// BATCH 6 — L10n.kt has been REPLACED by C++ in this folder.
// All runtime decisions for L10n already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell moved to ../facade/L10n.kt (package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kL10n {
    "L10n", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_L10n() {
    return &hketa::api::kL10n;
}
