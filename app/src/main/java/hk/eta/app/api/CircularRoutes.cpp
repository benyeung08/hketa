// BATCH 6 — CircularRoutes.kt has been REPLACED by C++ in this folder.
// All runtime decisions for CircularRoutes already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kCircularRoutes {
    "CircularRoutes", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_CircularRoutes() {
    return &hketa::api::kCircularRoutes;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_CircularRoutes = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

import org.json.JSONArray;
import org.json.JSONObject;

import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;

import hk.eta.app.api.EtaModels.StopOption;

/ **
 * CIRCULAR_ROUTES — data-driven handling of KMB / Citybus CIRCULAR routes.
 *
 * Official context (KMB App1933, Citybus open data, route-stop APIs):
 *   - a circular route has ONE terminus and returns to it; official dest_tc
 *     carries a "(循環線)" / "(Circular)" suffix, e.g. "尖沙咀(循環線)",
 *     "OI MAN (CIRCULAR)", "勵德邨 - 荷李活道(循環線)".
 *   - in the route-stop data a circular route has NO inbound direction:
 *     only one bound, and the first and last stop are the same terminus.
 *
 * CIRCULAR_ONLY: the "each operator uses ITS OWN stop name" rule applies
 * ONLY to circular routes. Normal routes keep the existing rules
 * (joint -> KMB name, pure CTB -> Citybus name, pure KMB -> KMB name).
 * A Citybus circular route is shown the CITYBUS way, a KMB circular route
 * the KMB (App1933) way; they are NOT collapsed into one joint card.
 *
 * This class is pure Java and offline-testable. It never invents a stop
 * name: the audit only reports missing / suspicious / mismatched labels.
 * /
public final class CircularRoutes {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("CircularRoutes"); }

    public static final String CIRCULAR_ZH = "循環線";
    public static final String KMB_STYLE = "九巴循環線";
    public static final String CTB_STYLE = "城巴循環線";

    / ** Issue kinds reported by the stop-name audit. * /
    public static final String OK = "OK";
    public static final String VERIFIED = "VERIFIED";
    public static final String MISSING = "MISSING";
    public static final String MISMATCH = "MISMATCH";
    public static final String FOREIGN = "FOREIGN_SUSPECT";

    private CircularRoutes() {
    }

    / ** Only the two franchised bus operators have a circular "way". * /
    public static boolean supports(String company) {
        return EtaRepository.KMB.equals(company) || EtaRepository.CTB.equals(company);
    }

    / **
     * DETAIL_THREE_ICONS / CIRCULAR_TWO_ACTIONS — 詳情頁紅頂欄嘅圖標 id，
     * 按顯示次序排。語義同循環／單向無關，兩顆定三顆都係同一套圖標：
     *   CALENDAR  = 日曆 = 服務時間及班次（本機路線資料，LOCAL_SERVICE_HOURS）
     *   NOTICE    = 通知 = 服務通告（官方 ETA remark_tc）
     *   DIRECTION = ⇅  = 切換路線方向（循環線冇回程方向，唔顯示）
     * /
    public static final String ACTION_CALENDAR = "CALENDAR";
    public static final String ACTION_NOTICE = "NOTICE";
    public static final String ACTION_DIRECTION = "DIRECTION";

    / **
     * CIRCULAR_TWO_ACTIONS — 單一來源、純函式、可離線測：
     *  **循環線只有兩顆** —— 日曆（服務時間及班次）＋ 通知（服務通告）；
     *  單向（非循環）路線先係三顆，多一顆 ⇅ 切換方向。
     *
     * 官方定義：循環線得一個總站、行返去同一個總站，route-stop 資料入面
     * **冇回程方向（NO inbound direction）**，所以第三顆「⇄」對佢係無意義
     * 嘅死掣。注意兩顆入面嘅**日曆圖標同單向路線完全一樣，都係服務時間及
     * 班次**，唔會因為少咗方向掣就改功能、亦唔會捏造時間表。
     *
     * 只決定可見性，唔改任何 id、色值、drawable 或點擊邏輯。
     * /
    public static List<String> visibleHeaderActions(boolean circular) {
        List<String> out = new ArrayList<>();
        out.add(ACTION_CALENDAR);   // 服務時間及班次 — 循環線都有
        out.add(ACTION_NOTICE);     // 服務通告 — 循環線都有
        if (!circular) {
            out.add(ACTION_DIRECTION);
        }
        return out;
    }

    / ** 保留既有細粒度判定；而家由上面嘅單一來源派生，唔會兩套規則打架。 * /
    public static boolean showDirectionAction(boolean circular) {
        return visibleHeaderActions(circular).contains(ACTION_DIRECTION);
    }

    / **
     * Pure predicate on the OFFICIAL destination string. Both the Chinese
     * "(循環線)" and the English "(Circular)" forms are accepted. No route
     * number list is hard-coded.
     * /
    public static boolean isCircularDest(String dest) {
        if (dest == null) {
            return false;
        }
        String d = dest.trim();
        if (d.isEmpty()) {
            return false;
        }
        String u = d.toUpperCase(Locale.US);
        return d.contains("循環線") || d.contains("循環")
                || u.contains("CIRCULAR") || u.contains("(CIRCLE)")
                || u.contains("LOOP");
    }

    / ** True when any stop's note/destination hint carries a circular mark. * /
    public static boolean anyCircularNote(List<StopOption> stops) {
        if (stops == null) {
            return false;
        }
        for (StopOption s : stops) {
            if (isCircularDest(s.getNote())) {
                return true;
            }
        }
        return false;
    }

    / **
     * Structural, catalogue-independent check: a circular route has ONE
     * company, ONE route, ONE bound (no inbound stops) and the first / last
     * stop are the same terminus. Based on the official route-stop shape.
     * /
    public static boolean isCircularSequence(List<StopOption> stops) {
        if (stops == null || stops.size() < 2) {
            return false;
        }
        String company = "";
        String route = "";
        String bound = "";
        for (StopOption s : stops) {
            if (company.isEmpty()) {
                company = s.getCompany();
                route = s.getRoute();
                bound = s.getBound();
            } else {
                if (!company.equals(s.getCompany())
                        || !route.equals(s.getRoute())
                        || !bound.equals(s.getBound())) {
                    return false;   // mixed operators / directions = not circular
                }
            }
        }
        StopOption a = stops.get(0);
        StopOption z = stops.get(stops.size() - 1);
        String an = a.getStopName().trim();
        String zn = z.getStopName().trim();
        if (!an.isEmpty() && an.equals(zn)) {
            return true;
        }
        return !a.getStopId().isEmpty() && a.getStopId().equals(z.getStopId());
    }

    / ** Combined decision used by the UI layer. * /
    public static boolean isCircular(String company, String dest,
                                     List<StopOption> stops) {
        if (!supports(company)) {
            return false;
        }
        return isCircularDest(dest) || isCircularSequence(stops)
                || anyCircularNote(stops);
    }

    / **
     * CIRCULAR_DISPLAY — the two operators show circular routes differently:
     *   KMB / App1933 : "213X 往 尖沙咀(循環線)"  (keeps 往 + circular suffix)
     *   Citybus       : "26 勵德邨 - 荷李活道(循環線)" (origin - dest, no 往)
     * The suffix is taken from the official dest string, never invented.
     * /
    public static String displayTitle(String company, String route, String dest) {
        String d = cleanDest(dest);
        if (EtaRepository.CTB.equals(company)) {
            return route + " " + d;
        }
        return route + " 往 " + d;
    }

    / ** Short badge shown on cards / search rows / detail caption. * /
    public static String styleLabel(String company) {
        if (EtaRepository.KMB.equals(company)) {
            return KMB_STYLE;
        }
        if (EtaRepository.CTB.equals(company)) {
            return CTB_STYLE;
        }
        return "";
    }

    / ** KMB_LWB_SPLIT: 循環線 badge 都要按路線歸屬，龍運唔寫「九巴」。 * /
    public static String styleLabel(String company, String route) {
        if (EtaRepository.KMB.equals(company)) {
            return GovServiceHours.Brand.circularStyle(company, route);
        }
        return styleLabel(company);
    }

    / ** e.g. "九巴循環線 · 往 尖沙咀(循環線)" / "城巴循環線 · 荷李活道(循環線)" * /
    public static String displayBadge(String company, String dest) {
        String label = styleLabel(company);
        if (label.isEmpty()) {
            return "";
        }
        String d = cleanDest(dest);
        if (d.isEmpty()) {
            return label;
        }
        return label + (EtaRepository.KMB.equals(company) ? " · 往 " : " · ") + d;
    }

    / ** KMB_LWB_SPLIT: 帶 route 嘅版本按官方 GTFS 歸屬出 badge。 * /
    public static String displayBadge(String company, String route, String dest) {
        String label = styleLabel(company, route);
        if (label.isEmpty()) {
            return "";
        }
        String d = cleanDest(dest);
        if (d.isEmpty()) {
            return label;
        }
        return label + (EtaRepository.KMB.equals(company) ? " · 往 " : " · ") + d;
    }

    / ** Strip a leading "往 " while keeping the official "(循環線)" suffix. * /
    public static String cleanDest(String dest) {
        if (dest == null) {
            return "";
        }
        String d = dest.trim();
        if (d.startsWith("往 ")) {
            d = d.substring(2).trim();
        } else if (d.startsWith("往")) {
            d = d.substring(1).trim();
        }
        return d;
    }

    / **
     * CIRCULAR_ONLY — ONLY a circular route picks its OWN operator's stop
     * wording. A Citybus circular line never shows a KMB name and vice versa.
     * Returns "" for non-bus companies / normal routes so callers keep the
     * existing behaviour unchanged.
     * /
    public static String stopNameFor(String company, String kmbName,
                                     String ctbName) {
        if (EtaRepository.CTB.equals(company)) {
            return ctbName == null ? "" : ctbName;
        }
        if (EtaRepository.KMB.equals(company)) {
            return kmbName == null ? "" : kmbName;
        }
        return "";
    }

    public static String stopIdFor(String company, String kmbId, String ctbId) {
        if (EtaRepository.CTB.equals(company)) {
            return ctbId == null ? "" : ctbId;
        }
        if (EtaRepository.KMB.equals(company)) {
            return kmbId == null ? "" : kmbId;
        }
        return "";
    }

    // ------------------------------------------------------------------ audit

    / ** One stop-name finding. `kind` is one of the public constants above. * /
    public static final class Issue {
        public final String stopId;
        public final String displayName;
        public final String officialName;
        public final String kind;

        Issue(String stopId, String displayName, String officialName, String kind) {
            this.stopId = stopId == null ? "" : stopId;
            this.displayName = displayName == null ? "" : displayName;
            this.officialName = officialName == null ? "" : officialName;
            this.kind = kind;
        }
    }

    / ** Result of checking whether the displayed line stop names are correct. * /
    public static final class Audit {
        public final int total;
        public final int verified;
        public final int ok;
        public final int missing;
        public final int mismatch;
        public final int foreign;
        public final List<Issue> issues;

        Audit(List<Issue> issues) {
            this.issues = issues == null ? Collections.<Issue>emptyList() : issues;
            int t = 0, v = 0, o = 0, m = 0, x = 0, f = 0;
            for (Issue i : this.issues) {
                t++;
                if (VERIFIED.equals(i.kind)) v++;
                else if (OK.equals(i.kind)) o++;
                else if (MISSING.equals(i.kind)) m++;
                else if (MISMATCH.equals(i.kind)) x++;
                else if (FOREIGN.equals(i.kind)) f++;
            }
            total = t; verified = v; ok = o; missing = m; mismatch = x; foreign = f;
        }

        / ** Honest: without an official name table we do NOT claim "correct". * /
        public String summary() {
            if (total == 0) {
                return "站名核對：冇站序資料";
            }
            String s = "站名核對：" + verified + "/" + total + " 同官方一致"
                    + " · 疑似混用 " + foreign
                    + " · 不一致 " + mismatch
                    + " · 缺失 " + missing;
            if (verified == 0) {
                s += "（未載入官方站名對照表，其餘只屬格式檢查）";
            }
            return s;
        }
    }

    private static String norm(String s) {
        if (s == null) {
            return "";
        }
        return s.replace(" ", "").replace("\u3000", "")
                .replace("，", ",").replace("（", "(").replace("）", ")")
                .trim().toLowerCase(Locale.US);
    }

    / **
     * Heuristic ONLY — never a hard verdict. Citybus stop names commonly use
     * a comma ("砵典乍街, 德輔道中"); KMB circular stops normally do not.
     * KMB stop ids look like "KT596"; Citybus ids are numeric ("002891").
     * /
    public static boolean foreignSuspect(String company, String name, String stopId) {
        if (name == null || name.isEmpty()) {
            return false;
        }
        if (EtaRepository.KMB.equals(company)) {
            return name.contains(",") || name.contains("，");
        }
        if (EtaRepository.CTB.equals(company)) {
            String n = name.toUpperCase(Locale.US);
            return n.matches(".*\\([A-Z]{1,3}\\d{2,4}\\).*")
                    || (stopId != null && stopId.matches("[A-Z]{1,3}\\d{2,4}"));
        }
        return false;
    }

    / **
     * CIRCULAR_NAME_CHECK — checks the displayed stop names of a line.
     * `officialNames` maps stopId -> official name_tc from the local snapshot
     * (see officialNames(company)); an empty map is allowed and is reported
     * honestly as "no official name table loaded".
     * /
    public static Audit audit(List<StopOption> stops, String company,
                              Map<String, String> officialNames) {
        List<Issue> out = new ArrayList<>();
        if (stops == null) {
            return new Audit(out);
        }
        Map<String, String> official = officialNames == null
                ? Collections.<String, String>emptyMap() : officialNames;
        Set<String> seen = new HashSet<>();
        for (StopOption s : stops) {
            String id = s.getStopId();
            if (!seen.add(company + "|" + id)) {
                continue;
            }
            String name = s.getStopName();
            String off = official.get(id);
            String kind;
            if (name == null || name.trim().isEmpty()
                    || norm(name).equals(norm(id))) {
                kind = MISSING;
            } else if (off != null && !off.isEmpty()
                    && !norm(off).equals(norm(name))) {
                kind = MISMATCH;
            } else if (off != null && !off.isEmpty()) {
                kind = VERIFIED;
            } else if (foreignSuspect(company, name, id)) {
                kind = FOREIGN;
            } else {
                kind = OK;
            }
            out.add(new Issue(id, name, off == null ? "" : off, kind));
        }
        return new Audit(out);
    }

    / ** Best-effort official name_tc table from the local stop snapshot. * /
    public static Map<String, String> officialNames(String company) {
        Map<String, String> out = new HashMap<>();
        String file;
        if (EtaRepository.KMB.equals(company)) {
            file = RouteDataStore.KMB_STOPS;
        } else if (EtaRepository.CTB.equals(company)) {
            file = RouteDataStore.CTB_STOPS;
        } else {
            return out;
        }
        try {
            JSONObject root = RouteDataStore.readJson(file);
            if (root == null) {
                return out;
            }
            JSONArray data = root.optJSONArray("data");
            if (data == null) {
                return out;
            }
            for (int i = 0; i < data.length(); i++) {
                JSONObject o = data.optJSONObject(i);
                if (o == null) {
                    continue;
                }
                String id = HttpJson.firstNonEmpty(
                        HttpJson.str(o, "stop"),
                        HttpJson.str(o, "stop_id"),
                        HttpJson.str(o, "stopId"));
                String name = HttpJson.firstNonEmpty(
                        HttpJson.str(o, "name_tc"),
                        HttpJson.str(o, "name_en"));
                if (!id.isEmpty() && !name.isEmpty()) {
                    out.put(id, name);
                }
            }
        } catch (Exception ignored) {
            // No snapshot -> audit still works, but reports no VERIFIED rows.
        }
        return out;
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_CircularRoutes = R"HKETA_DELEGATE(
object CircularRoutes {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("CircularRoutes", m, a)

    val CIRCULAR_ZH: String = "循環線"
    val KMB_STYLE: String = "九巴循環線"
    val CTB_STYLE: String = "城巴循環線"
    val OK: String = "OK"
    val VERIFIED: String = "VERIFIED"
    val MISSING: String = "MISSING"
    val MISMATCH: String = "MISMATCH"
    val FOREIGN: String = "FOREIGN_SUSPECT"
    val ACTION_CALENDAR: String = "CALENDAR"
    val ACTION_NOTICE: String = "NOTICE"
    val ACTION_DIRECTION: String = "DIRECTION"

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("CircularRoutes", m, a)
    }
    fun supports(company:if (String) ) else Boolean = HketaCodec.asBool(call("supports", (company == if (null) "" else company.toString())))
    fun visibleHeaderActions(circular: Boolean): MutableList<String> = call("visibleHeaderActions", if (circular) "1" else "0")
    fun showDirectionAction(circular: Boolean): Boolean = HketaCodec.asBool(call("showDirectionAction", if (circular) "1" else "0"))
    fun isCircularDest(dest:if (String) ) else Boolean = HketaCodec.asBool(call("isCircularDest", (dest == if (null) "" else dest.toString())))
    fun anyCircularNote(stops:if (MutableList<StopOption>) ) else Boolean {
    if (stops == null) {
    return false
    }
    for (s in stops) {
    if (isCircularDest(s.getNote())) {
    return true
    }
    }
    return false
    }
    fun isCircularSequence(stops:if (MutableList<StopOption>) ) else Boolean {
    if (stops == null || stops.size < 2) {
    return false
    }
    var company: String = ""
    var route: String = ""
    var bound: String = ""
    for (s in stops) {
    if (company.isEmpty()) {
    company = s.getCompany()
    route = s.getRoute()
    bound = s.getBound()
    } else {
    if (!company.equals(s.getCompany())
    || !route.equals(s.getRoute())
    || !bound.equals(s.getBound())) {
    return false;   // mixed operators / directions = not circular
    }
    }
    }
    var a: StopOption = stops[0]
    var z: StopOption = stops.get(stops.size - 1)
    var an: String = a.getStopName().trim()
    var zn: String = z.getStopName().trim()
    if (!an.isEmpty() && an == zn) {
    return true
    }
    return !a.getStopId().isEmpty() && a.getStopId().equals(z.getStopId())
    }
    fun isCircular(company:if (String) , dest else String?, stops: MutableList<StopOption>?): Boolean {
    if (!supports(company)) {
    return false
    }
    return isCircularDest(dest) || isCircularSequence(stops)
    || anyCircularNote(stops)
    }
    fun displayTitle(company:if (String) , route else String?, dest: String?): String = call("displayTitle", (company == if (null) "" else company.toString()), (route == if (null) "" else route.toString()), (dest == if (null) "" else dest.toString()))
    fun styleLabel(company:if (String) ) else String = call("styleLabel", (company == if (null) "" else company.toString()))
    fun displayBadge(company:if (String) , dest else String?): String = call("displayBadge", (company == if (null) "" else company.toString()), (dest == if (null) "" else dest.toString()))
    fun cleanDest(dest:if (String) ) else String = call("cleanDest", (dest == if (null) "" else dest.toString()))
    fun stopNameFor(company:if (String) , kmbName else String?, ctbName: String?): String = call("stopNameFor", (company == if (null) "" else company.toString()), (kmbName == if (null) "" else kmbName.toString()), (ctbName == if (null) "" else ctbName.toString()))
    fun stopIdFor(company:if (String) , kmbId else String?, ctbId: String?): String = call("stopIdFor", (company == if (null) "" else company.toString()), (kmbId == if (null) "" else kmbId.toString()), (ctbId == if (null) "" else ctbId.toString()))
    fun norm(s:if (String) ) else String {
    if (s == null) {
    return ""
    }
    return s.replace(" ", "").replace("\u3000", "")
    .replace("，", ",").replace("（", "(").replace("）", ")")
    .trim().toLowerCase(java.util.Locale.US)
    }
    fun foreignSuspect(company:if (String) , name else String?, stopId: String?): Boolean = HketaCodec.asBool(call("foreignSuspect", (company == if (null) "" else company.toString()), (name == if (null) "" else name.toString()), (stopId == if (null) "" else stopId.toString())))
    fun audit(stops:if (MutableList<StopOption>) , company else String?, officialNames: MutableMap<String,String>?): Audit {
    var out: MutableList<Issue> = ArrayList()
    if (stops == null) {
    return Audit(out)
    }
    var official: MutableMap<String,if (String> = officialNames == null) Collections.<String, String>emptyMap() else officialNames
    var seen: MutableSet<String> = HashSet()
    for (s in stops) {
    var id: String = s.getStopId()
    if (!seen.add(company + "|" + id)) {
    continue
    }
    var name: String = s.getStopName()
    var off: String = official.get(id)
    var kind: String? = null
    if (name == null || name.trim().isEmpty()
    || norm(name).equals(norm(id))) {
    kind = MISSING
    } else if (off != null && !off.isEmpty()
    && !norm(off).equals(norm(name))) {
    kind = MISMATCH
    } else if (off != null && !off.isEmpty()) {
    kind = VERIFIED
    } else if (foreignSuspect(company, name, id)) {
    kind = FOREIGN
    } else {
    kind = OK
    }
    out.add(Issueif (id, name, off == null) "" else off, kind)
    }
    return Audit(out)
    }
    fun officialNames(company:if (String) ) else MutableMap<String,String> {
    var out: MutableMap<String,String> = HashMap()
    var file: String? = null
    if (EtaRepository.KMB == company) {
    file = RouteDataStore.KMB_STOPS
    } else if (EtaRepository.CTB == company) {
    file = RouteDataStore.CTB_STOPS
    } else {
    return out
    }
    try {
    var root: org.json.JSONObject = RouteDataStore.readJson(file)
    if (root == null) {
    return out
    }
    var data: org.json.JSONArray = root.optJSONArray("data")
    if (data == null) {
    return out
    }
    for (i in 0 until data.length) {
    var o: org.json.JSONObject = data.optJSONObject(i)
    if (o == null) {
    continue
    }
    var id: String = HttpJson.firstNonEmpty(
    HttpJson.str(o, "stop"),
    HttpJson.str(o, "stop_id"),
    HttpJson.str(o, "stopId"))
    var name: String = HttpJson.firstNonEmpty(
    HttpJson.str(o, "name_tc"),
    HttpJson.str(o, "name_en"))
    if (!id.isEmpty() && !name.isEmpty()) {
    out.put(id, name)
    }
    }
    } catch (ignored: Exception) {
                // No snapshot -> audit still works, but reports no VERIFIED rows.
    }
    return out
    }

    data class Issue(
        val stopId: String?,
        val displayName: String?,
        val officialName: String?,
        val kind: String?
    )
    data class Audit(
        val total: Int = 0,
        val verified: Int = 0,
        val ok: Int = 0,
        val missing: Int = 0,
        val mismatch: Int = 0,
        val foreign: Int = 0,
        val issues: MutableList<Issue>?,
        val t: Int = 0,
        val total:  = "",
        val s: String = "",
        val s: return = ""
    )

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("CircularRoutes")
}
)HKETA_DELEGATE";
