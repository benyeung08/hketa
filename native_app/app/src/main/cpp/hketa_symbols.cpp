// HKETA_CPP_SYMBOLS / HKETA_CPP_REPLACE / NON_UI_KT_ZERO
// — 非 ui 嘅 .kt 已由 api/ C++ 取代。
// 25 個 object 嘅對照文本已搬入 api/*.cpp 嘅 R"HKETA_LEGACY(...)"；
// ui/HketaApi.kt 淨低 4,546 行零決策 delegate + JNI 型別邊界。
// 26 個 app/src/main/java/hk/eta/app/*.kt 已全部刪走：
//   25 個 api 符號殼 → 合併為 ui/HketaApi.kt（JVM 符號邊界，零決策）
//   HkEtaApp.kt     → 根目錄 HkEtaApp.kt（Application 入口 + JNI 底層，Manifest 指 .api.HkEtaApp）
// 全部業務決策由下面 25 個 C++17 模組 + libhketa.so 承載。
#include "hketa_symbols.h"
#include <cstdio>
#include <string>

namespace hketa { namespace symbols {
static const Entry kTable[] = {
    {"AppUpdate", "api/AppUpdate.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"AuditFixes", "api/AuditFixes.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"CircularRoutes", "api/CircularRoutes.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"CrossingWait", "api/CrossingWait.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"EtaModels", "api/EtaModels.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"EtaRepository", "api/EtaRepository.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"GeoStops", "api/GeoStops.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"GithubInstallStats", "api/GithubInstallStats.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"GmbCircularEta", "api/GmbCircularEta.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"GovServiceHours", "api/GovServiceHours.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"HkFlightsNative", "api/HkFlightsNative.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"HketaCodec", "api/HketaCodec.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"HketaNative", "api/HketaNative.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"HttpJson", "api/HttpJson.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"JointRoutes", "api/JointRoutes.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"L10n", "api/L10n.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"LocalServiceHours", "api/LocalServiceHours.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"LoopTermini", "api/LoopTermini.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"MtrCatalog", "api/MtrCatalog.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"PredictedArrivals", "api/PredictedArrivals.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"RouteDataStore", "api/RouteDataStore.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"RouteFares", "api/RouteFares.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"RouteSearch", "api/RouteSearch.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"TimeUtils", "api/TimeUtils.cpp", "libhketa.so / C++17", "COMPLETE"},
    {"TrafficSnapshots", "api/TrafficSnapshots.cpp", "libhketa.so / C++17", "COMPLETE"}
};
const Entry* table() noexcept { return kTable; }
std::size_t count() noexcept { return sizeof(kTable) / sizeof(kTable[0]); }
const char* manifestJson() noexcept {
    static std::string s;
    if (s.empty()) {
        s = R"({"schema":"HKETA_CPP_SYMBOLS/2","nonUiKt":0,"mergedShim":1,)"
          R"("decisionsInCpp":true,"legacyInCpp":20,"cppModules":25,"count":)"
          + std::to_string(count()) + R"(,"state":"ALL_COMPLETE"})";
    }
    return s.c_str();
}
} }
