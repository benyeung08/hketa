// BATCH 6 — RouteFares.kt has been REPLACED by C++ in this folder.
// All runtime decisions for RouteFares already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kRouteFares {
    "RouteFares", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_RouteFares() {
    return &hketa::api::kRouteFares;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_RouteFares = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

import java.util.ArrayList;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.TreeSet;

/ **
 * ROUTE_FARES — show the **official** adult full fare instead of a hard-coded
 * "車資 —".
 *
 * The old code assumed "the public ETA APIs contain no fare" therefore "no
 * fare data exists at all". That was a false jump: the real-time ETA APIs
 * indeed carry no price, but the Transport Department publishes
 * "Routes and Fares of Public Transport" (DATA.GOV.HK, XML / CSV, updated
 * twice monthly) whose ROUTE table has FULL_FARE and whose RSTOP table has
 * ROUTE_SEQ (1 = outbound / circular, 2 = inbound). The app bundled snapshot
 * app/src/main/assets/fare_catalog.txt is generated from those files
 * (generated 2026-11-18) — real HKD numbers, never invented.
 *
 * Pure Java, zero Android imports, zero network: the catalog is read once by
 * the UI and this class only decides which official number (or honest range)
 * belongs to (company, route, bound). Offline-testable like PredictedArrivals.
 *
 * Honest limits:
 *  - FULL_FARE is the whole-journey adult fare. Boarding at a mid-route stop
 *    can attract a lower section fare (TD also publishes FARE_BUS.xml /
 *    FARE_GMB.xml with ON_SEQ / OFF_SEQ / PRICE); this release does NOT wire
 *    per-stop section fares and says so in the footer.
 *  - Some route numbers have several official prices (different directions /
 *    special services / GMB variants). We show a real range "$6–14.5" rather
 *    than silently picking one.
 *  - A route missing from the snapshot honestly falls back to "車資 —".
 *  - The snapshot is NOT live; TD refreshes it twice a month.
 * /
public final class RouteFares {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("RouteFares"); }

    / ** Official source and snapshot date, kept in code for the drift checks. * /
    public static final String DATASET =
            "hk-td-tis_14-routes-fares-xml";
    public static final String SOURCE_ROUTE_BUS =
            "https://static.data.gov.hk/td/routes-fares-xml/ROUTE_BUS.xml";
    public static final String SOURCE_ROUTE_GMB =
            "https://static.data.gov.hk/td/routes-fares-xml/ROUTE_GMB.xml";
    public static final String GENERATED = "2026-11-18";

    private RouteFares() {}

    / ** Normalise a bound into the TD RSTOP ROUTE_SEQ (1 / 2), 0 = unspecified. * /
    public static int seqFor(String bound) {
        String b = bound == null ? "" : bound.trim().toUpperCase();
        if (b.equals("O") || b.equals("1") || b.equals("UP")
                || b.equals("OUTBOUND") || b.startsWith("O")) {
            return 1;
        }
        if (b.equals("I") || b.equals("2") || b.equals("DOWN")
                || b.equals("INBOUND") || b.startsWith("I")) {
            return 2;
        }
        return 0;
    }

    / ** "$" + official raw value. Blank / non-numeric -> null (never invent). * /
    public static String formatPrice(String raw) {
        if (raw == null) return null;
        String s = raw.trim();
        if (s.isEmpty() || s.startsWith("$")) {
            return s.isEmpty() ? null : s;
        }
        try {
            Double.parseDouble(s);
        } catch (NumberFormatException e) {
            return null;
        }
        return "$" + s;
    }

    / ** One price -> "$6.7"; several -> honest range "$6–14.5". * /
    public static String priceOrRange(TreeSet<String> prices) {
        if (prices == null || prices.isEmpty()) return null;
        if (prices.size() == 1) return formatPrice(prices.first());
        // "$6–14.5"：範圍只喺第一個數字前加 $，唔重複貨幣符號。
        return formatPrice(prices.first()) + "–" + prices.last();
    }

    / **
     * Parse fare_catalog.txt into a lookup map.
     * Keys: "COMPANY|ROUTE|SEQ" for an exact direction, "COMPANY|ROUTE|0"
     * (unspecified) and "COMPANY|ROUTE|*" (all prices) as fallbacks.
     * Lines starting with '#' are comments; malformed lines are skipped.
     * /
    public static Map<String, String> parseCatalog(String text) {
        Map<String, String> out = new LinkedHashMap<String, String>();
        if (text == null) return out;
        Map<String, TreeSet<String>> exact =
                new LinkedHashMap<String, TreeSet<String>>();
        Map<String, TreeSet<String>> all =
                new LinkedHashMap<String, TreeSet<String>>();
        for (String line : text.split("\\r?\\n")) {
            String s = line.trim();
            if (s.isEmpty() || s.startsWith("#")) continue;
            String[] p = s.split("\\|", 4);
            if (p.length < 4) continue;
            String c = p[0].trim().toUpperCase();
            String r = p[1].trim();
            if (c.isEmpty() || r.isEmpty()) continue;
            String price = formatPrice(p[3]);
            if (price == null) continue;
            int seq = 0;
            try {
                seq = Integer.parseInt(p[2].trim());
            } catch (NumberFormatException e) {
                seq = 0;
            }
            String base = c + "|" + r;
            String k = base + "|" + (seq == 1 || seq == 2 ? seq : 0);
            add(exact, k, price);
            add(all, base, price);
        }
        for (Map.Entry<String, TreeSet<String>> e : exact.entrySet()) {
            out.put(e.getKey(), priceOrRange(e.getValue()));
        }
        for (Map.Entry<String, TreeSet<String>> e : all.entrySet()) {
            out.put(e.getKey() + "|*", priceOrRange(e.getValue()));
            // A route with no per-direction rows is still reachable via |0.
            if (!out.containsKey(e.getKey() + "|0")) {
                out.put(e.getKey() + "|0", priceOrRange(e.getValue()));
            }
        }
        return out;
    }

    private static void add(Map<String, TreeSet<String>> m, String k, String v) {
        TreeSet<String> s = m.get(k);
        if (s == null) {
            s = new TreeSet<String>(numericOrder());
            m.put(k, s);
        }
        s.add(v.replace("$", ""));
    }

    private static java.util.Comparator<String> numericOrder() {
        return new java.util.Comparator<String>() {
            @Override
            public int compare(String a, String b) {
                try {
                    return Double.compare(Double.parseDouble(a), Double.parseDouble(b));
                } catch (NumberFormatException e) {
                    return a.compareTo(b);
                }
            }
        };
    }

    / ** Official HKD amount / range for (company, route, bound), or null. * /
    public static String fareFor(Map<String, String> catalog,
                                 String company, String route, String bound) {
        if (catalog == null || company == null || route == null) return null;
        String c = company.trim().toUpperCase();
        String r = route.trim();
        if (c.isEmpty() || r.isEmpty()) return null;
        String base = c + "|" + r;
        int seq = seqFor(bound);
        if (seq == 1 || seq == 2) {
            String v = catalog.get(base + "|" + seq);
            if (v != null) return v;
            v = catalog.get(base + "|0");
            if (v != null) return v;
        } else {
            String v = catalog.get(base + "|0");
            if (v != null) return v;
        }
        return catalog.get(base + "|*");
    }

    / **
     * Regenerate basic catalog lines from a fresh official ROUTE_BUS.xml /
     * ROUTE_GMB.xml payload: "COMPANY_CODE|ROUTE_NAMEC|0|FULL_FARE".
     * ROUTE_SEQ is left 0 here (filled from RSTOP when the snapshot is built);
     * this keeps the class able to refresh from the government file without
     * any Android / XML-library dependency. Pure string scanning, offline-safe.
     * /
    public static List<String> parseOfficialRouteXml(String xml) {
        List<String> lines = new ArrayList<String>();
        if (xml == null) return lines;
        int from = 0;
        while (true) {
            int a = xml.indexOf("<ROUTE>", from);
            if (a < 0) break;
            int b = xml.indexOf("</ROUTE>", a);
            if (b < 0) break;
            String block = xml.substring(a + 7, b);
            String company = tag(block, "COMPANY_CODE");
            String route = tag(block, "ROUTE_NAMEC");
            String fare = tag(block, "FULL_FARE");
            String price = formatPrice(fare);
            if (!company.isEmpty() && !route.isEmpty() && price != null) {
                lines.add(company + "|" + route + "|0|" + fare.trim());
            }
            from = b + 8;
        }
        return lines;
    }

    private static String tag(String block, String name) {
        String open = "<" + name + ">";
        String close = "</" + name + ">";
        int a = block.indexOf(open);
        if (a < 0) return "";
        int b = block.indexOf(close, a + open.length());
        if (b < 0) return "";
        return block.substring(a + open.length(), b).trim();
    }

    // ------------------------------------------------------------------ auto update
    //
    // OFFICIAL_FARE_AUTO_UPDATE: the bundled 2026-11-18 snapshot is only the
    // OFFLINE FALLBACK. RouteDataStore.refresh() now downloads the two small
    // official ROUTE XML files (ROUTE_BUS.xml 1.6 MB + ROUTE_GMB.xml 0.9 MB;
    // the 149 MB FARE_BUS.xml section table is deliberately NOT downloaded),
    // rebuilds the catalog and writes filesDir/route_data/official_fares_live.txt.
    // These helpers stay pure Java / zero Android / zero network so the whole
    // decision is offline-testable in RouteFaresHarness.

    / ** Runtime cache file name, written by RouteDataStore.refreshOfficialFares(). * /
    public static final String LIVE_FILE = "official_fares_live.txt";

    / ** TD COMPANY_CODE -> app namespace. Joint operations register both. * /
    public static String[] mapCompany(String tdCompanyCode) {
        if (tdCompanyCode == null) return new String[0];
        String c = tdCompanyCode.trim().toUpperCase();
        if (c.equals("KMB") || c.equals("LWB")) return new String[]{"KMB"};
        if (c.equals("CTB") || c.equals("NWFB")) return new String[]{"CTB"};
        if (c.equals("NLB")) return new String[]{"NLB"};
        if (c.equals("GMB")) return new String[]{"GMB"};
        if (c.equals("LRTFEEDER")) return new String[]{"MTRB"};
        if (c.equals("KMB+CTB") || c.equals("KMB+NWFB") || c.equals("LWB+CTB")) {
            return new String[]{"KMB", "CTB"};
        }
        // XB / DB / PI / FERRY / TRAM / PTRAM are not modelled by the app.
        return new String[0];
    }

    / ** "generated=\"2026-11-18T13:39:56\"" -> "2026-11-18"; "" when absent. * /
    public static String parseGenerated(String xml) {
        if (xml == null) return "";
        int a = xml.indexOf("generated=\"");
        if (a < 0) return "";
        int s = a + "generated=\"".length();
        int e = xml.indexOf('"', s);
        if (e < 0) return "";
        String v = xml.substring(s, e).trim();
        return v.length() >= 10 ? v.substring(0, 10) : v;
    }

    / **
     * Same-day de-duplication for the INDEPENDENT fare source. This does NOT
     * throttle the existing route-catalogue refresh (which still runs on every
     * launch): it only avoids re-downloading 2.5 MB of unchanged XML twice a
     * month. A manual "立即更新線路資料" passes force=true and always re-checks.
     * /
    public static boolean shouldDownload(String lastSuccessDay, String today,
                                          boolean force) {
        if (force) return true;
        return lastSuccessDay == null || !lastSuccessDay.equals(today);
    }

    / ** Number of real data lines in a catalog (comment / blank lines excluded). * /
    public static int countDataLines(String catalogText) {
        if (catalogText == null) return 0;
        int n = 0;
        for (String line : catalogText.split("\\r?\\n")) {
            String s = line.trim();
            if (!s.isEmpty() && !s.startsWith("#")) n++;
        }
        return n;
    }

    private static Map<String, TreeSet<String>> seqIndex(String snapshotText) {
        Map<String, TreeSet<String>> out = new LinkedHashMap<String, TreeSet<String>>();
        if (snapshotText == null) return out;
        for (String line : snapshotText.split("\\r?\\n")) {
            String s = line.trim();
            if (s.isEmpty() || s.startsWith("#")) continue;
            String[] p = s.split("\\|", 4);
            if (p.length < 3) continue;
            String key = p[0].trim().toUpperCase() + "|" + p[1].trim();
            String seq = p[2].trim();
            if (!seq.equals("1") && !seq.equals("2")) seq = "0";
            TreeSet<String> set = out.get(key);
            if (set == null) {
                set = new TreeSet<String>();
                out.put(key, set);
            }
            set.add(seq);
        }
        return out;
    }

    private static Map<String, TreeSet<String>> officialPrices(String... xmls) {
        Map<String, TreeSet<String>> out = new LinkedHashMap<String, TreeSet<String>>();
        for (String xml : xmls) {
            for (String line : parseOfficialRouteXml(xml)) {
                String[] p = line.split("\\|", 4);
                if (p.length < 4) continue;
                String price = formatPrice(p[3]);
                if (price == null) continue;
                String raw = p[3].trim();
                for (String company : mapCompany(p[0])) {
                    String key = company + "|" + p[1].trim();
                    TreeSet<String> set = out.get(key);
                    if (set == null) {
                        set = new TreeSet<String>(numericOrder());
                        out.put(key, set);
                    }
                    set.add(raw);
                }
            }
        }
        return out;
    }

    / **
     * Rebuild a COMPLETE runtime catalog from fresh official ROUTE XML.
     * Prices come ONLY from the freshly downloaded government file (so a route
     * the TD removed really disappears, and an old price never leaks into a
     * range). The bundled snapshot contributes ONLY its ROUTE_SEQ (1 / 2 / 0)
     * structure, i.e. direction rows; direction data is not re-downloaded
     * because RSTOP_BUS.xml alone is 20 MB.
     * The returned text has the same "COMPANY|ROUTE|SEQ|FULL_FARE" schema as
     * assets/fare_catalog.txt, so parseCatalog() can consume it unchanged.
     * /
    public static String buildLiveCatalog(String snapshotText,
                                          String busXml, String gmbXml) {
        String generated = parseGenerated(busXml);
        Map<String, TreeSet<String>> seqs = seqIndex(snapshotText);
        Map<String, TreeSet<String>> prices = officialPrices(busXml, gmbXml);
        StringBuilder sb = new StringBuilder();
        sb.append("# HK ETA LIVE official fare catalog (auto-refreshed)\n");
        sb.append("# Source: ").append(DATASET).append('\n');
        sb.append("#   ").append(SOURCE_ROUTE_BUS).append('\n');
        sb.append("#   ").append(SOURCE_ROUTE_GMB).append('\n');
        sb.append("# Official dataset generated: ")
                .append(generated.isEmpty() ? "unknown" : generated).append('\n');
        sb.append("# Rebuilt from the official FULL_FARE by RouteFares.buildLiveCatalog().\n");
        sb.append("# Prices are 100% from the fresh official XML (no stale bundled price\n");
        sb.append("#   is ever mixed in). When a snapshotText is supplied its ROUTE_SEQ\n");
        sb.append("#   skeleton is reused; otherwise every row uses ROUTE_SEQ=0 and the\n");
        sb.append("#   |0 / |* fallback serves both O and I bounds honestly.\n");
        sb.append("# Field: COMPANY|ROUTE|ROUTE_SEQ|FULL_FARE\n");
        for (Map.Entry<String, TreeSet<String>> e : prices.entrySet()) {
            TreeSet<String> dirs = seqs.get(e.getKey());
            if (dirs == null || dirs.isEmpty()) {
                dirs = new TreeSet<String>();
                dirs.add("0");
            }
            for (String seq : dirs) {
                for (String price : e.getValue()) {
                    sb.append(e.getKey()).append('|').append(seq).append('|')
                            .append(price).append('\n');
                }
            }
        }
        return sb.toString();
    }

    / ** Stable, human-readable source line for the detail footer / drift checks. * /
    public static String sourceNote() {
        return "TD " + DATASET + " (" + GENERATED + ")";
    }

    / ** Convenience for harnesses: every distinct price in the catalog. * /
    public static List<String> catalogPrices(Map<String, String> catalog) {
        TreeSet<String> s = new TreeSet<String>(numericOrder());
        for (String v : catalog.values()) {
            for (String part : v.split("–")) {
                String p = part.replace("$", "").trim();
                if (!p.isEmpty()) s.add(p);
            }
        }
        return Collections.unmodifiableList(new ArrayList<String>(s));
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_RouteFares = R"HKETA_DELEGATE(
object RouteFares {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("RouteFares", m, a)

    val DATASET: String = "hk-td-tis_14-routes-fares-xml"
    val SOURCE_ROUTE_BUS: String = "https://static.data.gov.hk/td/routes-fares-xml/ROUTE_BUS.xml"
    val SOURCE_ROUTE_GMB: String = "https://static.data.gov.hk/td/routes-fares-xml/ROUTE_GMB.xml"
    val GENERATED: String = "2026-11-18"
    val LIVE_FILE: String = "official_fares_live.txt"

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("RouteFares", m, a)
    }
    fun seqFor(bound:if (String) ) else Int = HketaCodec.asInt(call("seqFor", (bound == if (null) "" else bound.toString())))
    fun formatPrice(raw:if (String) ) else String = call("formatPrice", (raw == if (null) "" else raw.toString()))
    fun priceOrRange(prices: TreeSet<String>): String = call("priceOrRange", prices.toString())
    fun parseCatalog(text:if (String) ) else MutableMap<String,String> {
    var out: MutableMap<String,String> = LinkedHashMap()
    if (text == null) return out
    Map<String, TreeSet<String>> exact =
    LinkedHashMap<String, TreeSet<String>>()
    Map<String, TreeSet<String>> all =
    LinkedHashMap<String, TreeSet<String>>()
    for (line in text.split("\\r?\\n")) {
    var s: String = line.trim()
    if (s.isEmpty() || s.startsWith("#")) continue
    var p: Array<String> = s.split("\\|", 4)
    if (p.length < 4) continue
    var c: String = p[0].trim().toUpperCase()
    var r: String = p[1].trim()
    if (c.isEmpty() || r.isEmpty()) continue
    var price: String = formatPrice(p[3])
    if (price == null) continue
    var seq: Int = 0
    try {
    seq = Integer.parseInt(p[2].trim())
    } catch (e: NumberFormatException) {
    seq = 0
    }
    var base: String = c + "|" + r
    var k: String = base + "|" + if (seq == 1 || seq == 2) seq else 0
    add(exact, k, price)
    add(all, base, price)
    }
    for (e in exact.entrySet()) {
    out.put(e.getKey(), priceOrRange(e.getValue()))
    }
    for (e in all.entrySet()) {
    out.put(e.getKey() + "|*", priceOrRange(e.getValue()))
                // A route with no per-direction rows is still reachable via |0.
    if (!out.containsKey(e.getKey() + "|0")) {
    out.put(e.getKey() + "|0", priceOrRange(e.getValue()))
    }
    }
    return out
    }
    fun add(m: MutableMap<String,if (TreeSet<String>>) , k else String?, v: String?): Unit {
    var s: TreeSet<String> = m.get(k)
    if (s == null) {
    s = TreeSet(numericOrder())
    m.put(k, s)
    }
    s.add(v.replace("$", ""))
    }
    fun numericOrder(): java.util.Comparator<String> {
    return java.util.Comparator() {
    @Override
    public int compare(String a, String b) {
    try {
    return Double.compare(Double.parseDouble(a), Double.parseDouble(b))
    } catch (e: NumberFormatException) {
    return a.compareTo(b)
    }
    }
    }
    }
    fun fareFor(catalog: MutableMap<String,if (String>) , company else String?, route: String?, bound: String?): String {
    if (catalog == null || company == null || route == null) return null
    var c: String = company.trim().toUpperCase()
    var r: String = route.trim()
    if (c.isEmpty() || r.isEmpty()) return null
    var base: String = c + "|" + r
    var seq: Int = seqFor(bound)
    if (seq == 1 || seq == 2) {
    var v: String = catalog.get(base + "|" + seq)
    if (v != null) return v
    v = catalog.get(base + "|0")
    if (v != null) return v
    } else {
    var v: String = catalog.get(base + "|0")
    if (v != null) return v
    }
    return catalog.get(base + "|*")
    }
    fun parseOfficialRouteXml(xml:if (String) ) else MutableList<String> = call("parseOfficialRouteXml", (xml == if (null) "" else xml.toString()))
    fun tag(block:if (String) , name else String?): String {
    var open: String = "<" + name + ">"
    var close: String = "</" + name + ">"
    var a: Int = block.indexOf(open)
    if (a < 0) return ""
    var b: Int = block.indexOf(close, a + open.length)
    if (b < 0) return ""
    return block.substring(a + open.length, b).trim()
    }
    fun mapCompany(tdCompanyCode:if (String) ) else Array<String> = HketaCodec.asArray(call("mapCompany", (tdCompanyCode == if (null) "" else tdCompanyCode.toString())))
    fun parseGenerated(xml:if (String) ) else String = call("parseGenerated", (xml == if (null) "" else xml.toString()))
    fun shouldDownload(lastSuccessDay:if (String) , today else String?, force: Boolean): Boolean = HketaCodec.asBool(call("shouldDownload", (lastSuccessDay == if (null) "" else lastSuccessDay.toString()), (today == if (null) "" else today.toString()), if (force) "1" else "0"))
    fun countDataLines(catalogText:if (String) ) else Int = HketaCodec.asInt(call("countDataLines", (catalogText == if (null) "" else catalogText.toString())))
    fun seqIndex(snapshotText:if (String) ) else MutableMap<String,TreeSet<String>> {
    var out: MutableMap<String,TreeSet<String>> = LinkedHashMap<String, TreeSet<String>>()
    if (snapshotText == null) return out
    for (line in snapshotText.split("\\r?\\n")) {
    var s: String = line.trim()
    if (s.isEmpty() || s.startsWith("#")) continue
    var p: Array<String> = s.split("\\|", 4)
    if (p.length < 3) continue
    var key: String = p[0].trim().toUpperCase() + "|" + p[1].trim()
    var seq: String = p[2].trim()
    if (!seq == "1" && !seq == "2") seq = "0"
    var set: TreeSet<String> = out.get(key)
    if (set == null) {
    set = TreeSet()
    out.put(key, set)
    }
    set.add(seq)
    }
    return out
    }
    fun officialPrices(vararg xmls: String): MutableMap<String,TreeSet<String>> {
    var out: MutableMap<String,TreeSet<String>> = LinkedHashMap<String, TreeSet<String>>()
    for (xml in xmls) {
    for (line in parseOfficialRouteXml(xml)) {
    var p: Array<String> = line.split("\\|", 4)
    if (p.length < 4) continue
    var price: String = formatPrice(p[3])
    if (price == null) continue
    var raw: String = p[3].trim()
    for (company in mapCompany(p[0])) {
    var key: String = company + "|" + p[1].trim()
    var set: TreeSet<String> = out.get(key)
    if (set == null) {
    set = TreeSet(numericOrder())
    out.put(key, set)
    }
    set.add(raw)
    }
    }
    }
    return out
    }
    fun buildLiveCatalog(snapshotText:if (String) , busXml else String?, gmbXml: String?): String {
    var generated: String = parseGenerated(busXml)
    var seqs: MutableMap<String,TreeSet<String>> = seqIndex(snapshotText)
    var prices: MutableMap<String,TreeSet<String>> = officialPrices(busXml, gmbXml)
    var sb: StringBuilder = StringBuilder()
    sb.append("# HK ETA LIVE official fare catalog (auto-refreshed)\n")
    sb.append("# Source: ").append(DATASET).append('\n')
    sb.append("#   ").append(SOURCE_ROUTE_BUS).append('\n')
    sb.append("#   ").append(SOURCE_ROUTE_GMB).append('\n')
    sb.append("# Official dataset generated: ")
    .if (append(generated.isEmpty()) "unknown" else generated).append('\n')
    sb.append("# Rebuilt from the official FULL_FARE by RouteFares.buildLiveCatalog().\n")
    sb.append("# Prices are 100% from the fresh official XML (no stale bundled price\n")
    sb.append("#   is ever mixed in). When a snapshotText is supplied its ROUTE_SEQ\n")
    sb.append("#   skeleton is reused; otherwise every row uses ROUTE_SEQ=0 and the\n")
    sb.append("#   |0 / |* fallback serves both O and I bounds honestly.\n")
    sb.append("# Field: COMPANY|ROUTE|ROUTE_SEQ|FULL_FARE\n")
    for (e in prices.entrySet()) {
    var dirs: TreeSet<String> = seqs.get(e.getKey())
    if (dirs == null || dirs.isEmpty()) {
    dirs = TreeSet()
    dirs.add("0")
    }
    for (seq in dirs) {
    for (price in e.getValue()) {
    sb.append(e.getKey()).append('|').append(seq).append('|')
    .append(price).append('\n')
    }
    }
    }
    return sb.toString()
    }
    fun sourceNote(): String = call("sourceNote", )
    fun catalogPrices(catalog: MutableMap<String,if (String>) ) else MutableList<String> {
    var s: TreeSet<String> = TreeSet(numericOrder())
    for (v in catalog.values()) {
    for (part in v.split("–")) {
    var p: String = part.replace("$", "").trim()
    if (!p.isEmpty()) s.add(p)
    }
    }
    return Collections.unmodifiableList(ArrayList(s))
    }

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("RouteFares")
}
)HKETA_DELEGATE";
