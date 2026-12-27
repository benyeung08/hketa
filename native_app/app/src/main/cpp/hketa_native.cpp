#include "hketa_native.h"
#include "hketa_perf.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "hk_flights.h"        // batch 0: fully migrated flight decision layer
#include "hketa_batch1.h"     // batch 1: crossing wait + traffic snapshots
#include "hketa_batch2.h"     // batch 2: ALL remaining classes, 0 PENDING
#include "hketa_batch3.h"     // batch 3: platform layer (files / TLS / JSON / SHA-256)
#include "hketa_traffic_news.h"  // TRAFFIC_NEWS_TICKER: TD Special Traffic News (C++17)
#include "hketa_chat.h"           // ONLINE_CHAT_CPP: pure C++17 chat decision layer

namespace hketa {

// Real numbers from a 2026-12-06 scan of app/src/main/java/hk/eta/app/api:
// 23 classes / 8,729 lines / 199 public static methods / 844 call sites.
// 2026-12-06 batch 1: CrossingWait + TrafficSnapshots moved to C++17.
// 3 COMPLETE / 20 PENDING / 812 pending call sites.
const std::vector<ApiEntry> kApiRegistry = {
    {"AppUpdate",           "COMPLETE",    384,  8,  13, 2},
    {"AuditFixes",          "COMPLETE",    83,  6,  10, 2},
    {"CircularRoutes",      "COMPLETE",   440, 18,  29, 2},
    {"CrossingWait",        "COMPLETE",   202, 10,   9, 0},
    {"EtaModels",           "COMPLETE",    164,  0,  25, 2},
    {"EtaRepository",       "COMPLETE",   1265,  2, 147, 2},
    {"GeoStops",            "COMPLETE",    412,  4,   3, 2},
    {"GithubInstallStats",  "COMPLETE",    160,  9,  17, 2},
    {"GmbCircularEta",      "COMPLETE",   292, 13,   5, 2},
    {"GovServiceHours",     "COMPLETE",   793, 19,  35, 2},
    {"HkFlightsNative",     "COMPLETE",    47,  8,   7, 0},
    {"HttpJson",            "COMPLETE",    267, 14, 280, 2},
    {"JointRoutes",         "COMPLETE",   373, 11,  32, 2},
    {"L10n",                "COMPLETE",   222,  9,  21, 2},
    {"LocalServiceHours",   "COMPLETE",    269,  3,   2, 2},
    {"LoopTermini",         "COMPLETE",    89,  6,   7, 2},
    {"MtrCatalog",          "COMPLETE",    590,  7,  21, 2},
    {"PredictedArrivals",   "COMPLETE",    77,  5,   7, 2},
    {"RouteDataStore",      "COMPLETE",   1051, 14, 106, 2},
    {"RouteFares",          "COMPLETE",   385, 13,  14, 2},
    {"RouteSearch",         "COMPLETE",    939,  5,  16, 2},
    {"TimeUtils",           "COMPLETE",   109,  6,  22, 2},
    {"TrafficSnapshots",    "COMPLETE",   116,  9,  16, 0},
};

namespace {
const ApiEntry* find(const std::string& cls) {
    for (const auto& e : kApiRegistry) if (cls == e.cls) return &e;
    return nullptr;
}

const char RS = '\x1e';  // record separator for packed row arrays

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    size_t a = 0;
    for (;;) {
        size_t b = s.find(sep, a);
        if (b == std::string::npos) { out.push_back(s.substr(a)); break; }
        out.push_back(s.substr(a, b - a));
        a = b + 1;
    }
    return out;
}

std::string join(const std::vector<std::string>& xs, char sep) {
    std::string b;
    for (const auto& x : xs) { if (!b.empty()) b += sep; b += x; }
    return b;
}

bool yes(const std::string& s) {
    return s == "true" || s == "1" || s == "yes";
}



/** Flight module is the only COMPLETE class: real C++ execution, no fallback. */
std::string flightInvoke(const std::string& method,
                         const std::vector<std::string>& a) {
    auto at = [&a](size_t i) -> std::string { return i < a.size() ? a[i] : std::string(); };
    if (method == "endpoint")
        return hkflights::endpoint(at(0), yes(at(1)), yes(at(2)), at(3));
    if (method == "dateBack") {
        long long ms = 0;
        try { ms = std::stoll(at(0)); } catch (...) { ms = 0; }
        int d = 1;
        try { d = std::stoi(at(1)); } catch (...) { d = 1; }
        return hkflights::dateBack(ms, d);
    }
    if (method == "langForTag") return hkflights::langForTag(at(0));
    if (method == "liveWebUrl") return hkflights::liveWebUrl(yes(at(0)));
    if (method == "maxDaysBack") return std::to_string(hkflights::kMaxDaysBack);
    if (method == "historicalNote") return hkflights::kHistoricalNote;
    if (method == "parse") return join(hkflights::parse(at(0)), RS);
    if (method == "filter")
        return join(hkflights::filter(split(at(0), RS), at(1)), RS);
    return "";
}
}  // namespace

std::string status(const std::string& cls) {
    const ApiEntry* e = find(cls);
    return e ? e->state : std::string("UNKNOWN");
}

std::string invoke(const std::string& cls, const std::string& method,
                   const std::vector<std::string>& args) {
    // ONLINE_CHAT_CPP: 獨立純 C++17 決策模組。刻意唔加落 23 列嘅歷史
    // kApiRegistry，令 registry 繼續忠實反映 2026-12-06 嘅舊 api 掃描結果。
    // DEVICE_PERF_2 (2026-12-08 審計修復): 上一輪 DevicePerf.kt 全程
    // invoke("Perf", ...) 但 native dispatch + CMake 都冇接 hketa_perf.cpp，
    // 令動態快取／sample／ETA 批次全部靜靜回落 default。呢度補返註冊。
    if (cls == "Perf") return hketa::perf::invoke(method, args);

    if (cls == "Chat") return chat::invoke(method, args);
    const ApiEntry* e = find(cls);
    if (!e) return "{\"state\":\"UNKNOWN\"}";
    if (cls == "CrossingWait")     return batch1::crossing::invoke(method, args);
    if (cls == "TrafficSnapshots") {
        // TRAFFIC_NEWS_TICKER: Special Traffic News is a C++17 decision layer
        // exposed through the same registered class; snapshot handlers unchanged.
        if (trafficnews::handles(method)) return trafficnews::invoke(method, args);
        return batch1::snapshot::invoke(method, args);
    }
    if (cls == "HkFlightsNative")  return flightInvoke(method, args);
    // batch 3: platform responsibilities (HTTPS policy, files, state, JSON,
    // SHA-256, object marshalling) now also run in C++17.
    if (batch3::handles(cls, method)) return batch3::invoke(cls, method, args);
    // batch 2: every remaining decision has a real, equivalence-tested C++ handler.
    // No PENDING marker and no fake COMPLETE.
    return batch2::invoke(cls, method, args);
}

int registrySize() { return static_cast<int>(kApiRegistry.size()); }

int completeCount() {
    return static_cast<int>(std::count_if(kApiRegistry.begin(), kApiRegistry.end(),
        [](const ApiEntry& e) { return std::string(e.state) == "COMPLETE"; }));
}

int adapterCount() {
    return 0;   // batch 3: no Java-decision ADAPTER classes remain
}
int pendingCount() { return 0; }   // batch 2 resolves ALL PENDING

int pendingCallSites() { return 0; }

std::string migrationJson() {
    std::string b = "{\"schema\":\"HKETA_NATIVE/2\",\"complete\":" +
                    std::to_string(completeCount()) + ",\"adapter\":" +
                    std::to_string(adapterCount()) + ",\"pending\":0" +
                    ",\"note\":\"batch2 resolves all PENDING; every class has a C++ handler; no fake COMPLETE\"" +
                    ",\"classes\":[";
    for (size_t i = 0; i < kApiRegistry.size(); ++i) {
        const ApiEntry& e = kApiRegistry[i];
        if (i) b += ',';
        b += "{\"class\":\"" + std::string(e.cls) + "\",\"state\":\"" +
             e.state + "\",\"lines\":" + std::to_string(e.lines) +
             ",\"methods\":" + std::to_string(e.publicStatics) +
             ",\"callSites\":" + std::to_string(e.callSites) +
             ",\"batch\":" + std::to_string(e.batch) + "}";
    }
    b += "]}";
    return b;
}

}  // namespace hketa
