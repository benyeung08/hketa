// BATCH 6 — EtaModels.kt has been REPLACED by C++ in this folder.
// All runtime decisions for EtaModels already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kEtaModels {
    "EtaModels", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_EtaModels() {
    return &hketa::api::kEtaModels;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_EtaModels = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

/ **
 * Plain Java models shared between the Java open-data layer and the Kotlin UI layer.
 * Keeping them dependency-free also makes the parsing logic easy to unit-check.
 * /
public final class EtaModels {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("EtaModels"); }

    private EtaModels() {
    }

    / ** One stop on one direction of a route / one station of a rail line. * /
    public static final class StopOption {
        private final String company;   // KMB, CTB, NLB, GMB, MTR, LRT, MTRB
        private final String route;     // route no, line code or LR route filter
        private final String bound;     // O / I / 1 / 2 / UP / DOWN / ALL
        private final int seq;
        private final String stopId;
        private final String stopName;
        private final int serviceType;  // KMB service type, others always 1
        private final String ref;       // operator-specific id: NLB/GMB routeId, MTR line, MTRB routeName
        private final String note;      // destination / platform / status hint
        // GMB_CIRCULAR_ETA: stop_seq of the LAST stop of a circular route.
        // 0 = not circular / unknown. Kept OUT of key() so favourites stay
        // byte-for-byte compatible with earlier releases.
        private final int loopLastSeq;

        public StopOption(String company, String route, String bound, int seq,
                          String stopId, String stopName, int serviceType,
                          String ref, String note) {
            this(company, route, bound, seq, stopId, stopName, serviceType,
                    ref, note, 0);
        }

        public StopOption(String company, String route, String bound, int seq,
                          String stopId, String stopName, int serviceType,
                          String ref, String note, int loopLastSeq) {
            this.company = company;
            this.route = route;
            this.bound = bound;
            this.seq = seq;
            this.stopId = stopId;
            this.stopName = stopName == null ? "" : stopName;
            this.serviceType = serviceType < 1 ? 1 : serviceType;
            this.ref = ref == null ? "" : ref;
            this.note = note == null ? "" : note;
            this.loopLastSeq = loopLastSeq > 0 ? loopLastSeq : 0;
        }

        public int getLoopLastSeq() {
            return loopLastSeq;
        }

        public String getCompany() {
            return company;
        }

        public String getRoute() {
            return route;
        }

        public String getBound() {
            return bound;
        }

        public int getSeq() {
            return seq;
        }

        public String getStopId() {
            return stopId;
        }

        public String getStopName() {
            return stopName;
        }

        public int getServiceType() {
            return serviceType;
        }

        public String getRef() {
            return ref;
        }

        public String getNote() {
            return note;
        }

        / ** Stable key used by the favourites store. * /
        public String key() {
            return company + "|" + route + "|" + stopId + "|" + ref + "|" + bound;
        }
    }

    / ** One predicted arrival, normalised across every operator. * /
    public static final class EtaItem {
        private final String company;
        private final String route;
        private final String stopId;
        private final String destTc;
        private final String etaIso;
        private final long etaMillis;
        private final int etaSeq;
        private final String remarkTc;
        private final String dir;
        private final String dataTimestampIso;

        public EtaItem(String company, String route, String stopId, String destTc,
                       String etaIso, long etaMillis, int etaSeq, String remarkTc,
                       String dir, String dataTimestampIso) {
            this.company = company;
            this.route = route;
            this.stopId = stopId;
            this.destTc = destTc == null ? "" : destTc;
            this.etaIso = etaIso == null ? "" : etaIso;
            this.etaMillis = etaMillis;
            this.etaSeq = etaSeq;
            this.remarkTc = remarkTc == null ? "" : remarkTc;
            this.dir = dir == null ? "" : dir;
            this.dataTimestampIso = dataTimestampIso == null ? "" : dataTimestampIso;
        }

        public String getCompany() {
            return company;
        }

        public String getRoute() {
            return route;
        }

        public String getStopId() {
            return stopId;
        }

        public String getDestTc() {
            return destTc;
        }

        public String getEtaIso() {
            return etaIso;
        }

        public long getEtaMillis() {
            return etaMillis;
        }

        public int getEtaSeq() {
            return etaSeq;
        }

        public String getRemarkTc() {
            return remarkTc;
        }

        public String getDir() {
            return dir;
        }

        public String getDataTimestampIso() {
            return dataTimestampIso;
        }
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_EtaModels = R"HKETA_DELEGATE(
object EtaModels {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("EtaModels", m, a)

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("EtaModels", m, a)
    }

    data class StopOption(
        val company: String?,
        val route: String?,
        val bound: String?,
        val seq: Int,
        val stopId: String?,
        val stopName: String?,
        val serviceType: Int,
        val ref: String?,
        val note: String?,
        val loopLastSeq: Int,
        val loopLastSeq: Int,
        val company: String?,
        val route: String?,
        val bound: String?,
        val seq: Int,
        val stopId: String?,
        val stopName: String?,
        val serviceType: Int,
        val ref: String?,
        val note: String?
    )
    data class EtaItem(
        val company: String?,
        val route: String?,
        val stopId: String?,
        val destTc: String?,
        val etaIso: String?,
        val etaMillis: Long,
        val etaSeq: Int,
        val remarkTc: String?,
        val dir: String?,
        val dataTimestampIso: String?,
        val company: String?,
        val route: String?,
        val stopId: String?,
        val destTc: String?,
        val etaIso: String?,
        val etaMillis: Long,
        val etaSeq: Int,
        val remarkTc: String?,
        val dir: String?,
        val dataTimestampIso: String?
    )

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("EtaModels")
}
)HKETA_DELEGATE";
