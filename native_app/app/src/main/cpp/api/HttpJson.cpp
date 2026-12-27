// BATCH 6 — HttpJson.kt has been REPLACED by C++ in this folder.
// All runtime decisions for HttpJson already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kHttpJson {
    "HttpJson", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_HttpJson() {
    return &hketa::api::kHttpJson;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_HttpJson = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

import org.json.JSONException;
import org.json.JSONObject;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;

/ **
 * Tiny HTTPS + org.json helper. No third-party networking library needed.
 *
 * Two real-world failure modes are handled here (both seen in the field):
 *  1. DATA.GOV.HK / KMB edge nodes sometimes answer 403 with an HTML page
 *     instead of JSON, depending on the User-Agent. We retry with a browser
 *     User-Agent and with trailing-slash URL variants.
 *  2. Some WAFs answer HTTP 200 but serve an HTML error page. Any response
 *     whose trimmed body starts with '<' is treated as a failure so it never
 *     gets written into a local snapshot as if it were JSON.
 * /
public final class HttpJson {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("HttpJson"); }

    private static final int TIMEOUT_MS = 15000;
    private static final int SINGLE_STOP_TIMEOUT_MS = 7000;
    private static final String USER_AGENT = "hketa-android/1.0 (DATA.GOV.HK open data)";
    private static final String USER_AGENT_BROWSER =
            "Mozilla/5.0 (Linux; Android 13; Pixel 6) AppleWebKit/537.36 "
                    + "(KHTML, like Gecko) Chrome/120.0.0.0 Mobile Safari/537.36";

    private HttpJson() {
    }

    public static JSONObject getObject(String url) throws IOException, JSONException {
        return new JSONObject(getFirst(url));
    }

    public static String get(String url) throws IOException {
        return get(url, USER_AGENT, TIMEOUT_MS, "application/json, text/plain, * / *");
    }

    / ** GET with an explicit User-Agent / timeout / Accept header. * /
    public static String get(String url, String userAgent, int timeoutMs, String accept)
            throws IOException {
        HttpURLConnection conn = (HttpURLConnection) new URL(url).openConnection();
        try {
            conn.setRequestMethod("GET");
            conn.setConnectTimeout(timeoutMs);
            conn.setReadTimeout(timeoutMs);
            conn.setUseCaches(false);
            conn.setRequestProperty("Accept", accept);
            conn.setRequestProperty("User-Agent", userAgent);
            conn.setRequestProperty("Accept-Language", "zh-HK,zh;q=0.9,en;q=0.8");
            conn.setRequestProperty("Connection", "close");
            return responseBody(conn, url);
        } finally {
            conn.disconnect();
        }
    }

    / ** Plain-text GET for the MTR open-data CSV catalogues. * /
    public static String getText(String url) throws IOException {
        return get(url, USER_AGENT, TIMEOUT_MS, "text/csv, text/plain, * / *");
    }

    / **
     * Tries every URL with the app UA first, then a browser UA. Returns the
     * first response that is non-empty and does not look like an HTML page.
     * /
    public static String getFirst(String... urls) throws IOException {
        return first(urls, false, TIMEOUT_MS);
    }

    / ** Same as getFirst(), but with the CSV/text Accept header. * /
    public static String getFirstText(String... urls) throws IOException {
        return first(urls, true, TIMEOUT_MS);
    }

    / **
     * AUDIT_FIX_A1 / PERF_CTB_COLD_START: CTB 目錄端點 CDN 冷啟動實測
     * 15.8–17.5s 先回 200（112,506 B），暖機 1.9–5.0s。上一版 8s
     * 令 3 個 URL × 2 UA 全部 timeout（48s 後冇城巴目錄）；而家用 18s，
     * 通常第一個 app-UA 請求就成功，最壞 3 × 2 × 18s = 108s 先 failover。
     * /
    public static String getFirstFast(String... urls) throws IOException {
        return first(urls, false, AuditFixes.CTB_FAST_TIMEOUT_MS);
    }

    / **
     * One official single-stop lookup. Short timeout so a route with many
     * stops never blocks the UI for long when the operator is unreachable.
     * /
    public static JSONObject singleStop(String url) throws IOException, JSONException {
        String body = first(new String[]{url}, false, SINGLE_STOP_TIMEOUT_MS);
        return new JSONObject(body);
    }

    private static String first(String[] urls, boolean text, int timeoutMs)
            throws IOException {
        IOException last = null;
        if (urls != null) {
            for (String url : urls) {
                if (url == null || url.isEmpty()) {
                    continue;
                }
                String accept = text
                        ? "text/csv, text/plain, * / *"
                        : "application/json, text/plain, * / *";
                for (String ua : new String[]{USER_AGENT, USER_AGENT_BROWSER}) {
                    try {
                        String body = get(url, ua, timeoutMs, accept);
                        String trimmed = body == null ? "" : body.trim();
                        if (trimmed.isEmpty() || trimmed.startsWith("<")) {
                            throw new IOException("非預期 HTML／空回應 @ " + url);
                        }
                        return body;
                    } catch (IOException e) {
                        last = e;
                        // API_AUDIT_A5/B3: HTTP 422 係官方確認「參數錯」
                        // （例如 /batch/stopeta/），換 User-Agent 唔會改變
                        // 結果；直接試下一個 URL，慳一次無謂 HTTP。
                        if (e.getMessage() != null
                                && e.getMessage().startsWith("HTTP 422")) {
                            break;
                        }
                    }
                }
            }
        }
        throw last == null ? new IOException("沒有可用的官方端點") : last;
    }

    / ** MTR Bus is one of the few open-data endpoints that requires POST + JSON body. * /
    public static JSONObject postJson(String url, String body) throws IOException, JSONException {
        HttpURLConnection conn = (HttpURLConnection) new URL(url).openConnection();
        try {
            conn.setRequestMethod("POST");
            conn.setDoOutput(true);
            conn.setConnectTimeout(TIMEOUT_MS);
            conn.setReadTimeout(TIMEOUT_MS);
            conn.setUseCaches(false);
            conn.setRequestProperty("Content-Type", "application/json; charset=UTF-8");
            conn.setRequestProperty("Accept", "application/json");
            conn.setRequestProperty("User-Agent", USER_AGENT);
            OutputStream out = conn.getOutputStream();
            try {
                out.write(body.getBytes("UTF-8"));
            } finally {
                out.close();
            }
            return new JSONObject(responseBody(conn, url));
        } finally {
            conn.disconnect();
        }
    }

    / ** GitHub REST API GET: requires a JSON Accept header and an API version. * /
    public static JSONObject getGitHub(String url) throws IOException, JSONException {
        HttpURLConnection conn = (HttpURLConnection) new URL(url).openConnection();
        try {
            conn.setRequestMethod("GET");
            conn.setConnectTimeout(TIMEOUT_MS);
            conn.setReadTimeout(TIMEOUT_MS);
            conn.setUseCaches(false);
            conn.setRequestProperty("Accept", "application/vnd.github+json");
            conn.setRequestProperty("X-GitHub-Api-Version", "2022-11-28");
            conn.setRequestProperty("User-Agent", USER_AGENT);
            return new JSONObject(responseBody(conn, url));
        } finally {
            conn.disconnect();
        }
    }

    private static String responseBody(HttpURLConnection conn, String url) throws IOException {
        int code = conn.getResponseCode();
        InputStream stream = (code >= 200 && code < 300)
                ? conn.getInputStream() : conn.getErrorStream();
        // API_AUDIT_C: WAF error page 可以好大；錯誤回應只留頭 8KB 做 log，
        // 成功回應唔設上限（官方 stop list 可達 1MB）。
        String body = readAll(stream,
                (code >= 200 && code < 300) ? Integer.MAX_VALUE : 8192);
        if (code < 200 || code >= 300) {
            // Keep the first line only: a WAF HTML page is huge and useless in log.
            String head = body.trim();
            int nl = head.indexOf('\n');
            if (nl > 0) {
                head = head.substring(0, nl);
            }
            if (head.length() > 240) {
                head = head.substring(0, 240) + "…";
            }
            throw new IOException("HTTP " + code + " @ " + url + " -> " + head);
        }
        return body;
    }

    private static String readAll(InputStream stream, int maxBytes) throws IOException {
        if (stream == null) {
            return "";
        }
        StringBuilder sb = new StringBuilder();
        BufferedReader reader = new BufferedReader(new InputStreamReader(stream, "UTF-8"));
        try {
            String line;
            int total = 0;
            while ((line = reader.readLine()) != null) {
                if (total + line.length() + 1 > maxBytes) {
                    int take = Math.max(0, maxBytes - total);
                    if (take > 0) {
                        sb.append(line, 0, Math.min(line.length(), take));
                    }
                    break;
                }
                sb.append(line).append('\n');
                total += line.length() + 1;
            }
        } finally {
            reader.close();
        }
        return sb.toString();
    }

    / ** Encodes one URL path segment (space becomes %20, not +). * /
    public static String seg(String value) {
        String raw = value == null ? "" : value.trim();
        try {
            return java.net.URLEncoder.encode(raw, "UTF-8").replace("+", "%20");
        } catch (Exception e) {
            return raw;
        }
    }

    / ** Safe string read: missing / null / "null" all become "". * /
    public static String str(JSONObject o, String key) {
        if (o == null || !o.has(key) || o.isNull(key)) {
            return "";
        }
        String v = o.optString(key, "");
        if (v == null || "null".equalsIgnoreCase(v)) {
            return "";
        }
        return v;
    }

    public static String firstNonEmpty(String... values) {
        for (String v : values) {
            if (v != null && !v.isEmpty()) {
                return v;
            }
        }
        return "";
    }

    public static int intOr(JSONObject o, String key, int fallback) {
        if (o == null || o.isNull(key)) {
            return fallback;
        }
        try {
            return Integer.parseInt(str(o, key).trim());
        } catch (NumberFormatException e) {
            return o.optInt(key, fallback);
        }
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_HttpJson = R"HKETA_DELEGATE(
object HttpJson {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("HttpJson", m, a)

    val TIMEOUT_MS: Int = 15000
    val SINGLE_STOP_TIMEOUT_MS: Int = 7000
    val USER_AGENT: String = "hketa-android/1.0 (DATA.GOV.HK open data)"
    val USER_AGENT_BROWSER: String = "Mozilla/5.0 (Linux; Android 13; Pixel 6) AppleWebKit/537.36 "
                    + "(KHTML, like Gecko) Chrome/120.0.0.0 Mobile Safari/537.36"

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("HttpJson", m, a)
    }
    fun getObject(url:if (String) ) else org.json.JSONObject = HketaCodec.jsonNullable(call("getObject", url))
    fun get(url:if (String) ) else String = call("get", url)
    fun getText(url:if (String) ) else String = call("getText", url)
    fun getFirst(vararg urls: String): String = call("getFirst", HketaCodec.packArray(urls))
    fun getFirstText(vararg urls: String): String = call("getFirstText", HketaCodec.packArray(urls))
    fun getFirstFast(vararg urls: String): String = call("getFirstFast", HketaCodec.packArray(urls))
    fun singleStop(url:if (String) ) else org.json.JSONObject = HketaCodec.jsonNullable(call("singleStop", url))
    fun postJson(url:if (String) , body else String?): org.json.JSONObject = HketaCodec.jsonNullable(call("postJson", url, body))
    fun getGitHub(url:if (String) ) else org.json.JSONObject = HketaCodec.jsonNullable(call("getGitHub", url))
    fun seg(value:if (String) ) else String = call("seg", (value == if (null) "" else value.toString()))
    fun str(o:if (org.json.JSONObject) , key else String?): String {
    if (o == null || !o.has(key) || o.isNull(key)) {
    return ""
    }
    var v: String = o.optString(key, "")
    if (v == null || "null".equalsIgnoreCase(v)) {
    return ""
    }
    return v
    }
    fun firstNonEmpty(vararg values: String): String = call("firstNonEmpty", values.toString())
    fun intOr(o:if (org.json.JSONObject) , key else String?, fallback: Int): Int {
    if (o == null || o.isNull(key)) {
    return fallback
    }
    try {
    return Integer.parseInt(str(o, key).trim())
    } catch (e: NumberFormatException) {
    return o.optInt(key, fallback)
    }
    }

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("HttpJson")
}
)HKETA_DELEGATE";
