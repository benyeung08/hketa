#pragma once
// HKETA_NATIVE — unified C++17 registry / dispatch for the whole api/ package.
//
// Honest scope (ALL_JAVA_API_TO_CPP): EVERY class in hk/eta/app/api is
// registered here and exposes a Java-side nativeRoute() entry, but only the
// flight module is actually implemented in C++ today. The other 22 classes
// still execute their original Java decision logic as a fallback; invoke()
// returns an explicit PENDING marker for them instead of pretending success.
//
// This file is pure C++: zero Android, zero JNI, zero IO, zero reflection.
#include <string>
#include <vector>

namespace hketa {

struct ApiEntry {
    const char* cls;
    const char* state;      // "COMPLETE" | "PENDING"
    int lines;
    int publicStatics;
    int callSites;
    int batch;              // 0 = done, 1..4 = migration order
};

extern const std::vector<ApiEntry> kApiRegistry;

/** "COMPLETE" / "PENDING" / "UNKNOWN". */
std::string status(const std::string& cls);

/**
 * Unified dispatch. COMPLETE classes are actually executed in C++; PENDING
 * classes return an explicit marker and NEVER fabricate a result.
 * `args` are plain UTF-8 strings; complex Java objects are not serialised
 * until the owning batch is migrated (see MIGRATION_STATUS.md).
 */
std::string invoke(const std::string& cls, const std::string& method,
                   const std::vector<std::string>& args);

int registrySize();
int completeCount();
int adapterCount();
int pendingCount();
int pendingCallSites();

/** Machine-readable, honest migration status for tooling / diagnostics. */
std::string migrationJson();

}  // namespace hketa
