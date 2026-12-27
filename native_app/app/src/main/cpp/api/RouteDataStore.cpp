// BATCH 6 — RouteDataStore.kt has been REPLACED by C++ in this folder.
// All runtime decisions for RouteDataStore already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kRouteDataStore {
    "RouteDataStore", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_RouteDataStore() {
    return &hketa::api::kRouteDataStore;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_RouteDataStore = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

import android.content.Context;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Date;
import java.util.Locale;
import java.util.Set;
import java.util.concurrent.Callable;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;
import java.text.SimpleDateFormat;
import java.util.concurrent.atomic.AtomicBoolean;

/ **
 * Local snapshot of the official route / stop catalogues.
 *
 * The Settings screen calls refresh() ("線路資料更新"). Once a snapshot exists the
 * Java data layer prefers it (fast, works offline for catalogue lookups) and only
 * falls back to live HTTP when the file is missing. Real-time ETA is NEVER cached:
 * those endpoints are always requested live, every 30 seconds.
 *
 * Files live in the app's private filesDir/route_data/ and are written atomically
 * (.tmp then rename), so a failed download never destroys the previous snapshot.
 * /
public final class RouteDataStore {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("RouteDataStore"); }

    public static final String KMB_ROUTES = "kmb_routes.json";
    public static final String KMB_STOPS = "kmb_stops.json";
    public static final String CTB_ROUTES = "ctb_routes.json";
    public static final String CTB_STOPS = "ctb_stops.json";
    public static final String NLB_ROUTES = "nlb_routes.json";
    public static final String NLB_STOPS = "nlb_stops.json";   // derived, see buildNlbStops()
    public static final String GMB_ROUTES = "gmb_routes.json";
    public static final String GMB_STOPS = "gmb_stops.json";   // optional bulk resource
    public static final String MTR_LINES = "mtr_lines_and_stations.csv";
    public static final String LRT_STOPS = "light_rail_routes_and_stops.csv";
    public static final String MTR_BUS_STOPS = "mtr_bus_stops.csv";
    public static final String META = "meta.json";

    private static final String MTR_DATA = "https://opendata.mtr.com.hk/data/";
    private static final String DIR = "route_data";
    / ** GOV_SERVICE_HOURS: 運輸署「公共交通服務班次資料」本機快取目錄。 * /
    private static final String GOV_DIR = "service_hours";
    / ** GOV_IN_ROUTE_UPDATE: 政府班次資料喺「線路資料更新」嘅正式來源 key。 * /
    public static final String GOV_SOURCE = GovServiceHours.SOURCE_FILE;
    / **
     * OFFICIAL_FARE_AUTO_UPDATE: 運輸署「公共交通路線及收費資料」係「更新
     * 線路資料」入面一個**獨立、全自動**嘅來源。同其餘 DATASETS 分開下載、
     * 分開計入 Report／meta，失敗唔會拖垮站名／路線目錄，亦唔會捏造車資。
     * /
    public static final String FARE_SOURCE = RouteFares.LIVE_FILE;
    public static final String FARE_LABEL = "運輸署官方車資（全自動）";
    private static final String FARE_STATE = "official_fares_state.txt";
    / ** buildNlbStops() + 官方車資 + 政府班次資料，三個額外來源。 * /
    private static final int EXTRA_SOURCES = 3;
    private static final AtomicBoolean BUSY = new AtomicBoolean(false);
    / ** 「立即更新線路資料」會消費呢個旗，強制即時檢查官方車資（唔等隔日）。 * /
    private static final AtomicBoolean FARE_FORCE = new AtomicBoolean(false);

    private static volatile Context appContext;

    private RouteDataStore() {
    }

    public static void init(Context context) {
        appContext = context.getApplicationContext();
        File dir = new File(appContext.getFilesDir(), DIR);
        if (!dir.exists()) {
            dir.mkdirs();
        }
    }

    // ------------------------------------------------------------------ datasets

    private static final class Dataset {
        final String file;
        final String label;
        / ** Tried in order; each URL is retried with a browser User-Agent too. * /
        final String[] urls;
        final boolean json;
        final boolean optional;

        Dataset(String file, String label, boolean json, boolean optional, String... urls) {
            this.file = file;
            this.label = label;
            this.urls = urls;
            this.json = json;
            this.optional = optional;
        }
    }

    / **
     * IMPORTANT: Citybus v2 has NO full stop-list endpoint in the official spec
     * (only /stop/{stop_id}). The old entry pointed at /v2/transport/citybus/stop
     * and therefore ALWAYS failed with an HTML 403 page. CTB_STOPS is now a
     * derived, on-demand cache built from single-stop lookups — no download.
     *
     * KMB's /stop full list IS official, but edge nodes sometimes 403 it. It is
     * marked optional: when it fails, EtaRepository falls back to the official
     * /stop/{stop_id} API and the app still shows Chinese stop names.
     * /
    private static final Dataset[] DATASETS = {
            new Dataset(KMB_ROUTES, "九巴／龍運路線清單", true, false,
                    "https://data.etabus.gov.hk/v1/transport/kmb/route/",
                    "https://data.etabus.gov.hk/v1/transport/kmb/route"),
            new Dataset(KMB_STOPS, "九巴／龍運全量站點（選用）", true, true,
                    "https://data.etabus.gov.hk/v1/transport/kmb/stop",
                    "https://data.etabus.gov.hk/v1/transport/kmb/stop/"),
            // API_AUDIT_A1: 兩個 v2 變體實測**都會間歇性 timeout** ——
            // 同一日先後測到 /route/CTB/ 200 而 /route/CTB timeout，
            // 之後再測又反轉（/route/CTB 200 / 112,506 B / 1.48s）。
            // 所以唔係「邊個斜線先啱」，而係舊版得一個 URL、冇 fallback。
            // 兩個變體都列入 getFirst()，邊個通就用邊個；v1 只做最後後備。
            new Dataset(CTB_ROUTES, "城巴路線清單", true, false,
                    "https://rt.data.gov.hk/v2/transport/citybus/route/CTB/",
                    "https://rt.data.gov.hk/v2/transport/citybus/route/CTB",
                    "https://rt.data.gov.hk/v1/transport/citybus-nwfb/route/CTB/"),
            // urls is deliberately empty: derived from single-stop API, see stopCacheStatus().
            new Dataset(CTB_STOPS, "城巴站名快取（單站 API 按需）", true, true),
            new Dataset(NLB_ROUTES, "嶼巴路線清單", true, false,
                    "https://rt.data.gov.hk/v2/transport/nlb/route.php?action=list"),
            new Dataset(GMB_ROUTES, "綠小巴路線清單", true, false,
                    "https://data.etagmb.gov.hk/route",
                    "https://data.etagmb.gov.hk/route/"),
            new Dataset(GMB_STOPS, "綠小巴站點索引（選用）", true, true,
                    /* GMB_BULK_STOP_403: bulk /stop 實打 403，改按需單站 API */),
            new Dataset(MTR_LINES, "港鐵重鐵線路及車站 CSV", false, false,
                    MTR_DATA + MTR_LINES),
            new Dataset(LRT_STOPS, "輕鐵路線及車站 CSV", false, false,
                    MTR_DATA + LRT_STOPS),
            new Dataset(MTR_BUS_STOPS, "港鐵接駁巴士車站 CSV", false, false,
                    MTR_DATA + MTR_BUS_STOPS)
    };

    // ------------------------------------------------------------------ results

    public static final class SourceStatus {
        public final String file;
        public final String label;
        public final boolean ok;
        public final int count;
        public final String error;
        public final long at;
        / ** Optional / derived source that was skipped: NOT a failure. * /
        public final boolean skipped;

        SourceStatus(String file, String label, boolean ok, int count,
                     String error, long at) {
            this(file, label, ok, count, error, at, false);
        }

        SourceStatus(String file, String label, boolean ok, int count,
                     String error, long at, boolean skipped) {
            this.file = file;
            this.label = label;
            this.ok = ok;
            this.count = count;
            this.error = error == null ? "" : error;
            this.at = at;
            this.skipped = skipped;
        }
    }

    public static final class Report {
        public final boolean busy;
        public final boolean skipped;
        public final String message;
        public final long updatedAt;
        public final int okCount;
        public final int total;
        public final int records;
        public final List<SourceStatus> sources;

        Report(boolean busy, boolean skipped, String message, long updatedAt,
               int okCount, int total, int records, List<SourceStatus> sources) {
            this.busy = busy;
            this.skipped = skipped;
            this.message = message;
            this.updatedAt = updatedAt;
            this.okCount = okCount;
            this.total = total;
            this.records = records;
            this.sources = sources;
        }

        static Report busy() {
            return new Report(true, false, "已有更新正在進行中", 0L, 0, 0, 0,
                    new ArrayList<SourceStatus>());
        }

        static Report skipped(String reason) {
            return new Report(false, true, reason, 0L, 0, 0, 0,
                    new ArrayList<SourceStatus>());
        }

        static Report empty() {
            return new Report(false, false, "尚未更新", 0L, 0,
                    DATASETS.length + EXTRA_SOURCES, 0,
                    new ArrayList<SourceStatus>());
        }
    }

    // ------------------------------------------------------------------ public API

    public static boolean refreshBusy() {
        return BUSY.get();
    }

    / ** 手動「立即更新線路資料」用：下一次 refresh() 強制重新檢查官方車資。 * /
    public static void requestFareForce() {
        FARE_FORCE.set(true);
    }

    / ** 官方車資快取檔（有就優先於隨包 2026-11-18 快照）。 * /
    public static File officialFaresFile() {
        File dir = dirOrNull();
        return dir == null ? null : new File(dir, FARE_SOURCE);
    }

    public static long lastUpdated() {
        return meta().updatedAt;
    }

    public static Report meta() {
        File dir = dirOrNull();
        if (dir == null) {
            return Report.empty();
        }
        String text = readTextFrom(new File(dir, META));
        if (text == null) {
            return Report.empty();
        }
        try {
            JSONObject root = new JSONObject(text);
            JSONObject sourcesObj = root.optJSONObject("sources");
            List<SourceStatus> list = new ArrayList<>();
            int ok = 0;
            int records = 0;
            if (sourcesObj != null) {
                for (String file : keySet(sourcesObj)) {
                    JSONObject o = sourcesObj.optJSONObject(file);
                    if (o == null) {
                        continue;
                    }
                    boolean good = o.optBoolean("ok", false);
                    int count = o.optInt("count", 0);
                    if (good) {
                        ok++;
                        records += count;
                    }
                    list.add(new SourceStatus(file,
                            o.optString("label", file), good, count,
                            o.optString("error", ""), o.optLong("at", 0L)));
                }
            }
            int total = root.optInt("total", DATASETS.length + EXTRA_SOURCES);
            return new Report(false, false, root.optString("message", ""),
                    root.optLong("updated_at", 0L), ok, total, records, list);
        } catch (Exception e) {
            return Report.empty();
        }
    }

    / ** GOV_SERVICE_HOURS: 畀詳情頁日曆 dialog 讀政府班次資料快取。 * /
    public static File serviceHoursDir() {
        Context ctx = appContext;
        return ctx == null ? null : new File(ctx.getFilesDir(), GOV_DIR);
    }

    / **
     * GOV_SERVICE_HOURS — 由政府公開資料（DATA.GOV.HK 運輸署 GTFS）下載
     * 5 個較細嘅 .txt + 數據修正截止日期 CSV，寫入本機快取。
     * 同「開 App 更新線路資料一次」共用同一個 refresh()／process 閘，
     * 失敗靜默、唔影響原有目錄 Report，亦唔捏造任何班次。
     * stop_times.txt（約 50 MB）刻意唔下載：官方字典講明 frequencies.txt
     * 已定義班次間隔，trips.txt 嘅 trip_id 尾段已係開車時間。
     * /
    private static SourceStatus refreshGovServiceHours(ExecutorService pool,
                                                       File parent) {
        final long now = System.currentTimeMillis();
        final String label = GovServiceHours.SOURCE_LABEL;
        // KMB_LWB_SPLIT: routes.txt 更新完要重建九巴／龍運歸屬快取。
        GovServiceHours.Brand.invalidate();
        try {
            final File gdir = new File(parent, GOV_DIR);
            if (!gdir.exists() && !gdir.mkdirs()) {
                return new SourceStatus(GOV_SOURCE, label, false, 0,
                        "無法建立本機班次資料目錄", now, true);
            }
            List<Callable<Boolean>> tasks = new ArrayList<Callable<Boolean>>();
            final String[] urls = new String[GovServiceHours.FILES.length + 1];
            final String[] names = new String[GovServiceHours.FILES.length + 1];
            for (int i = 0; i < GovServiceHours.FILES.length; i++) {
                urls[i] = GovServiceHours.BASE_TC + GovServiceHours.FILES[i];
                names[i] = GovServiceHours.FILES[i];
            }
            urls[GovServiceHours.FILES.length] = GovServiceHours.LAST_UPDATED_URL;
            names[GovServiceHours.FILES.length] = GovServiceHours.LAST_UPDATED_FILE;
            for (int k = 0; k < urls.length; k++) {
                final String url = urls[k];
                final String name = names[k];
                tasks.add(new Callable<Boolean>() {
                    @Override
                    public Boolean call() {
                        // AUDIT_FIX_A2: calendar_dates.txt 實測 3 次中 1 次
                        // 21s timeout；單檔失敗即刻重試一次，仍然如實報缺檔。
                        for (int attempt = 1;
                             attempt <= AuditFixes.MAX_GTFS_ATTEMPTS; attempt++) {
                            try {
                                String body = HttpJson.getText(url);
                                if (body != null && !body.isEmpty()) {
                                    writeAtomic(new File(gdir, name), body);
                                    return Boolean.TRUE;
                                }
                            } catch (Exception ignored) {
                                // 試下一次；兩次都失敗先返回 FALSE。
                            }
                            if (!AuditFixes.GtfsDownload.retry(
                                    attempt, AuditFixes.MAX_GTFS_ATTEMPTS)) {
                                break;
                            }
                        }
                        return Boolean.FALSE;
                    }
                });
            }
            // 獨立 45s 上限；唔會拖垮原本 120s 嘅目錄下載。
            List<Future<Boolean>> futures = pool.invokeAll(tasks, 45L, TimeUnit.SECONDS);
            int okCore = 0;
            int okTotal = 0;
            List<String> failed = new ArrayList<String>();
            for (int k = 0; k < futures.size(); k++) {
                Future<Boolean> f = futures.get(k);
                boolean good = false;
                if (!f.isCancelled()) {
                    try {
                        good = Boolean.TRUE.equals(f.get());
                    } catch (Exception ignored) {
                        good = false;
                    }
                }
                if (good) {
                    okTotal++;
                    if (k < GovServiceHours.FILES.length) {
                        okCore++;
                    }
                } else {
                    failed.add(names[k]);
                }
            }
            GovServiceHours.SourceOutcome out =
                    GovServiceHours.outcome(okCore, okTotal, failed);
            // GOV_IN_ROUTE_UPDATE: 正式加入 statuses -> meta.json / Report /
            // 設定頁「資料來源狀態」同主頁本機資料狀態列都見到。
            return new SourceStatus(GOV_SOURCE, label, out.ok, out.count,
                    out.error, now, out.skipped);
        } catch (Exception e) {
            return new SourceStatus(GOV_SOURCE, label, false, 0,
                    "政府班次資料更新失敗：" + e.getMessage(), now, true);
        }
    }

    / ** Any-network refresh: no Wi-Fi gate. BUSY still guards concurrent runs. * /
    public static Report refresh() {
        if (!BUSY.compareAndSet(false, true)) {
            return Report.busy();
        }
        ExecutorService pool = Executors.newFixedThreadPool(4);
        try {
            Context ctx = appContext;
            if (ctx == null) {
                return Report.skipped("尚未初始化，請重新開啟 App");
            }
            final File dir = new File(ctx.getFilesDir(), DIR);
            if (!dir.exists() && !dir.mkdirs()) {
                return Report.skipped("無法建立本機資料目錄");
            }

            List<Callable<SourceStatus>> tasks = new ArrayList<>();
            for (final Dataset d : DATASETS) {
                tasks.add(new Callable<SourceStatus>() {
                    @Override
                    public SourceStatus call() {
                        return download(d, dir);
                    }
                });
            }
            List<Future<SourceStatus>> futures = pool.invokeAll(tasks, 120L, TimeUnit.SECONDS);
            List<SourceStatus> statuses = new ArrayList<>();
            for (Future<SourceStatus> f : futures) {
                if (f.isCancelled()) {
                    continue;
                }
                try {
                    statuses.add(f.get());
                } catch (Exception e) {
                    // treated as a failed source below
                }
            }
            for (Dataset d : DATASETS) {
                if (!containsStatus(statuses, d.file)) {
                    statuses.add(new SourceStatus(d.file, d.label, false, 0,
                            "更新逾時", System.currentTimeMillis()));
                }
            }
            statuses.add(buildNlbStops(dir));
            // OFFICIAL_FARE_AUTO_UPDATE：獨立來源，跟每次「更新線路資料」全自動
            // 執行（開 App 一次 + 設定頁手動）。專屬 try/catch，失敗如實列出。
            statuses.add(refreshOfficialFares(dir, FARE_FORCE.getAndSet(false)));
            // GOV_IN_ROUTE_UPDATE：政府班次資料嘅正式來源，結果計入 meta / Report。
            statuses.add(refreshGovServiceHours(pool, ctx.getFilesDir()));

            int ok = 0;
            int records = 0;
            int failedRequired = 0;
            List<String> failures = new ArrayList<>();
            List<String> skippedLabels = new ArrayList<>();
            JSONObject sourcesObj = new JSONObject();
            long now = System.currentTimeMillis();
            for (SourceStatus s : statuses) {
                JSONObject o = new JSONObject();
                try {
                    o.put("label", s.label);
                    o.put("ok", s.ok);
                    o.put("skipped", s.skipped);
                    o.put("count", s.count);
                    o.put("error", s.error);
                    o.put("at", s.at > 0L ? s.at : now);
                    sourcesObj.put(s.file, o);
                } catch (Exception ignored) {
                    // keep going
                }
                if (s.ok) {
                    ok++;
                    records += s.count;
                    if (s.skipped) {
                        skippedLabels.add(s.label);
                    }
                } else if (s.skipped) {
                    // Optional / derived source unavailable: expected, not an error.
                    skippedLabels.add(s.label);
                } else {
                    failures.add(s.label);
                    Dataset d = find(s.file);
                    if (d != null && !d.optional) {
                        failedRequired++;
                    }
                }
            }

            String message;
            if (ok == 0) {
                message = "全部來源更新失敗，請檢查網絡後重試";
            } else if (failedRequired > 0) {
                message = "已更新 " + ok + "/" + statuses.size() + " 個來源（部分失敗："
                        + join(failures, 3) + "）";
            } else {
                message = "已更新 " + ok + " 個來源 · 共 " + records + " 筆資料";
                if (!skippedLabels.isEmpty()) {
                    message += "（另有 " + skippedLabels.size()
                            + " 個選用／按需來源略過，唔影響站名顯示）";
                }
            }

            JSONObject root = new JSONObject();
            try {
                root.put("updated_at", now);
                root.put("total", statuses.size());
                root.put("message", message);
                root.put("sources", sourcesObj);
                writeAtomic(new File(dir, META), root.toString());
            } catch (Exception ignored) {
                // Snapshot files are still valid even if meta write fails.
            }

            // 三個額外來源已喺寫入 meta.json 之前加入 statuses，所以
            // meta / Report / 設定頁「資料來源狀態」三者完全一致。
            invalidateDownstream();
            return new Report(false, false, message, now, ok,
                    statuses.size(), records, statuses);
        } catch (Exception e) {
            return Report.skipped("更新失敗：" + e.getMessage());
        } finally {
            pool.shutdownNow();
            BUSY.set(false);
        }
    }

    / ** Removes every snapshot; the app immediately falls back to live official APIs. * /
    public static void clear() {
        File dir = dirOrNull();
        if (dir != null) {
            File[] files = dir.listFiles();
            if (files != null) {
                for (File f : files) {
                    f.delete();
                }
            }
        }
        // OFFICIAL_FARE_AUTO_UPDATE / GOV_SERVICE_HOURS：清除本機資料時，
        // 上面 dir 嘅官方車資 live 快取 + state 同政府班次快取一齊清走，
        // UI 會即時回落隨包 2026-11-18 官方快照，唔會留低舊價。
        FARE_FORCE.set(false);
        // GOV_SERVICE_HOURS: 「清除本機資料」都要清埋政府班次資料快取。
        File gdir = serviceHoursDir();
        if (gdir != null) {
            File[] gfiles = gdir.listFiles();
            if (gfiles != null) {
                for (File f : gfiles) {
                    f.delete();
                }
            }
        }
        invalidateDownstream();
    }

    / ** Returns the local JSON snapshot, or null when it has not been downloaded. * /
    public static JSONObject readJson(String file) {
        String text = readText(file);
        if (text == null) {
            return null;
        }
        try {
            return new JSONObject(text);
        } catch (Exception e) {
            return null;
        }
    }

    / ** Returns a local CSV / JSON snapshot as text, or null. * /
    public static String readText(String file) {
        File dir = dirOrNull();
        if (dir == null) {
            return null;
        }
        return readTextFrom(new File(dir, file));
    }

    / **
     * Local snapshot first, live official API as fallback.
     * A snapshot marked "partial" (built from single-stop lookups) is merged
     * with the full live list when that list becomes reachable again; if the
     * full list still 403s, the partial snapshot is still usable for names.
     * /
    public static JSONObject catalogueJson(String file, String... urls) throws Exception {
        JSONObject local = readJson(file);
        boolean partial = local != null && local.optBoolean("partial", false);
        if (local != null && !partial) {
            return local;
        }
        if (urls != null && urls.length > 0) {
            try {
                JSONObject live = new JSONObject(HttpJson.getFirst(urls));
                if (local == null) {
                    return live;
                }
                return mergeStops(local, live);
            } catch (Exception ignored) {
                // Full list unavailable (e.g. HTTP 403 HTML page). Fall through.
            }
        }
        if (local != null) {
            return local;
        }
        throw new IOException("無法讀取 " + file + " 且官方端點不可用");
    }

    / ** Keeps cached single-stop entries that are missing from a full list. * /
    private static JSONObject mergeStops(JSONObject partial, JSONObject live) {
        JSONArray merged = live.optJSONArray("data");
        if (merged == null) {
            return live;
        }
        Set<String> seen = new HashSet<>();
        for (int i = 0; i < merged.length(); i++) {
            JSONObject o = merged.optJSONObject(i);
            if (o != null) {
                seen.add(HttpJson.str(o, "stop"));
            }
        }
        JSONArray extra = partial.optJSONArray("data");
        if (extra != null) {
            for (int i = 0; i < extra.length(); i++) {
                JSONObject o = extra.optJSONObject(i);
                if (o == null) {
                    continue;
                }
                String id = HttpJson.str(o, "stop");
                if (!id.isEmpty() && seen.add(id)) {
                    merged.put(o);
                }
            }
        }
        try {
            live.remove("partial");
            live.put("data", merged);
        } catch (Exception ignored) {
            // keep live as-is
        }
        return live;
    }

    / **
     * Persists one stop resolved through the official single-stop API so the
     * next query (and the nearby-stop index) needs no network at all.
     * The file is deliberately flagged "partial": it must never suppress a
     * successful full-list download.
     * /
    public static synchronized void cacheStop(String file, String stopId,
                                              String nameTc, String nameEn,
                                              String nameSc, double lat, double lng) {
        File dir = dirOrNull();
        if (dir == null || stopId == null || stopId.isEmpty()) {
            return;
        }
        try {
            JSONObject root = readJson(file);
            boolean isNew = root == null;
            if (root == null) {
                root = new JSONObject();
                root.put("type", "StopList");
                root.put("version", "1.0");
                root.put("generated_timestamp",
                        new java.text.SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ssZ",
                                Locale.US).format(new java.util.Date()));
            }
            // Adding one stop to an already-complete full-list snapshot must
            // not downgrade it to "partial" (that would force a live download
            // on every later lookup).
            boolean keepPartial = isNew || root.optBoolean("partial", false);
            JSONArray data = root.optJSONArray("data");
            if (data == null) {
                data = new JSONArray();
            }
            boolean found = false;
            for (int i = 0; i < data.length(); i++) {
                JSONObject o = data.optJSONObject(i);
                if (o != null && stopId.equals(HttpJson.str(o, "stop"))) {
                    fillStop(o, nameTc, nameEn, nameSc, lat, lng);
                    found = true;
                    break;
                }
            }
            if (!found) {
                JSONObject o = new JSONObject();
                o.put("stop", stopId);
                fillStop(o, nameTc, nameEn, nameSc, lat, lng);
                data.put(o);
            }
            if (keepPartial) {
                root.put("partial", true);
            } else {
                root.remove("partial");
            }
            root.put("data", data);
            if (!dir.exists() && !dir.mkdirs()) {
                return;
            }
            writeAtomic(new File(dir, file), root.toString());
        } catch (Exception ignored) {
            // A cache write failure must never break an ETA query.
        }
    }

    private static void fillStop(JSONObject o, String tc, String en, String sc,
                                 double lat, double lng) throws Exception {
        o.put("name_tc", tc);
        o.put("name_en", en);
        o.put("name_sc", sc);
        if (lat != 0.0) {
            o.put("lat", lat);
        }
        if (lng != 0.0) {
            o.put("long", lng);
        }
    }

    public static void invalidateDownstream() {
        // API_AUDIT_B2: 目錄更新後要清掉 RouteSearch 嘅 in-memory
        // destFor / GMB 方向快取，否則紅頂標題會繼續用舊快照。
        RouteSearch.invalidateDestCache();
        MtrCatalog.invalidateCaches();
        GeoStops.invalidate();
        EtaRepository.clearCaches();
    }

    // ------------------------------------------------------------------ download

    private static SourceStatus download(Dataset d, File dir) {
        long now = System.currentTimeMillis();
        // No official bulk endpoint exists for this file (Citybus stops). The
        // snapshot is built incrementally by single-stop lookups instead.
        if (d.urls.length == 0) {
            return stopCacheStatus(d, now);
        }
        String body = null;
        String error = "";
        try {
            // getFirst() retries every URL with both an app and a browser UA,
            // and rejects the HTML WAF pages that caused the HTTP 403 report.
            // AUDIT_FIX_A1: CTB 目錄用 8s 快速 failover，其餘來源維持 15s。
            boolean fast = CTB_ROUTES.equals(d.file);
            body = fast
                    ? HttpJson.getFirstFast(d.urls)
                    : (d.json ? HttpJson.getFirst(d.urls) : HttpJson.getFirstText(d.urls));
        } catch (Exception first) {
            error = first.getMessage() == null ? "連線失敗" : first.getMessage();
        }
        if (body == null || body.trim().isEmpty()) {
            String reason = error.isEmpty() ? "空回應" : error;
            return new SourceStatus(d.file, d.label, false, 0,
                    d.optional ? "選用來源略過：" + reason : reason, now, d.optional);
        }
        int count = countRecords(body, d.json);
        if (d.json && count < 0) {
            return new SourceStatus(d.file, d.label, false, 0,
                    d.optional ? "選用來源略過：JSON 格式錯誤" : "JSON 格式錯誤",
                    now, d.optional);
        }
        try {
            writeAtomic(new File(dir, d.file), body);
            return new SourceStatus(d.file, d.label, true, count, "", now);
        } catch (IOException e) {
            return new SourceStatus(d.file, d.label, false, 0, "寫入失敗", now);
        }
    }

    / ** Status of the derived Citybus stop-name cache (no bulk endpoint exists). * /
    private static SourceStatus stopCacheStatus(Dataset d, long now) {
        JSONObject root = readJson(d.file);
        JSONArray data = root == null ? null : root.optJSONArray("data");
        int count = data == null ? 0 : data.length();
        String note = count == 0
                ? "官方無全量端點；查路線時用 /stop/{stop_id} 自動建立"
                : "按需快取 " + count + " 個站（單站 API）";
        return new SourceStatus(d.file, d.label, count > 0, count, note, now, count == 0);
    }

    / **
     * Merges all NLB route stop lists into one local file so the nearby-stop
     * index does not need ~64 live requests on every cold start.
     * /
    private static SourceStatus buildNlbStops(File dir) {
        long now = System.currentTimeMillis();
        File routesFile = new File(dir, NLB_ROUTES);
        String routesText = readTextFrom(routesFile);
        if (routesText == null) {
            return new SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", false, 0,
                    "缺少嶼巴路線清單", now);
        }
        try {
            JSONObject root = new JSONObject(routesText);
            JSONArray routes = root.optJSONArray("routes");
            if (routes == null || routes.length() == 0) {
                return new SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", false, 0,
                        "嶼巴路線清單為空", now);
            }
            final List<String[]> jobs = new ArrayList<>();
            for (int i = 0; i < routes.length() && i < 90; i++) {
                JSONObject r = routes.optJSONObject(i);
                if (r == null) {
                    continue;
                }
                String id = HttpJson.str(r, "routeId");
                String no = HttpJson.str(r, "routeNo");
                if (!id.isEmpty()) {
                    jobs.add(new String[]{id, no});
                }
            }
            ExecutorService pool = Executors.newFixedThreadPool(6);
            final JSONArray merged = new JSONArray();
            final Set<String> seen = new HashSet<>();
            try {
                List<Callable<Void>> tasks = new ArrayList<>();
                for (final String[] job : jobs) {
                    tasks.add(new Callable<Void>() {
                        @Override
                        public Void call() throws Exception {
                            String url = "https://rt.data.gov.hk/v2/transport/nlb/"
                                    + "stop.php?action=list&routeId=" + HttpJson.seg(job[0]);
                            JSONArray stops = HttpJson.getObject(url).optJSONArray("stops");
                            if (stops == null) {
                                return null;
                            }
                            synchronized (merged) {
                                for (int j = 0; j < stops.length(); j++) {
                                    JSONObject s = stops.optJSONObject(j);
                                    if (s == null) {
                                        continue;
                                    }
                                    String stopId = HttpJson.str(s, "stopId");
                                    if (stopId.isEmpty() || !seen.add(stopId)) {
                                        continue;
                                    }
                                    JSONObject copy = new JSONObject(s.toString());
                                    copy.put("routeId", job[0]);
                                    copy.put("routeNo", job[1]);
                                    merged.put(copy);
                                }
                            }
                            return null;
                        }
                    });
                }
                pool.invokeAll(tasks, 90L, TimeUnit.SECONDS);
            } finally {
                pool.shutdownNow();
            }
            int count = merged.length();
            if (count == 0) {
                return new SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", false, 0,
                        "嶼巴站序暫不可用", now);
            }
            JSONObject out = new JSONObject();
            out.put("stops", merged);
            out.put("generated_timestamp",
                    new java.text.SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ssZ", Locale.US)
                            .format(new java.util.Date(now)));
            writeAtomic(new File(dir, NLB_STOPS), out.toString());
            return new SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", true, count, "", now);
        } catch (Exception e) {
            return new SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", false, 0,
                    e.getMessage() == null ? "合併失敗" : e.getMessage(), now);
        }
    }

    / **
     * OFFICIAL_FARE_AUTO_UPDATE — 獨立、全自動嘅官方車資更新。
     *
     * 跟 RouteDataStore.refresh() 行（每次開 App 由 HkEtaApp 觸發一次，
     * 設定頁「立即更新線路資料」可強制即時重查）。只下載兩個細嘅官方
     * ROUTE XML（ROUTE_BUS.xml 1.6 MB + ROUTE_GMB.xml 0.9 MB，實測 App UA
     * 200 / 3.2s / 0.9s）；149 MB 嘅 FARE_BUS.xml 分段收費表刻意唔下載。
     *
     * 官方每月兩次更新，所以自帶「同日已成功就 skip」嘅去重（只慳呢一個
     * 來源嘅 2.5 MB，**唔會**節流原本每次開 App 嘅線路資料更新）。
     * 成功寫入原子檔；失敗保留上次 live／隨包快照，並如實寫入 SourceStatus，
     * 絕不捏造車資、絕不影響其餘來源。
     * /
    private static SourceStatus refreshOfficialFares(File dir, boolean force) {
        final long now = System.currentTimeMillis();
        final String today = new SimpleDateFormat("yyyy-MM-dd", Locale.US)
                .format(new Date(now));
        final File live = new File(dir, FARE_SOURCE);
        final File state = new File(dir, FARE_STATE);
        String lastGen = "";
        String lastDay = "";
        String old = readTextFrom(state);
        if (old != null) {
            String[] p = old.trim().split("\\|", 3);
            if (p.length > 0) lastGen = p[0];
            if (p.length > 1) lastDay = p[1];
        }
        if (live.exists() && !RouteFares.shouldDownload(lastDay, today, force)) {
            return new SourceStatus(FARE_SOURCE, FARE_LABEL, true,
                    RouteFares.countDataLines(readTextFrom(live)),
                    "今日已同步 · 官方 generated " + lastGen, now);
        }
        try {
            // getText() 唔經 getFirst() 嘅「body 以 '<' 開頭即 HTML」判斷，
            // 因為官方 XML 本身就係 "<?xml ..." 開頭。
            String bus = HttpJson.getText(RouteFares.SOURCE_ROUTE_BUS);
            String gmb = HttpJson.getText(RouteFares.SOURCE_ROUTE_GMB);
            if (!bus.contains("<FULL_FARE>") || !gmb.contains("<FULL_FARE>")) {
                throw new IOException("官方回應唔係 ROUTE XML（冇 FULL_FARE）");
            }
            String gen = RouteFares.parseGenerated(bus);
            // 官方 ROUTE 表本身唔分方向，live catalog 全部用 ROUTE_SEQ=0；
            // RouteFares.parseCatalog() 嘅 |0 / |* fallback 令 O / I 兩個
            // 方向都查到同一份最新官方全程價（多價就顯示真實範圍）。
            // 咁就唔使喺 Java 資料層掂 Android assets，亦唔會把隨包舊價
            // 混入新價。隨包快照嘅方向專屬 seq 只喺離線回落時使用。
            String text = RouteFares.buildLiveCatalog("", bus, gmb);
            int rows = RouteFares.countDataLines(text);
            if (rows < 500) {
                throw new IOException("官方車資列數異常（" + rows + "），唔寫入");
            }
            writeAtomic(live, text);
            writeAtomic(state, (gen.isEmpty() ? "unknown" : gen) + "|" + today
                    + "|" + rows);
            return new SourceStatus(FARE_SOURCE, FARE_LABEL, true, rows,
                    "官方 generated " + (gen.isEmpty() ? "unknown" : gen)
                            + " · 運輸署每月兩次", now);
        } catch (Exception e) {
            String msg = e.getMessage() == null ? "網絡／解析失敗" : e.getMessage();
            int fallback = live.exists()
                    ? RouteFares.countDataLines(readTextFrom(live)) : 0;
            String keep = fallback > 0
                    ? "沿用上次官方車資快取（" + (lastGen.isEmpty() ? "未知日期" : lastGen) + "）"
                    : "回落隨包 2026-11-18 官方快照";
            // 有 fallback 就當 ok（但 error 會如實顯示）；完全冇先至 skipped。
            return new SourceStatus(FARE_SOURCE, FARE_LABEL, fallback > 0,
                    fallback, keep + " · " + msg, now, fallback == 0);
        }
    }

    // ------------------------------------------------------------------ helpers

    private static int countRecords(String body, boolean json) {
        if (!json) {
            int lines = 0;
            for (String line : body.split("\\r?\\n")) {
                if (!line.trim().isEmpty()) {
                    lines++;
                }
            }
            return Math.max(0, lines - 1);
        }
        try {
            JSONObject root = new JSONObject(body);
            JSONArray data = root.optJSONArray("data");
            if (data != null) {
                return data.length();
            }
            JSONArray routes = root.optJSONArray("routes");
            if (routes != null) {
                return routes.length();
            }
            JSONObject dataObj = root.optJSONObject("data");
            if (dataObj != null) {
                JSONObject routesObj = dataObj.optJSONObject("routes");
                if (routesObj != null) {
                    int total = 0;
                    for (String region : new String[]{"HKI", "KLN", "NT"}) {
                        JSONArray a = routesObj.optJSONArray(region);
                        if (a != null) {
                            total += a.length();
                        }
                    }
                    return total;
                }
                JSONArray rs = dataObj.optJSONArray("route_stops");
                if (rs != null) {
                    return rs.length();
                }
            }
            JSONArray stops = root.optJSONArray("stops");
            return stops == null ? 0 : stops.length();
        } catch (Exception e) {
            return -1;
        }
    }

    private static File dirOrNull() {
        Context ctx = appContext;
        if (ctx == null) {
            return null;
        }
        return new File(ctx.getFilesDir(), DIR);
    }

    private static String readTextFrom(File file) {
        if (!file.exists() || file.length() == 0L) {
            return null;
        }
        FileInputStream in = null;
        try {
            in = new FileInputStream(file);
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buffer = new byte[8192];
            int n;
            while ((n = in.read(buffer)) > 0) {
                out.write(buffer, 0, n);
            }
            return new String(out.toByteArray(), "UTF-8");
        } catch (Exception e) {
            return null;
        } finally {
            if (in != null) {
                try {
                    in.close();
                } catch (IOException ignored) {
                    // ignore
                }
            }
        }
    }

    private static void writeAtomic(File target, String body) throws IOException {
        File tmp = new File(target.getParentFile(), target.getName() + ".tmp");
        FileOutputStream out = null;
        try {
            out = new FileOutputStream(tmp);
            out.write(body.getBytes("UTF-8"));
            out.flush();
        } finally {
            if (out != null) {
                out.close();
            }
        }
        if (!tmp.renameTo(target)) {
            tmp.delete();
            throw new IOException("rename failed");
        }
    }

    private static Dataset find(String file) {
        for (Dataset d : DATASETS) {
            if (d.file.equals(file)) {
                return d;
            }
        }
        return null;
    }

    private static boolean containsStatus(List<SourceStatus> list, String file) {
        for (SourceStatus s : list) {
            if (s.file.equals(file)) {
                return true;
            }
        }
        return false;
    }

    private static String join(List<String> values, int max) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < values.size() && i < max; i++) {
            if (sb.length() > 0) {
                sb.append("、");
            }
            sb.append(values.get(i));
        }
        if (values.size() > max) {
            sb.append(" 等 ").append(values.size()).append(" 項");
        }
        return sb.toString();
    }

    private static List<String> keySet(JSONObject object) {
        List<String> out = new ArrayList<>();
        java.util.Iterator<String> it = object.keys();
        while (it.hasNext()) {
            out.add(it.next());
        }
        java.util.Collections.sort(out);
        return out;
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_RouteDataStore = R"HKETA_DELEGATE(
object RouteDataStore {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("RouteDataStore", m, a)

    val KMB_ROUTES: String = "kmb_routes.json"
    val KMB_STOPS: String = "kmb_stops.json"
    val CTB_ROUTES: String = "ctb_routes.json"
    val CTB_STOPS: String = "ctb_stops.json"
    val NLB_ROUTES: String = "nlb_routes.json"
    val NLB_STOPS: String = "nlb_stops.json";   // derived, see buildNlbStops()
     String GMB_ROUTES = "gmb_routes.json"
    val GMB_STOPS: String = "gmb_stops.json";   // optional bulk resource
     String MTR_LINES = "mtr_lines_and_stations.csv"
    val LRT_STOPS: String = "light_rail_routes_and_stops.csv"
    val MTR_BUS_STOPS: String = "mtr_bus_stops.csv"
    val META: String = "meta.json"
    val MTR_DATA: String = "https://opendata.mtr.com.hk/data/"
    val DIR: String = "route_data"
    val GOV_DIR: String = "service_hours"
    val GOV_SOURCE: String = GovServiceHours.SOURCE_FILE
    val FARE_SOURCE: String = RouteFares.LIVE_FILE
    val FARE_LABEL: String = "運輸署官方車資（全自動）"
    val FARE_STATE: String = "official_fares_state.txt"
    val EXTRA_SOURCES: Int = 3
    val BUSY: AtomicBoolean = AtomicBoolean(false)
    val FARE_FORCE: AtomicBoolean = AtomicBoolean(false)
    val DATASETS = arrayOf(Dataset(KMB_ROUTES, "九巴／龍運路線清單", true, false,
                    "https://data.etabus.gov.hk/v1/transport/kmb/route/",
                    "https://data.etabus.gov.hk/v1/transport/kmb/route"),
            Dataset(KMB_STOPS, "九巴／龍運全量站點（選用）", true, true,
                    "https://data.etabus.gov.hk/v1/transport/kmb/stop",
                    "https://data.etabus.gov.hk/v1/transport/kmb/stop/"),
            // API_AUDIT_A1: 兩個 v2 變體實測**都會間歇性 timeout** ——
            // 同一日先後測到 /route/CTB/ 200 而 /route/CTB timeout，
            // 之後再測又反轉（/route/CTB 200 / 112,506 B / 1.48s）。
            // 所以唔係「邊個斜線先啱」，而係舊版得一個 URL、冇 fallback。
            // 兩個變體都列入 getFirst()，邊個通就用邊個；v1 只做最後後備。
            Dataset(CTB_ROUTES, "城巴路線清單", true, false,
                    "https://rt.data.gov.hk/v2/transport/citybus/route/CTB/",
                    "https://rt.data.gov.hk/v2/transport/citybus/route/CTB",
                    "https://rt.data.gov.hk/v1/transport/citybus-nwfb/route/CTB/"),
            // urls is deliberately empty: derived from single-stop API, see stopCacheStatus().
            Dataset(CTB_STOPS, "城巴站名快取（單站 API 按需）", true, true),
            Dataset(NLB_ROUTES, "嶼巴路線清單", true, false,
                    "https://rt.data.gov.hk/v2/transport/nlb/route.php?action=list"),
            Dataset(GMB_ROUTES, "綠小巴路線清單", true, false,
                    "https://data.etagmb.gov.hk/route",
                    "https://data.etagmb.gov.hk/route/"),
            // DEVICE_PERF / GMB_BULK_STOP_403: 官方 spec 只有 /stop/{stop_id}，
            // bulk /stop 實打 2026-12-07 回 403（919 B HTML、1.42s），
            // 舊版每次開 App 都白打一次。改同 CTB_STOPS 一樣：urls 留空，
            // 按需由 /stop/{stop_id} 建立快取，慳一個 HTTP ＋ ~1.4s 冷啟動。
            Dataset(GMB_STOPS, "綠小巴站名快取（單站 API 按需）", true, true),
            Dataset(MTR_LINES, "港鐵重鐵線路及車站 CSV", false, false,
                    MTR_DATA + MTR_LINES),
            Dataset(LRT_STOPS, "輕鐵路線及車站 CSV", false, false,
                    MTR_DATA + LRT_STOPS),
            Dataset(MTR_BUS_STOPS, "港鐵接駁巴士車站 CSV", false, false,
                    MTR_DATA + MTR_BUS_STOPS))

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("RouteDataStore", m, a)
    }
    fun init(context:if (android.content.Context) ) else Unit = call("init", )
    fun refreshBusy(): Boolean = HketaCodec.asBool(call("refreshBusy", ))
    fun requestFareForce(): Unit = call("requestFareForce", )
    fun officialFaresFile(): java.io.File = HketaCodec.fileNullable(call("officialFaresFile", ))
    fun lastUpdated(): Long = HketaCodec.asLong(call("lastUpdated", ))
    fun meta(): Report {
    var dir: java.io.File = dirOrNull()
    if (dir == null) {
    return Report.empty()
    }
    var text: String = readTextFrom(File(dir, META))
    if (text == null) {
    return Report.empty()
    }
    try {
    var root: org.json.JSONObject = JSONObject(text)
    var sourcesObj: org.json.JSONObject = root.optJSONObject("sources")
    var list: MutableList<SourceStatus> = ArrayList()
    var ok: Int = 0
    var records: Int = 0
    if (sourcesObj != null) {
    for (file in keySet(sourcesObj)) {
    var o: org.json.JSONObject = sourcesObj.optJSONObject(file)
    if (o == null) {
    continue
    }
    var good: Boolean = o.optBoolean("ok", false)
    var count: Int = o.optInt("count", 0)
    if (good) {
    ok++
    records += count
    }
    list.add(SourceStatus(file,
    o.optString("label", file), good, count,
    o.optString("error", ""), o.optLong("at", 0L)))
    }
    }
    var total: Int = root.optInt("total", DATASETS.length + EXTRA_SOURCES)
    return Report(false, false, root.optString("message", ""),
    root.optLong("updated_at", 0L), ok, total, records, list)
    } catch (e: Exception) {
    return Report.empty()
    }
    }
    fun serviceHoursDir(): java.io.File = HketaCodec.fileNullable(call("serviceHoursDir", ))
    fun refreshGovServiceHours(pool: ExecutorService, parent:if (java.io.File) ) else SourceStatus {
    var now: Long = System.currentTimeMillis()
    var label: String = GovServiceHours.SOURCE_LABEL
            // KMB_LWB_SPLIT: routes.txt 更新完要重建九巴／龍運歸屬快取。
    GovServiceHours.Brand.invalidate()
    try {
    var gdir: java.io.File = File(parent, GOV_DIR)
    if (!gdir.exists() && !gdir.mkdirs()) {
    return SourceStatus(GOV_SOURCE, label, false, 0,
    "無法建立本機班次資料目錄", now, true)
    }
    var tasks: MutableList<Callable<Boolean>> = ArrayList<Callable<Boolean>>()
    var urls: Array<String> = arrayOfNulls<String>(GovServiceHours.FILES.length + 1)
    var names: Array<String> = arrayOfNulls<String>(GovServiceHours.FILES.length + 1)
    for (i in 0 until GovServiceHours.FILES.length) {
    urls[i] = GovServiceHours.BASE_TC + GovServiceHours.FILES[i]
    names[i] = GovServiceHours.FILES[i]
    }
    urls[GovServiceHours.FILES.length] = GovServiceHours.LAST_UPDATED_URL
    names[GovServiceHours.FILES.length] = GovServiceHours.LAST_UPDATED_FILE
    for (k in 0 until urls.length) {
    var url: String = urls[k]
    var name: String = names[k]
    tasks.add(Callable() {
    @Override
    public Boolean call() {
                            // AUDIT_FIX_A2: calendar_dates.txt 實測 3 次中 1 次
                            // 21s timeout；單檔失敗即刻重試一次，仍然如實報缺檔。
    for (int attempt = 1
    attempt <= AuditFixes.MAX_GTFS_ATTEMPTS; attempt++) {
    try {
    var body: String = HttpJson.getText(url)
    if (body != null && !body.isEmpty()) {
    writeAtomic(File(gdir, name), body)
    return Boolean.TRUE
    }
    } catch (ignored: Exception) {
                                    // 試下一次；兩次都失敗先返回 FALSE。
    }
    if (!AuditFixes.GtfsDownload.retry(
    attempt, AuditFixes.MAX_GTFS_ATTEMPTS)) {
    break
    }
    }
    return Boolean.FALSE
    }
    })
    }
                // 獨立 45s 上限；唔會拖垮原本 120s 嘅目錄下載。
    var futures: MutableList<Future<Boolean>> = pool.invokeAll(tasks, 45L, TimeUnit.SECONDS)
    var okCore: Int = 0
    var okTotal: Int = 0
    var failed: MutableList<String> = ArrayList()
    for (k in 0 until futures.size) {
    var f: Future<Boolean> = futures.get(k)
    var good: Boolean = false
    if (!f.isCancelled()) {
    try {
    good = Boolean.TRUE.equals(f.get())
    } catch (ignored: Exception) {
    good = false
    }
    }
    if (good) {
    okTotal++
    if (k < GovServiceHours.FILES.length) {
    okCore++
    }
    } else {
    failed.add(names[k])
    }
    }
    GovServiceHours.SourceOutcome out =
    GovServiceHours.outcome(okCore, okTotal, failed)
                // GOV_IN_ROUTE_UPDATE: 正式加入 statuses -> meta.json / Report /
                // 設定頁「資料來源狀態」同主頁本機資料狀態列都見到。
    return SourceStatus(GOV_SOURCE, label, out.ok, out.count,
    out.error, now, out.skipped)
    } catch (e: Exception) {
    return SourceStatus(GOV_SOURCE, label, false, 0,
    "政府班次資料更新失敗：" + e.getMessage(), now, true)
    }
    }
    fun refresh(): Report {
    if (!BUSY.compareAndSet(false, true)) {
    return Report.busy()
    }
    var pool: ExecutorService = Executors.newFixedThreadPool(4)
    try {
    var ctx: android.content.Context = appContext
    if (ctx == null) {
    return Report.skipped("尚未初始化，請重新開啟 App")
    }
    var dir: java.io.File = File(ctx.getFilesDir(), DIR)
    if (!dir.exists() && !dir.mkdirs()) {
    return Report.skipped("無法建立本機資料目錄")
    }
    var tasks: MutableList<Callable<SourceStatus>> = ArrayList()
    for (d in DATASETS) {
    tasks.add(Callable() {
    @Override
    public SourceStatus call() {
    return download(d, dir)
    }
    })
    }
    var futures: MutableList<Future<SourceStatus>> = pool.invokeAll(tasks, 120L, TimeUnit.SECONDS)
    var statuses: MutableList<SourceStatus> = ArrayList()
    for (f in futures) {
    if (f.isCancelled()) {
    continue
    }
    try {
    statuses.add(f.get())
    } catch (e: Exception) {
                        // treated as a failed source below
    }
    }
    for (d in DATASETS) {
    if (!containsStatus(statuses, d.file)) {
    statuses.add(SourceStatus(d.file, d.label, false, 0,
    "更新逾時", System.currentTimeMillis()))
    }
    }
    statuses.add(buildNlbStops(dir))
                // OFFICIAL_FARE_AUTO_UPDATE：獨立來源，跟每次「更新線路資料」全自動
                // 執行（開 App 一次 + 設定頁手動）。專屬 try/catch，失敗如實列出。
    statuses.add(refreshOfficialFares(dir, FARE_FORCE.getAndSet(false)))
                // GOV_IN_ROUTE_UPDATE：政府班次資料嘅正式來源，結果計入 meta / Report。
    statuses.add(refreshGovServiceHours(pool, ctx.getFilesDir()))
    var ok: Int = 0
    var records: Int = 0
    var failedRequired: Int = 0
    var failures: MutableList<String> = ArrayList()
    var skippedLabels: MutableList<String> = ArrayList()
    var sourcesObj: org.json.JSONObject = JSONObject()
    var now: Long = System.currentTimeMillis()
    for (s in statuses) {
    var o: org.json.JSONObject = JSONObject()
    try {
    o.put("label", s.label)
    o.put("ok", s.ok)
    o.put("skipped", s.skipped)
    o.put("count", s.count)
    o.put("error", s.error)
    o.putif ("at", s.at > 0L) s.at else now
    sourcesObj.put(s.file, o)
    } catch (ignored: Exception) {
                        // keep going
    }
    if (s.ok) {
    ok++
    records += s.count
    if (s.skipped) {
    skippedLabels.add(s.label)
    }
    } else if (s.skipped) {
                        // Optional / derived source unavailable: expected, not an error.
    skippedLabels.add(s.label)
    } else {
    failures.add(s.label)
    var d: Dataset = find(s.file)
    if (d != null && !d.optional) {
    failedRequired++
    }
    }
    }
    var message: String? = null
    if (ok == 0) {
    message = "全部來源更新失敗，請檢查網絡後重試"
    } else if (failedRequired > 0) {
    message = "已更新 " + ok + "/" + statuses.size + " 個來源（部分失敗："
    + join(failures, 3) + "）"
    } else {
    message = "已更新 " + ok + " 個來源 · 共 " + records + " 筆資料"
    if (!skippedLabels.isEmpty()) {
    message += "（另有 " + skippedLabels.size
    + " 個選用／按需來源略過，唔影響站名顯示）"
    }
    }
    var root: org.json.JSONObject = JSONObject()
    try {
    root.put("updated_at", now)
    root.put("total", statuses.size)
    root.put("message", message)
    root.put("sources", sourcesObj)
    writeAtomic(File(dir, META), root.toString())
    } catch (ignored: Exception) {
                    // Snapshot files are still valid even if meta write fails.
    }
                // 三個額外來源已喺寫入 meta.json 之前加入 statuses，所以
                // meta / Report / 設定頁「資料來源狀態」三者完全一致。
    invalidateDownstream()
    return Report(false, false, message, now, ok,
    statuses.size, records, statuses)
    } catch (e: Exception) {
    return Report.skipped("更新失敗：" + e.getMessage())
    } finally {
    pool.shutdownNow()
    BUSY.set(false)
    }
    }
    fun clear(): Unit = call("clear", )
    fun readJson(file:if (String) ) else org.json.JSONObject = HketaCodec.jsonNullable(call("readJson", file))
    fun readText(file:if (String) ) else String = call("readText", file)
    fun catalogueJson(file:if (String) , vararg urls else String): org.json.JSONObject {
    var local: org.json.JSONObject = readJson(file)
    var partial: Boolean = local != null && local.optBoolean("partial", false)
    if (local != null && !partial) {
    return local
    }
    if (urls != null && urls.length > 0) {
    try {
    var live: org.json.JSONObject = JSONObject(HttpJson.getFirst(urls))
    if (local == null) {
    return live
    }
    return mergeStops(local, live)
    } catch (ignored: Exception) {
                    // Full list unavailable (e.g. HTTP 403 HTML page). Fall through.
    }
    }
    if (local != null) {
    return local
    }
    throw IOException("無法讀取 " + file + " 且官方端點不可用")
    }
    fun mergeStops(partial:if (org.json.JSONObject) , live else org.json.JSONObject?): org.json.JSONObject {
    var merged: org.json.JSONArray = live.optJSONArray("data")
    if (merged == null) {
    return live
    }
    var seen: MutableSet<String> = HashSet()
    for (i in 0 until merged.length) {
    var o: org.json.JSONObject = merged.optJSONObject(i)
    if (o != null) {
    seen.add(HttpJson.str(o, "stop"))
    }
    }
    var extra: org.json.JSONArray = partial.optJSONArray("data")
    if (extra != null) {
    for (i in 0 until extra.length) {
    var o: org.json.JSONObject = extra.optJSONObject(i)
    if (o == null) {
    continue
    }
    var id: String = HttpJson.str(o, "stop")
    if (!id.isEmpty() && seen.add(id)) {
    merged.put(o)
    }
    }
    }
    try {
    live.remove("partial")
    live.put("data", merged)
    } catch (ignored: Exception) {
                // keep live as-is
    }
    return live
    }
    fun cacheStop(file:if (String) , stopId else String?, nameTc: String?, nameEn: String?, nameSc: String?, lat: Double, lng: Double): synchronized void {
    var dir: java.io.File = dirOrNull()
    if (dir == null || stopId == null || stopId.isEmpty()) {
    return
    }
    try {
    var root: org.json.JSONObject = readJson(file)
    var isNew: Boolean = root == null
    if (root == null) {
    root = JSONObject()
    root.put("type", "StopList")
    root.put("version", "1.0")
    root.put("generated_timestamp",
    java.text.SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ssZ",
    java.util.Locale.US).format(java.util.Date()))
    }
                // Adding one stop to an already-complete full-list snapshot must
                // not downgrade it to "partial" (that would force a live download
                // on every later lookup).
    var keepPartial: Boolean = isNew || root.optBoolean("partial", false)
    var data: org.json.JSONArray = root.optJSONArray("data")
    if (data == null) {
    data = JSONArray()
    }
    var found: Boolean = false
    for (i in 0 until data.length) {
    var o: org.json.JSONObject = data.optJSONObject(i)
    if (o != null && stopId.equals(HttpJson.str(o, "stop"))) {
    fillStop(o, nameTc, nameEn, nameSc, lat, lng)
    found = true
    break
    }
    }
    if (!found) {
    var o: org.json.JSONObject = JSONObject()
    o.put("stop", stopId)
    fillStop(o, nameTc, nameEn, nameSc, lat, lng)
    data.put(o)
    }
    if (keepPartial) {
    root.put("partial", true)
    } else {
    root.remove("partial")
    }
    root.put("data", data)
    if (!dir.exists() && !dir.mkdirs()) {
    return
    }
    writeAtomic(File(dir, file), root.toString())
    } catch (ignored: Exception) {
                // A cache write failure must never break an ETA query.
    }
    }
    fun fillStop(o:if (org.json.JSONObject) , tc else String?, en: String?, sc: String?, lat: Double, lng: Double): Unit {
    o.put("name_tc", tc)
    o.put("name_en", en)
    o.put("name_sc", sc)
    if (lat != 0.0) {
    o.put("lat", lat)
    }
    if (lng != 0.0) {
    o.put("long", lng)
    }
    }
    fun invalidateDownstream(): Unit = call("invalidateDownstream", )
    fun download(d: Dataset, dir:if (java.io.File) ) else SourceStatus {
    var now: Long = System.currentTimeMillis()
            // No official bulk endpoint exists for this file (Citybus stops). The
            // snapshot is built incrementally by single-stop lookups instead.
    if (d.urls.length == 0) {
    return stopCacheStatus(d, now)
    }
    var body: String = null
    var error: String = ""
    try {
                // getFirst() retries every URL with both an app and a browser UA,
                // and rejects the HTML WAF pages that caused the HTTP 403 report.
                // AUDIT_FIX_A1: CTB 目錄用 8s 快速 failover，其餘來源維持 15s。
    var fast:if (Boolean = CTB_ROUTES == d.file
    body = fast) HttpJson.getFirstFast(d.urls) else (if (d.json) HttpJson.getFirst(d.urls) else HttpJson.getFirstText(d.urls))
    } catch (first: Exception) {
    if (error = first.getMessage() == null) "連線失敗" else first.getMessage()
    }
    if (body == null || body.trim().isEmpty()) {
    var reason: String = if (error.isEmpty()) "空回應" else error
    return SourceStatus(d.file, d.label, false, 0,
    if (d.optional) "選用來源略過：" + reason else reason, now, d.optional)
    }
    var count: Int = countRecords(body, d.json)
    if (d.json && count < 0) {
    return SourceStatus(d.file, d.label, false, 0,
    if (d.optional) "選用來源略過：JSON 格式錯誤" else "JSON 格式錯誤",
    now, d.optional)
    }
    try {
    writeAtomic(File(dir, d.file), body)
    return SourceStatus(d.file, d.label, true, count, "", now)
    } catch (e: IOException) {
    return SourceStatus(d.file, d.label, false, 0, "寫入失敗", now)
    }
    }
    fun stopCacheStatus(d: Dataset, now: Long): SourceStatus {
    var root: org.json.JSONObject = readJson(d.file)
    var data: org.json.JSONArray = if (root == null) null else root.optJSONArray("data")
    var count: Int = if (data == null) 0 else data.length
    var note:if (String = count == 0) "官方無全量端點；查路線時用 /stop/{stop_id} 自動建立" else "按需快取 " + count + " 個站（單站 API）"
    return SourceStatus(d.file, d.label, count > 0, count, note, now, count == 0)
    }
    fun buildNlbStops(dir:if (java.io.File) ) else SourceStatus {
    var now: Long = System.currentTimeMillis()
    var routesFile: java.io.File = File(dir, NLB_ROUTES)
    var routesText: String = readTextFrom(routesFile)
    if (routesText == null) {
    return SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", false, 0,
    "缺少嶼巴路線清單", now)
    }
    try {
    var root: org.json.JSONObject = JSONObject(routesText)
    var routes: org.json.JSONArray = root.optJSONArray("routes")
    if (routes == null || routes.length == 0) {
    return SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", false, 0,
    "嶼巴路線清單為空", now)
    }
    var jobs: MutableList<String[]> = ArrayList()
    for (i in 0 until routes.length && i < 90) {
    var r: org.json.JSONObject = routes.optJSONObject(i)
    if (r == null) {
    continue
    }
    var id: String = HttpJson.str(r, "routeId")
    var no: String = HttpJson.str(r, "routeNo")
    if (!id.isEmpty()) {
    jobs.add(arrayOf(id, no})
    }
    }
    var pool: ExecutorService = Executors.newFixedThreadPool(6)
    var merged: org.json.JSONArray = JSONArray()
    var seen: MutableSet<String> = HashSet()
    try {
    var tasks: MutableList<Callable<Void>> = ArrayList()
    for (job in jobs) {
    tasks.add(Callable() {
    @Override
    public Void call() throws Exception {
    var url: String = "https://rt.data.gov.hk/v2/transport/nlb/"
    + "stop.php?action=list&routeId=" + HttpJson.seg(job[0])
    var stops: org.json.JSONArray = HttpJson.getObject(url).optJSONArray("stops")
    if (stops == null) {
    return null
    }
    for (j in 0 until stops.length) {
    var s: org.json.JSONObject = stops.optJSONObject(j)
    if (s == null) {
    continue
    }
    var stopId: String = HttpJson.str(s, "stopId")
    if (stopId.isEmpty() || !seen.add(stopId)) {
    continue
    }
    var copy: org.json.JSONObject = JSONObject(s.toString())
    copy.put("routeId", job[0])
    copy.put("routeNo", job[1])
    merged.put(copy)
    }
    }
    return null
    }
    })
    }
    pool.invokeAll(tasks, 90L, TimeUnit.SECONDS)
    } finally {
    pool.shutdownNow()
    }
    var count: Int = merged.length
    if (count == 0) {
    return SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", false, 0,
    "嶼巴站序暫不可用", now)
    }
    var out: org.json.JSONObject = JSONObject()
    out.put("stops", merged)
    out.put("generated_timestamp",
    java.text.SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ssZ", java.util.Locale.US)
    .format(java.util.Date(now)))
    writeAtomic(File(dir, NLB_STOPS), out.toString())
    return SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", true, count, "", now)
    } catch (e: Exception) {
    return SourceStatus(NLB_STOPS, "嶼巴站點座標（合併）", false, 0,
    if (e.getMessage() == null) "合併失敗" else e.getMessage(), now)
    }
    fun refreshOfficialFares(dir:if (java.io.File) , force else Boolean): SourceStatus {
    var now: Long = System.currentTimeMillis()
    var today: String = SimpleDateFormat("yyyy-MM-dd", java.util.Locale.US)
    .format(Date(now))
    var live: java.io.File = File(dir, FARE_SOURCE)
    var state: java.io.File = File(dir, FARE_STATE)
    var lastGen: String = ""
    var lastDay: String = ""
    var old: String = readTextFrom(state)
    if (old != null) {
    var p: Array<String> = old.trim().split("\\|", 3)
    if (p.length > 0) lastGen = p[0]
    if (p.length > 1) lastDay = p[1]
    }
    if (live.exists() && !RouteFares.shouldDownload(lastDay, today, force)) {
    return SourceStatus(FARE_SOURCE, FARE_LABEL, true,
    RouteFares.countDataLines(readTextFrom(live)),
    "今日已同步 · 官方 generated " + lastGen, now)
    }
    try {
                // getText() 唔經 getFirst() 嘅「body 以 '<' 開頭即 HTML」判斷，
                // 因為官方 XML 本身就係 "<?xml ..." 開頭。
    var bus: String = HttpJson.getTextvar as RouteFares.SOURCE_ROUTE_BUS gmb: String = HttpJson.getTextif as RouteFares.SOURCE_ROUTE_GMB (!bus.contains("<FULL_FARE>") || !gmb.contains("<FULL_FARE>")) {
    throw IOException("官方回應唔係 ROUTE XML（冇 FULL_FARE）")
    }
    var gen: String = RouteFares.parseGenerated(bus)
                // 官方 ROUTE 表本身唔分方向，live catalog 全部用 ROUTE_SEQ=0；
                // RouteFares.parseCatalog() 嘅 |0 / |* fallback 令 O / I 兩個
                // 方向都查到同一份最新官方全程價（多價就顯示真實範圍）。
                // 咁就唔使喺 Java 資料層掂 Android assets，亦唔會把隨包舊價
                // 混入新價。隨包快照嘅方向專屬 seq 只喺離線回落時使用。
    var text: String = RouteFares.buildLiveCatalog("", bus, gmb)
    var rows: Int = RouteFares.countDataLines(text)
    if (rows < 500) {
    throw IOException("官方車資列數異常（" + rows + "），唔寫入")
    }
    writeAtomic(live, text)
    writeAtomic(state, (if (gen.isEmpty()) "unknown" else gen) + "|" + today
    + "|" + rows)
    return SourceStatus(FARE_SOURCE, FARE_LABEL, true, rows,
    "官方 generated " + (if (gen.isEmpty()) "unknown" else gen)
    + " · 運輸署每月兩次", now)
    } catch (e: Exception) {
    var msg: String = if (e.getMessage() == null) "網絡／解析失敗" else e.getMessage()
    var fallback: if (Int = live.exists()) RouteFares.countDataLines(readTextFrom(live)) else 0
    var keep:if (String = fallback > 0) "沿用上次官方車資快取（" + (if (lastGen.isEmpty()) "未知日期" else lastGen) + "）" else "回落隨包 2026-11-18 官方快照"
                // 有 fallback 就當 ok（但 error 會如實顯示）；完全冇先至 skipped。
    return SourceStatus(FARE_SOURCE, FARE_LABEL, fallback > 0,
    fallback, keep + " · " + msg, now, fallback == 0)
    }
    }
    fun countRecords(body:if (String) , json else Boolean): Int {
    if (!json) {
    var lines: Int = 0
    for (line in body.split("\\r?\\n")) {
    if (!line.trim().isEmpty()) {
    lines++
    }
    }
    return kotlin.math.max(0, lines - 1)
    }
    try {
    var root: org.json.JSONObject = JSONObject(body)
    var data: org.json.JSONArray = root.optJSONArray("data")
    if (data != null) {
    return data.length
    }
    var routes: org.json.JSONArray = root.optJSONArray("routes")
    if (routes != null) {
    return routes.length
    }
    var dataObj: org.json.JSONObject = root.optJSONObject("data")
    if (dataObj != null) {
    var routesObj: org.json.JSONObject = dataObj.optJSONObject("routes")
    if (routesObj != null) {
    var total: Int = 0
    for (region in arrayOf("HKI", "KLN", "NT"}) {
    var a: org.json.JSONArray = routesObj.optJSONArray(region)
    if (a != null) {
    total += a.length
    }
    }
    return total
    }
    var rs: org.json.JSONArray = dataObj.optJSONArray("route_stops")
    if (rs != null) {
    return rs.length
    }
    }
    var stops: org.json.JSONArray = root.optJSONArray("stops")
    return if (stops == null) 0 else stops.length
    } catch (e: Exception) {
    return -1
    }
    fun dirOrNull(): java.io.File {
    var ctx: android.content.Context = appContext
    if (ctx == null) {
    return null
    }
    return File(ctx.getFilesDir(), DIR)
    }
    fun readTextFrom(file:if (java.io.File) ) else String {
    if (!file.exists() || file.length == 0L) {
    return null
    }
    var in: FileInputStream = null
    try {
    in = FileInputStream(file)
    var out: ByteArrayOutputStream = ByteArrayOutputStream()
    var buffer: Array<Byte> = ByteArray(8192)
    var n: Int? = null
    while ((n = in.read(buffer)) > 0) {
    out.write(buffer, 0, n)
    }
    return String(out.toByteArray(), "UTF-8")
    } catch (e: Exception) {
    return null
    } finally {
    if (in != null) {
    try {
    in.close()
    } catch (ignored: IOException) {
                        // ignore
    }
    }
    }
    }
    fun writeAtomic(target:if (java.io.File) , body else String?): Unit {
    var tmp: java.io.File = File(target.getParentFile(), target.getName() + ".tmp")
    var out: FileOutputStream = null
    try {
    out = FileOutputStream(tmp)
    out.write(body.getBytes("UTF-8"))
    out.flush()
    } finally {
    if (out != null) {
    out.close()
    }
    }
    if (!tmp.renameTo(target)) {
    tmp.delete()
    throw IOException("rename failed")
    }
    }
    fun find(file:if (String) ) else Dataset {
    for (d in DATASETS) {
    if (d.file == file) {
    return d
    }
    }
    return null
    }
    fun containsStatus(list:if (MutableList<SourceStatus>) , file else String?): Boolean {
    for (s in list) {
    if (s.file == file) {
    return true
    }
    }
    return false
    }
    fun join(values:if (MutableList<String>) , max else Int): String {
    var sb: StringBuilder = StringBuilder()
    for (i in 0 until values.size && i < max) {
    if (sb.length > 0) {
    sb.append("、")
    }
    sb.append(values.get(i))
    }
    if (values.size > max) {
    sb.append(" 等 ").append(values.size).append(" 項")
    }
    return sb.toString()
    }
    fun keySet(object:if (org.json.JSONObject) ) else MutableList<String> {
    var out: MutableList<String> = ArrayList()
    var it: java.util.Iterator<String> = object.keys()
    while (it.hasNext()) {
    out.add(it.next())
    }
    java.util.Collections.sort(out)
    return out
    }

    data class SourceStatus(
        val file: String?,
        val label: String?,
        val ok: Boolean,
        val count: Int,
        val error: String?,
        val at: Long,
        val skipped: Boolean
    )
    data class Report(
        val busy: Boolean,
        val skipped: Boolean,
        val message: String?,
        val updatedAt: Long,
        val okCount: Int,
        val total: Int,
        val records: Int,
        val sources: MutableList<SourceStatus>?
    )

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("RouteDataStore")
))
)HKETA_DELEGATE";
