// HKETA_CPP_UI_PHASE1 — Android 平台層（唯一含 Android header 嘅檔）。
//
// android.app.NativeActivity (framework class) 直接 dlopen libhketa_native_ui.so
// 並呼叫 ANativeActivity_onCreate。App 側 0 個 .java / 0 個 .kt / 0 dex：
//   - 所有「畫咩、點排、撳邊度」決策喺 hketa_ui_core.cpp（純 C++17）
//   - 所有官方資料決策喺原有 42 個 .cpp（libhketa 決策層）
//   - 呢個檔只做 EGL/GLES2 初始化、touch 收集、DrawCmd 執行
//
// ⚠️ 如實（第一期）：
//   1) 用 polling render loop，未用 ALooper 事件驅動（慳複雜度，耗電較高，第二期改）
//   2) 內建 5x7 ASCII bitmap font（ASCII 32..95）；中文原文保留喺 DrawCmd，
//      ascii=false 時逐字畫一個方框標示「待字型 atlas」，唔扮畫到中文
//   3) 官方 packed rows 未接 transport：hketa_transport_framework.cpp 用 JNI
//      reflection 行 Android TLS，需要 AttachCurrentThread；第二期接線
//   4) 只畫主頁＋詳情骨架＋其餘頁「PHASE SCHEDULED」佔位，見 roadmap
//   5) 未經 NDK/真機編譯驗證（本機冇 SDK/NDK），CI 首次 build 要睇 log
#include "hketa_ui_core.h"

#ifdef __ANDROID__

#include <android/configuration.h>
#include <android/input.h>
#include <android/log.h>
#include <android/looper.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>

#include <pthread.h>
#include <unistd.h>

#include <cmath>
#include <cstring>
#include <vector>

namespace {

constexpr const char* kTag = "HKETA_CPP_UI";
void logI(const char* s) { __android_log_print(ANDROID_LOG_INFO, kTag, "%s", s); }
void logE(const char* s) { __android_log_print(ANDROID_LOG_ERROR, kTag, "%s", s); }

// ---- 5x7 ASCII font, ASCII 32..95 (64 glyphs), 每 glyph 7 個 5-bit row ----
// bit 4 = 左，bit 0 = 右。只覆蓋大寫／數字／標點，夠第一期 tab + 路線號 + 分鐘用。
static const unsigned char kFont[64][7] = {
 {0,0,0,0,0,0,0}, {4,4,4,4,4,0,4}, {10,10,0,0,0,0,0}, {10,10,31,10,31,10,10},
 {4,15,20,14,5,30,4}, {24,25,2,4,8,19,3}, {12,18,20,8,21,18,13}, {4,4,0,0,0,0,0},
 {2,4,8,8,8,4,2}, {8,4,2,2,2,4,8}, {0,10,4,31,4,10,0}, {0,4,4,31,4,4,0},
 {0,0,0,0,4,4,8}, {0,0,0,31,0,0,0}, {0,0,0,0,0,12,12}, {1,2,2,4,8,16,16},
 {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
 {31,1,2,6,1,17,14}, {2,6,10,18,31,2,2}, {31,16,30,1,1,17,14},
 {6,8,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
 {14,17,17,15,1,2,12}, {0,4,0,4,0,0,0}, {0,4,0,4,4,8,0},
 {2,4,8,16,8,4,2}, {0,0,31,0,31,0,0}, {8,4,2,1,2,4,8},
 {14,17,1,2,4,0,4}, {14,17,23,21,23,16,14}, {4,10,17,17,31,17,17},
 {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
 {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16}, {14,17,16,23,17,17,15},
 {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14}, {7,2,2,2,18,18,12},
 {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31}, {17,27,21,21,17,17,17},
 {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
 {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17}, {15,16,16,14,1,1,30},
 {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14}, {17,17,17,17,10,10,4},
 {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17}, {17,17,10,4,4,4,4},
 {31,1,2,4,8,16,31}, {14,8,8,8,8,8,14}, {16,8,4,2,1,0,0},
 {14,2,2,2,2,2,14}, {4,10,0,0,0,0,0}, {0,0,0,0,0,0,31}
};
constexpr int kAtlasCols = 16, kAtlasRows = 4, kGlyphW = 8, kGlyphH = 8;

struct Engine {
    ANativeActivity* activity = nullptr;
    ANativeWindow* window = nullptr;
    AInputQueue* queue = nullptr;
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    GLuint program = 0, tex = 0;
    GLint aPos = -1, aUv = -1, uColor = -1, uUseTex = -1, uTex = -1;
    volatile bool running = false;
    volatile bool windowReady = false;
    volatile bool paused = false;
    pthread_t thread{};
    hketa::ui::Model model;
    float lastX = 0.f, lastY = 0.f;
    bool dragging = false;
};

static Engine* g_engine = nullptr;

const char* kVert =
  "attribute vec2 aPos; attribute vec2 aUv; varying vec2 vUv;"
  "void main(){ vUv=aUv; gl_Position=vec4(aPos,0.0,1.0); }";
const char* kFrag =
  "precision mediump float; varying vec2 vUv; uniform vec4 uColor;"
  "uniform sampler2D uTex; uniform float uUseTex;"
  "void main(){ float a = mix(1.0, texture2D(uTex,vUv).a, uUseTex);"
  " gl_FragColor = vec4(uColor.rgb, uColor.a*a); }";

GLuint compile(GLenum t, const char* src) {
    GLuint s = glCreateShader(t);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { logE("shader compile failed"); glDeleteShader(s); return 0; }
    return s;
}

void rgba(std::uint32_t c, float out[4]) {
    out[0] = static_cast<float>(c & 0xFF) / 255.f;
    out[1] = static_cast<float>((c >> 8) & 0xFF) / 255.f;
    out[2] = static_cast<float>((c >> 16) & 0xFF) / 255.f;
    out[3] = static_cast<float>((c >> 24) & 0xFF) / 255.f;
}

void quad(Engine* e, float x0, float y0, float x1, float y1,
          float u0, float v0, float u1, float v1) {
    const float W = static_cast<float>(e->model.widthPx);
    const float H = static_cast<float>(e->model.heightPx);
    float p[8] = {
        x0 / W * 2.f - 1.f, 1.f - y0 / H * 2.f,
        x1 / W * 2.f - 1.f, 1.f - y0 / H * 2.f,
        x0 / W * 2.f - 1.f, 1.f - y1 / H * 2.f,
        x1 / W * 2.f - 1.f, 1.f - y1 / H * 2.f};
    float uv[8] = {u0,v0, u1,v0, u0,v1, u1,v1};
    glVertexAttribPointer(e->aPos, 2, GL_FLOAT, GL_FALSE, 0, p);
    glVertexAttribPointer(e->aUv, 2, GL_FLOAT, GL_FALSE, 0, uv);
    glEnableVertexAttribArray(e->aPos);
    glEnableVertexAttribArray(e->aUv);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void drawRect(Engine* e, const hketa::ui::DrawCmd& c) {
    float col[4]; rgba(c.color, col);
    glUniform4fv(e->uColor, 1, col);
    glUniform1f(e->uUseTex, 0.f);
    quad(e, c.x, c.y, c.x + c.w, c.y + c.h, 0.f, 0.f, 0.f, 0.f);
}

// 第一期中文降級：逐字畫一個空心方框，明確標示「待字型 atlas」，唔扮畫到。
void drawNonAsciiPlaceholder(Engine* e, const hketa::ui::DrawCmd& c) {
    float col[4]; rgba(c.color, col);
    glUniform4fv(e->uColor, 1, col);
    glUniform1f(e->uUseTex, 0.f);
    const float sz = c.textPx * 0.8f;
    std::size_t chars = 0;
    for (unsigned char ch : c.text) if (ch >= 128) ++chars;
    if (chars == 0) chars = c.text.size();
    for (std::size_t i = 0; i < chars && i < 24; ++i) {
        const float x = c.x + static_cast<float>(i) * sz;
        quad(e, x, c.y, x + sz, c.y + c.textPx * 0.1f, 0,0,0,0);
        quad(e, x, c.y + c.textPx * 0.9f, x + sz, c.y + c.textPx, 0,0,0,0);
        quad(e, x, c.y, x + c.textPx * 0.08f, c.y + c.textPx, 0,0,0,0);
        quad(e, x + sz - c.textPx * 0.08f, c.y, x + sz, c.y + c.textPx, 0,0,0,0);
    }
}

void drawText(Engine* e, const hketa::ui::DrawCmd& c) {
    if (!c.ascii) { drawNonAsciiPlaceholder(e, c); return; }
    float col[4]; rgba(c.color, col);
    glUniform4fv(e->uColor, 1, col);
    glUniform1f(e->uUseTex, 1.f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, e->tex);
    glUniform1i(e->uTex, 0);
    const float cw = c.textPx * 0.62f;
    const float ch = c.textPx;
    for (std::size_t i = 0; i < c.text.size(); ++i) {
        int g = static_cast<unsigned char>(c.text[i]) - 32;
        if (g < 0 || g >= 64) g = 0;
        const float u0 = static_cast<float>(g % kAtlasCols) / kAtlasCols;
        const float v0 = static_cast<float>(g / kAtlasCols) / kAtlasRows;
        const float u1 = u0 + 1.f / kAtlasCols;
        const float v1 = v0 + 1.f / kAtlasRows;
        const float x = c.x + static_cast<float>(i) * cw;
        quad(e, x, c.y, x + cw, c.y + ch, u0, v0, u1, v1);
    }
}

bool initGl(Engine* e) {
    e->display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (e->display == EGL_NO_DISPLAY) { logE("eglGetDisplay failed"); return false; }
    if (!eglInitialize(e->display, nullptr, nullptr)) { logE("eglInitialize failed"); return false; }
    const EGLint attribs[] = {EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
                              EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_RED_SIZE, 8,
                              EGL_NONE};
    EGLConfig cfg; EGLint n = 0;
    if (!eglChooseConfig(e->display, attribs, &cfg, 1, &n) || n < 1) {
        logE("eglChooseConfig failed"); return false;
    }
    e->surface = eglCreateWindowSurface(e->display, cfg, e->window, nullptr);
    if (e->surface == EGL_NO_SURFACE) { logE("eglCreateWindowSurface failed"); return false; }
    const EGLint ctx[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    e->context = eglCreateContext(e->display, cfg, EGL_NO_CONTEXT, ctx);
    if (!eglMakeCurrent(e->display, e->surface, e->surface, e->context)) {
        logE("eglMakeCurrent failed"); return false;
    }
    GLuint vs = compile(GL_VERTEX_SHADER, kVert), fs = compile(GL_FRAGMENT_SHADER, kFrag);
    if (!vs || !fs) return false;
    e->program = glCreateProgram();
    glAttachShader(e->program, vs); glAttachShader(e->program, fs);
    glLinkProgram(e->program);
    GLint ok = 0; glGetProgramiv(e->program, GL_LINK_STATUS, &ok);
    if (!ok) { logE("program link failed"); return false; }
    glUseProgram(e->program);
    e->aPos = glGetAttribLocation(e->program, "aPos");
    e->aUv = glGetAttribLocation(e->program, "aUv");
    e->uColor = glGetUniformLocation(e->program, "uColor");
    e->uUseTex = glGetUniformLocation(e->program, "uUseTex");
    e->uTex = glGetUniformLocation(e->program, "uTex");
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // 8x8×64 glyph atlas (128×32)，一次性上傳。
    const int AW = kAtlasCols * kGlyphW, AH = kAtlasRows * kGlyphH;
    std::vector<unsigned char> px(AW * AH, 0);
    for (int g = 0; g < 64; ++g)
        for (int r = 0; r < 7; ++r)
            for (int c = 0; c < 5; ++c)
                if (kFont[g][r] & (1 << (4 - c)))
                    px[(g / kAtlasCols * kGlyphH + r) * AW +
                       (g % kAtlasCols * kGlyphW + c)] = 255;
    glGenTextures(1, &e->tex);
    glBindTexture(GL_TEXTURE_2D, e->tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, AW, AH, 0,
                 GL_ALPHA, GL_UNSIGNED_BYTE, px.data());
    logI("EGL/GLES2 ready; ASCII atlas uploaded");
    return true;
}

void releaseGl(Engine* e) {
    if (e->display != EGL_NO_DISPLAY) {
        eglMakeCurrent(e->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (e->surface != EGL_NO_SURFACE) eglDestroySurface(e->display, e->surface);
        if (e->context != EGL_NO_CONTEXT) eglDestroyContext(e->display, e->context);
        eglTerminate(e->display);
    }
    e->surface = EGL_NO_SURFACE; e->context = EGL_NO_CONTEXT; e->display = EGL_NO_DISPLAY;
}

void processInput(Engine* e) {
    if (!e->queue) return;
    AInputEvent* ev = nullptr;
    while (AInputQueue_getEvent(e->queue, &ev) >= 0) {
        if (AInputQueue_preDispatchEvent(e->queue, ev)) continue;
        if (AInputEvent_getType(ev) == AINPUT_EVENT_TYPE_MOTION) {
            const int32_t act = AMotionEvent_getAction(ev) & AMOTION_EVENT_ACTION_MASK;
            const float x = AMotionEvent_getX(ev, 0);
            const float y = AMotionEvent_getY(ev, 0);
            if (act == AMOTION_EVENT_ACTION_DOWN) {
                e->dragging = true; e->lastX = x; e->lastY = y;
            } else if (act == AMOTION_EVENT_ACTION_MOVE && e->dragging) {
                const float dy = y - e->lastY;
                if (std::fabs(dy) > 4.f) {
                    e->model = hketa::ui::reduce(e->model,
                        hketa::ui::hitTest(e->model, x, y, true, dy));
                    e->lastY = y;
                }
            } else if (act == AMOTION_EVENT_ACTION_UP) {
                if (e->dragging && std::fabs(y - e->lastY) < 12.f &&
                    std::fabs(x - e->lastX) < 12.f) {
                    e->model = hketa::ui::reduce(e->model,
                        hketa::ui::hitTest(e->model, x, y, false, 0.f));
                }
                e->dragging = false;
            }
        }
        AInputQueue_finishEvent(e->queue, ev, 0);
    }
}

void* renderThread(void* arg) {
    Engine* e = static_cast<Engine*>(arg);
    bool glReady = false;
    while (e->running) {
        if (e->paused) { usleep(66000); continue; }
        if (e->windowReady && !glReady && e->window) glReady = initGl(e);
        processInput(e);
        if (glReady) {
            const int w = ANativeWindow_getWidth(e->window);
            const int h = ANativeWindow_getHeight(e->window);
            e->model.widthPx = w > 0 ? w : e->model.widthPx;
            e->model.heightPx = h > 0 ? h : e->model.heightPx;
            glViewport(0, 0, e->model.widthPx, e->model.heightPx);
            glClearColor(0.95f, 0.95f, 0.95f, 1.f);
            glClear(GL_COLOR_BUFFER_BIT);
            for (const auto& c : hketa::ui::layout(e->model)) {
                if (c.kind == hketa::ui::DrawKind::RECT) drawRect(e, c);
                else if (c.kind == hketa::ui::DrawKind::TEXT) drawText(e, c);
            }
            eglSwapBuffers(e->display, e->surface);
        }
        usleep(33000);  // ~30fps polling loop（第二期改 ALooper 事件驅動）
    }
    if (glReady) releaseGl(e);
    return nullptr;
}

void onStart(ANativeActivity*) {}
void onResume(ANativeActivity*) { if (g_engine) g_engine->paused = false; }
void onPause(ANativeActivity*)   { if (g_engine) g_engine->paused = true; }
void onStop(ANativeActivity*) {}
void onDestroy(ANativeActivity*) {
    if (!g_engine) return;
    g_engine->running = false;
    g_engine->paused = false;
    pthread_join(g_engine->thread, nullptr);
    g_engine = nullptr;
}
void onWindowFocusChanged(ANativeActivity*, int) {}
void onNativeWindowCreated(ANativeActivity*, ANativeWindow* w) {
    if (g_engine) { g_engine->window = w; g_engine->windowReady = true; }
}
void onNativeWindowResized(ANativeActivity*, ANativeWindow*) {}
void onNativeWindowRedrawNeeded(ANativeActivity*, ANativeWindow*) {}
void onNativeWindowDestroyed(ANativeActivity*, ANativeWindow*) {
    if (g_engine) { g_engine->windowReady = false; g_engine->window = nullptr; }
}
void onInputQueueCreated(ANativeActivity*, AInputQueue* q) {
    if (g_engine) g_engine->queue = q;
}
void onInputQueueDestroyed(ANativeActivity*, AInputQueue*) {
    if (g_engine) g_engine->queue = nullptr;
}
void onContentRectChanged(ANativeActivity*, const ARect*) {}
void onConfigurationChanged(ANativeActivity* a) {
    // 摺疊／平板／轉向：模型尺寸由 renderThread 每幀讀 ANativeWindow，唔靠重建。
    if (g_engine) {
        g_engine->model.densityDpi = AConfiguration_getDensity(a->config);
        g_engine->model = hketa::ui::reduce(g_engine->model, hketa::ui::Action{});
    }
}
void onLowMemory(ANativeActivity*) {}
void onSaveInstanceState(ANativeActivity*, void*, size_t*) {}

}  // namespace

extern "C" __attribute__((visibility("default")))
void ANativeActivity_onCreate(ANativeActivity* activity, void* savedState,
                              size_t savedStateSize) {
    (void)savedState; (void)savedStateSize;
    logI("ANativeActivity_onCreate: pure C++ UI, hasCode=false");
    if (g_engine) { logE("double onCreate"); return; }
    Engine* e = new Engine();
    e->activity = activity;
    e->model = hketa::ui::initialModel(1080, 1920, AConfiguration_getDensity(activity->config));
    // 第一期刻意唔注入任何假資料：cards 空 -> 狀態列 "LOADING / official catalogue pending"
    // 第二期由 hketa_native 決策層（JNI reflection transport）填 packed rows。
    activity->callbacks->onStart = onStart;
    activity->callbacks->onResume = onResume;
    activity->callbacks->onPause = onPause;
    activity->callbacks->onStop = onStop;
    activity->callbacks->onDestroy = onDestroy;
    activity->callbacks->onWindowFocusChanged = onWindowFocusChanged;
    activity->callbacks->onNativeWindowCreated = onNativeWindowCreated;
    activity->callbacks->onNativeWindowResized = onNativeWindowResized;
    activity->callbacks->onNativeWindowRedrawNeeded = onNativeWindowRedrawNeeded;
    activity->callbacks->onNativeWindowDestroyed = onNativeWindowDestroyed;
    activity->callbacks->onInputQueueCreated = onInputQueueCreated;
    activity->callbacks->onInputQueueDestroyed = onInputQueueDestroyed;
    activity->callbacks->onContentRectChanged = onContentRectChanged;
    activity->callbacks->onConfigurationChanged = onConfigurationChanged;
    activity->callbacks->onLowMemory = onLowMemory;
    activity->callbacks->onSaveInstanceState = onSaveInstanceState;
    e->running = true;
    g_engine = e;
    pthread_create(&e->thread, nullptr, renderThread, e);
}

#else
// 桌面／CI 無 NDK 時空 TU：決策層由 harness 真跑，平台層唔假編譯。
[[maybe_unused]] const char* kPlatformAndroidOnly = "ANativeActivity_onCreate is __ANDROID__ only";
#endif
