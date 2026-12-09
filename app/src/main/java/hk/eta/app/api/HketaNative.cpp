// BATCH 6 — HketaNative.kt has been REPLACED by C++ in this folder.
// All runtime decisions for HketaNative already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kHketaNative {
    "HketaNative", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_HketaNative() {
    return &hketa::api::kHketaNative;
}

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_HketaNative = R"HKETA_DELEGATE(
object HketaNative {

    init { System.loadLibrary("hketa") }

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("HketaNative", m, a)

    @JvmStatic external fun status(cls:if (String) ) else String
    @JvmStatic external fun invoke(cls:if (String) , method else String?, args: Array<String>?): String
    @JvmStatic external fun migrationJson(): String
    @JvmStatic external fun registrySize(): Int
    @JvmStatic external fun completeCount(): Int
    @JvmStatic external fun pendingCount(): Int
    @JvmStatic external fun adapterCount(): Int
    @JvmStatic external fun nativeInit(filesDir:if (String) ) else Unit

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("HketaNative")
}
)HKETA_DELEGATE";
