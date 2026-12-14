// ONLINE_CHAT_CPP — 線上聊天嘅純 C++17 決策層。
// 取代上一輪留喺 Kotlin 嘅平台 JSON 讀寫、URL 白名單、回覆挑選、
// 本機模式判斷同 100 條上限。零 Android／JNI／第三方 JSON 依賴。
#pragma once
#include <string>
#include <vector>

namespace hketa {
namespace chat {

bool handles(const std::string& method);
/** SECURITY_POST_JSON: 用戶喺設定頁明確填嘅聊天端點（已擋內網／IP／保留後綴）。
 *  由 BATCH 3 postJson 复用，避免複製一份白名單邏輯。 */
bool isUserEndpoint(const std::string& url);
std::string invoke(const std::string& method,
                   const std::vector<std::string>& args);

}  // namespace chat
}  // namespace hketa
