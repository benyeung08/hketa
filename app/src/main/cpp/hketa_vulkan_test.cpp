// VULKAN_FIRST harness — g++ -std=c++17 -Wall -Wextra -Werror 真跑。
//
// 用户改口：有 Vulkan 直接用 Vulkan；**只有無 Vulkan** 先用 Android OpenGL ES。
// A 段：後端決策（Vulkan 優先、GLES 後備、有 Vulkan 唔准行 GLES、
//       其他平台 WSI 仍拒、狀態機、兩條幀路徑）。
// B 段：std::filesystem 直接審平台層／Manifest／CMake／CI。
// 只用 C++17 標準庫，零 Android／JNI／Vulkan／EGL header／第三方依賴。
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "hketa_vulkan.h"

namespace fs = std::filesystem;
static int passed = 0;
static void ok(bool c, const char* m) {
    if (!c) { std::printf("FAIL: %s\n", m); std::exit(1); }
    ++passed;
}
static std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s; s << f.rdbuf(); return s.str();
}
static bool has(const std::string& h, const std::string& n) {
    return h.find(n) != std::string::npos;
}
static int occurrences(const std::string& h, const std::string& n) {
    int c = 0; size_t p = 0;
    while ((p = h.find(n, p)) != std::string::npos) { ++c; p += n.size(); }
    return c;
}
static std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
static std::string codeOnly(const std::string& s) {
    std::string t;
    bool line = false, block = false, str = false;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i], n = i + 1 < s.size() ? s[i + 1] : '\0';
        if (line) { if (c == '\n') { line = false; t += c; } continue; }
        if (block) { if (c == '*' && n == '/') { block = false; ++i; } continue; }
        if (str) {
            if (c == '\\') { ++i; continue; }
            if (c == '"') str = false;
            continue;
        }
        if (c == '/' && n == '/') { line = true; ++i; continue; }
        if (c == '/' && n == '*') { block = true; ++i; continue; }
        if (c == '"') { str = true; continue; }
        t += c;
    }
    return t;
}
static std::string call(const std::string& m,
                        std::initializer_list<std::string> a = {}) {
    return hketa::vulkan::invoke(m, std::vector<std::string>(a));
}

int main(int argc, char** argv) {
    const fs::path ROOT = argc > 1 ? fs::path(argv[1]) : fs::path(".");
    const fs::path CPP = ROOT / "app/src/main/cpp";
    const fs::path MAN = ROOT / "app/src/main/AndroidManifest.xml";
    const fs::path RES = ROOT / "app/src/main/res";

    // ================================================================ A ===
    ok(hketa::vulkan::handles("gpuBackend"), "A1 handles 登記");
    ok(!hketa::vulkan::handles("noSuchMethod"), "A2 未登記 method 唔受理");
    ok(call("gpuBackend") == "VULKAN", "A3 無參默認有 Vulkan -> VULKAN");
    ok(call("gpuBackend", {"1"}) == "VULKAN", "A4 顯式有 Vulkan -> VULKAN");
    ok(call("gpuBackend", {"0"}) == "GLES", "A5 無 Vulkan -> GLES");
    ok(call("devicePolicy") == "VULKAN_FIRST_GLES_FALLBACK",
       "A6 政策：Vulkan 優先、GLES 後備（唔再零降級）");
    ok(call("status") == "VK_FIRST_GLES_FALLBACK_ANDROID_WSI",
       "A7 狀態標記");
    ok(call("wsiExtension") == "VK_KHR_android_surface", "A8 Android Vulkan WSI");
    ok(has(call("glesWsi"), "eglCreateWindowSurface(ANativeWindow)") &&
       has(call("glesWsi"), "EGL_CONTEXT_CLIENT_VERSION_2"),
       "A9 GLES WSI 都係 Android ANativeWindow");
    ok(call("instanceExtensions") == "VK_KHR_surface,VK_KHR_android_surface",
       "A10 Vulkan instance extensions");
    ok(call("deviceExtensions") == "VK_KHR_swapchain", "A11 device extension");

    // 核心：有 Vulkan 就只准 VULKAN；無 Vulkan 就只准 GLES。
    ok(call("backendAllowed", {"1", "VULKAN"}) == "OK", "A12 有 Vulkan 用 Vulkan");
    ok(call("backendAllowed", {"1", "GLES"}) == "REJECT",
       "A13 有 Vulkan **唔准**行 GLES");
    ok(call("backendAllowed", {"1", "EGL"}) == "REJECT", "A14 有 Vulkan 唔准 EGL");
    ok(call("backendAllowed", {"0", "GLES"}) == "OK", "A15 無 Vulkan 用 GLES");
    ok(call("backendAllowed", {"0", "VULKAN"}) == "REJECT",
       "A16 無 Vulkan 唔扮用 Vulkan");
    ok(call("backendAllowed", {"0", "EGL"}) == "REJECT" &&
       call("backendAllowed", {"1", "UNKNOWN"}) == "REJECT",
       "A17 其餘組合一律 REJECT");

    ok(call("minApi") == "24" && call("glesMinApi") == "8",
       "A18 Vulkan 由 API 24、GLES2 由 API 8（歷史事實）");
    ok(call("apiSupported", {"23"}) == "0" &&
       call("apiSupported", {"24"}) == "1" &&
       call("apiSupported", {"37"}) == "1",
       "A19 Android 7.0 (24) -> 17 (37) Vulkan 可用");
    ok(call("vulkanVersion") == "0x400000", "A20 Vulkan 1.0 基線");

    for (const char* e : {"VK_KHR_surface", "VK_KHR_android_surface",
                          "VK_KHR_swapchain",
                          "VK_KHR_get_physical_device_properties2",
                          "VK_EXT_debug_utils"}) {
        ok(call("acceptExtension", {e}) == "1", "A21 Vulkan 白名單接受");
    }
    for (const char* e : {"VK_KHR_xlib_surface", "VK_KHR_xcb_surface",
                          "VK_KHR_wayland_surface", "VK_KHR_win32_surface",
                          "VK_MVK_macos_surface", "VK_KHR_display",
                          "VK_EXT_metal_surface", "VK_UNKNOWN_EXT"}) {
        ok(call("acceptExtension", {e}) == "0", "A26 其他平台 WSI 全拒");
    }
    // 而家 Android GLES 係合法後備；其他平台後端仍然 REJECT。
    ok(call("rejectFallback", {"GLES"}) == "OK" &&
       call("rejectFallback", {"libGLESv2.so"}) == "OK" &&
       call("rejectFallback", {"libEGL.so"}) == "OK",
       "A34 Android GLES/EGL 後備合法");
    ok(call("rejectFallback", {"VK_KHR_wayland_surface"}) == "REJECT" &&
       call("rejectFallback", {"VK_KHR_win32_surface"}) == "REJECT" &&
       call("rejectFallback", {"VK_MVK_macos_surface"}) == "REJECT",
       "A35 非 Android 平台後端仍 REJECT");

    ok(call("selectQueue", {"1", "1"}) == "GRAPHICS_PRESENT", "A36 graphics+present");
    ok(call("selectQueue", {"1", "0"}) == "REJECT" &&
       call("selectQueue", {"0", "1"}) == "REJECT", "A37 缺一即拒");

    ok(call("init", {"23", "1"}) == "GLES|NO_VULKAN_API",
       "A38 API<24 -> GLES 後備（唔再 UNSUPPORTED）");
    ok(call("init", {"24", "0"}) == "GLES|NO_VULKAN_DEVICE",
       "A39 API24 無 Vulkan 裝置 -> GLES");
    ok(call("init", {"37", "0"}) == "GLES|NO_VULKAN_DEVICE",
       "A40 Android 17 無裝置都係 GLES");
    ok(call("init", {"24", "1"}) ==
       "READY|CREATE_INSTANCE|ENUMERATE_PHYSICAL_DEVICES|CREATE_DEVICE",
       "A41 有裝置 -> 直接 Vulkan");
    ok(has(call("init", {"37", "1"}), "READY"), "A42 API37 有裝置 READY");

    ok(call("onWindow", {"UNINIT", "NATIVE_WINDOW_CREATED"}) ==
       "SURFACE|CREATE_ANDROID_SURFACE", "A43 Vulkan surface 建立");
    ok(call("onWindow", {"SWAPCHAIN", "NATIVE_WINDOW_RESIZED"}) ==
       "SWAPCHAIN|RECREATE_SWAPCHAIN", "A44 resize -> 重建 swapchain");
    ok(call("onWindow", {"SWAPCHAIN", "NATIVE_WINDOW_DESTROYED"}) ==
       "READY|DESTROY_SURFACE", "A45 Vulkan 視窗銷毀");
    ok(call("onWindow", {"SWAPCHAIN", "APP_CMD_PAUSE"}) == "PAUSED|STOP_FRAMES",
       "A46 Vulkan 暫停停幀");
    ok(call("onWindow", {"SWAPCHAIN", "NO_VULKAN_DEVICE"}) ==
       "GLES|CREATE_EGL_SURFACE", "A47 無 Vulkan 裝置 -> 降級 GLES");
    ok(call("onWindow", {"SWAPCHAIN", "DEVICE_LOST"}) ==
       "GLES|CREATE_EGL_SURFACE" &&
       call("onWindow", {"SURFACE", "VULKAN_LOADER_FAILED"}) ==
       "GLES|CREATE_EGL_SURFACE",
       "A48 DEVICE_LOST / loader 失敗都降級 GLES");
    ok(call("onWindow", {"GLES", "APP_CMD_PAUSE"}) == "PAUSED|STOP_GLES_FRAMES" &&
       call("onWindow", {"GLES", "NATIVE_WINDOW_DESTROYED"}) ==
       "READY|DESTROY_EGL_SURFACE",
       "A49 GLES 狀態機");
    ok(call("onWindow", {"PAUSED", "APP_CMD_RESUME"}) ==
       "PAUSED|RESUME_FRAMES", "A50 恢復");

    ok(call("frame", {"SWAPCHAIN"}) ==
       "ACQUIRE_NEXT_IMAGE|RECORD_COMMAND_BUFFER|"
       "SUBMIT_GRAPHICS_QUEUE|QUEUE_PRESENT|SWAPCHAIN",
       "A51 Vulkan 一幀路徑");
    ok(call("frame", {"PAUSED"}) == "SKIP|PAUSED" &&
       call("frame", {"UNINIT"}) == "SKIP|UNINIT", "A52 未就緒唔畫");
    ok(call("glesFrame") == "eglMakeCurrent|glClearColor|glClear|eglSwapBuffers",
       "A53 GLES 一幀路徑");
    ok(call("swapchainFormat") == "VK_FORMAT_R8G8B8A8_UNORM", "A54 格式");
    ok(call("presentMode") == "VK_PRESENT_MODE_FIFO_KHR", "A55 FIFO");
    const std::string vkApi = call("apiCalls");
    ok(has(vkApi, "vkCreateAndroidSurfaceKHR") && has(vkApi, "vkQueuePresentKHR") &&
       has(vkApi, "vkQueueSubmit"), "A56 Vulkan API 鏈完整");
    ok(!has(vkApi, "egl") && !has(vkApi, "glClear") && !has(vkApi, "GLES"),
       "A57 Vulkan 幀路徑零 GLES 混入");
    const std::string glesApi = call("glesApiCalls");
    ok(has(glesApi, "eglCreateWindowSurface") && has(glesApi, "eglSwapBuffers") &&
       has(glesApi, "glClearColor") && has(glesApi, "eglTerminate"),
       "A58 GLES API 鏈完整且可釋放");
    ok(!has(glesApi, "vkQueue") && !has(glesApi, "vkCreate"),
       "A59 GLES 幀路徑零 Vulkan 混入");
    ok(call("noSuchMethod") == "", "A60 未登記 method 唔扮成功");

    // ================================================================ B ===
    const std::string dec = slurp(CPP / "hketa_vulkan.cpp");
    const std::string plat = slurp(CPP / "hketa_vulkan_android.cpp");
    const std::string platCode = codeOnly(plat);
    const std::string man = slurp(MAN);
    const std::string cmake = slurp(CPP / "CMakeLists.txt");
    const std::string wf = slurp(ROOT / ".github/workflows/build-apk.yml");
    const std::string pf = slurp(ROOT / "scripts/preflight.py");

    ok(fs::is_regular_file(CPP / "hketa_vulkan.h") &&
       fs::is_regular_file(CPP / "hketa_vulkan.cpp") &&
       fs::is_regular_file(CPP / "hketa_vulkan_android.cpp") &&
       fs::is_regular_file(CPP / "hketa_vulkan_test.cpp"),
       "B1 4 個 C++ 檔隨包");
    ok(!has(dec, "#include <vulkan/") && !has(dec, "#include <android/") &&
       !has(dec, "#include <EGL/") && !has(dec, "#include <GLES"),
       "B2 決策層零平台 header（可桌面真跑）");
    ok(has(plat, "#ifdef __ANDROID__") && has(plat, "#else") &&
       has(plat, "ANativeActivity_onCreate"), "B3 平台層 __ANDROID__ gate");
    for (const char* s : {"VK_KHR_android_surface", "vkCreateAndroidSurfaceKHR",
                          "VkAndroidSurfaceCreateInfoKHR", "ANativeWindow",
                          "VK_KHR_swapchain", "vkCreateSwapchainKHR",
                          "vkQueueSubmit", "vkQueuePresentKHR",
                          "VK_PRESENT_MODE_FIFO_KHR"}) {
        ok(has(plat, s), "B4 Vulkan 必需符號仍在");
    }
    for (const char* s : {"#include <EGL/egl.h>", "#include <GLES2/gl2.h>",
                          "eglGetDisplay", "eglCreateWindowSurface",
                          "EGL_OPENGL_ES2_BIT", "EGL_CONTEXT_CLIENT_VERSION",
                          "eglMakeCurrent", "glClearColor", "glClear",
                          "eglSwapBuffers", "eglTerminate",
                          "fallbackToGles", "tryVulkan", "useVulkan"}) {
        ok(has(plat, s), "B18 Android GLES fallback 必需符號");
    }
    ok(has(plat, "if (e.useVulkan) drawVulkanFrame(e);") &&
       has(plat, "else             drawGlesFrame(e);"),
       "B32 分流：有 Vulkan 唔會行 GLES");
    ok(plat.find("if (tryVulkan(*e, w))") < plat.find("fallbackToGles(*e, w)"),
       "B33 先試 Vulkan、失敗先 fallback");
    ok(has(plat, "\"backendAllowed\", {\"1\", \"VULKAN\"}") &&
       has(plat, "\"backendAllowed\", {\"0\", \"GLES\"}"),
       "B34 兩條路徑都問決策層，唔自己硬 coding");
    ok(!has(upper(platCode), "XLIB") && !has(upper(platCode), "WAYLAND") &&
       !has(upper(platCode), "WIN32") && !has(upper(platCode), "MACOS"),
       "B35 平台層零其他平台 WSI");
    ok(has(plat, "visibility(\"default\")") && has(plat, "extern \"C\""),
       "B36 NativeActivity 入口有導出");

    ok(has(man, "android.hardware.vulkan.version") &&
       has(man, "android.hardware.vulkan.level") &&
       occurrences(man, "android:required=\"false\"") == 2 &&
       !has(man, "android:required=\"true\""),
       "B37 Manifest required=false（否則無 Vulkan 裝置裝唔到，冇得 fallback）");
    ok(has(man, "android.app.NativeActivity") &&
       has(man, "android.app.lib_name") && has(man, "hketa_vulkan"),
       "B38 NativeActivity + lib_name");
    ok(occurrences(man, "android.intent.action.MAIN") == 1 &&
       occurrences(man, "android.intent.category.LAUNCHER") == 1,
       "B39 現有 launcher 未被搶走");
    ok(occurrences(man, "android:resizeableActivity=\"true\"") == 6,
       "B40 六個 Activity 可調整尺寸");

    ok(has(cmake, "add_library(hketa_vulkan SHARED") &&
       has(cmake, "find_library(vulkan-lib vulkan)") &&
       has(cmake, "find_library(egl-lib EGL)") &&
       has(cmake, "find_library(gles-lib GLESv2)") &&
       has(cmake, "HKETA_VULKAN_FIRST"),
       "B41 CMake 鏈 libvulkan + libEGL + libGLESv2");
    ok(has(wf, "HKETA_VULKAN_CPP") && has(wf, "hketa_vulkan_test.cpp") &&
       has(pf, "hketa_vulkan_android.cpp"),
       "B42 workflow / preflight 覆蓋");
    ok(has(slurp(ROOT / "app/build.gradle.kts"), "versionName = \"1.0.5\"") &&
       has(slurp(ROOT / "app/build.gradle.kts"), "versionCode = 6"),
       "B43 版本仍 v1.0.5 / 6");
    for (const char* f : {"values", "values-en", "values-zh-rCN"}) {
        ok(occurrences(slurp(RES / f / "strings.xml"), "<string name=\"") == 366,
           "B44 三語 366:366:366 不變");
    }
    int kt = 0;
    for (const auto& e : fs::directory_iterator(ROOT / "app/src/main/java/hk/eta/app/ui"))
        if (e.is_regular_file() && e.path().extension() == ".kt") ++kt;
    ok(kt == 45, "B47 45 個 ui/*.kt 一個都冇郁");

    std::printf("hketa_vulkan_test OK: %d assertions | "
                "VULKAN_FIRST / GLES only when no Vulkan / Android WSI | "
                "A decisions + B Manifest/CMake/CI audit | g++ -Werror\n", passed);
    return 0;
}
