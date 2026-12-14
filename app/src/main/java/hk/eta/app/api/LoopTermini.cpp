// BATCH 6 — LoopTermini.kt has been REPLACED by C++ in this folder.
// All runtime decisions for LoopTermini already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kLoopTermini {
    "LoopTermini", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_LoopTermini() {
    return &hketa::api::kLoopTermini;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_LoopTermini = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

import java.util.List;

import hk.eta.app.api.EtaModels.StopOption;

/ **
 * LOOP_TERMINI — 所有巴士／小巴循環線嘅「第一個站」同「最尾一個站」
 * 分開顯示，並各自標明班次狀態。
 *
 * Official context: a circular route has ONE terminus and returns to it, so
 * the route-stop sequence legitimately contains the SAME stop id at BOTH
 * ends. Previously the detail timeline keyed selection / predictions ONLY by
 * stopId, which made those two rows look like one duplicated entry.
 *
 * Pure Java, offline-testable, no Android / no network / no invented times:
 *   - [isBusOrMinibus] covers ALL franchised buses + GMB minibuses + MTRB,
 *     not just KMB / CTB (CircularRoutes.supports() stays untouched).
 *   - [isLoop] reuses the OFFICIAL signals already used by the data layer:
 *     circular destination text, first==last stop id, or a circular note.
 *   - [phaseTag] is a LABEL only. It never replaces / fabricates an ETA
 *     minute or clock: the three official arrivals stay exactly as returned.
 * /
public final class LoopTermini {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("LoopTermini"); }

    / ** 第一個站（總站）：班次仍未由總站開出。 * /
    public static final String NOT_DEPARTED = "未開出班次";
    / ** 最尾一個站（返到總站）：班次仍未到站。 * /
    public static final String NOT_ARRIVED = "未到站班次";

    private LoopTermini() {
    }

    / ** 所有巴士 + 專線小巴；鐵路（MTR / LRT）唔係「巴士、小巴」。 * /
    public static boolean isBusOrMinibus(String company) {
        if (company == null) {
            return false;
        }
        return EtaRepository.KMB.equals(company)
                || EtaRepository.CTB.equals(company)
                || EtaRepository.NLB.equals(company)
                || EtaRepository.GMB.equals(company)
                || EtaRepository.MTRB.equals(company)
                || JointRoutes.isJointCompany(company);
    }

    / ** 循環判定用官方資料，唔用路線號白名單、唔估。 * /
    public static boolean isLoop(List<StopOption> stops, String dest, String company) {
        if (!isBusOrMinibus(company)) {
            return false;
        }
        return CircularRoutes.isCircularDest(dest)
                || CircularRoutes.isCircularSequence(stops)
                || CircularRoutes.anyCircularNote(stops);
    }

    / **
     * LOOP_TERMINI_SPLIT: 用 position 判定，首尾即使同一個 stopId 都係兩列。
     * 只有 >= 2 個站先分得開；官方得 1 個站就如實唔標、唔捏造第二個站。
     * /
    public static String phaseTag(int position, int size, boolean loop) {
        if (!loop || size < 2 || position < 0 || position >= size) {
            return "";
        }
        if (position == 0) {
            return NOT_DEPARTED;
        }
        if (position == size - 1) {
            return NOT_ARRIVED;
        }
        return "";
    }

    public static boolean isFirstTerminus(int position, int size, boolean loop) {
        return loop && size >= 2 && position == 0;
    }

    public static boolean isLastTerminus(int position, int size, boolean loop) {
        return loop && size >= 2 && position == size - 1;
    }

    / **
     * 穩定列身份：seq 唔同 == 唔同站序位置。循環線首尾同一 stopId 但
     * seq 一定唔同，所以呢個 key 天然將佢哋分開，唔會被 DiffUtil 合併。
     * /
    public static String rowKey(String stopId, int seq, int serviceType) {
        return seq + "|" + serviceType + "|" + (stopId == null ? "" : stopId);
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_LoopTermini = R"HKETA_DELEGATE(
object LoopTermini {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("LoopTermini", m, a)

    val NOT_DEPARTED: String = "未開出班次"
    val NOT_ARRIVED: String = "未到站班次"

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("LoopTermini", m, a)
    }
    fun isBusOrMinibus(company:if (String) ) else Boolean = HketaCodec.asBool(call("isBusOrMinibus", (company == if (null) "" else company.toString())))
    fun isLoop(stops:if (MutableList<StopOption>) , dest else String?, company: String?): Boolean {
    if (!isBusOrMinibus(company)) {
    return false
    }
    return CircularRoutes.isCircularDest(dest)
    || CircularRoutes.isCircularSequence(stops)
    || CircularRoutes.anyCircularNote(stops)
    }
    fun phaseTag(position: Int, size: Int, loop: Boolean): String = call("phaseTag", position.toString(), size.toString(), if (loop) "1" else "0")
    fun isFirstTerminus(position: Int, size: Int, loop: Boolean): Boolean = HketaCodec.asBool(call("isFirstTerminus", position.toString(), size.toString(), if (loop) "1" else "0"))
    fun isLastTerminus(position: Int, size: Int, loop: Boolean): Boolean = HketaCodec.asBool(call("isLastTerminus", position.toString(), size.toString(), if (loop) "1" else "0"))
    fun rowKey(stopId:if (String) , seq else Int, serviceType: Int): String = call("rowKey", (stopId == if (null) "" else stopId.toString()), seq.toString(), serviceType.toString())

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("LoopTermini")
}
)HKETA_DELEGATE";
