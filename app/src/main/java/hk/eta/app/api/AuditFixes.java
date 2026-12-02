package hk.eta.app.api;

/**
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
 */
public final class AuditFixes {

    /** E2: 一個 MTR Bus POST 已含成套路線所有站 ETA；10s 內重用。 */
    public static final long MTR_BUS_TTL_MS = 10_000L;
    /** A1: 目錄下載嘅 CTB 專用快速 timeout（一般係 15s）。 */
    // PERF_CTB_COLD_START: 8s 實測（用 App UA）三個 CTB 目錄變體全部
    // timeout；同一端點放寬到 18–20s 就 200（112,506 B，冷 15.8–17.5s、
    // 暖 1.9–5.0s）。8s 令新裝機 48s 後全部 failover 失敗、冇城巴目錄。
    public static final int CTB_FAST_TIMEOUT_MS = 18_000;
    /** A2: GTFS 單檔最多試 2 次。 */
    public static final int MAX_GTFS_ATTEMPTS = 2;

    private AuditFixes() {}

    /** E1: 揀上車站。>=0 原樣返回；-1 = 舊 selectedId 唔喺新方向，應該 SKIP。 */
    public static final class SelectedIndex {
        private SelectedIndex() {}
        public static int guard(int found) {
            return found >= 0 ? found : -1;
        }
        /** 畀 UI / ViewModel 判斷：true = 要清空 predictions 並返回，唔好由 0 開始查。 */
        public static boolean shouldSkip(int found) {
            return guard(found) < 0;
        }
    }

    /** E2: MTR Bus payload 快取新鮮度判定。 */
    public static final class MtrBusCache {
        private MtrBusCache() {}
        public static boolean fresh(long cachedAt, long now, long ttlMs) {
            return cachedAt > 0L && now >= cachedAt && (now - cachedAt) < ttlMs;
        }
    }

    /**
     * E4: 主頁卡片／上車站三班次仍需要聯營 partner 標籤；
     * 「第二站起預計到站」只需要該站該路線最早一班，partner 用同一個
     * stopId 打第間公司命名空間實測只返空 data[]，18 站 = 18 次無效請求。
     */
    public static final class PartnerLookup {
        private PartnerLookup() {}
        public static boolean needed(String purpose) {
            return !"predictions".equalsIgnoreCase(purpose == null ? "" : purpose);
        }
    }

    /** A2: 第 attempt 次（1-based）失敗後，仲應唔應該再試。 */
    public static final class GtfsDownload {
        private GtfsDownload() {}
        public static boolean retry(int attempt, int maxAttempts) {
            return attempt >= 1 && attempt < maxAttempts;
        }
    }

    /**
     * E5: LRT「ALL／空」filter 要認任何官方 route_no；具體號碼仍然精確比對
     * （大小寫寬容），唔會撈第條線。
     */
    public static final class LrtFilter {
        private LrtFilter() {}
        public static boolean matches(String filter, String routeNo) {
            String f = filter == null ? "" : filter.trim();
            if (f.isEmpty() || "ALL".equalsIgnoreCase(f)) return true;
            return f.equalsIgnoreCase(routeNo == null ? "" : routeNo.trim());
        }
    }
}
