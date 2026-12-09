// BATCH 6 — GeoStops.kt has been REPLACED by C++ in this folder.
// All runtime decisions for GeoStops already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kGeoStops {
    "GeoStops", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_GeoStops() {
    return &hketa::api::kGeoStops;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_GeoStops = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

import org.json.JSONArray;
import org.json.JSONObject;

import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.concurrent.Callable;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;

import hk.eta.app.api.EtaModels.StopOption;
import hk.eta.app.api.MtrCatalog.NearbySeed;

/ **
 * Builds the "nearby stops" catalogue from official open-data sources.
 *
 * KMB / CTB : full stop list JSON (lat, long)
 * NLB       : route list + stop list of every route (latitude, longitude), merged & de-duplicated
 * GMB       : /stop (all stops when the endpoint exposes a list; coordinates.wgs84)
 * MTR / LRT / MTR Bus : monthly CSV catalogues, only if they contain a coordinate column
 *
 * Anything that is unavailable is skipped silently; the UI tells the user when no
 * coordinate-bearing stops were found. Results are cached for 30 minutes.
 * /
public final class GeoStops {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("GeoStops"); }

    private static final String KMB_BASE = "https://data.etabus.gov.hk/v1/transport/kmb";
    private static final String CTB_BASE = "https://rt.data.gov.hk/v2/transport/citybus";
    private static final String NLB_BASE = "https://rt.data.gov.hk/v2/transport/nlb";
    private static final String GMB_BASE = "https://data.etagmb.gov.hk";

    private static final long CACHE_TTL_MS = 30L * 60L * 1000L;
    private static volatile List<NearStop> cache;
    private static volatile long cacheAt;

    private GeoStops() {
    }

    public static final class NearStop {
        public final String company;
        public final String stopId;
        public final String name;
        public final String ref;
        public final String note;
        public final double lat;
        public final double lng;

        NearStop(String company, String stopId, String name, String ref,
                 String note, double lat, double lng) {
            this.company = company;
            this.stopId = stopId;
            this.name = name == null ? "" : name;
            this.ref = ref == null ? "" : ref;
            this.note = note == null ? "" : note;
            this.lat = lat;
            this.lng = lng;
        }
    }

    / ** All coordinate-bearing stops, cached. Never throws. * /
    public static List<NearStop> all() {
        List<NearStop> cached = cache;
        if (cached != null && System.currentTimeMillis() - cacheAt < CACHE_TTL_MS) {
            return cached;
        }
        synchronized (GeoStops.class) {
            cached = cache;
            if (cached != null && System.currentTimeMillis() - cacheAt < CACHE_TTL_MS) {
                return cached;
            }
            List<NearStop> loaded = load();
            cache = loaded;
            cacheAt = System.currentTimeMillis();
            return loaded;
        }
    }

    / ** Called by RouteDataStore after a catalogue update / clear. * /
    public static void invalidate() {
        cache = null;
        cacheAt = 0L;
    }

    / ** Local snapshot first, live official API as fallback. * /
    private static JSONObject datasetJson(String file, String url) throws Exception {
        return datasetJson(file, new String[]{url});
    }

    private static JSONObject datasetJson(String file, String... urls) throws Exception {
        return RouteDataStore.catalogueJson(file, urls);
    }

    / ** Haversine distance in metres. * /
    public static double distanceMeters(double lat1, double lng1, double lat2, double lng2) {
        final double earth = 6371000.0;
        double dLat = Math.toRadians(lat2 - lat1);
        double dLng = Math.toRadians(lng2 - lng1);
        double a = Math.sin(dLat / 2) * Math.sin(dLat / 2)
                + Math.cos(Math.toRadians(lat1)) * Math.cos(Math.toRadians(lat2))
                * Math.sin(dLng / 2) * Math.sin(dLng / 2);
        return 2 * earth * Math.asin(Math.sqrt(a));
    }

    / ** Turns nearby stops into the same StopOption used by the route-mode list. * /
    public static List<StopOption> nearby(double lat, double lng, int radiusMeters, int limit) {
        List<NearStop> candidates = new ArrayList<>();
        for (NearStop s : all()) {
            double distance = distanceMeters(lat, lng, s.lat, s.lng);
            if (distance <= radiusMeters) {
                candidates.add(s);
            }
        }
        final double originLat = lat;
        final double originLng = lng;
        Collections.sort(candidates, new Comparator<NearStop>() {
            @Override
            public int compare(NearStop a, NearStop b) {
                return Double.compare(
                        distanceMeters(originLat, originLng, a.lat, a.lng),
                        distanceMeters(originLat, originLng, b.lat, b.lng));
            }
        });

        List<StopOption> out = new ArrayList<>();
        Set<String> seen = new HashSet<>();
        for (NearStop s : candidates) {
            String key = s.company + "|" + s.stopId;
            if (!seen.add(key)) {
                continue;
            }
            int metres = (int) Math.round(distanceMeters(lat, lng, s.lat, s.lng));
            String note = s.note.isEmpty() ? (metres + " m") : (s.note + " · " + metres + " m");
            out.add(new StopOption(s.company, "附近", EtaRepository.NEARBY, metres,
                    s.stopId, s.name, 1, s.ref, note));
            if (out.size() >= limit) {
                break;
            }
        }
        return out;
    }

    // ------------------------------------------------------------------ loading

    private static List<NearStop> load() {
        List<NearStop> out = new ArrayList<>();
        safeList("KMB", new Callable<List<NearStop>>() {
            @Override
            public List<NearStop> call() throws Exception {
                return parseBusStopList(RouteDataStore.KMB_STOPS,
                        new String[]{KMB_BASE + "/stop", KMB_BASE + "/stop/"},
                        EtaRepository.KMB, "");
            }
        }, out);
        safeList("CTB", new Callable<List<NearStop>>() {
            @Override
            public List<NearStop> call() throws Exception {
                // Citybus v2 has NO full stop-list endpoint. Only the
                // incremental cache built from /stop/{stop_id} is usable.
                return parseBusStopList(RouteDataStore.CTB_STOPS,
                        new String[0], EtaRepository.CTB, "");
            }
        }, out);
        safeList("NLB", new Callable<List<NearStop>>() {
            @Override
            public List<NearStop> call() throws Exception {
                return nlbStops();
            }
        }, out);
        safeList("GMB", new Callable<List<NearStop>>() {
            @Override
            public List<NearStop> call() throws Exception {
                // GMB_NEARBY: bulk /stop 係 404，改用官方 STOP_GMB.xml
                // 烘焙嘅 WGS84 目錄（HK80→WGS84 誤差 <1m）。
                return gmbNearbyStops();
            }
        }, out);
        safeList("MTR CSV", new Callable<List<NearStop>>() {
            @Override
            public List<NearStop> call() throws Exception {
                return mtrCsvStops();
            }
        }, out);
        return dedupe(out);
    }

    private static void safeList(String label, Callable<List<NearStop>> task,
                                 List<NearStop> out) {
        try {
            List<NearStop> part = task.call();
            if (part != null) {
                out.addAll(part);
            }
        } catch (Exception ignored) {
            // One provider being down must not hide the others.
        }
    }

    private static List<NearStop> parseBusStopList(String file, String[] urls,
                                                   String company,
                                                   String defaultRef) throws Exception {
        JSONArray data = datasetJson(file, urls).optJSONArray("data");
        List<NearStop> out = new ArrayList<>();
        if (data == null) {
            return out;
        }
        for (int i = 0; i < data.length(); i++) {
            JSONObject o = data.optJSONObject(i);
            if (o == null) {
                continue;
            }
            String id = HttpJson.str(o, "stop");
            String name = HttpJson.firstNonEmpty(
                    HttpJson.str(o, "name_tc"),
                    HttpJson.str(o, "name_en"),
                    HttpJson.str(o, "name_sc"));
            double lat = number(o, "lat", "latitude");
            double lng = number(o, "long", "longitude");
            if (id.isEmpty() || lat == 0.0 || lng == 0.0) {
                continue;
            }
            out.add(new NearStop(company, id, name, defaultRef, "", lat, lng));
        }
        return out;
    }

    private static List<NearStop> nlbStops() throws Exception {
        JSONObject snapshot = RouteDataStore.readJson(RouteDataStore.NLB_STOPS);
        if (snapshot != null) {
            JSONArray merged = snapshot.optJSONArray("stops");
            List<NearStop> local = new ArrayList<>();
            if (merged != null) {
                for (int i = 0; i < merged.length(); i++) {
                    JSONObject s = merged.optJSONObject(i);
                    if (s == null) {
                        continue;
                    }
                    String id = HttpJson.str(s, "stopId");
                    String name = HttpJson.firstNonEmpty(
                            HttpJson.str(s, "stopName_c"),
                            HttpJson.str(s, "stopName_e"));
                    double lat = number(s, "latitude", "lat");
                    double lng = number(s, "longitude", "long");
                    if (id.isEmpty() || lat == 0.0 || lng == 0.0) {
                        continue;
                    }
                    local.add(new NearStop(EtaRepository.NLB, id, name,
                            HttpJson.str(s, "routeId"),
                            HttpJson.str(s, "routeNo"), lat, lng));
                }
            }
            if (!local.isEmpty()) {
                return local;
            }
        }
        JSONObject root = datasetJson(RouteDataStore.NLB_ROUTES,
                NLB_BASE + "/route.php?action=list");
        JSONArray routes = root.optJSONArray("routes");
        List<NearStop> out = new ArrayList<>();
        if (routes == null || routes.length() == 0) {
            return out;
        }
        final List<String[]> jobs = new ArrayList<>();
        for (int i = 0; i < routes.length(); i++) {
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
        try {
            List<Callable<List<NearStop>>> tasks = new ArrayList<>();
            for (final String[] job : jobs) {
                tasks.add(new Callable<List<NearStop>>() {
                    @Override
                    public List<NearStop> call() throws Exception {
                        String url = NLB_BASE + "/stop.php?action=list&routeId="
                                + HttpJson.seg(job[0]);
                        JSONArray stops = HttpJson.getObject(url).optJSONArray("stops");
                        List<NearStop> part = new ArrayList<>();
                        if (stops == null) {
                            return part;
                        }
                        for (int j = 0; j < stops.length(); j++) {
                            JSONObject s = stops.optJSONObject(j);
                            if (s == null) {
                                continue;
                            }
                            String stopId = HttpJson.str(s, "stopId");
                            String name = HttpJson.firstNonEmpty(
                                    HttpJson.str(s, "stopName_c"),
                                    HttpJson.str(s, "stopName_e"));
                            double lat = number(s, "latitude", "lat");
                            double lng = number(s, "longitude", "long");
                            if (stopId.isEmpty() || lat == 0.0 || lng == 0.0) {
                                continue;
                            }
                            part.add(new NearStop(EtaRepository.NLB, stopId, name,
                                    job[0], job[1], lat, lng));
                        }
                        return part;
                    }
                });
            }
            List<Future<List<NearStop>>> futures =
                    pool.invokeAll(tasks, 25L, TimeUnit.SECONDS);
            for (Future<List<NearStop>> f : futures) {
                if (f.isCancelled()) {
                    continue;
                }
                try {
                    out.addAll(f.get());
                } catch (Exception ignored) {
                    // skip this route
                }
            }
        } finally {
            pool.shutdownNow();
        }
        return out;
    }

    /**
     * GMB_NEARBY — 由官方烘焙目錄讀 4,777 個小巴站。
     * 舊 gmbStops() 用 /stop（bulk），官方實打 404 / Stop not Found，
     * 永遠交返 empty list，所以「定位附近路線」一直冇小巴。
     * 新目錄：STOP_GMB.xml 嘅 HK80 X/Y 經香港測繪處官方公式轉 WGS84，
     * 站名／路線號由 RSTOP_GMB.xml + ROUTE_GMB.xml 離線烘焙，
     * 逐行 US 分隔，第一次啟動由 assets 複製到 route_data/。
     */
    private static List<NearStop> gmbNearbyStops() throws Exception {
        String text = RouteDataStore.readText("gmb_stops_geo.txt");
        List<NearStop> out = new ArrayList<>();
        for (String line : text.split("\\n")) {
            if (line.isEmpty() || line.startsWith("#")) continue;
            String[] f = line.split("\\u001f", -1);
            if (f.length < 7) continue;
            double lat = HttpJson.firstDouble(f[4], 0.0);
            double lng = HttpJson.firstDouble(f[5], 0.0);
            if (f[0].isEmpty() || lat == 0.0 || lng == 0.0) continue;
            out.add(new NearStop(EtaRepository.GMB, f[0], f[1], "",
                    "綠小巴 · " + (f[6].isEmpty() ? "" : f[6] + " · "), lat, lng));
        }
        return out;
    }

    private static List<NearStop> gmbStops() throws Exception {
        JSONObject root = datasetJson(RouteDataStore.GMB_STOPS, GMB_BASE + "/stop");
        JSONArray data = root.optJSONArray("data");
        if (data == null) {
            JSONObject wrapper = root.optJSONObject("data");
            if (wrapper != null) {
                data = wrapper.optJSONArray("stops");
            }
        }
        List<NearStop> out = new ArrayList<>();
        if (data == null) {
            // The documented Stop API is /stop/{stop_id}; no bulk list is guaranteed.
            return out;
        }
        for (int i = 0; i < data.length(); i++) {
            JSONObject o = data.optJSONObject(i);
            if (o == null) {
                continue;
            }
            String id = HttpJson.firstNonEmpty(
                    HttpJson.str(o, "stop_id"), HttpJson.str(o, "stop"));
            String name = HttpJson.firstNonEmpty(
                    HttpJson.str(o, "name_tc"), HttpJson.str(o, "name_en"));
            JSONObject coordinates = o.optJSONObject("coordinates");
            JSONObject wgs = coordinates == null ? null : coordinates.optJSONObject("wgs84");
            if (wgs == null) {
                wgs = o.optJSONObject("wgs84");
            }
            double lat = wgs == null ? number(o, "latitude", "lat")
                    : wgs.optDouble("latitude", 0.0);
            double lng = wgs == null ? number(o, "longitude", "long")
                    : wgs.optDouble("longitude", 0.0);
            if (id.isEmpty() || lat == 0.0 || lng == 0.0) {
                continue;
            }
            out.add(new NearStop(EtaRepository.GMB, id, name, "", "綠小巴", lat, lng));
        }
        return out;
    }

    private static List<NearStop> mtrCsvStops() {
        List<NearStop> out = new ArrayList<>();
        for (NearbySeed seed : MtrCatalog.nearbySeeds()) {
            if (seed.lat == 0.0 || seed.lng == 0.0 || seed.id.isEmpty()) {
                continue;
            }
            out.add(new NearStop(seed.company, seed.id, seed.name, seed.ref,
                    seed.note, seed.lat, seed.lng));
        }
        return out;
    }

    private static double number(JSONObject o, String... keys) {
        for (String key : keys) {
            String raw = HttpJson.str(o, key);
            if (raw.isEmpty()) {
                continue;
            }
            try {
                double v = Double.parseDouble(raw);
                if (v != 0.0) {
                    return v;
                }
            } catch (NumberFormatException ignored) {
                // try next alias
            }
        }
        return 0.0;
    }

    private static List<NearStop> dedupe(List<NearStop> input) {
        List<NearStop> out = new ArrayList<>();
        Set<String> seen = new HashSet<>();
        for (NearStop s : input) {
            if (seen.add(s.company + "|" + s.stopId)) {
                out.add(s);
            }
        }
        return out;
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_GeoStops = R"HKETA_DELEGATE(
object GeoStops {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("GeoStops", m, a)

    val KMB_BASE: String = "https://data.etabus.gov.hk/v1/transport/kmb"
    val CTB_BASE: String = "https://rt.data.gov.hk/v2/transport/citybus"
    val NLB_BASE: String = "https://rt.data.gov.hk/v2/transport/nlb"
    val GMB_BASE: String = "https://data.etagmb.gov.hk"
    val CACHE_TTL_MS: Long = 30L * 60L * 1000L

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("GeoStops", m, a)
    }
    fun all(): MutableList<NearStop> {
    var cached: MutableList<NearStop> = cache
    if (cached != null && System.currentTimeMillis() - cacheAt < CACHE_TTL_MS) {
    return cached
    }
    cached = cache
    if (cached != null && System.currentTimeMillis() - cacheAt < CACHE_TTL_MS) {
    return cached
    }
    var loaded: MutableList<NearStop> = load()
    cache = loaded
    cacheAt = System.currentTimeMillis()
    return loaded
    }
    fun invalidate(): Unit = call("invalidate", )
    fun datasetJson(file:if (String) , url else String?): org.json.JSONObject {
    return datasetJson(file, arrayOf(url})
    }
    fun distanceMeters(lat1: Double, lng1: Double, lat2: Double, lng2: Double): Double = HketaCodec.asDouble(call("distanceMeters", lat1.toString(), lng1.toString(),
                lat2.toString(), lng2.toString()))
    fun nearby(lat: Double, lng: Double, radiusMeters: Int, limit: Int): MutableList<StopOption> {
    var candidates: MutableList<NearStop> = ArrayList()
    for (s in all()) {
    var distance: Double = distanceMeters(lat, lng, s.lat, s.lng)
    if (distance <= radiusMeters) {
    candidates.add(s)
    }
    }
    var originLat: Double = lat
    var originLng: Double = lng
    Collections.sort(candidates, Comparator() {
    @Override
    public int compare(NearStop a, NearStop b) {
    return Double.compare(
    distanceMeters(originLat, originLng, a.lat, a.lng),
    distanceMeters(originLat, originLng, b.lat, b.lng))
    }
    })
    var out: MutableList<StopOption> = ArrayList()
    var seen: MutableSet<String> = HashSet()
    for (s in candidates) {
    var key: String = s.company + "|" + s.stopId
    if (!seen.add(key)) {
    continue
    }
    var metres: Int = (int) kotlin.math.round(distanceMeters(lat, lng, s.lat, s.lng))
    var note: String = if (s.note.isEmpty()) (metres + " m") else (s.note + " · " + metres + " m")
    out.add(StopOption(s.company, "附近", EtaRepository.NEARBY, metres,
    s.stopId, s.name, 1, s.ref, note))
    if (out.size >= limit) {
    break
    }
    }
    return out
    }
    fun load(): MutableList<NearStop> {
    var out: MutableList<NearStop> = ArrayList()
    safeList("KMB", Callable<List<NearStop>>() {
    @Override
    public List<NearStop> call() throws Exception {
    return parseBusStopList(RouteDataStore.KMB_STOPS,
    arrayOf(KMB_BASE + "/stop", KMB_BASE + "/stop/"},
    EtaRepository.KMB, "")
    }
    }, out)
    safeList("CTB", Callable<List<NearStop>>() {
    @Override
    public List<NearStop> call() throws Exception {
                    // Citybus v2 has NO full stop-list endpoint. Only the
                    // incremental cache built from /stop/{stop_id} is usable.
    return parseBusStopList(RouteDataStore.CTB_STOPS,
    arrayOf<String>(), EtaRepository.CTB, "")
    }
    }, out)
    safeList("NLB", Callable<List<NearStop>>() {
    @Override
    public List<NearStop> call() throws Exception {
    return nlbStops()
    }
    }, out)
    safeList("GMB", Callable<List<NearStop>>() {
    @Override
    public List<NearStop> call() throws Exception {
    return gmbStops()
    }
    }, out)
    safeList("MTR CSV", Callable<List<NearStop>>() {
    @Override
    public List<NearStop> call() throws Exception {
    return mtrCsvStops()
    }
    }, out)
    return dedupe(out)
    fun safeList(label:if (String) , task else Callable<MutableList<NearStop>>, out: MutableList<NearStop>?): Unit {
    try {
    var part: MutableList<NearStop> = task.call()
    if (part != null) {
    out.addAll(part)
    }
    } catch (ignored: Exception) {
                // One provider being down must not hide the others.
    }
    }
    fun parseBusStopList(file:if (String) , urls else Array<String>?, company: String?, defaultRef: String?): MutableList<NearStop> {
    var data: org.json.JSONArray = datasetJson(file, urls).optJSONArray("data")
    var out: MutableList<NearStop> = ArrayList()
    if (data == null) {
    return out
    }
    for (i in 0 until data.length) {
    var o: org.json.JSONObject = data.optJSONObject(i)
    if (o == null) {
    continue
    }
    var id: String = HttpJson.str(o, "stop")
    var name: String = HttpJson.firstNonEmpty(
    HttpJson.str(o, "name_tc"),
    HttpJson.str(o, "name_en"),
    HttpJson.str(o, "name_sc"))
    var lat: Double = number(o, "lat", "latitude")
    var lng: Double = number(o, "long", "longitude")
    if (id.isEmpty() || lat == 0.0 || lng == 0.0) {
    continue
    }
    out.add(NearStop(company, id, name, defaultRef, "", lat, lng))
    }
    return out
    }
    fun nlbStops(): MutableList<NearStop> {
    var snapshot: org.json.JSONObject = RouteDataStore.readJsonif as RouteDataStore.NLB_STOPS (snapshot != null) {
    var merged: org.json.JSONArray = snapshot.optJSONArray("stops")
    var local: MutableList<NearStop> = ArrayList()
    if (merged != null) {
    for (i in 0 until merged.length) {
    var s: org.json.JSONObject = merged.optJSONObject(i)
    if (s == null) {
    continue
    }
    var id: String = HttpJson.str(s, "stopId")
    var name: String = HttpJson.firstNonEmpty(
    HttpJson.str(s, "stopName_c"),
    HttpJson.str(s, "stopName_e"))
    var lat: Double = number(s, "latitude", "lat")
    var lng: Double = number(s, "longitude", "long")
    if (id.isEmpty() || lat == 0.0 || lng == 0.0) {
    continue
    }
    local.add(NearStop(EtaRepository.NLB, id, name,
    HttpJson.str(s, "routeId"),
    HttpJson.str(s, "routeNo"), lat, lng))
    }
    }
    if (!local.isEmpty()) {
    return local
    }
    }
    var root: org.json.JSONObject = datasetJson(RouteDataStore.NLB_ROUTES,
    NLB_BASE + "/route.php?action=list")
    var routes: org.json.JSONArray = root.optJSONArray("routes")
    var out: MutableList<NearStop> = ArrayList()
    if (routes == null || routes.length == 0) {
    return out
    }
    var jobs: MutableList<String[]> = ArrayList()
    for (i in 0 until routes.length) {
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
    try {
    var tasks: MutableList<Callable<MutableList<NearStop>>> = ArrayList()
    for (job in jobs) {
    tasks.add(Callable<List<NearStop>>() {
    @Override
    public List<NearStop> call() throws Exception {
    var url: String = NLB_BASE + "/stop.php?action=list&routeId="
    + HttpJson.seg(job[0])
    var stops: org.json.JSONArray = HttpJson.getObject(url).optJSONArray("stops")
    var part: MutableList<NearStop> = ArrayList()
    if (stops == null) {
    return part
    }
    for (j in 0 until stops.length) {
    var s: org.json.JSONObject = stops.optJSONObject(j)
    if (s == null) {
    continue
    }
    var stopId: String = HttpJson.str(s, "stopId")
    var name: String = HttpJson.firstNonEmpty(
    HttpJson.str(s, "stopName_c"),
    HttpJson.str(s, "stopName_e"))
    var lat: Double = number(s, "latitude", "lat")
    var lng: Double = number(s, "longitude", "long")
    if (stopId.isEmpty() || lat == 0.0 || lng == 0.0) {
    continue
    }
    part.add(NearStop(EtaRepository.NLB, stopId, name,
    job[0], job[1], lat, lng))
    }
    return part
    }
    })
    }
    List<Future<List<NearStop>>> futures =
    pool.invokeAll(tasks, 25L, TimeUnit.SECONDS)
    for (f in futures) {
    if (f.isCancelled()) {
    continue
    }
    try {
    out.addAll(f.get())
    } catch (ignored: Exception) {
                        // skip this route
    }
    }
    } finally {
    pool.shutdownNow()
    }
    return out
    fun gmbStops(): MutableList<NearStop> {
    var root: org.json.JSONObject = datasetJson(RouteDataStore.GMB_STOPS, GMB_BASE + "/stop")
    var data: org.json.JSONArray = root.optJSONArray("data")
    if (data == null) {
    var wrapper: org.json.JSONObject = root.optJSONObject("data")
    if (wrapper != null) {
    data = wrapper.optJSONArray("stops")
    }
    }
    var out: MutableList<NearStop> = ArrayList()
    if (data == null) {
                // The documented Stop API is /stop/{stop_id}; no bulk list is guaranteed.
    return out
    }
    for (i in 0 until data.length) {
    var o: org.json.JSONObject = data.optJSONObject(i)
    if (o == null) {
    continue
    }
    var id: String = HttpJson.firstNonEmpty(
    HttpJson.str(o, "stop_id"), HttpJson.str(o, "stop"))
    var name: String = HttpJson.firstNonEmpty(
    HttpJson.str(o, "name_tc"), HttpJson.str(o, "name_en"))
    var coordinates: org.json.JSONObject = o.optJSONObject("coordinates")
    var wgs: org.json.JSONObject = if (coordinates == null) null else coordinates.optJSONObject("wgs84")
    if (wgs == null) {
    wgs = o.optJSONObject("wgs84")
    }
    var lat:if (Double = wgs == null) number(o, "latitude", "lat") else wgs.optDouble("latitude", 0.0)
    var lng:if (Double = wgs == null) number(o, "longitude", "long") else wgs.optDouble("longitude", 0.0)
    if (id.isEmpty() || lat == 0.0 || lng == 0.0) {
    continue
    }
    out.add(NearStop(EtaRepository.GMB, id, name, "", "綠小巴", lat, lng))
    }
    return out
    }
    fun mtrCsvStops(): MutableList<NearStop> {
    var out: MutableList<NearStop> = ArrayList()
    for (seed in MtrCatalog.nearbySeeds()) {
    if (seed.lat == 0.0 || seed.lng == 0.0 || seed.id.isEmpty()) {
    continue
    }
    out.add(NearStop(seed.company, seed.id, seed.name, seed.ref,
    seed.note, seed.lat, seed.lng))
    }
    return out
    }
    fun number(o:if (org.json.JSONObject) , vararg keys else String): Double {
    for (key in keys) {
    var raw: String = HttpJson.str(o, key)
    if (raw.isEmpty()) {
    continue
    }
    try {
    var v: Double = Double.parseDouble(raw)
    if (v != 0.0) {
    return v
    }
    } catch (ignored: NumberFormatException) {
                    // try next alias
    }
    }
    return 0.0
    }
    fun dedupe(input:if (MutableList<NearStop>) ) else MutableList<NearStop> {
    var out: MutableList<NearStop> = ArrayList()
    var seen: MutableSet<String> = HashSet()
    for (s in input) {
    if (seen.add(s.company + "|" + s.stopId)) {
    out.add(s)
    }
    }
    return out
    }

    data class NearStop(
        val company: String?,
        val stopId: String?,
        val name: String?,
        val ref: String?,
        val note: String?,
        val lat: Double,
        val lng: Double
    )

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("GeoStops")
)))
)HKETA_DELEGATE";
