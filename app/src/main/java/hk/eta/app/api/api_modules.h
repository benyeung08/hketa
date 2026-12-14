// HKETA_NATIVE BATCH 6 — the api/ folder is C++ ONLY (0 .kt / 0 .java).
#pragma once

namespace hketa { namespace api {
struct ApiModule {
    const char* cls;
    const char* backend;
    const char* status;
};
// Implemented by exactly one <Class>.cpp in this same folder.
} }

// One symbol per former .kt class; collected by hketa_api_folder.cpp.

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
