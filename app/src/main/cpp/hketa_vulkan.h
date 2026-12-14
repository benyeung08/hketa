// VULKAN_FIRST — GPU 後端決策層（純 C++17）。
//
// 用户改口：有 Vulkan 嘅裝置**直接用 Vulkan**；只有**無 Vulkan** 嘅裝置
// 先至用 Android OpenGL ES。呢個同上一輪「VULKAN_ONLY 零降級」相反。
//
// 零 Vulkan／Android／EGL header：所有「揀邊個後端、要咩 WSI、點降級、
// 狀態機點行」都用 std::string 表達，畀 hketa_vulkan_test.cpp 用
// g++ -Werror 喺任何平台真跑。真正 vk* / egl* / gl* 呼叫隔離喺
// hketa_vulkan_android.cpp（__ANDROID__ 分支）。
#pragma once
#include <string>
#include <vector>

namespace hketa {
namespace vulkan {

bool handles(const std::string& method);
std::string invoke(const std::string& method,
                   const std::vector<std::string>& args);

}  // namespace vulkan
}  // namespace hketa
