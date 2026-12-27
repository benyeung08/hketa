// BATCH 6 — index of the 25 C++ modules in the api/ folder.
// Pure C++17, no JNI, no Android.
#include "api_modules.h"
#include <cstring>

extern "C" const hketa::api::ApiModule* hketa_api_module_AppUpdate();
extern "C" const hketa::api::ApiModule* hketa_api_module_AuditFixes();
extern "C" const hketa::api::ApiModule* hketa_api_module_CircularRoutes();
extern "C" const hketa::api::ApiModule* hketa_api_module_CrossingWait();
extern "C" const hketa::api::ApiModule* hketa_api_module_EtaModels();
extern "C" const hketa::api::ApiModule* hketa_api_module_EtaRepository();
extern "C" const hketa::api::ApiModule* hketa_api_module_GeoStops();
extern "C" const hketa::api::ApiModule* hketa_api_module_GithubInstallStats();
extern "C" const hketa::api::ApiModule* hketa_api_module_GmbCircularEta();
extern "C" const hketa::api::ApiModule* hketa_api_module_GovServiceHours();
extern "C" const hketa::api::ApiModule* hketa_api_module_HkFlightsNative();
extern "C" const hketa::api::ApiModule* hketa_api_module_HketaCodec();
extern "C" const hketa::api::ApiModule* hketa_api_module_HketaNative();
extern "C" const hketa::api::ApiModule* hketa_api_module_HttpJson();
extern "C" const hketa::api::ApiModule* hketa_api_module_JointRoutes();
extern "C" const hketa::api::ApiModule* hketa_api_module_L10n();
extern "C" const hketa::api::ApiModule* hketa_api_module_LocalServiceHours();
extern "C" const hketa::api::ApiModule* hketa_api_module_LoopTermini();
extern "C" const hketa::api::ApiModule* hketa_api_module_MtrCatalog();
extern "C" const hketa::api::ApiModule* hketa_api_module_PredictedArrivals();
extern "C" const hketa::api::ApiModule* hketa_api_module_RouteDataStore();
extern "C" const hketa::api::ApiModule* hketa_api_module_RouteFares();
extern "C" const hketa::api::ApiModule* hketa_api_module_RouteSearch();
extern "C" const hketa::api::ApiModule* hketa_api_module_TimeUtils();
extern "C" const hketa::api::ApiModule* hketa_api_module_TrafficSnapshots();

namespace hketa { namespace api {
using ModuleFn = const ApiModule* (*)();
static const ModuleFn kModules[] = {
    &hketa_api_module_AppUpdate,
    &hketa_api_module_AuditFixes,
    &hketa_api_module_CircularRoutes,
    &hketa_api_module_CrossingWait,
    &hketa_api_module_EtaModels,
    &hketa_api_module_EtaRepository,
    &hketa_api_module_GeoStops,
    &hketa_api_module_GithubInstallStats,
    &hketa_api_module_GmbCircularEta,
    &hketa_api_module_GovServiceHours,
    &hketa_api_module_HkFlightsNative,
    &hketa_api_module_HketaCodec,
    &hketa_api_module_HketaNative,
    &hketa_api_module_HttpJson,
    &hketa_api_module_JointRoutes,
    &hketa_api_module_L10n,
    &hketa_api_module_LocalServiceHours,
    &hketa_api_module_LoopTermini,
    &hketa_api_module_MtrCatalog,
    &hketa_api_module_PredictedArrivals,
    &hketa_api_module_RouteDataStore,
    &hketa_api_module_RouteFares,
    &hketa_api_module_RouteSearch,
    &hketa_api_module_TimeUtils,
    &hketa_api_module_TrafficSnapshots,
};
} }

extern "C" int hketa_api_folder_count() {
    return static_cast<int>(sizeof(hketa::api::kModules) / sizeof(hketa::api::kModules[0]));
}
extern "C" const char* hketa_api_folder_class(int i) {
    if (i < 0 || i >= hketa_api_folder_count()) return "";
    return hketa::api::kModules[i]()->cls;
}
extern "C" int hketa_api_folder_all_cpp() {
    for (auto fn : hketa::api::kModules) {
        const hketa::api::ApiModule* m = fn();
        if (!m || std::strcmp(m->backend, "libhketa.so / C++17") != 0
            || std::strcmp(m->status, "COMPLETE") != 0) return 0;
    }
    return 1;
}
