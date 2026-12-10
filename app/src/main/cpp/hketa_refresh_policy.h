// REFRESH_LOAD_POLICY — Android 7–17 直板／摺疊／平板共用嘅加載策略決策層。
// 純 C++17、零 Android／JNI／第三方依賴；可由 g++ -Werror 單獨真跑。
// 依據 2026-12-10 實打官方端點：
//   TD V2 三語 1489 B / s-maxage=300 / CONTENT_EN 完全相同
//   TD V1 19534 B / s-maxage=60
//   static.data.gov.hk 四份 XML 第一次 27–43 s timeout，第二次 1.0–3.7 s
//   GMB /stop-route/{id} 9 s timeout；/eta/stop/{id} 1.6 s
// 呢層只做「幾時問、問幾耐、失敗點算」嘅決策，唔發 HTTP、唔寫檔。
#ifndef HKETA_REFRESH_POLICY_H
#define HKETA_REFRESH_POLICY_H

#include <string>

namespace hketa {
namespace refreshpolicy {

// 官方 cache-control 對齊：問得密過 CDN 新鮮期只會攞到同一份 XML。
// V2 = 300 s；V1 = 60 s；未知代數保守用 300 s。
int revalidateIntervalSec(int generation);

// 三語 V2 嘅 CONTENT_EN 係同一份官方英文原文 → 英文模式可复用，唔使再拉。
bool reuseEnglishPayload(const std::string& tcContentEn,
                         const std::string& enContentEn);

// 按官方檔大小給單一 HTTP timeout 預算，並封頂，避免 27–43 s 卡死冷啟動。
// baseMs 係既有 HttpJson 嘅 15000；返回永遠唔會大過 baseMs。
int timeoutBudgetMs(long long estBytes, int baseMs);

// 串行 refresh 嘅總預算：超咗就停低餘下大檔，已寫入嘅細檔照樣可用。
bool withinBudget(int elapsedMs, int totalBudgetMs);
int totalBudgetMs();

enum class Action { STALE, SKIP, RETRY, ABORT };

// 失敗降級：有本機快取＝照舊顯示（stale-while-revalidate）；
// 選用來源＝跳過；其餘按 15/30/60 s 退避，第三次先放棄。
Action onFailure(bool hasCache, bool optional, int attempt);
int backoffMs(int attempt);

// 並行度只食 RAM，唔食螢幕尺寸（大屏唔代表後端承受力高）。
// framework JNI reflection transport 嘅多執行緒要 AttachCurrentThread，
// 未經真 NDK／實機驗之前一律串行 = 1，唔盲改；
// HKETA_PURE_CPP (OpenSSL) 先容許 2／4。
int parallelism(int memClassMB, bool pureCppTransport);

// 冷啟動有 cache 就即刻渲染，背景先 revalidate（感知延遲 0 ms）。
bool serveCacheFirst(bool hasCache);

// 細檔先寫入，令搜尋／站名快取早啲有得用。
bool smallFirst(long long aBytes, long long bBytes);

}  // namespace refreshpolicy
}  // namespace hketa

#endif  // HKETA_REFRESH_POLICY_H
