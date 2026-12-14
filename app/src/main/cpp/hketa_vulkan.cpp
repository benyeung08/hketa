// VULKAN_FIRST — 純 C++17 GPU 後端決策層（Vulkan 優先，GLES 只做後備）。
//
//   * 有 Vulkan 1.0 裝置  -> 直接 VULKAN / VK_KHR_android_surface，
//                             **唔准**同時行 GLES（backendAllowed 會 REJECT）；
//   * 無 Vulkan（API<24 / 無 physical device / loader 失敗 / DEVICE_LOST）
//                          -> Android OpenGL ES 2.0（EGL + ANativeWindow）；
//   * 其他平台 WSI（xlib / wayland / win32 / macOS / display）仍然一律拒，
//     因為呢個係 Android App，唔係「乜後端都收」。
//
// 如實邊界：Android View / HWUI 嘅 GPU 後端由系統決定，App 唔可以強制；
// 呢個決策層服務嘅係獨立 android.app.NativeActivity 自繪路徑。
#include "hketa_vulkan.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <string>
#include <vector>

namespace hketa {
namespace vulkan {
namespace {

const char* kVulkan   = "VULKAN";
const char* kGles     = "GLES";
const char* kWsi      = "VK_KHR_android_surface";
const char* kPolicy   = "VULKAN_FIRST_GLES_FALLBACK";
const char* kStatus   = "VK_FIRST_GLES_FALLBACK_ANDROID_WSI";

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
bool contains(const std::string& h, const std::string& n) {
    return h.find(n) != std::string::npos;
}
bool yes(const std::string& s) {
    return s == "1" || upper(s) == "TRUE" || upper(s) == "YES";
}

const std::set<std::string>& allowedVk() {
    static const std::set<std::string> k = {
        "VK_KHR_surface", "VK_KHR_android_surface", "VK_KHR_swapchain",
        "VK_KHR_get_physical_device_properties2", "VK_EXT_debug_utils"
    };
    return k;
}
const std::set<std::string>& bannedWsi() {
    static const std::set<std::string> k = {
        "VK_KHR_xlib_surface", "VK_KHR_xcb_surface", "VK_KHR_wayland_surface",
        "VK_KHR_win32_surface", "VK_MVK_macos_surface", "VK_MVK_ios_surface",
        "VK_KHR_display", "VK_KHR_vi_surface", "VK_EXT_metal_surface",
        "VK_FUCHSIA_imagepipe_surface"
    };
    return k;
}
const std::set<std::string>& methods() {
    static const std::set<std::string> k = {
        "gpuBackend", "devicePolicy", "backendAllowed", "status",
        "wsiExtension", "glesWsi", "instanceExtensions", "deviceExtensions",
        "acceptExtension", "rejectFallback", "minApi", "glesMinApi",
        "apiSupported", "vulkanVersion", "selectQueue", "init", "onWindow",
        "frame", "glesFrame", "swapchainFormat", "presentMode",
        "apiCalls", "glesApiCalls"
    };
    return k;
}

// 仍然拒絕「非 Android 平台」嘅圖形後端；Android GLES 而家係合法後備。
bool isForeignBackend(const std::string& in) {
    const std::string s = upper(in);
    for (const char* w : {"XLIB", "XCB", "WAYLAND", "WIN32", "MACOS",
                          "IOS_SURFACE", "METAL_SURFACE", "FUCHSIA",
                          "VK_KHR_DISPLAY", "SWRAST"}) {
        if (contains(s, w)) return true;
    }
    return false;
}

// 狀態機：UNINIT / READY / SURFACE / SWAPCHAIN / PAUSED / GLES / FAILED
std::string transition(const std::string& stage, const std::string& event) {
    const std::string s = upper(stage), e = upper(event);
    // 無 Vulkan / 裝置消失 -> 降級去 Android GLES，唔再 FAILED。
    if (e == "NO_VULKAN_DEVICE" || e == "DEVICE_LOST" ||
        e == "VULKAN_LOADER_FAILED" || e == "UNSUPPORTED_API")
        return "GLES|CREATE_EGL_SURFACE";
    if (s == "GLES") {
        if (e == "NATIVE_WINDOW_DESTROYED") return "READY|DESTROY_EGL_SURFACE";
        if (e == "APP_CMD_PAUSE") return "PAUSED|STOP_GLES_FRAMES";
        return "GLES|IGNORE";
    }
    if (s == "FAILED") return "FAILED|STAY";
    if (e == "NATIVE_WINDOW_CREATED") return "SURFACE|CREATE_ANDROID_SURFACE";
    if (e == "NATIVE_WINDOW_RESIZED")
        return (s == "SWAPCHAIN" || s == "SURFACE" || s == "PAUSED")
            ? "SWAPCHAIN|RECREATE_SWAPCHAIN" : s + "|IGNORE";
    if (e == "NATIVE_WINDOW_DESTROYED") return "READY|DESTROY_SURFACE";
    if (e == "APP_CMD_PAUSE") return "PAUSED|STOP_FRAMES";
    if (e == "APP_CMD_RESUME")
        return (s == "PAUSED") ? s + "|RESUME_FRAMES" : s + "|IGNORE";
    return s + "|IGNORE";
}

}  // namespace

bool handles(const std::string& method) {
    return methods().count(method) != 0;
}

std::string invoke(const std::string& method, const std::vector<std::string>& a) {
    auto at = [&a](size_t i) -> std::string {
        return i < a.size() ? a[i] : std::string();
    };
    const std::string m = method;

    // 無參默認「有 Vulkan」-> VULKAN；顯式 "0" -> GLES。
    if (m == "gpuBackend")
        return (a.empty() || yes(at(0))) ? kVulkan : kGles;
    if (m == "devicePolicy") return kPolicy;
    if (m == "status")       return kStatus;
    if (m == "wsiExtension") return kWsi;
    if (m == "glesWsi")
        return "EGL_DEFAULT_DISPLAY|eglCreateWindowSurface(ANativeWindow)|"
               "EGL_CONTEXT_CLIENT_VERSION_2";
    if (m == "instanceExtensions") return "VK_KHR_surface,VK_KHR_android_surface";
    if (m == "deviceExtensions") return "VK_KHR_swapchain";
    if (m == "minApi")       return "24";   // Android 7.0 = Vulkan 1.0
    if (m == "glesMinApi")   return "8";    // Android 2.2 = OpenGL ES 2.0
    if (m == "vulkanVersion") return "0x400000";

    if (m == "apiSupported") {
        long api = 0;
        try { api = std::stol(at(0)); } catch (...) { api = 0; }
        return api >= 24 ? "1" : "0";
    }

    if (m == "acceptExtension") {
        const std::string n = at(0);
        if (bannedWsi().count(n) || isForeignBackend(n)) return "0";
        return allowedVk().count(n) ? "1" : "0";
    }

    // 而家淨係拒「非 Android 平台」後端；Android GLES 係合法後備。
    if (m == "rejectFallback") {
        const std::string n = at(0);
        if (isForeignBackend(n) || bannedWsi().count(n)) return "REJECT";
        return "OK";
    }

    // 核心：有 Vulkan 就**只准** VULKAN；無 Vulkan 就**只准** GLES。
    if (m == "backendAllowed") {
        const bool hasVk = yes(at(0));
        const std::string b = upper(at(1));
        if (hasVk) return b == "VULKAN" ? "OK" : "REJECT";
        return b == "GLES" ? "OK" : "REJECT";
    }

    if (m == "selectQueue") {
        const bool graphics = yes(at(0));
        const bool present  = yes(at(1));
        return (graphics && present) ? "GRAPHICS_PRESENT" : "REJECT";
    }

    if (m == "init") {
        long api = 0;
        try { api = std::stol(at(0)); } catch (...) { api = 0; }
        const bool hasDevice = a.size() > 1 && yes(at(1));
        if (api < 24) return "GLES|NO_VULKAN_API";
        if (!hasDevice) return "GLES|NO_VULKAN_DEVICE";   // 唔再 VULKAN_UNAVAILABLE
        return "READY|CREATE_INSTANCE|ENUMERATE_PHYSICAL_DEVICES|CREATE_DEVICE";
    }

    if (m == "onWindow") return transition(at(0), at(1));

    if (m == "frame") {
        const std::string s = upper(at(0));
        if (s != "SWAPCHAIN" && s != "SURFACE") return "SKIP|" + s;
        return "ACQUIRE_NEXT_IMAGE|RECORD_COMMAND_BUFFER|"
               "SUBMIT_GRAPHICS_QUEUE|QUEUE_PRESENT|SWAPCHAIN";
    }
    if (m == "glesFrame")
        return "eglMakeCurrent|glClearColor|glClear|eglSwapBuffers";

    if (m == "swapchainFormat") return "VK_FORMAT_R8G8B8A8_UNORM";
    if (m == "presentMode")     return "VK_PRESENT_MODE_FIFO_KHR";

    if (m == "apiCalls") {
        return "vkCreateInstance,vkEnumeratePhysicalDevices,"
               "vkGetPhysicalDeviceQueueFamilyProperties,vkCreateDevice,"
               "vkCreateAndroidSurfaceKHR,vkGetPhysicalDeviceSurfaceSupportKHR,"
               "vkCreateSwapchainKHR,vkCreateRenderPass,vkCreateFramebuffer,"
               "vkAcquireNextImageKHR,vkQueueSubmit,vkQueuePresentKHR";
    }
    if (m == "glesApiCalls") {
        return "eglGetDisplay,eglInitialize,eglChooseConfig,"
               "eglCreateWindowSurface,eglCreateContext,eglMakeCurrent,"
               "glClearColor,glClear,eglSwapBuffers,eglDestroySurface,"
               "eglDestroyContext,eglTerminate";
    }

    return "";   // 未登記 method 唔靜靜地扮成功
}

}  // namespace vulkan
}  // namespace hketa
