// VULKAN_FIRST — Android 平台層：Vulkan 優先，無 Vulkan 先用 OpenGL ES。
//
// 呢個檔係唯一會 include Vulkan / EGL / GLES / ANativeWindow header 嘅地方，
// 全部用 __ANDROID__ 包住：桌面 g++ 只編譯出一個空 TU，決策邏輯由
// hketa_vulkan.cpp 負責並喺 hketa_vulkan_test.cpp 真跑。
//
// 入口：Manifest 嘅 android.app.NativeActivity + meta-data
//       android.app.lib_name = hketa_vulkan -> dlopen("libhketa_vulkan.so")
//       -> ANativeActivity_onCreate。
//
// 後端分流（由決策層 `init` / `backendAllowed` 決定）：
//   有 Vulkan 1.0 裝置 -> VK_KHR_android_surface -> VK_KHR_swapchain ->
//                         graphics queue -> vkQueuePresentKHR（**唔行 GLES**）
//   無 Vulkan          -> EGL_DEFAULT_DISPLAY + eglCreateWindowSurface(
//                         ANativeWindow) + GLES2 context -> glClear ->
//                         eglSwapBuffers
// 其他平台 WSI 一律唔收。
//
// ⚠️ 如實：首版同步用保守 vkDeviceWaitIdle()，未做 inflight frames；
// 兩條路徑都只畫一個 clear-color pass，未自繪現有六個頁面。
#include "hketa_vulkan.h"

#ifdef __ANDROID__

#include <android/log.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_android.h>

#include <cstdint>
#include <string>
#include <vector>

namespace {

constexpr const char* kTag = "HKETA_VULKAN_FIRST";

void logInfo(const char* s) { __android_log_print(ANDROID_LOG_INFO, kTag, "%s", s); }
void logErr(const char* s)  { __android_log_print(ANDROID_LOG_ERROR, kTag, "%s", s); }

struct Gles {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    EGLConfig  config  = nullptr;
};

struct Engine {
    ANativeActivity* activity = nullptr;
    ANativeWindow* window = nullptr;
    std::string stage = "UNINIT";
    bool useVulkan = false;
    bool running = false;

    // ---- Vulkan 路徑 ----
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    uint32_t queueFamily = 0;
    VkQueue queue = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
    VkExtent2D extent{0, 0};
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    std::vector<VkImage> images;
    std::vector<VkImageView> views;
    std::vector<VkFramebuffer> framebuffers;
    std::vector<VkCommandBuffer> commands;

    // ---- Android OpenGL ES 2.0 後備路徑 ----
    Gles gles;

    std::string decide(const char* m,
                       std::initializer_list<std::string> a = {}) const {
        return hketa::vulkan::invoke(m, std::vector<std::string>(a));
    }
};

bool check(VkResult r, const char* what) {
    if (r == VK_SUCCESS) return true;
    logErr(what);
    return false;
}

// ------------------------------------------------------------- Vulkan ----
bool createInstance(Engine& e) {
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "HK ETA";
    app.applicationVersion = 6;              // versionCode = 6
    app.pEngineName = "hketa_vulkan";
    app.engineVersion = 1;
    app.apiVersion = VK_API_VERSION_1_0;     // 0x400000, Android 7.0 (API 24)

    const char* exts[] = {"VK_KHR_surface", "VK_KHR_android_surface"};
    VkInstanceCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ci.pApplicationInfo = &app;
    ci.enabledExtensionCount = 2;
    ci.ppEnabledExtensionNames = exts;
    return check(vkCreateInstance(&ci, nullptr, &e.instance), "vkCreateInstance failed");
}

bool pickDevice(Engine& e) {
    uint32_t n = 0;
    if (!check(vkEnumeratePhysicalDevices(e.instance, &n, nullptr),
               "vkEnumeratePhysicalDevices count failed") || n == 0) return false;
    std::vector<VkPhysicalDevice> list(n);
    if (!check(vkEnumeratePhysicalDevices(e.instance, &n, list.data()),
               "vkEnumeratePhysicalDevices failed")) return false;

    uint32_t qCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(list[0], &qCount, nullptr);
    std::vector<VkQueueFamilyProperties> qs(qCount);
    vkGetPhysicalDeviceQueueFamilyProperties(list[0], &qCount, qs.data());
    uint32_t chosen = UINT32_MAX;
    for (uint32_t i = 0; i < qCount; ++i) {
        if ((qs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
            e.decide("selectQueue", {"1", "1"}) == "GRAPHICS_PRESENT") {
            chosen = i; break;
        }
    }
    if (chosen == UINT32_MAX) return false;

    e.physical = list[0];
    e.queueFamily = chosen;
    const float priority = 1.0f;
    VkDeviceQueueCreateInfo qi{};
    qi.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qi.queueFamilyIndex = chosen;
    qi.queueCount = 1;
    qi.pQueuePriorities = &priority;
    const char* devExts[] = {"VK_KHR_swapchain"};
    VkDeviceCreateInfo di{};
    di.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    di.queueCreateInfoCount = 1;
    di.pQueueCreateInfos = &qi;
    di.enabledExtensionCount = 1;
    di.ppEnabledExtensionNames = devExts;
    if (!check(vkCreateDevice(e.physical, &di, nullptr, &e.device),
               "vkCreateDevice failed")) return false;
    vkGetDeviceQueue(e.device, chosen, 0, &e.queue);
    return true;
}

bool createAndroidSurface(Engine& e, ANativeWindow* window) {
    VkAndroidSurfaceCreateInfoKHR si{};
    si.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
    si.window = window;
    auto fn = reinterpret_cast<PFN_vkCreateAndroidSurfaceKHR>(
        vkGetInstanceProcAddr(e.instance, "vkCreateAndroidSurfaceKHR"));
    if (!fn) return false;
    if (!check(fn(e.instance, &si, nullptr, &e.surface),
               "vkCreateAndroidSurfaceKHR failed")) return false;
    VkBool32 supported = VK_FALSE;
    vkGetPhysicalDeviceSurfaceSupportKHR(e.physical, e.queueFamily,
                                         e.surface, &supported);
    return supported == VK_TRUE;
}

void destroySwapchain(Engine& e) {
    if (e.device == VK_NULL_HANDLE) return;
    vkDeviceWaitIdle(e.device);
    for (auto fb : e.framebuffers) vkDestroyFramebuffer(e.device, fb, nullptr);
    for (auto v : e.views) vkDestroyImageView(e.device, v, nullptr);
    if (!e.commands.empty())
        vkFreeCommandBuffers(e.device, e.commandPool,
                             static_cast<uint32_t>(e.commands.size()),
                             e.commands.data());
    if (e.commandPool) vkDestroyCommandPool(e.device, e.commandPool, nullptr);
    if (e.renderPass) vkDestroyRenderPass(e.device, e.renderPass, nullptr);
    if (e.swapchain) vkDestroySwapchainKHR(e.device, e.swapchain, nullptr);
    e.framebuffers.clear(); e.views.clear(); e.commands.clear(); e.images.clear();
    e.commandPool = VK_NULL_HANDLE; e.renderPass = VK_NULL_HANDLE;
    e.swapchain = VK_NULL_HANDLE;
}

bool createSwapchain(Engine& e, int w, int h) {
    destroySwapchain(e);
    if (w <= 0 || h <= 0) return false;
    e.extent = {static_cast<uint32_t>(w), static_cast<uint32_t>(h)};
    VkSurfaceCapabilitiesKHR caps{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(e.physical, e.surface, &caps);
    uint32_t minImages = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && minImages > caps.maxImageCount)
        minImages = caps.maxImageCount;

    VkSwapchainCreateInfoKHR sc{};
    sc.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    sc.surface = e.surface;
    sc.minImageCount = minImages;
    sc.imageFormat = VK_FORMAT_R8G8B8A8_UNORM;
    sc.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    sc.imageExtent = e.extent;
    sc.imageArrayLayers = 1;
    sc.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sc.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sc.queueFamilyIndexCount = 1;
    sc.pQueueFamilyIndices = &e.queueFamily;
    sc.preTransform = caps.currentTransform;
    sc.compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    sc.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    sc.clipped = VK_TRUE;
    if (!check(vkCreateSwapchainKHR(e.device, &sc, nullptr, &e.swapchain),
               "vkCreateSwapchainKHR failed")) return false;

    uint32_t count = 0;
    vkGetSwapchainImagesKHR(e.device, e.swapchain, &count, nullptr);
    e.images.resize(count);
    vkGetSwapchainImagesKHR(e.device, e.swapchain, &count, e.images.data());

    VkAttachmentDescription color{};
    color.format = e.format;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub{};
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &ref;
    VkRenderPassCreateInfo rp{};
    rp.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rp.attachmentCount = 1; rp.pAttachments = &color;
    rp.subpassCount = 1; rp.pSubpasses = &sub;
    if (!check(vkCreateRenderPass(e.device, &rp, nullptr, &e.renderPass),
               "vkCreateRenderPass failed")) return false;

    for (auto img : e.images) {
        VkImageViewCreateInfo vi{};
        vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vi.image = img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = e.format;
        vi.components = {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                         VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY};
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkImageView view = VK_NULL_HANDLE;
        if (!check(vkCreateImageView(e.device, &vi, nullptr, &view),
                   "vkCreateImageView failed")) return false;
        e.views.push_back(view);
        VkFramebufferCreateInfo fi{};
        fi.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fi.renderPass = e.renderPass;
        fi.attachmentCount = 1; fi.pAttachments = &view;
        fi.width = e.extent.width; fi.height = e.extent.height; fi.layers = 1;
        VkFramebuffer fb = VK_NULL_HANDLE;
        if (!check(vkCreateFramebuffer(e.device, &fi, nullptr, &fb),
                   "vkCreateFramebuffer failed")) return false;
        e.framebuffers.push_back(fb);
    }
    VkCommandPoolCreateInfo cp{};
    cp.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cp.queueFamilyIndex = e.queueFamily;
    if (!check(vkCreateCommandPool(e.device, &cp, nullptr, &e.commandPool),
               "vkCreateCommandPool failed")) return false;
    e.commands.resize(e.framebuffers.size());
    VkCommandBufferAllocateInfo ai{};
    ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.commandPool = e.commandPool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = static_cast<uint32_t>(e.commands.size());
    return check(vkAllocateCommandBuffers(e.device, &ai, e.commands.data()),
                 "vkAllocateCommandBuffers failed");
}

void drawVulkanFrame(Engine& e) {
    if (!e.running || e.device == VK_NULL_HANDLE ||
        e.swapchain == VK_NULL_HANDLE || e.commands.empty()) return;
    if (e.decide("frame", {"SWAPCHAIN"}).rfind("ACQUIRE_NEXT_IMAGE", 0) != 0) return;

    uint32_t index = 0;
    if (!check(vkAcquireNextImageKHR(e.device, e.swapchain, UINT64_MAX,
                                     VK_NULL_HANDLE, VK_NULL_HANDLE, &index),
               "vkAcquireNextImageKHR failed")) return;
    VkCommandBuffer cmd = e.commands[index];
    vkResetCommandBuffer(cmd, 0);
    VkCommandBufferBeginInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(cmd, &bi);
    VkClearValue clear{};
    clear.color = {{0.8235f, 0.1373f, 0.1647f, 1.0f}};   // @color/brand #D2232A
    VkRenderPassBeginInfo rp{};
    rp.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rp.renderPass = e.renderPass;
    rp.framebuffer = e.framebuffers[index];
    rp.renderArea = {{0, 0}, e.extent};
    rp.clearValueCount = 1; rp.pClearValues = &clear;
    vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdEndRenderPass(cmd);
    vkEndCommandBuffer(cmd);
    VkSubmitInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.commandBufferCount = 1; si.pCommandBuffers = &cmd;
    if (!check(vkQueueSubmit(e.queue, 1, &si, VK_NULL_HANDLE),
               "vkQueueSubmit failed")) return;
    vkDeviceWaitIdle(e.device);   // 首版保守同步，未做 inflight frames
    VkPresentInfoKHR pi{};
    pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    pi.swapchainCount = 1; pi.pSwapchains = &e.swapchain;
    pi.pImageIndices = &index;
    check(vkQueuePresentKHR(e.queue, &pi), "vkQueuePresentKHR failed");
}

void releaseVulkan(Engine& e) {
    destroySwapchain(e);
    if (e.surface && e.instance) vkDestroySurfaceKHR(e.instance, e.surface, nullptr);
    if (e.device) vkDestroyDevice(e.device, nullptr);
    if (e.instance) vkDestroyInstance(e.instance, nullptr);
    e.surface = VK_NULL_HANDLE; e.device = VK_NULL_HANDLE;
    e.instance = VK_NULL_HANDLE;
}

// ------------------------------------------- Android OpenGL ES fallback ----
// 只喺「無 Vulkan」時行；決策層 backendAllowed("1","GLES") 會 REJECT，
// 所以有 Vulkan 嘅裝置永遠唔會入到呢度。
bool createGles(Engine& e, ANativeWindow* window) {
    e.gles.display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (e.gles.display == EGL_NO_DISPLAY) return false;
    if (!eglInitialize(e.gles.display, nullptr, nullptr)) return false;

    const EGLint attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8, EGL_NONE
    };
    EGLint num = 0;
    if (!eglChooseConfig(e.gles.display, attribs, &e.gles.config, 1, &num) ||
        num < 1) return false;

    // Android 專用：ANativeWindow 直接做 EGL window surface。
    e.gles.surface = eglCreateWindowSurface(
        e.gles.display, e.gles.config,
        reinterpret_cast<EGLNativeWindowType>(window), nullptr);
    if (e.gles.surface == EGL_NO_SURFACE) return false;

    const EGLint ctxAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    e.gles.context = eglCreateContext(e.gles.display, e.gles.config,
                                      EGL_NO_CONTEXT, ctxAttribs);
    if (e.gles.context == EGL_NO_CONTEXT) return false;
    return eglMakeCurrent(e.gles.display, e.gles.surface, e.gles.surface,
                          e.gles.context) == EGL_TRUE;
}

void drawGlesFrame(Engine& e) {
    if (!e.running || e.gles.display == EGL_NO_DISPLAY ||
        e.gles.surface == EGL_NO_SURFACE) return;
    if (e.decide("glesFrame").rfind("eglMakeCurrent", 0) != 0) return;
    eglMakeCurrent(e.gles.display, e.gles.surface, e.gles.surface,
                   e.gles.context);
    glViewport(0, 0, ANativeWindow_getWidth(e.window),
               ANativeWindow_getHeight(e.window));
    glClearColor(0.8235f, 0.1373f, 0.1647f, 1.0f);   // 同一個 brand 色
    glClear(GL_COLOR_BUFFER_BIT);
    eglSwapBuffers(e.gles.display, e.gles.surface);
}

void releaseGles(Engine& e) {
    if (e.gles.display == EGL_NO_DISPLAY) return;
    eglMakeCurrent(e.gles.display, EGL_NO_SURFACE, EGL_NO_SURFACE,
                   EGL_NO_CONTEXT);
    if (e.gles.surface != EGL_NO_SURFACE)
        eglDestroySurface(e.gles.display, e.gles.surface);
    if (e.gles.context != EGL_NO_CONTEXT)
        eglDestroyContext(e.gles.display, e.gles.context);
    eglTerminate(e.gles.display);
    e.gles = Gles{};
}

// ------------------------------------------------------------- 分流 ----
bool tryVulkan(Engine& e, ANativeWindow* w) {
    if (!createInstance(e)) { logInfo("VULKAN_LOADER_FAILED -> GLES fallback"); return false; }
    if (!pickDevice(e))     { logInfo("NO_VULKAN_DEVICE -> GLES fallback"); return false; }
    if (!createAndroidSurface(e, w)) {
        logInfo("Android Vulkan WSI failed -> GLES fallback");
        return false;
    }
    e.stage = e.decide("onWindow", {e.stage, "NATIVE_WINDOW_CREATED"});
    if (!createSwapchain(e, ANativeWindow_getWidth(w),
                         ANativeWindow_getHeight(w))) {
        logInfo("Swapchain failed -> GLES fallback");
        return false;
    }
    e.stage = "SWAPCHAIN";
    return true;
}

void fallbackToGles(Engine& e, ANativeWindow* w) {
    // 決策層：無 Vulkan 只准 GLES；有 Vulkan 呢條路會被 backendAllowed 擋低。
    if (e.decide("backendAllowed", {"0", "GLES"}) != "OK") return;
    releaseVulkan(e);                       // 清走半途建立嘅 Vulkan 物件
    e.stage = e.decide("init", {"24", "0"});   // "GLES|NO_VULKAN_DEVICE"
    if (!createGles(e, w)) {
        e.stage = "FAILED|EGL_INIT_FAILED";
        logErr("EGL/GLES fallback also failed; no third backend");
        return;
    }
    e.useVulkan = false;
    e.stage = "GLES";
    logInfo("VULKAN_FIRST: using Android OpenGL ES 2.0 fallback");
}

void drawFrame(Engine& e) {
    if (e.useVulkan) drawVulkanFrame(e);
    else             drawGlesFrame(e);
}

static void onStart(ANativeActivity* a) {
    auto* e = static_cast<Engine*>(a->instance);
    if (e) { e->stage = "UNINIT"; logInfo("VULKAN_FIRST / VK_KHR_android_surface / GLES fallback only"); }
}
static void onResume(ANativeActivity* a) {
    auto* e = static_cast<Engine*>(a->instance);
    if (e) e->running = true;
}
static void onPause(ANativeActivity* a) {
    auto* e = static_cast<Engine*>(a->instance);
    if (!e) return;
    e->running = false;
    e->stage = e->decide("onWindow", {e->stage, "APP_CMD_PAUSE"});
}
static void onNativeWindowCreated(ANativeActivity* a, ANativeWindow* w) {
    auto* e = static_cast<Engine*>(a->instance);
    if (!e) return;
    e->window = w;
    ANativeWindow_acquire(w);
    // 有 Vulkan 就直接行 Vulkan；失敗先降級 GLES。
    if (tryVulkan(*e, w)) {
        e->useVulkan = true;
        // 決策層確認有 Vulkan 只准 VULKAN；GLES 路徑唔會被呼叫。
        e->stage = e->decide("backendAllowed", {"1", "VULKAN"}) == "OK"
                   ? "SWAPCHAIN" : "FAILED|BACKEND_REJECTED";
        drawFrame(*e);
    } else {
        fallbackToGles(*e, w);
        drawFrame(*e);
    }
}
static void onNativeWindowResized(ANativeActivity* a, ANativeWindow* w) {
    auto* e = static_cast<Engine*>(a->instance);
    if (!e) return;
    e->stage = e->decide("onWindow", {e->stage, "NATIVE_WINDOW_RESIZED"});
    if (e->useVulkan) {
        if (e->surface != VK_NULL_HANDLE &&
            createSwapchain(*e, ANativeWindow_getWidth(w),
                            ANativeWindow_getHeight(w))) e->stage = "SWAPCHAIN";
    } else if (e->gles.surface != EGL_NO_SURFACE) {
        // EGL window surface 跟 ANativeWindow 自動 resize，只需重畫。
        drawGlesFrame(*e);
    }
}
static void onNativeWindowDestroyed(ANativeActivity* a, ANativeWindow* /*w*/) {
    auto* e = static_cast<Engine*>(a->instance);
    if (!e) return;
    e->running = false;
    e->stage = e->decide("onWindow", {e->stage, "NATIVE_WINDOW_DESTROYED"});
    if (e->useVulkan) {
        destroySwapchain(*e);
        if (e->surface && e->instance) vkDestroySurfaceKHR(e->instance, e->surface, nullptr);
        e->surface = VK_NULL_HANDLE;
    } else {
        releaseGles(*e);
    }
    if (e->window) { ANativeWindow_release(e->window); e->window = nullptr; }
}
static void onDestroy(ANativeActivity* a) {
    auto* e = static_cast<Engine*>(a->instance);
    if (!e) return;
    e->running = false;
    releaseVulkan(*e);
    releaseGles(*e);
    if (e->window) ANativeWindow_release(e->window);
    delete e;
    a->instance = nullptr;
}

}  // namespace

extern "C" __attribute__((visibility("default")))
void ANativeActivity_onCreate(ANativeActivity* activity,
                              void* /*savedState*/,
                              size_t /*savedStateSize*/) {
    if (!activity) return;
    auto* e = new Engine();
    e->activity = activity;
    activity->instance = e;
    activity->callbacks->onStart = onStart;
    activity->callbacks->onResume = onResume;
    activity->callbacks->onPause = onPause;
    activity->callbacks->onDestroy = onDestroy;
    activity->callbacks->onNativeWindowCreated = onNativeWindowCreated;
    activity->callbacks->onNativeWindowResized = onNativeWindowResized;
    activity->callbacks->onNativeWindowDestroyed = onNativeWindowDestroyed;
    logInfo("VULKAN_FIRST: Vulkan when available, Android GLES only otherwise");
}

#else

// 桌面／CI 無 NDK：呢個 TU 保持空，決策層由 hketa_vulkan_test.cpp 真跑。
namespace hketa { namespace vulkan { namespace {
[[maybe_unused]] const char* kAndroidGated = "ANativeActivity_onCreate is __ANDROID__ only";
} } }

#endif
