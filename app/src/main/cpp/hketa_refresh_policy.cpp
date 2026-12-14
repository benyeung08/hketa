// REFRESH_LOAD_POLICY — 實作，純 C++17，零平台依賴。
#include "hketa_refresh_policy.h"

#include <algorithm>

namespace hketa {
namespace refreshpolicy {

int revalidateIntervalSec(int generation) {
    if (generation == 1) return 60;    // V1: s-maxage=60, public
    return 300;                        // V2: s-maxage=300（實打 2026-12-10）
}

bool reuseEnglishPayload(const std::string& tcContentEn,
                         const std::string& enContentEn) {
    return !tcContentEn.empty() && tcContentEn == enContentEn;
}

int timeoutBudgetMs(long long estBytes, int baseMs) {
    if (baseMs <= 0) return 0;
    const long long KiB = 100LL * 1024LL;
    const long long MiB = 1024LL * 1024LL;
    int cap;
    if (estBytes < KiB)        cap = 8000;
    else if (estBytes < MiB)  cap = 10000;
    else                      cap = 12000;
    return std::min(baseMs, cap);
}

int totalBudgetMs() { return 60000; }

bool withinBudget(int elapsedMs, int totalBudgetMs) {
    if (elapsedMs < 0 || totalBudgetMs <= 0) return false;
    return elapsedMs < totalBudgetMs;
}

Action onFailure(bool hasCache, bool optional, int attempt) {
    if (hasCache) return Action::STALE;   // 舊資料照顯示，唔阻塞首屏
    if (optional) return Action::SKIP;    // 選用來源冇就算
    if (attempt < 3) return Action::RETRY;
    return Action::ABORT;
}

int backoffMs(int attempt) {
    if (attempt <= 1) return 15000;
    if (attempt == 2) return 30000;
    return 60000;
}

int parallelism(int memClassMB, bool pureCppTransport) {
    if (memClassMB < 64) return 1;
    if (!pureCppTransport) return 1;   // JNI AttachCurrentThread 未實機驗 → 串行
    return memClassMB >= 256 ? 4 : 2;
}

bool serveCacheFirst(bool hasCache) { return hasCache; }

bool smallFirst(long long aBytes, long long bBytes) { return aBytes < bBytes; }

}  // namespace refreshpolicy
}  // namespace hketa
