// DEVICE_PERF_CPP — Android 7–17 直板／摺疊／平板嘅純 C++17 效能決策層。
// 圖片解碼取樣、位元組上限、低 RAM 設定、semaphore 等待、視窗尺寸優先、
// 玻璃昂貴探測嘅快取週期。零 Android／JNI／第三方依賴，g++ -Werror 真跑。
#pragma once
#include <string>
#include <vector>

namespace hketa {
namespace perf {
bool handles(const std::string& method);
std::string invoke(const std::string& method,
                   const std::vector<std::string>& args);
}  // namespace perf
}  // namespace hketa
