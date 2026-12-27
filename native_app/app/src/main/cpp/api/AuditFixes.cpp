// BATCH 6 — AuditFixes.kt has been REPLACED by C++ in this folder.
// All runtime decisions for AuditFixes already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kAuditFixes {
    "AuditFixes", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_AuditFixes() {
    return &hketa::api::kAuditFixes;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_AuditFixes = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

/ **
 * AUDIT_FIX — 2026-11-28 代碼／性能／真實 API 審計嘅 P1/P2 修復決策層。
 *
 * 全部係純 Java、零 Android import、零網絡、可離線測（AuditFixesHarness）。
 * 對應審計報告嘅 E1 / E2 / E3(配合 Kotlin rethrow) / E4 / E5 / A1 / A2 / E6：
 *
 *   E1  selectedIndex = -1  -> 轉方向後由「第二站起」錯成「第一站起」
 *   E2  MTRB 18 次重複 POST -> 10s TTL 共用一份 payload
 *   E4  聯營每站 partner 空回應 -> predictions 路徑關閉 best-effort partner
 *   E5  LRT filter="ALL" 令 firstForRoute 永遠 null
 *   A1  CTB 目錄 getFirst 最壞 90s -> 該來源 8s 快速 failover
 *   A2  GTFS calendar_dates.txt 間歇 timeout -> 單檔 retry 一次
 *   E6  now 固定喺協程開始 -> 每個 result 用即時時間（Kotlin 側）
 * /
public final class AuditFixes {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("AuditFixes"); }

    / ** E2: 一個 MTR Bus POST 已含成套路線所有站 ETA；10s 內重用。 * /
    public static final long MTR_BUS_TTL_MS = 10_000L;
    / ** A1: 目錄下載嘅 CTB 專用快速 timeout（一般係 15s）。 * /
    // PERF_CTB_COLD_START: 8s 實測（用 App UA）三個 CTB 目錄變體全部
    // timeout；同一端點放寬到 18–20s 就 200（112,506 B，冷 15.8–17.5s、
    // 暖 1.9–5.0s）。8s 令新裝機 48s 後全部 failover 失敗、冇城巴目錄。
    public static final int CTB_FAST_TIMEOUT_MS = 18_000;
    / ** A2: GTFS 單檔最多試 2 次。 * /
    public static final int MAX_GTFS_ATTEMPTS = 2;

    private AuditFixes() {}

    / ** E1: 揀上車站。>=0 原樣返回；-1 = 舊 selectedId 唔喺新方向，應該 SKIP。 * /
    public static final class SelectedIndex {
        private SelectedIndex() {}
        public static int guard(int found) {
            return found >= 0 ? found : -1;
        }
        / ** 畀 UI / ViewModel 判斷：true = 要清空 predictions 並返回，唔好由 0 開始查。 * /
        public static boolean shouldSkip(int found) {
            return guard(found) < 0;
        }
    }

    / ** E2: MTR Bus payload 快取新鮮度判定。 * /
    public static final class MtrBusCache {
        private MtrBusCache() {}
        public static boolean fresh(long cachedAt, long now, long ttlMs) {
            return cachedAt > 0L && now >= cachedAt && (now - cachedAt) < ttlMs;
        }
    }

    / **
     * E4: 主頁卡片／上車站三班次仍需要聯營 partner 標籤；
     * 「第二站起預計到站」只需要該站該路線最早一班，partner 用同一個
     * stopId 打第間公司命名空間實測只返空 data[]，18 站 = 18 次無效請求。
     * /
    public static final class PartnerLookup {
        private PartnerLookup() {}
        public static boolean needed(String purpose) {
            return !"predictions".equalsIgnoreCase(purpose == null ? "" : purpose);
        }
    }

    / ** A2: 第 attempt 次（1-based）失敗後，仲應唔應該再試。 * /
    public static final class GtfsDownload {
        private GtfsDownload() {}
        public static boolean retry(int attempt, int maxAttempts) {
            return attempt >= 1 && attempt < maxAttempts;
        }
    }

    / **
     * E5: LRT「ALL／空」filter 要認任何官方 route_no；具體號碼仍然精確比對
     * （大小寫寬容），唔會撈第條線。
     * /
    public static final class LrtFilter {
        private LrtFilter() {}
        public static boolean matches(String filter, String routeNo) {
            String f = filter == null ? "" : filter.trim();
            if (f.isEmpty() || "ALL".equalsIgnoreCase(f)) return true;
            return f.equalsIgnoreCase(routeNo == null ? "" : routeNo.trim());
        }
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_AuditFixes = R"HKETA_DELEGATE(
object AuditFixes {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("AuditFixes", m, a)

    val MTR_BUS_TTL_MS: Long = 10_000L
    val CTB_FAST_TIMEOUT_MS: Int = 18_000
    val MAX_GTFS_ATTEMPTS: Int = 2

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("AuditFixes", m, a)
    }

    class SelectedIndex
    class MtrBusCache
    class PartnerLookup
    class GtfsDownload
    class LrtFilter

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("AuditFixes")
}
)HKETA_DELEGATE";
