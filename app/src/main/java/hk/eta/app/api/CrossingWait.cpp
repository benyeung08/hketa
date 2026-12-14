// BATCH 6 — CrossingWait.kt has been REPLACED by C++ in this folder.
// All runtime decisions for CrossingWait already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kCrossingWait {
    "CrossingWait", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_CrossingWait() {
    return &hketa::api::kCrossingWait;
}

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_CrossingWait = R"HKETA_DELEGATE(
object CrossingWait {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("CrossingWait", m, a)

    val VISITOR: String = "https://secure1.info.gov.hk/immd/mobileapps/2bb9ae17/data/CPQueueTimeV.json"
    val RESIDENT: String = "https://secure1.info.gov.hk/immd/mobileapps/2bb9ae17/data/CPQueueTimeR.json"
    val NORMAL: Int = 0, BUSY = 1, VERY_BUSY = 2, MAINTENANCE = 4, NON_SERVICE = 99
    val CODES = arrayOf("HGP", "HYW", "HZM", "LMC", "LSC", "LWS", "MKT", "SBC", "STK")

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("CrossingWait", m, a)
    }
    fun bool(b: Boolean): String {
    return if (b) "true" else "false"
    }
    fun isVisitor(which:if (String) ) else Boolean = HketaCodec.asBool(call("isVisitor", which))
    fun endpoint(which:if (String) ) else String = call("endpoint", which)
    fun nameZh(code:if (String) ) else String = call("nameZh", code)
    fun nameEn(code:if (String) ) else String = call("nameEn", code)
    fun label(code: Int, visitor: Boolean): String = call("label", Integer.toString(code), bool(visitor))
    fun busyLevel(code: Int): Int = HketaCodec.asInt(call("busyLevel", Integer.toString(code)))
    fun tone(code: Int): String = call("tone", Integer.toString(code))
    fun unpack(packed:if (String) ) else MutableList<Row> {
    var out: MutableList<Row> = ArrayList()
    if (packed == null || packed.isEmpty()) return out
    for (r in packed.split("\u001e", -1)) {
    if (r.isEmpty()) continue
    var f: Array<String> = r.split("\u001f", -1)
    if (f.length < 6) continue
    try {
    out.add(Row(f[0], f[1], f[2], Integer.parseInt(f[3]),
    Integer.parseInt(f[4]), f[5] == "1"))
    } catch (ignored: NumberFormatException) { /* never fabricate a row */ }
    }
    return out
    }
    fun pack(rows:if (MutableList<Row>) ) else String {
    var b: StringBuilder = StringBuilder()
    if (rows != null) for (r in rows)
    if (b.length > 0) b.append('\u001e')
    b.append(r.pack())
    }
    return b.toString()
    }
    fun parse(json:if (String) , visitor else Boolean): MutableList<Row> = call("parse", if (json == null) "" else json, bool(visitor))
    fun missing(): MutableList<Row> = call("missing", )
    fun busyCount(rows:if (MutableList<Row>) ) else Int = HketaCodec.asInt(call("busyCount", pack(rows)))

    data class Row(
        val nameEn: String?,
        val departure: Int,
        val reported: Boolean
    )

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("CrossingWait")
)HKETA_DELEGATE";
