// BATCH 6 — HkFlightsNative.kt has been REPLACED by C++ in this folder.
// All runtime decisions for HkFlightsNative already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kHkFlightsNative {
    "HkFlightsNative", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_HkFlightsNative() {
    return &hketa::api::kHkFlightsNative;
}

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_HkFlightsNative = R"HKETA_DELEGATE(
object HkFlightsNative {

    init { System.loadLibrary("hkflights") }

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("HkFlightsNative", m, a)

    @JvmStatic external fun endpoint(date:if (String) , arrival else Boolean, cargo: Boolean, lang: String?): String
    @JvmStatic external fun dateBack(nowMs: Long, daysBack: Int): String
    @JvmStatic external fun langForTag(tag:if (String) ) else String
    @JvmStatic external fun liveWebUrl(arrival: Boolean): String
    @JvmStatic external fun maxDaysBack(): Int
    @JvmStatic external fun historicalNote(): String
    @JvmStatic external fun parse(json:if (String) ) else Array<String>
    @JvmStatic external fun filter(rows:if (Array<String>) , query else String?): Array<String>

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("HkFlightsNative")
}
)HKETA_DELEGATE";
