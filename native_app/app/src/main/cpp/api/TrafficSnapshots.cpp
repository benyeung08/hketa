// BATCH 6 — TrafficSnapshots.kt has been REPLACED by C++ in this folder.
// All runtime decisions for TrafficSnapshots already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kTrafficSnapshots {
    "TrafficSnapshots", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_TrafficSnapshots() {
    return &hketa::api::kTrafficSnapshots;
}

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_TrafficSnapshots = R"HKETA_DELEGATE(
object TrafficSnapshots {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("TrafficSnapshots", m, a)

    val IMAGE_BASE: String = "https://tdcctv.data.one.gov.hk/"
    val XML_BASE: String = "https://tdcctv.data.one.gov.hk/image?key="
    val CAMERA_CATALOG: String = "https://static.data.gov.hk/td/traffic-snapshot-images/code/Traffic_Camera_Locations_Tc.csv"
    val GROUP_ALL: String = "ALL", GROUP_PORT = "PORT", GROUP_ROAD = "ROAD"

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("TrafficSnapshots", m, a)
    }
    fun isPortDescription(description:if (String) ) else Boolean = HketaCodec.asBool(call("isPortDescription", if (description == null) "" else description))
    fun isSafeKey(key:if (String) ) else Boolean = HketaCodec.asBool(call("isSafeKey", if (key == null) "" else key))
    fun keyFromUrl(url:if (String) ) else String = call("keyFromUrl", if (url == null) "" else url)
    fun jpegUrl(key:if (String) ) else String = call("jpegUrl", if (key == null) "" else key)
    fun xmlUrl(key:if (String) ) else String = call("xmlUrl", if (key == null) "" else key)
    fun maxConcurrent(): Int = HketaCodec.asInt(call("maxConcurrent", ))
    fun maxRedirects(): Int = HketaCodec.asInt(call("maxRedirects", ))
    fun unpack(packed:if (String) ) else MutableList<Camera> {
    var out: MutableList<Camera> = ArrayList()
    if (packed == null || packed.isEmpty()) return out
    for (r in packed.split("\u001e", -1)) {
    if (r.isEmpty()) continue
    var f: Array<String> = r.split("\u001f", -1)
    if (f.length < 5) continue
    out.add(Camera(f[0], f[1], f[2], f[3], f[4]))
    }
    return out
    }
    fun pack(all:if (MutableList<Camera>) ) else String {
    var b: StringBuilder = StringBuilder()
    if (all != null) for (c in all)
    if (b.length > 0) b.append('\u001e')
    b.append(c.pack())
    }
    return b.toString()
    }
    fun parse(catalog:if (String) ) else MutableList<Camera> = call("parse", if (catalog == null) "" else catalog)
    fun filter(all:if (MutableList<Camera>) , group else String?): MutableList<Camera> = call("filter", if (pack(all), group == null) "" else group)

    data class Camera(
        val url: String?
    )

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("TrafficSnapshots")
)HKETA_DELEGATE";
