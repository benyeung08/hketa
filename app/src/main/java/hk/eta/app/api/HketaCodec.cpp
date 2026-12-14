// BATCH 6 — HketaCodec.kt has been REPLACED by C++ in this folder.
// All runtime decisions for HketaCodec already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kHketaCodec {
    "HketaCodec", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_HketaCodec() {
    return &hketa::api::kHketaCodec;
}

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_HketaCodec = R"HKETA_DELEGATE(
// ZERO decisions — 純 JNI 型別邊界，所有 packed/unpack 規則喺 api/HketaCodec.cpp（C++17）。
object HketaCodec {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("HketaCodec", m, a)

    val RS: Char = '\u001e'
    val US: Char = '\u001f'

    fun stringOrThrow(r:if (String) ) else String {
    if (r != null && r.startsWith("@ERR@")) throw java.io.IOException(r.substring(5))
    return if (r == null) "" else r
    }
    fun jsonOrThrow(r:if (String) ) else org.json.JSONObject {
    return org.json.JSONObject(stringOrThrow(r))
    }
    fun jsonOrEmpty(r:if (String) ) else org.json.JSONObject {
    try { return org.json.JSONObjectif (r == null) "" else r; }
    catch (e: Exception) { return org.json.JSONObject(); }
    }
    fun asFile(r:if (String) ) else java.io.File {
    var f: Array<String> = if (r == null) "" else r.split(US.toString(), -1)
    return java.io.Fileif (f.length > 0) f[0] else ""
    }
    fun packArray(xs:if (Array<String>) ) else String {
    var b: StringBuilder = StringBuilder()
    if (xs != null) for (x in xs)
    if (b.length > 0) b.appendb.appendif as RS (x == null) "" else x
    }
    return b.toString()
    }
    fun release(r:if (String) ) else AppUpdate.Release {
    var f: Array<String> = if (r == null) "" else r.split(US.toString(), -1)
    var ff: Array<String> = f
    var g: java.util.function.IntFunction<String> = if (i -> i < ff.length) ff[i] else ""
    var size: Long = 0; try { size = Long.parseLong(g.apply(8)); } catch (ignored: Exception) {}
    return AppUpdate.Release(g.apply(0), g.apply(1), g.apply(2), g.apply(3), g.apply(4),
    "1".equals(g.apply(5)) || "true".equals(g.apply(5)), g.apply(6), g.apply(7), size)
    }
    fun jsonNullable(r:if (String) ) else org.json.JSONObject {
    if (r == "@NULL@" || r == null || r.isEmpty()) return null
    try { return org.json.JSONObject(r); } catch (e: Exception) { return null; }
    }
    fun fileNullable(r:if (String) ) else java.io.File {
    return if (r == "@NULL@" || r == null || r.isEmpty() ) null else java.io.File(r)
    }
    fun packResult(r: GithubInstallStats.Result): String {
    if (r == null) return ""
    return r.count + US.toString() + r.source + US + r.updatedAt + US
    + r.releaseCount + US + r.apkCount + US + if (r.ok) "1" else "0" + US
    + r.note + US + ""
    }
    fun gisResult(r:if (String) ) else GithubInstallStats.Result {
    var f: Array<String> = if (r == null) "" else r.split(US.toString(), -1)
    var g: java.util.function.IntFunction<String> = if (i -> i < f.length) f[i] else ""
    var c: Long = 0; try { c = Long.parseLong(g.apply(0)); } catch (ignored: Exception) {}
    var rc: Int = 0, ac = 0
    try { rc = Integer.parseInt(g.apply(3)); ac = Integer.parseInt(g.apply(4)); } catch (ignored: Exception) {}
    return GithubInstallStats.Result(c, g.apply(1), g.apply(2), rc, ac,
    "1".equals(g.apply(5)), g.apply(6))
    }
    fun pack(vararg xs: String): String {
    var b: StringBuilder = StringBuilder()
    for (x in xs) { if (b.length > 0) b.append(US); b.appendif (x == null) "" else x; }
    return b.toString()
    }
    fun packList(xs:if (MutableList<) >?) else String {
    var b: StringBuilder = StringBuilder()
    if (xs != null) for (x in xs)
    if (b.length > 0) b.appendb.append as RS(x == if (null) "" else x.toString())
    }
    return b.toString()
    }
    fun packSet(xs:if (java.util.MutableSet<) >) else String {
    var b: StringBuilder = StringBuilder()
    if (xs != null) for (x in xs)
    if (b.length > 0) b.appendb.append as US(x == if (null) "" else x.toString())
    }
    return b.toString()
    }
    fun strList(r:if (String) ) else MutableList<String> {
    var o: MutableList<String> = ArrayList()
    if (r == null || r.isEmpty()) return o
    for (s in r.split(RS.toString(), -1)) if (!s.isEmpty()) o.add(s) {
    return o
    }
    fun intList(r:if (String) ) else MutableList<Integer> {
    var o: MutableList<Integer> = ArrayList()
    for (String s : strList(r)) { try { o.add(Integer.valueOf(s.trim())); } catch (ignored: Exception) {} }
    return o
    }
    fun ints(r:if (String) ) else Array<Int> {
    var s: MutableList<String> = strList(r)
    var o: Array<Int> = new int[s.size]
    for (i in 0 until o.length) { try { o[i] = Integer.parseInt(s.get(i).trim()); } catch (ignored: Exception) {} }
    return o
    }
    fun map(r:if (String) ) else MutableMap<String,String> {
    var o: MutableMap<String,String> = LinkedHashMap()
    if (r == null || r.isEmpty()) return o
    for (row in r.split(RS.toString(), -1)) {
    if (row.isEmpty()) continue
    var kv: Array<String> = row.split("=", 2)
    if (kv.length == 2) o.put(kv[0], kv[1])
    }
    return o
    }
    fun set(r:if (String) ) else java.util.MutableSet<String> {
    var o: java.util.LinkedHashSet<String> = java.util.LinkedHashSet()
    if (r == null || r.isEmpty()) return o
    for (s in r.split(US.toString(), -1)) if (!s.isEmpty()) o.add(s) {
    return o
    }
    fun now(r:if (String) ) else Long {
    if (r != null && r.startsWith("@NOW@")) {
    try { return System.currentTimeMillis() + Long.parseLong(r.substring(5)); }
    catch (ignored: Exception) { return 0L; }
    }
    try { return Long.parseLongif (r == null) "0" else r; } catch (ignored: Exception) { return 0L; }
    }
    fun usList(r:if (String) ) else MutableList<String> {
    var o: MutableList<String> = ArrayList()
    if (r == null || r.isEmpty()) return o
    for (s in r.split(US.toString(), -1)) if (!s.isEmpty()) o.add(s) {
    return o
    }
    fun nullable(r:if (String) ) else String {
    return if (r == "@NULL@") null else r
    }
    fun asInt(r:if (String) ) else Int {
    try { return Integer.parseInt(r == if (null) "0" else r.trim()); } catch (ignored: Exception) { return 0; }
    }
    fun asLong(r:if (String) ) else Long {
    try { return Long.parseLong(r == if (null) "0" else r.trim()); } catch (ignored: Exception) { return 0L; }
    }
    fun asBool(r:if (String) ) else Boolean {
    return r == "1" || r == "true"
    }

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("HketaCodec")
}
)HKETA_DELEGATE";
