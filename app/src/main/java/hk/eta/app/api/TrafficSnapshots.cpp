// BATCH 6 — TrafficSnapshots.kt has been REPLACED by C++ in this folder.
// All runtime decisions for TrafficSnapshots already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell moved to ../facade/TrafficSnapshots.kt (package hk.eta.app.api,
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
