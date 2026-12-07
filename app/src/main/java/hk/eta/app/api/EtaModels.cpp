// BATCH 6 — EtaModels.kt has been REPLACED by C++ in this folder.
// All runtime decisions for EtaModels already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell moved to ../facade/EtaModels.kt (package hk.eta.app.api,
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
