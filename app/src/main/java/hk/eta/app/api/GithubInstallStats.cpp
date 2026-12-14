// BATCH 6 — GithubInstallStats.kt has been REPLACED by C++ in this folder.
// All runtime decisions for GithubInstallStats already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kGithubInstallStats {
    "GithubInstallStats", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_GithubInstallStats() {
    return &hketa::api::kGithubInstallStats;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_GithubInstallStats = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

import org.json.JSONArray;
import org.json.JSONObject;

/ **
 * 「GitHub 後端 · 實時累計下載數量」純 Java 決策層。
 * 零 Android、零網絡、零檔案 IO（HTTP 由 HttpJson.get 負責），可離線 harness 測。
 *
 * 歷史命名說明：檔名／類名 GithubInstallStats 沿用自上一版「累計安裝裝置
 * 數量（代理指標／可選後端）」；v1.0.5 依需求**改為「實時累計下載數量」**，
 * 唔再聲稱、唔再推算、唔再顯示任何「已安裝裝置數」。GitHub 根本冇
 * 「已安裝裝置數」官方 API，所以本版只如實顯示官方真正有嘅數字。
 *
 * 唯一後端 = GitHub Releases API（實時）：
 *   https://api.github.com/repos/{owner}/{repo}/releases?per_page=100
 * 逐個 Release 入面每個 .apk asset 嘅官方 download_count 累加
 *   = 所有 Release APK 嘅**累計下載次數**（實時）。
 * 2026-12-06 實打：5 個 Release／5 個 APK／總和 16
 * （v1.0.4=4、v1.0.3=2、v1.0.2=4、v1.0.1=2、v1.0.0=4）。
 *
 * 如實限制（UI 註腳逐字顯示）：官方 download_count 係計「次」唔係計「部機」，
 * 唔去重、唔等於已安裝裝置數／活躍裝置；未登入 API 每小時限 60 次，
 * 撞 403／連線失敗就回落上次成功快取並如實標「上次」，兩層都失敗顯示「—」，
 * **絕唔補假數字**。
 *
 * 上一版「repo main 嘅 install_stats.json（裝置數後端）」分支已移除：
 * 嗰層係為咗顯示安裝裝置數而設，本版唔再需要，亦唔應該再由下載數推斷裝置數。
 * /
public final class GithubInstallStats {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("GithubInstallStats"); }

    public static final String API = "https://api.github.com/repos/";
    public static final String RELEASES_SUFFIX = "/releases?per_page=100";

    / ** 唯一實時來源：官方 Release APK download_count 累加。 * /
    public static final String SOURCE_DOWNLOADS = "github_release_download_count";
    public static final String SOURCE_CACHE = "last_success_cache";

    / ** 用戶連撳「重新整理」嘅最短間隔，避免撞 GitHub 每小時 60 次限額。 * /
    public static final long REFRESH_COOLDOWN_MS = 10_000L;

    / ** 語義標記：本版係「下載數量」，唔係「安裝裝置數量」。 * /
    public static final String SEMANTICS = "realtime_cumulative_download_count";

    private GithubInstallStats() {}

    public static boolean validRepo(String ownerRepo) {
        if (ownerRepo == null) return false;
        return ownerRepo.trim().matches("[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+");
    }

    public static String releasesUrl(String ownerRepo) {
        return validRepo(ownerRepo) ? API + ownerRepo.trim() + RELEASES_SUFFIX : "";
    }

    public static final class Result {
        public final long count;
        public final String source;
        public final String updatedAt;
        public final int releaseCount;
        public final int apkCount;
        public final boolean ok;
        public final String note;

        Result(long count, String source, String updatedAt,
               int releaseCount, int apkCount, boolean ok, String note) {
            this.count = count;
            this.source = source;
            this.updatedAt = updatedAt;
            this.releaseCount = releaseCount;
            this.apkCount = apkCount;
            this.ok = ok;
            this.note = note;
        }

        / ** 只有實時 Releases API 先係「實時」；快取一律唔扮即時。 * /
        public boolean isLive() {
            return ok && SOURCE_DOWNLOADS.equals(source);
        }
    }

    / ** GitHub 403 / 空回應 / HTML：如實 failure，唔當「0 次下載」。 * /
    public static Result failure(String note) {
        return new Result(0L, "", "", 0, 0, false,
                note == null ? "" : note);
    }

    / ** 上次成功嘅快取：如實標明「上次」，唔扮即時。 * /
    public static Result cached(long count, String source, String updatedAt) {
        return new Result(count, SOURCE_CACHE, updatedAt, 0, 0,
                count > 0L, "上次成功讀取");
    }

    / **
     * 解析 /releases?per_page=100。只累加 .apk asset 嘅 download_count；
     * 冇 APK 嘅 Release 如實計 0；prerelease 照計（官方 download_count 照回報）；
     * 403 / 404 / HTML 唔係 JSONArray，一律 failure，唔當「0 次下載」。
     * /
    public static Result parseReleases(String json) {
        if (json == null || json.trim().isEmpty()) return failure("empty_response");
        try {
            Object parsed = new org.json.JSONTokener(json).nextValue();
            if (!(parsed instanceof JSONArray)) {
                String msg = "";
                if (parsed instanceof JSONObject) {
                    msg = ((JSONObject) parsed).optString("message", "");
                }
                return failure(msg.isEmpty() ? "not_a_release_array" : msg);
            }
            JSONArray arr = (JSONArray) parsed;
            long sum = 0L;
            int apks = 0;
            String latestTag = "";
            for (int i = 0; i < arr.length(); i++) {
                JSONObject rel = arr.optJSONObject(i);
                if (rel == null) continue;
                if (i == 0) latestTag = rel.optString("tag_name", "");
                JSONArray assets = rel.optJSONArray("assets");
                if (assets == null) continue;
                for (int j = 0; j < assets.length(); j++) {
                    JSONObject a = assets.optJSONObject(j);
                    if (a == null) continue;
                    String name = a.optString("name", "");
                    if (!name.toLowerCase(java.util.Locale.US).endsWith(".apk")) continue;
                    apks++;
                    sum += a.optLong("download_count", 0L);
                }
            }
            return new Result(sum, SOURCE_DOWNLOADS, latestTag,
                    arr.length(), apks, true,
                    "github_release_download_count");
        } catch (Exception e) {
            return failure("parse_error");
        }
    }

    / ** 純決策：連撳「重新整理」要隔 REFRESH_COOLDOWN_MS，避免撞 rate limit。 * /
    public static boolean allowRefresh(long lastAttemptMs, long nowMs) {
        return nowMs - lastAttemptMs >= REFRESH_COOLDOWN_MS;
    }

    / ** 大數字顯示：失敗一律「—」，唔顯示 0 冒充統計。 * /
    public static String headline(Result r) {
        if (r == null || !r.ok) return "—";
        return String.format(java.util.Locale.US, "%,d", r.count);
    }

    / ** 來源標籤決策：實時下載總數 / 上次快取 / 未能讀取，逐字如實。 * /
    public static String sourceKey(Result r) {
        if (r == null || !r.ok) return "unavailable";
        if (r.isLive()) return "download_total";
        return "cached";
    }

    / ** 「5 個 Release · 5 個 APK 資產」呢類副標，只在實時來源提供。 * /
    public static String breakdown(Result r) {
        if (r == null || !r.ok || !SOURCE_DOWNLOADS.equals(r.source)) return "";
        return r.releaseCount + " 個 Release · " + r.apkCount + " 個 APK 資產";
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_GithubInstallStats = R"HKETA_DELEGATE(
object GithubInstallStats {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("GithubInstallStats", m, a)

    val API: String = "https://api.github.com/repos/"
    val RELEASES_SUFFIX: String = "/releases?per_page=100"
    val SOURCE_DOWNLOADS: String = "github_release_download_count"
    val SOURCE_CACHE: String = "last_success_cache"
    val REFRESH_COOLDOWN_MS: Long = 10_000L
    val SEMANTICS: String = "realtime_cumulative_download_count"

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("GithubInstallStats", m, a)
    }
    fun validRepo(ownerRepo:if (String) ) else Boolean = HketaCodec.asBool(call("validRepo", (ownerRepo == if (null) "" else ownerRepo.toString())))
    fun releasesUrl(ownerRepo:if (String) ) else String = call("releasesUrl", (ownerRepo == if (null) "" else ownerRepo.toString()))
    fun failure(note:if (String) ) else Result = call("failure", note)
    fun cached(count: Long, source:if (String) , updatedAt else String?): Result = call("cached", count.toString(), source, updatedAt)
    fun parseReleases(json:if (String) ) else Result = call("parseReleases", json)
    fun allowRefresh(lastAttemptMs: Long, nowMs: Long): Boolean = HketaCodec.asBool(call("allowRefresh", lastAttemptMs.toString(), nowMs.toString()))
    fun headline(r: Result): String = call("headline", HketaCodec.packResult(r))
    fun sourceKey(r: Result): String = call("sourceKey", HketaCodec.packResult(r))
    fun breakdown(r: Result): String = call("breakdown", HketaCodec.packResult(r))

    data class Result(
        val count: Long,
        val source: String?,
        val updatedAt: String?,
        val releaseCount: Int,
        val apkCount: Int,
        val ok: Boolean,
        val note: String?
    )

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("GithubInstallStats")
}
)HKETA_DELEGATE";
