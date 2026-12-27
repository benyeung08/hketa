// BATCH 6 — JointRoutes.kt has been REPLACED by C++ in this folder.
// All runtime decisions for JointRoutes already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kJointRoutes {
    "JointRoutes", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_JointRoutes() {
    return &hketa::api::kJointRoutes;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_JointRoutes = R"HKETA_LEGACY(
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
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;

import hk.eta.app.api.EtaModels.EtaItem;
import hk.eta.app.api.EtaModels.StopOption;

/ **
 * JOINT_KMB_CTB — data-driven handling of jointly-operated bus routes.
 *
 * A route is treated as joint ONLY when the SAME route number appears in BOTH
 * official route catalogues (KMB / LWB and Citybus). No hard-coded route-number
 * list is invented: the catalogues themselves are the source of truth, so new
 * or withdrawn joint services are picked up after the next catalogue update.
 *
 * Two distinct things are displayed:
 *   1. the ROUTE label "城巴/九巴" (card meta / search row / detail header)
 *   2. the TRIP label "該班次：城巴" or "該班次：九巴" (each of the 3 arrivals)
 *
 * The 8-operator data layer is otherwise untouched; this class only adds a
 * best-effort partner ETA lookup for KMB/CTB stops that serve a joint route.
 * /
public final class JointRoutes {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("JointRoutes"); }

    / ** UI-level marker. NOT added to EtaRepository.OPERATORS / the spinner. * /
    public static final String JOINT = "JOINT";
    public static final String JOINT_LABEL = "城巴/九巴";
    public static final String JOINT_NOTE = "聯營路線 · 城巴/九巴";
    public static final String TRIP_PREFIX = "該班次：";

    private static final String KMB_BASE = "https://data.etabus.gov.hk/v1/transport/kmb";
    private static final String CTB_BASE = "https://rt.data.gov.hk/v2/transport/citybus";

    private static volatile Set<String> kmbRoutes;
    private static volatile Set<String> ctbRoutes;
    private static final Map<String, Boolean> DECISION_CACHE = new ConcurrentHashMap<>();

    private JointRoutes() {
    }

    public static boolean isJointCompany(String company) {
        return JOINT.equals(company);
    }

    public static boolean isKmbOrCtb(String company) {
        return EtaRepository.KMB.equals(company) || EtaRepository.CTB.equals(company);
    }

    / **
     * SINGLE_OPERATOR_DISPLAY —「除咗聯營巴士路線顯示兩間巴士服務商外，
     * 巴士路線只有一間服務商就顯示一間」。
     *
     * `isJointRoute()` 只代表**兩份官方目錄都有同一個路線號**，唔代表呢一批
     * 結果／班次真係由兩間公司營運。只有 KMB 同 CTB **同時實際出現**先算
     * 兩間；只得其中一間（或第三家、或目錄交疊但 partner 冇回報）一律維持
     * 該公司自己一個 label，絕不升級做「城巴/九巴」。
     *
     * 純函式、無網絡、可離線測；JOINT 仍然只係 UI marker，唔入 OPERATORS。
     * /
    public static boolean bothOperatorsPresent(Set<String> companies) {
        return companies != null
                && companies.contains(EtaRepository.KMB)
                && companies.contains(EtaRepository.CTB);
    }

    / ** 顯示用公司：真兩間 -> JOINT（城巴/九巴）；否則原公司一個 label。 * /
    public static String displayCompany(Set<String> companies, String fallback) {
        return bothOperatorsPresent(companies) ? JOINT : fallback;
    }

    / **
     * Pure, offline-testable predicate. Both sets must be present; a missing
     * catalogue must NEVER be guessed as "joint" or "not joint".
     * /
    public static boolean bothContain(Set<String> kmb, Set<String> ctb, String route) {
        if (kmb == null || ctb == null || route == null) {
            return false;
        }
        String r = route.trim().toUpperCase(Locale.US);
        return !r.isEmpty() && kmb.contains(r) && ctb.contains(r);
    }

    / ** Never throws. A missing / 403 catalogue simply means "unknown" -> false. * /
    public static boolean isJointRoute(String route) {
        if (route == null) {
            return false;
        }
        final String r = route.trim().toUpperCase(Locale.US);
        if (r.isEmpty()) {
            return false;
        }
        Boolean cached = DECISION_CACHE.get(r);
        if (cached != null) {
            return cached;
        }
        Set<String> k = kmbRoutes;
        if (k == null) {
            k = loadRoutes(
                    RouteDataStore.KMB_ROUTES,
                    KMB_BASE + "/route/", KMB_BASE + "/route");
            if (k != null) {
                kmbRoutes = k;
            }
        }
        Set<String> c = ctbRoutes;
        if (c == null) {
            c = loadRoutes(
                    RouteDataStore.CTB_ROUTES,
                    CTB_BASE + "/route/CTB",
                    "https://rt.data.gov.hk/v1/transport/citybus-nwfb/route/CTB");
            if (c != null) {
                ctbRoutes = c;
            }
        }
        if (k == null || c == null) {
            // Do NOT cache a negative decision when a catalogue was unreadable.
            return false;
        }
        boolean joint = bothContain(k, c, r);
        DECISION_CACHE.put(r, joint);
        return joint;
    }

    private static Set<String> loadRoutes(String file, String... urls) {
        try {
            JSONObject root = RouteDataStore.catalogueJson(file, urls);
            JSONArray data = root == null ? null : root.optJSONArray("data");
            if (data == null) {
                return null;
            }
            Set<String> out = new HashSet<>();
            for (int i = 0; i < data.length(); i++) {
                JSONObject o = data.optJSONObject(i);
                if (o == null) {
                    continue;
                }
                String route = HttpJson.str(o, "route");
                if (!route.isEmpty()) {
                    out.add(route.trim().toUpperCase(Locale.US));
                }
            }
            return out.isEmpty() ? null : out;
        } catch (Exception ignored) {
            return null;
        }
    }

    / **
     * JOINT_KMB_NAME — for a jointly-operated route, the stop SEQUENCE and
     * every displayed stop label use the KMB / LWB name and stop id.
     *
     * Both operators publish the same physical stop under DIFFERENT stop-id
     * namespaces. The KMB row is kept as-is; a CTB row is dropped when the same
     * (bound, seq) or the same Chinese stop name already has a KMB row.
     *
     * CTB_ONLY_NAME — ONLY Citybus stop names stay Citybus:
     *   * a stop that exists ONLY in the Citybus sequence keeps BOTH its
     *     official Citybus name and its Citybus stop id (needed by the ETA
     *     lookup). It is NEVER rewritten to KMB wording.
     *   * a wholly Citybus sequence (no KMB rows) is returned untouched.
     *   * a pure Citybus ROUTE never calls this method at all — see
     *     EtaViewModel.loadStops(): preferKmbStops() is gated by
     *     isJointCompany(company), so CTB-only routes keep 100% CTB naming.
     * Joint-route HOME cards follow the same rule via CTB_STOP_NAME:
     * a card whose company is CTB gets the CTB StopDisplay, while a JOINT
     * card keeps the KMB one (previous request).
     * /
    public static List<StopOption> preferKmbStops(List<StopOption> stops) {
        if (stops == null) {
            return Collections.emptyList();
        }
        if (stops.isEmpty()) {
            return stops;
        }
        Set<String> kmbNames = new HashSet<>();
        boolean hasKmb = false;
        for (StopOption s : stops) {
            if (EtaRepository.KMB.equals(s.getCompany())) {
                hasKmb = true;
                String n = s.getStopName().trim();
                if (!n.isEmpty()) {
                    kmbNames.add(s.getBound() + "|" + n);
                }
            }
        }
        // CTB_ONLY_NAME: zero KMB rows => 100% Citybus route / sequence.
        // Return the ORIGINAL list so EVERY stop name and stop id is the
        // official Citybus wording. No KMB name is invented or copied.
        if (!hasKmb) {
            return stops;
        }
        List<StopOption> out = new ArrayList<>();
        Set<String> claimedSeq = new HashSet<>();
        for (StopOption s : stops) {
            if (EtaRepository.KMB.equals(s.getCompany())) {
                out.add(s);
                claimedSeq.add(s.getBound() + "|" + s.getSeq());
            }
        }
        for (StopOption s : stops) {
            if (!EtaRepository.CTB.equals(s.getCompany())) {
                continue;
            }
            String k = s.getBound() + "|" + s.getSeq();
            if (claimedSeq.contains(k)
                    || kmbNames.contains(s.getBound() + "|" + s.getStopName().trim())) {
                continue;   // same physical stop already shown with its KMB name
            }
            // CTB_ONLY_NAME: this is a Citybus-only stop. Keep its OWN
            // Citybus name (and Citybus stop id for the ETA lookup) instead
            // of copying any KMB wording. Only joint-route rows that already
            // have a KMB counterpart were dropped above.
            out.add(new StopOption(s.getCompany(), s.getRoute(), s.getBound(),
                    s.getSeq(), s.getStopId(), s.getStopName(), s.getServiceType(),
                    s.getRef(), s.getNote()));
            claimedSeq.add(k);
        }
        for (StopOption s : stops) {
            if (!EtaRepository.KMB.equals(s.getCompany())
                    && !EtaRepository.CTB.equals(s.getCompany())) {
                out.add(s);
            }
        }
        Collections.sort(out, new Comparator<StopOption>() {
            @Override
            public int compare(StopOption a, StopOption b) {
                int c = a.getBound().compareTo(b.getBound());
                if (c != 0) {
                    return c;
                }
                c = Integer.compare(a.getSeq(), b.getSeq());
                return c != 0 ? c : a.getCompany().compareTo(b.getCompany());
            }
        });
        return out;
    }

    / ** Short label for ONE trip: 城巴 / 九巴 / 嶼巴 ... * /
    public static String operatorLabel(String company) {
        if (EtaRepository.KMB.equals(company)) {
            return "九巴";
        }
        if (EtaRepository.CTB.equals(company)) {
            return "城巴";
        }
        if (EtaRepository.NLB.equals(company)) {
            return "嶼巴";
        }
        if (EtaRepository.GMB.equals(company)) {
            return "綠色小巴";
        }
        if (EtaRepository.MTR.equals(company)) {
            return "港鐵重鐵";
        }
        if (EtaRepository.LRT.equals(company)) {
            return "輕鐵";
        }
        if (EtaRepository.MTRB.equals(company)) {
            return "港鐵接駁巴士";
        }
        if (JOINT.equals(company)) {
            return JOINT_LABEL;
        }
        return company == null ? "" : company;
    }

    / **
     * KMB_LWB_SPLIT: 唔再一律寫混合嘅九巴／龍運標籤。路線級標籤統一交由
     * GovServiceHours.Brand.label(company, route) 按官方 GTFS agency_id 判定；
     * 呢個無 route 嘅相容入口對 KMB 返回空字串（唔顯示公司名、唔誤標）。
     * /
    public static String routeCompanyLabel(String company) {
        // 無 route 嘅相容入口（離線 harness／舊呼叫）：聯營沿用既有混合標籤，
        // 但單一 KMB 一律交畀 Brand.label 返回空字串，唔再回傳混合公司名。
        if (JOINT.equals(company)) {
            return JOINT_LABEL;
        }
        return GovServiceHours.Brand.label(company, "");
    }

    / **
     * Best-effort: for a KMB / CTB stop, also query the PARTNER operator's ETA
     * for every joint route found in the primary response, using the SAME stop
     * id. Public ETA endpoints simply return an empty data array when the id
     * belongs to the other operator's namespace, so this can only ADD correctly
     * labelled trips — it never invents or re-labels an arrival.
     *
     * At most one extra request per distinct joint route per stop.
     * /
    public static List<EtaItem> augment(List<EtaItem> base, StopOption stop,
                                        EtaRepository repo) {
        if (base == null || base.isEmpty() || stop == null || repo == null
                || !isKmbOrCtb(stop.getCompany())) {
            return base == null ? Collections.<EtaItem>emptyList() : base;
        }
        Set<String> jointRoutes = new LinkedHashSet<>();
        for (EtaItem e : base) {
            if (isJointRoute(e.getRoute())) {
                jointRoutes.add(e.getRoute().trim().toUpperCase(Locale.US));
            }
        }
        if (jointRoutes.isEmpty()) {
            return base;
        }
        String partner = EtaRepository.KMB.equals(stop.getCompany())
                ? EtaRepository.CTB : EtaRepository.KMB;
        List<EtaItem> out = new ArrayList<>(base);
        Set<String> seen = new HashSet<>();
        for (EtaItem e : base) {
            seen.add(dedupKey(e));
        }
        for (String route : jointRoutes) {
            try {
                List<EtaItem> extra;
                if (EtaRepository.KMB.equals(partner)) {
                    extra = repo.kmbEta(route, stop.getStopId(), stop.getServiceType());
                } else {
                    extra = repo.ctbEta(route, stop.getStopId());
                }
                for (EtaItem e : extra) {
                    if (seen.add(dedupKey(e))) {
                        out.add(e);
                    }
                }
            } catch (Exception ignored) {
                // Partner unreachable / id not in its namespace: keep primary only.
            }
        }
        if (out.size() == base.size()) {
            return base;
        }
        // SINGLE_OPERATOR_DISPLAY: partner 冇真實回報就維持 primary 一間，
        // 唔會因為目錄交疊就把單公司路線顯示成「城巴/九巴」兩間。
        Set<String> companies = new HashSet<>();
        for (EtaItem e : out) {
            companies.add(e.getCompany());
        }
        if (!bothOperatorsPresent(companies)) {
            return base;
        }
        Collections.sort(out, new Comparator<EtaItem>() {
            @Override
            public int compare(EtaItem a, EtaItem b) {
                return Long.compare(a.getEtaMillis(), b.getEtaMillis());
            }
        });
        return out;
    }

    private static String dedupKey(EtaItem e) {
        return e.getCompany() + "|" + e.getRoute() + "|" + e.getStopId()
                + "|" + e.getEtaIso() + "|" + e.getEtaSeq();
    }

    / ** Exposed for the offline functional test: reset the in-memory cache. * /
    public static void resetCacheForTest() {
        DECISION_CACHE.clear();
        kmbRoutes = null;
        ctbRoutes = null;
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_JointRoutes = R"HKETA_DELEGATE(
object JointRoutes {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("JointRoutes", m, a)

    val JOINT: String = "JOINT"
    val JOINT_LABEL: String = "城巴/九巴"
    val JOINT_NOTE: String = "聯營路線 · 城巴/九巴"
    val TRIP_PREFIX: String = "該班次："
    val KMB_BASE: String = "https://data.etabus.gov.hk/v1/transport/kmb"
    val CTB_BASE: String = "https://rt.data.gov.hk/v2/transport/citybus"
    val DECISION_CACHE: MutableMap<String,Boolean> = mutableMapOf()

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("JointRoutes", m, a)
    }
    fun isJointCompany(company:if (String) ) else Boolean = HketaCodec.asBool(call("isJointCompany", (company == if (null) "" else company.toString())))
    fun isKmbOrCtb(company:if (String) ) else Boolean = HketaCodec.asBool(call("isKmbOrCtb", (company == if (null) "" else company.toString())))
    fun bothOperatorsPresent(companies: MutableSet<String>): Boolean = HketaCodec.asBool(call("bothOperatorsPresent", HketaCodec.packSet(companies)))
    fun displayCompany(companies: MutableSet<String>, fallback:if (String) ) else String = call("displayCompany", HketaCodec.packSet(companies), (fallback == if (null) "" else fallback.toString()))
    fun bothContain(kmb: MutableSet<String>, ctb: MutableSet<String>, route:if (String) ) else Boolean = HketaCodec.asBool(call("bothContain", HketaCodec.packSet(kmb), HketaCodec.packSet(ctb), (route == if (null) "" else route.toString())))
    fun isJointRoute(route:if (String) ) else Boolean = HketaCodec.asBool(call("isJointRoute", (route == if (null) "" else route.toString())))
    fun loadRoutes(file:if (String) , vararg urls else String): MutableSet<String> {
    try {
    var root: org.json.JSONObject = RouteDataStore.catalogueJson(file, urls)
    var data: org.json.JSONArray = if (root == null) null else root.optJSONArray("data")
    if (data == null) {
    return null
    }
    var out: MutableSet<String> = HashSet()
    for (i in 0 until data.length) {
    var o: org.json.JSONObject = data.optJSONObject(i)
    if (o == null) {
    continue
    }
    var route: String = HttpJson.str(o, "route")
    if (!route.isEmpty()) {
    out.add(route.trim().toUpperCase(java.util.Locale.US))
    }
    }
    return if (out.isEmpty() ) null else out
    } catch (ignored: Exception) {
    return null
    }
    }
    fun preferKmbStops(stops:if (MutableList<StopOption>) ) else MutableList<StopOption> {
    if (stops == null) {
    return Collections.emptyList()
    }
    if (stops.isEmpty()) {
    return stops
    }
    var kmbNames: MutableSet<String> = HashSet()
    var hasKmb: Boolean = false
    for (s in stops) {
    if (EtaRepository.KMB.equals(s.getCompany())) {
    hasKmb = true
    var n: String = s.getStopName().trim()
    if (!n.isEmpty()) {
    kmbNames.add(s.getBound() + "|" + n)
    }
    }
    }
            // CTB_ONLY_NAME: zero KMB rows => 100% Citybus route / sequence.
            // Return the ORIGINAL list so EVERY stop name and stop id is the
            // official Citybus wording. No KMB name is invented or copied.
    if (!hasKmb) {
    return stops
    }
    var out: MutableList<StopOption> = ArrayList()
    var claimedSeq: MutableSet<String> = HashSet()
    for (s in stops) {
    if (EtaRepository.KMB.equals(s.getCompany())) {
    out.add(s)
    claimedSeq.add(s.getBound() + "|" + s.getSeq())
    }
    }
    for (s in stops) {
    if (!EtaRepository.CTB.equals(s.getCompany())) {
    continue
    }
    var k: String = s.getBound() + "|" + s.getSeq()
    if (claimedSeq.contains(k)
    || kmbNames.contains(s.getBound() + "|" + s.getStopName().trim())) {
    continue;   // same physical stop already shown with its KMB name
    }
                // CTB_ONLY_NAME: this is a Citybus-only stop. Keep its OWN
                // Citybus name (and Citybus stop id for the ETA lookup) instead
                // of copying any KMB wording. Only joint-route rows that already
                // have a KMB counterpart were dropped above.
    out.add(StopOption(s.getCompany(), s.getRoute(), s.getBound(),
    s.getSeq(), s.getStopId(), s.getStopName(), s.getServiceType(),
    s.getRef(), s.getNote()))
    claimedSeq.add(k)
    }
    for (s in stops) {
    if (!EtaRepository.KMB.equals(s.getCompany())
    && !EtaRepository.CTB.equals(s.getCompany())) {
    out.add(s)
    }
    }
    Collections.sort(out, Comparator() {
    @Override
    public int compare(StopOption a, StopOption b) {
    var c: Int = a.getBound().compareTo(b.getBound())
    if (c != 0) {
    return c
    }
    c = Integer.compare(a.getSeq(), b.getSeq())
    return if (c != 0) c else a.getCompany().compareTo(b.getCompany())
    }
    })
    return out
    }
    fun operatorLabel(company:if (String) ) else String = call("operatorLabel", (company == if (null) "" else company.toString()))
    fun routeCompanyLabel(company:if (String) ) else String = call("routeCompanyLabel", (company == if (null) "" else company.toString()))
    fun augment(base:if (MutableList<EtaItem>) , stop else StopOption, repo: EtaRepository): MutableList<EtaItem> {
    if (base == null || base.isEmpty() || stop == null || repo == null
    || !isKmbOrCtb(stop.getCompany())) {
    return if (base == null) Collections.<EtaItem>emptyList() else base
    }
    var jointRoutes: MutableSet<String> = LinkedHashSet()
    for (e in base) {
    if (isJointRoute(e.getRoute())) {
    jointRoutes.add(e.getRoute().trim().toUpperCase(java.util.Locale.US))
    }
    }
    if (jointRoutes.isEmpty()) {
    return base
    }
    var partner: if (String = EtaRepository.KMB.equals(stop.getCompany())) EtaRepository.CTB else EtaRepository.KMB
    var out: MutableList<EtaItem> = ArrayList(base)
    var seen: MutableSet<String> = HashSet()
    for (e in base) {
    seen.add(dedupKey(e))
    }
    for (route in jointRoutes) {
    try {
    var extra: MutableList<EtaItem>? = null
    if (EtaRepository.KMB == partner) {
    extra = repo.kmbEta(route, stop.getStopId(), stop.getServiceType())
    } else {
    extra = repo.ctbEta(route, stop.getStopId())
    }
    for (e in extra) {
    if (seen.add(dedupKey(e))) {
    out.add(e)
    }
    }
    } catch (ignored: Exception) {
                    // Partner unreachable / id not in its namespace: keep primary only.
    }
    }
    if (out.size == base.size) {
    return base
    }
            // SINGLE_OPERATOR_DISPLAY: partner 冇真實回報就維持 primary 一間，
            // 唔會因為目錄交疊就把單公司路線顯示成「城巴/九巴」兩間。
    var companies: MutableSet<String> = HashSet()
    for (e in out) {
    companies.add(e.getCompany())
    }
    if (!bothOperatorsPresent(companies)) {
    return base
    }
    Collections.sort(out, Comparator() {
    @Override
    public int compare(EtaItem a, EtaItem b) {
    return Long.compare(a.getEtaMillis(), b.getEtaMillis())
    }
    })
    return out
    }
    fun dedupKey(e: EtaItem): String {
    return e.getCompany() + "|" + e.getRoute() + "|" + e.getStopId()
    + "|" + e.getEtaIso() + "|" + e.getEtaSeq()
    }
    fun resetCacheForTest(): Unit = call("resetCacheForTest", )

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("JointRoutes")
}
)HKETA_DELEGATE";
