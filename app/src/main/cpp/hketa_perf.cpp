// DEVICE_PERF_CPP — 全部決策落 C++17，Kotlin 只剩 View / Bitmap glue。
//
// 2026-12-08 審計實打：官方 CCTV JPEG 30,803 B；但 decodeByteArray 無
// inSampleSize、無位元組上限、ARGB_8888 全尺寸解碼 -> 低 RAM API 24 直板機
// 同摺疊機快速捲動時 decode 峰值可以 OOM；Semaphore.acquire() 又唔理協程
// 取消，捲走嘅 job 會繼續霸住 IO 線等 permit。呢個檔提供可離線驗證嘅決策。
#include "hketa_perf.h"
#include "hketa_gmb_nearby.h"

#include <algorithm>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

namespace hketa {
namespace perf {
namespace {

constexpr int kLowRamMb = 95;          // 同 DevicePerf.maxImageConcurrent 一致
constexpr int kLowRamMaxBytes = 2 * 1024 * 1024;
constexpr int kNormalMaxBytes = 4 * 1024 * 1024;
constexpr int kGateWaitMs = 1500;
constexpr int kImageTimeoutMs = 12000;
constexpr long long kProbeCacheMs = 30000;

int intAt(const std::vector<std::string>& a, size_t i, int dflt) {
    if (i >= a.size()) return dflt;
    try { return std::stoi(a[i]); } catch (...) { return dflt; }
}

/** 最大 2 的冪 sample，令兩邊都唔會細過目標；壞輸入一律 1（如實唔放大）。 */
int jpegSampleSize(int srcW, int srcH, int maxW, int maxH) {
    if (srcW <= 0 || srcH <= 0 || maxW <= 0 || maxH <= 0) return 1;
    int s = 1;
    while ((srcW / (s * 2)) >= maxW && (srcH / (s * 2)) >= maxH &&
           s < 64) {
        s *= 2;
    }
    return s;
}

int jpegMaxBytes(int memMb) {
    if (memMb <= 0) return kNormalMaxBytes;
    return memMb <= kLowRamMb ? kLowRamMaxBytes : kNormalMaxBytes;
}

bool jpegUse565(int memMb) {
    return memMb > 0 && memMb <= kLowRamMb;
}

/** 視窗優先：split-screen／摺疊姿態下 DisplayMetrics 唔等於可用視窗。 */
int windowPx(int displayPx, int rootPx) {
    return rootPx > 0 ? rootPx : (displayPx > 0 ? displayPx : 0);
}

int windowSizeClass(int sw) {
    if (sw >= 840) return 3;      // EXPANDED
    if (sw >= 600) return 2;      // MEDIUM
    return 1;                     // COMPACT
}

/** 同 LargeScreenSupport.bottomInsetDp 逐字對齊（離線對照用）。 */
int bottomInsetDp(int heightDp, int sw) {
    int lifted = std::max(48, std::min(160, static_cast<int>(heightDp * 0.12f)));
    int extra = sw >= 600 ? 16 : 0;
    return std::max(200, std::min(260, lifted + 56 + 24 + extra));
}

long long probeEpoch(long long nowMs) {
    return nowMs / kProbeCacheMs;
}

// DEVICE_PERF_2 / LOAD_ADAPTIVE_ETA_BATCH — 2026-12-08 實打：
// 2000m 半徑 KMB /stop 1.05 MB / 7.08 s，舊版固定 chunked(12)+delay(120ms)
// 喺低 RAM 直板機 decode/協程峰值太高，大屏平板又浪費並發。
// 依 RAM + smallestScreenWidthDp 動態，**唔截總站數**（所有車站所有路線照舊）。
int etaBatchSize(int memMb, bool large) {
    if (memMb <= 0) return 12;                  // 未知 RAM：沿用舊值
    if (memMb <= 95) return large ? 8 : 6;      // 低 RAM 直板／細摺疊
    return large ? 16 : 12;                     // 平板／展開摺疊 / 一般直板
}
long long etaBatchDelayMs(int memMb, bool large) {
    if (memMb <= 0) return 120;
    if (memMb <= 95) return 160;                 // 給低 RAM 機喘息
    return large ? 80 : 120;                    // 大屏更快排空
}

// NETWORK_BUDGET_DECOUPLED_20261209 — Android 7–17 直板／摺疊／平板審計：
// 舊 etaBatchSize/etaBatchDelayMs 用 smallestScreenWidthDp 一併放大
// **官方 ETA API 並發**（平板／展開摺疊 12→16）。螢幕尺寸同後端
// 速率承受力係兩個維度：大屏只應該放大 UI prefetch／item cache，
// 唔應該令同一條路線逐站打多 4 個官方請求。呢組新決策**只食 RAM**，
// 三個形態共用同一個網絡預算；舊函式保留做離線對照，唔再畀網絡鏈用。
int etaNetworkBatchSize(int memMb) {
    if (memMb <= 0) return 12;                  // 未知 RAM：沿用舊值
    return memMb <= kLowRamMb ? 6 : 12;         // 低 RAM 直板／細摺疊慳 concurrency
}
long long etaNetworkDelayMs(int memMb) {
    if (memMb <= 0) return 120;
    return memMb <= kLowRamMb ? 160 : 120;      // 低 RAM 機批次間多讓 40ms
}
/** 只喺「批次之間」delay；最後一批唔白等 120/160ms。 */
int batchDelayCount(int nBatches) {
    return nBatches > 1 ? nBatches - 1 : 0;
}

const std::set<std::string>& methods() {
    static const std::set<std::string> k = {
        "jpegSampleSize", "jpegMaxBytes", "jpegUse565", "bitmapCacheKb",
        "gmbNearbyLimit",
        "imageGateWaitMs", "imageTimeoutMs",
        "windowWidthPx", "windowHeightPx", "windowSizeClass",
        "bottomInsetDp", "probeCacheMs", "probeEpoch",
        "etaBatchSize", "etaBatchDelayMs",
        "etaNetworkBatchSize", "etaNetworkDelayMs", "batchDelayCount"
    };
    return k;
}

}  // namespace

/** LRU_CACHE_KILOBYTES: LruCache 默認 sizeOf=1（計「張數」唔計 bytes），
 *  24 張 320x240 ARGB_8888 ≈ 7.4 MB，低 RAM 直板機（32MB heap）會推高
 *  decode 峰值。呢度回傳以 KB 計嘅上限，配合 override sizeOf(byteCount/1024)。 */
int bitmapCacheKb(int memMb, bool large) {
    if (memMb <= 0) return 4096;
    int kb = (memMb / 8) * 1024;              // heap class 1/8 做 bitmap 上限
    if (large) kb = kb * 2;                    // 平板／摺疊展開一屏見到更多圖
    if (kb < 2048) kb = 2048;
    if (kb > 24576) kb = 24576;
    return kb;
}

bool handles(const std::string& m) { return methods().count(m) != 0; }

std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (!handles(m)) return "";
    if (m == "jpegSampleSize")
        return std::to_string(jpegSampleSize(intAt(a,0,0), intAt(a,1,0),
                                             intAt(a,2,0), intAt(a,3,0)));
    if (m == "jpegMaxBytes")
        return std::to_string(jpegMaxBytes(intAt(a,0,0)));
    if (m == "jpegUse565") return jpegUse565(intAt(a,0,0)) ? "1" : "0";
    if (m == "imageGateWaitMs") return std::to_string(kGateWaitMs);
    if (m == "imageTimeoutMs") return std::to_string(kImageTimeoutMs);
    if (m == "windowWidthPx" || m == "windowHeightPx")
        return std::to_string(windowPx(intAt(a,0,0), intAt(a,1,0)));
    if (m == "windowSizeClass")
        return std::to_string(windowSizeClass(intAt(a,0,0)));
    if (m == "bottomInsetDp")
        return std::to_string(bottomInsetDp(intAt(a,0,0), intAt(a,1,0)));
    if (m == "probeCacheMs") return std::to_string(kProbeCacheMs);
    if (m == "gmbNearbyLimit")
        return std::to_string(hketa::gmb_nearby::budget(intAt(a,0,0), intAt(a,1,0) == 1));
    if (m == "bitmapCacheKb")
        return std::to_string(bitmapCacheKb(intAt(a,0,0), intAt(a,1,0) == 1));
    if (m == "etaBatchSize")
        return std::to_string(etaBatchSize(intAt(a,0,0), intAt(a,1,0) == 1));
    if (m == "etaBatchDelayMs")
        return std::to_string(etaBatchDelayMs(intAt(a,0,0), intAt(a,1,0) == 1));
    if (m == "etaNetworkBatchSize")
        return std::to_string(etaNetworkBatchSize(intAt(a,0,0)));
    if (m == "etaNetworkDelayMs")
        return std::to_string(etaNetworkDelayMs(intAt(a,0,0)));
    if (m == "batchDelayCount")
        return std::to_string(batchDelayCount(intAt(a,0,0)));
    if (m == "probeEpoch") {
        long long now = 0;
        try { now = std::stoll(a.empty() ? "0" : a[0]); } catch (...) { now = 0; }
        return std::to_string(probeEpoch(now));
    }
    return "";
}

}  // namespace perf
}  // namespace hketa
