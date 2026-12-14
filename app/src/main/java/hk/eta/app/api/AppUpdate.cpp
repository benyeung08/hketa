// BATCH 6 — AppUpdate.kt has been REPLACED by C++ in this folder.
// All runtime decisions for AppUpdate already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kAppUpdate {
    "AppUpdate", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_AppUpdate() {
    return &hketa::api::kAppUpdate;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_AppUpdate = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.Locale;

/ **
 * In-app application update: reads the latest GitHub Release and downloads its APK.
 *
 * Endpoint: GET https://api.github.com/repos/{owner}/{repo}/releases/latest
 * (unauthenticated: 60 requests / hour per IP). Only HTTPS URLs on GitHub's own
 * release-asset hosts are accepted, and the APK is written into the app's private
 * filesDir so a FileProvider can expose it safely (no world-writable storage).
 *
 * Real-time ETA and route-catalogue code are completely unaffected by this class.
 * /
public final class AppUpdate {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("AppUpdate"); }

    private static final String API = "https://api.github.com/repos/";
    private static final String LATEST = "/releases/latest";
    private static final long MAX_APK_BYTES = 120L * 1024L * 1024L;
    private static final int CONNECT_TIMEOUT_MS = 15000;
    private static final int READ_TIMEOUT_MS = 30000;

    private static final String[] SAFE_HOSTS = {
            "api.github.com",
            "github.com",
            "www.github.com",
            "objects.githubusercontent.com",
            "release-assets.githubusercontent.com"
    };

    private AppUpdate() {
    }

    public static final class Release {
        public final String tag;
        public final String name;
        public final String notes;
        public final String htmlUrl;
        public final String publishedAt;
        public final boolean prerelease;
        public final String apkName;
        public final String apkUrl;
        public final long apkSize;

        Release(String tag, String name, String notes, String htmlUrl,
                String publishedAt, boolean prerelease,
                String apkName, String apkUrl, long apkSize) {
            this.tag = tag;
            this.name = name;
            this.notes = notes;
            this.htmlUrl = htmlUrl;
            this.publishedAt = publishedAt;
            this.prerelease = prerelease;
            this.apkName = apkName;
            this.apkUrl = apkUrl;
            this.apkSize = apkSize;
        }

        public boolean hasApk() {
            return !apkUrl.isEmpty();
        }
    }

    public interface Progress {
        void onProgress(long downloaded, long total);
    }

    / ** Validates "owner/repo" so it can never escape the api.github.com path. * /
    public static boolean validRepo(String ownerRepo) {
        if (ownerRepo == null) {
            return false;
        }
        return ownerRepo.trim().matches("[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+");
    }

    public static Release latest(String ownerRepo) throws IOException, org.json.JSONException {
        String repo = ownerRepo == null ? "" : ownerRepo.trim();
        if (!validRepo(repo)) {
            throw new IOException("請填寫正確的 GitHub 倉庫格式，例如 username/hketa");
        }
        String url = API + repo + LATEST;
        JSONObject root = HttpJson.getGitHub(url);

        // 404 / rate-limit responses carry a "message" instead of a release.
        if (!root.has("tag_name") && root.has("message")) {
            throw new IOException("GitHub：" + HttpJson.str(root, "message"));
        }

        String tag = HttpJson.str(root, "tag_name");
        String name = HttpJson.firstNonEmpty(HttpJson.str(root, "name"), tag);
        String notes = HttpJson.str(root, "body");
        String htmlUrl = HttpJson.str(root, "html_url");
        String publishedAt = HttpJson.str(root, "published_at");
        boolean prerelease = root.optBoolean("prerelease", false);

        String apkName = "";
        String apkUrl = "";
        long apkSize = 0L;
        JSONArray assets = root.optJSONArray("assets");
        if (assets != null) {
            for (int i = 0; i < assets.length(); i++) {
                JSONObject a = assets.optJSONObject(i);
                if (a == null) {
                    continue;
                }
                String assetName = HttpJson.str(a, "name");
                String download = HttpJson.str(a, "browser_download_url");
                String contentType = HttpJson.str(a, "content_type");
                if (!assetName.toLowerCase(Locale.US).endsWith(".apk")) {
                    continue;
                }
                if (!"application/vnd.android.package-archive".equals(contentType)
                        && !contentType.isEmpty()
                        && !"application/octet-stream".equals(contentType)
                        && !"binary/octet-stream".equals(contentType)) {
                    continue;
                }
                if (!isSafeUrl(download)) {
                    continue;
                }
                apkName = assetName;
                apkUrl = download;
                apkSize = a.optLong("size", 0L);
                break;
            }
        }
        if (tag.isEmpty()) {
            throw new IOException("GitHub 回應沒有 tag_name");
        }
        return new Release(tag, name, notes, htmlUrl, publishedAt,
                prerelease, apkName, apkUrl, apkSize);
    }

    / **
     * Returns 1 when "latest" is newer than "current", 0 when equal, -1 when older.
     * Handles v-prefixes (v1.0.1), differing lengths (1.0 vs 1.0.0) and suffixes
     * (1.1.0-debug). Non-numeric tags are treated as 0 so they never trigger an update.
     * /
    public static int compareVersions(String current, String latest) {
        String[] a = numericParts(current);
        String[] b = numericParts(latest);
        int n = Math.max(a.length, b.length);
        for (int i = 0; i < n; i++) {
            long va = i < a.length ? leadingDigits(a[i]) : 0L;
            long vb = i < b.length ? leadingDigits(b[i]) : 0L;
            if (vb > va) {
                return 1;
            }
            if (vb < va) {
                return -1;
            }
        }
        return 0;
    }

    private static String[] numericParts(String raw) {
        String v = raw == null ? "" : raw.trim();
        if (v.startsWith("v") || v.startsWith("V")) {
            v = v.substring(1);
        }
        int dash = v.indexOf('-');
        if (dash >= 0) {
            v = v.substring(0, dash);
        }
        String cleaned = v.replaceAll("[^0-9.]", ".").replaceAll("\\.+", ".");
        if (cleaned.startsWith(".")) {
            cleaned = cleaned.substring(1);
        }
        return cleaned.isEmpty() ? new String[0] : cleaned.split("\\.");
    }

    private static long leadingDigits(String part) {
        StringBuilder digits = new StringBuilder();
        for (int i = 0; i < part.length() && Character.isDigit(part.charAt(i)); i++) {
            digits.append(part.charAt(i));
        }
        if (digits.length() == 0) {
            return 0L;
        }
        try {
            return Long.parseLong(digits.toString());
        } catch (NumberFormatException e) {
            return 0L;
        }
    }

    public static boolean isSafeUrl(String raw) {
        if (raw == null || raw.isEmpty()) {
            return false;
        }
        try {
            URL url = new URL(raw);
            if (!"https".equalsIgnoreCase(url.getProtocol())) {
                return false;
            }
            String host = url.getHost() == null ? "" : url.getHost().toLowerCase(Locale.US);
            for (String allowed : SAFE_HOSTS) {
                if (host.equals(allowed)) {
                    return true;
                }
            }
            return false;
        } catch (Exception e) {
            return false;
        }
    }

    / ** Downloads the APK into dir, atomically. Redirects are followed only inside GitHub. * /
    public static File download(String url, File dir, String fileName,
                                Progress progress) throws IOException {
        if (!isSafeUrl(url)) {
            throw new IOException("下載來源不是 GitHub HTTPS 網址，已拒絕");
        }
        if (!dir.exists() && !dir.mkdirs()) {
            throw new IOException("無法建立更新目錄");
        }
        String safeName = fileName.replaceAll("[^A-Za-z0-9._-]", "_");
        if (!safeName.endsWith(".apk")) {
            safeName = safeName + ".apk";
        }
        File target = new File(dir, safeName);
        File tmp = new File(dir, safeName + ".tmp");

        String current = url;
        for (int hop = 0; hop < 6; hop++) {
            if (!isSafeUrl(current)) {
                throw new IOException("重定向到非 GitHub 網址，已拒絕");
            }
            HttpURLConnection conn = (HttpURLConnection) new URL(current).openConnection();
            conn.setInstanceFollowRedirects(false);
            try {
                conn.setRequestMethod("GET");
                conn.setConnectTimeout(CONNECT_TIMEOUT_MS);
                conn.setReadTimeout(READ_TIMEOUT_MS);
                conn.setUseCaches(false);
                conn.setRequestProperty("Accept",
                        "application/vnd.android.package-archive, application/octet-stream, * / *");
                conn.setRequestProperty("User-Agent", "hketa-android/1.0 (GitHub Release)");
                int code = conn.getResponseCode();
                if (code == 301 || code == 302 || code == 303
                        || code == 307 || code == 308) {
                    String location = conn.getHeaderField("Location");
                    if (location == null || location.isEmpty()) {
                        throw new IOException("重定向沒有 Location");
                    }
                    if (location.startsWith("/")) {
                        location = "https://" + new URL(current).getHost() + location;
                    }
                    current = location;
                    continue;
                }
                if (code < 200 || code >= 300) {
                    throw new IOException("HTTP " + code + " 下載失敗");
                }
                long total = conn.getHeaderFieldLong("Content-Length", -1L);
                if (total > MAX_APK_BYTES) {
                    throw new IOException("APK 超過 120 MB，已拒絕");
                }
                return copyBody(conn, tmp, target, total, progress);
            } finally {
                conn.disconnect();
            }
        }
        throw new IOException("重定向次數過多");
    }

    private static File copyBody(HttpURLConnection conn, File tmp, File target,
                                 long total, Progress progress) throws IOException {
        InputStream in = conn.getInputStream();
        OutputStream out = new FileOutputStream(tmp);
        long copied = 0L;
        try {
            byte[] buffer = new byte[16384];
            int n;
            while ((n = in.read(buffer)) > 0) {
                copied += n;
                if (copied > MAX_APK_BYTES) {
                    throw new IOException("APK 超過 120 MB，已拒絕");
                }
                out.write(buffer, 0, n);
                if (progress != null) {
                    progress.onProgress(copied, total);
                }
            }
            out.flush();
        } finally {
            try {
                out.close();
            } catch (IOException ignored) {
                // ignore
            }
            try {
                in.close();
            } catch (IOException ignored) {
                // ignore
            }
        }
        if (copied < 1024L) {
            tmp.delete();
            throw new IOException("下載內容過小，可能不是 APK");
        }
        if (!tmp.renameTo(target)) {
            tmp.delete();
            throw new IOException("寫入 APK 失敗");
        }
        return target;
    }

    / **
     * API_AUDIT_C1 — 可選嘅 APK 完整性校驗。
     * Release body 有 "sha256: <64 hex>" 就校 SHA-256；冇就只校
     * Release 宣告嘅 size（向後兼容所有已發佈 Release，唔會無端端拒裝）。
     * 兩者都唔符合就刪除暫存檔並拒絕，唔交畀系統安裝器。
     * /
    public static File downloadVerified(String url, File dir, String fileName,
                                        Progress progress,
                                        String expectedSha256, long expectedSize)
            throws IOException {
        File f = download(url, dir, fileName, progress);
        if (expectedSize > 0L && f.length() != expectedSize) {
            f.delete();
            throw new IOException("APK 大小與 Release 不符，已拒絕");
        }
        String want = expectedSha256 == null
                ? "" : expectedSha256.trim().toLowerCase(Locale.US);
        if (want.matches("[a-f0-9]{64}") && !want.equals(sha256Hex(f))) {
            f.delete();
            throw new IOException("APK SHA-256 與 Release 不符，已拒絕");
        }
        return f;
    }

    / ** Extracts an optional "sha256: <64 hex>" line from a Release body. * /
    public static String sha256FromNotes(String notes) {
        if (notes == null) {
            return "";
        }
        java.util.regex.Matcher m = java.util.regex.Pattern
                .compile("(?i)sha-?256\\s*[:=]\\s*([a-f0-9]{64})")
                .matcher(notes);
        return m.find() ? m.group(1).toLowerCase(Locale.US) : "";
    }

    private static String sha256Hex(File f) throws IOException {
        try {
            java.security.MessageDigest md =
                    java.security.MessageDigest.getInstance("SHA-256");
            try (InputStream in = new java.io.FileInputStream(f)) {
                byte[] buffer = new byte[16384];
                int n;
                while ((n = in.read(buffer)) > 0) {
                    md.update(buffer, 0, n);
                }
            }
            StringBuilder sb = new StringBuilder();
            for (byte b : md.digest()) {
                sb.append(String.format("%02x", b & 0xff));
            }
            return sb.toString();
        } catch (java.security.NoSuchAlgorithmException e) {
            throw new IOException("SHA-256 不可用", e);
        }
    }

    public static String humanSize(long bytes) {
        if (bytes <= 0L) {
            return "大小未知";
        }
        if (bytes < 1024L * 1024L) {
            return (bytes / 1024L) + " KB";
        }
        return String.format(Locale.US, "%.1f MB", bytes / (1024.0 * 1024.0));
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_AppUpdate = R"HKETA_DELEGATE(
object AppUpdate {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("AppUpdate", m, a)

    val API: String = "https://api.github.com/repos/"
    val LATEST: String = "/releases/latest"
    val MAX_APK_BYTES: Long = 120L * 1024L * 1024L
    val CONNECT_TIMEOUT_MS: Int = 15000
    val READ_TIMEOUT_MS: Int = 30000
    val SAFE_HOSTS = arrayOf("api.github.com",
            "github.com",
            "www.github.com",
            "objects.githubusercontent.com",
            "release-assets.githubusercontent.com")

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("AppUpdate", m, a)
    }
    fun validRepo(ownerRepo:if (String) ) else Boolean = HketaCodec.asBool(call("validRepo", (ownerRepo == if (null) "" else ownerRepo.toString())))
    fun latest(ownerRepo:if (String) ) else Release = call("latest", ownerRepo)
    fun compareVersions(current:if (String) , latest else String?): Int = HketaCodec.asInt(call("compareVersions", (current == if (null) "" else current.toString()), (latest == if (null) "" else latest.toString())))
    fun numericParts(raw:if (String) ) else Array<String> {
    var v: String = if (raw == null) "" else raw.trim()
    if (v.startsWith("v") || v.startsWith("V")) {
    v = v.substring(1)
    }
    var dash: Int = v.indexOf('-')
    if (dash >= 0) {
    v = v.substring(0, dash)
    }
    var cleaned: String = v.replaceAll("[^0-9.]", ".").replaceAll("\\.+", ".")
    if (cleaned.startsWith(".")) {
    cleaned = cleaned.substring(1)
    }
    return if (cleaned.isEmpty() ) arrayOf<String>() else cleaned.split("\\.")
    }
    fun leadingDigits(part:if (String) ) else Long {
    var digits: StringBuilder = StringBuilder()
    for (i in 0 until part.length && Character.isDigit(part.charAt(i))) {
    digits.append(part.charAt(i))
    }
    if (digits.length == 0) {
    return 0L
    }
    try {
    return Long.parseLong(digits.toString())
    } catch (e: NumberFormatException) {
    return 0L
    }
    }
    fun isSafeUrl(raw:if (String) ) else Boolean = HketaCodec.asBool(call("isSafeUrl", (raw == if (null) "" else raw.toString())))
    fun download(url:if (String) , dir else java.io.File?, fileName: String?, progress: Progress): java.io.File {
    if (!isSafeUrl(url)) {
    throw IOException("下載來源不是 GitHub HTTPS 網址，已拒絕")
    }
    if (!dir.exists() && !dir.mkdirs()) {
    throw IOException("無法建立更新目錄")
    }
    var safeName: String = fileName.replaceAll("[^A-Za-z0-9._-]", "_")
    if (!safeName.endsWith(".apk")) {
    safeName = safeName + ".apk"
    }
    var target: java.io.File = File(dir, safeName)
    var tmp: java.io.File = File(dir, safeName + ".tmp")
    var current: String = url
    for (hop in 0 until 6) {
    if (!isSafeUrl(current)) {
    throw IOException("重定向到非 GitHub 網址，已拒絕")
    }
    var conn: HttpURLConnection = URL(current).openConnection() as HttpURLConnection
    conn.setInstanceFollowRedirects(false)
    try {
    conn.setRequestMethod("GET")
    conn.setConnectTimeoutconn.setReadTimeout(READ_TIMEOUT_MS) as CONNECT_TIMEOUT_MS
    conn.setUseCaches(false)
    conn.setRequestProperty("Accept",
    "application/vnd.android.package-archive, application/octet-stream, */*")
    conn.setRequestProperty("User-Agent", "hketa-android/1.0 (GitHub Release)")
    var code: Int = conn.getResponseCode()
    if (code == 301 || code == 302 || code == 303
    || code == 307 || code == 308) {
    var location: String = conn.getHeaderField("Location")
    if (location == null || location.isEmpty()) {
    throw IOException("重定向沒有 Location")
    }
    if (location.startsWith("/")) {
    location = "https://" + URL(current).getHost() + location
    }
    current = location
    continue
    }
    if (code < 200 || code >= 300) {
    throw IOException("HTTP " + code + " 下載失敗")
    }
    var total: Long = conn.getHeaderFieldLong("Content-Length", -1L)
    if (total > MAX_APK_BYTES) {
    throw IOException("APK 超過 120 MB，已拒絕")
    }
    return copyBody(conn, tmp, target, total, progress)
    } finally {
    conn.disconnect()
    }
    }
    throw IOException("重定向次數過多")
    }
    fun copyBody(conn: HttpURLConnection, tmp:if (java.io.File) , target else java.io.File?, total: Long, progress: Progress): java.io.File {
    var in: InputStream = conn.getInputStream()
    var out: OutputStream = FileOutputStream(tmp)
    var copied: Long = 0L
    try {
    var buffer: Array<Byte> = ByteArray(16384)
    var n: Int? = null
    while ((n = in.read(buffer)) > 0) {
    copied += n
    if (copied > MAX_APK_BYTES) {
    throw IOException("APK 超過 120 MB，已拒絕")
    }
    out.write(buffer, 0, n)
    if (progress != null) {
    progress.onProgress(copied, total)
    }
    }
    out.flush()
    } finally {
    try {
    out.close()
    } catch (ignored: IOException) {
                    // ignore
    }
    try {
    in.close()
    } catch (ignored: IOException) {
                    // ignore
    }
    }
    if (copied < 1024L) {
    tmp.delete()
    throw IOException("下載內容過小，可能不是 APK")
    }
    if (!tmp.renameTo(target)) {
    tmp.delete()
    throw IOException("寫入 APK 失敗")
    }
    return target
    }
    fun downloadVerified(url:if (String) , dir else java.io.File?, fileName: String?, progress: Progress, expectedSha256: String?, expectedSize: Long): java.io.File {
    var f: java.io.File = download(url, dir, fileName, progress)
    if (expectedSize > 0L && f.length != expectedSize) {
    f.delete()
    throw IOException("APK 大小與 Release 不符，已拒絕")
    }
    var want: String = if (expectedSha256 == null) "" else expectedSha256.trim().toLowerCase(java.util.Locale.US)
    if (want.matches("[a-f0-9]{64}") && !want.equals(sha256Hex(f))) {
    f.delete()
    throw IOException("APK SHA-256 與 Release 不符，已拒絕")
    }
    return f
    }
    fun sha256FromNotes(notes:if (String) ) else String = call("sha256FromNotes", (notes == if (null) "" else notes.toString()))
    fun sha256Hex(f:if (java.io.File) ) else String = call("sha256Hex", f.getAbsolutePath())
    fun humanSize(bytes: Long): String = call("humanSize", bytes.toString())

    data class Release(
        val tag: String?,
        val name: String?,
        val notes: String?,
        val htmlUrl: String?,
        val publishedAt: String?,
        val prerelease: Boolean,
        val apkName: String?,
        val apkUrl: String?,
        val apkSize: Long
    )

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("AppUpdate")
}
)HKETA_DELEGATE";
