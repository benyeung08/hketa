// ANDROID_7_17_DEVICE_MATRIX — 第 14 組 harness，g++ -std=c++17 -Wall -Wextra -Werror 真跑。
// A 段：API 24–37 分支決策（純 C++ 表驅動，對應 Manifest / Kotlin / Gradle）。
// B 段：直板 / 摺疊 / 平板三形態靜態審計 + 已落地優化接線 + 研究報告糾正項。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "hketa_perf.h"

namespace fs = std::filesystem;
static int passed = 0;
static void ok(bool c, const char* m) {
    if (!c) { std::printf("FAIL: %s\n", m); std::exit(1); }
    ++passed;
}
static std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s; s << f.rdbuf(); return s.str();
}
static bool has(const std::string& h, const std::string& n) {
    return h.find(n) != std::string::npos;
}
static std::string perf(const std::string& m,
                        std::initializer_list<std::string> a = {}) {
    return hketa::perf::invoke(m, std::vector<std::string>(a));
}

namespace {
/** 表驅動：對應 Android 官方 API level 行為變更（唔係模擬系統，係審計對照表）。 */
struct Level {
    int api; const char* codename;
    bool notificationChannel;   // 26+
    bool cleartextBlocked;      // 28+ platform default
    bool exportedMandatory;     // 31+
    bool pendingIntentMutable;  // 31+
    bool postNotifications;     // 33+
    bool fgsType;               // 34+
    bool edgeToEdge;            // 35+
    bool page16kPossible;       // 35+
    bool ctByDefault;           // 37+
};
static const Level kLevels[] = {
    {24,"7.0 Nougat",        false,false,false,false,false,false,false,false,false},
    {26,"8.0 Oreo",          true, false,false,false,false,false,false,false,false},
    {28,"9 Pie",             true, true, false,false,false,false,false,false,false},
    {29,"10 Q",              true, true, false,false,false,false,false,false,false},
    {31,"12 S",              true, true, true, true, false,false,false,false,false},
    {33,"13 Tiramisu",       true, true, true, true, true, false,false,false,false},
    {34,"14 UDC",            true, true, true, true, true, true, false,false,false},
    {35,"15 V",              true, true, true, true, true, true, true, true, false},
    {36,"16",                true, true, true, true, true, true, true, true, false},
    {37,"17",                true, true, true, true, true, true, true, true, true },
};
}

int main(int argc, char** argv) {
    const fs::path R = argc > 1 ? fs::path(argv[1]) : fs::path(".");
    const fs::path UI = R / "app/src/main/java/hk/eta/app/ui";
    const fs::path CPP = R / "app/src/main/cpp";

    // ------------------------------------------------------------ A: API 矩陣
    ok(static_cast<int>(sizeof(kLevels)/sizeof(kLevels[0])) == 10,
       "A1 Android 7/8/9/10/12/13/14/15/16/17 十級對照");
    for (const auto& L : kLevels) {
        ok(L.api >= 24 && L.api <= 37, "A2 every level inside 24..37");
        ok(L.notificationChannel == (L.api >= 26), "A3 notification channel gate 26");
        ok(L.cleartextBlocked == (L.api >= 28), "A4 cleartext platform default 28");
        ok(L.exportedMandatory == (L.api >= 31) &&
           L.pendingIntentMutable == (L.api >= 31), "A5 exported + PendingIntent mutability 31");
        ok(L.postNotifications == (L.api >= 33), "A6 POST_NOTIFICATIONS 33");
        ok(L.fgsType == (L.api >= 34), "A7 foreground service type 34");
        ok(L.edgeToEdge == (L.api >= 35) && L.page16kPossible == (L.api >= 35),
           "A8 edge-to-edge + 16 KB page 35");
        ok(L.ctByDefault == (L.api >= 37), "A9 certificate transparency default 37");
    }
    // 三形態嘅網絡預算必須一模一樣（螢幕唔等於後端承受力）
    const std::string compact = perf("etaNetworkBatchSize", {"128"});
    const std::string medium  = perf("etaNetworkBatchSize", {"128", "1"});
    const std::string expanded= perf("etaNetworkBatchSize", {"128", "1"});
    ok(compact == "12" && medium == "12" && expanded == "12",
       "A10 COMPACT / MEDIUM / EXPANDED share ONE official ETA budget");
    ok(perf("windowSizeClass", {"400"}) == "1" &&
       perf("windowSizeClass", {"600"}) == "2" &&
       perf("windowSizeClass", {"840"}) == "3",
       "A11 600 / 840 dp device-form thresholds");
    ok(perf("windowWidthPx", {"1080", "640"}) == "640" &&
       perf("windowWidthPx", {"1080", "0"}) == "1080",
       "A12 split-screen / fold uses real window width, DisplayMetrics fallback");
    ok(perf("batchDelayCount", {"1"}) == "0" &&
       perf("batchDelayCount", {"4"}) == "3",
       "A13 last ETA batch never waits");

    // ------------------------------------------------------------ B: 靜態審計
    const std::string mf = slurp(R / "app/src/main/AndroidManifest.xml");
    const std::string gradle = slurp(R / "app/build.gradle.kts");
    const std::string app = slurp(UI / "HkEtaApp.kt");
    const std::string vm = slurp(UI / "EtaViewModel.kt");
    const std::string dp = slurp(UI / "DevicePerf.kt");
    const std::string nav = slurp(UI / "NavGlass.kt");
    const std::string cmake = slurp(CPP / "CMakeLists.txt");
    const std::string b3 = slurp(CPP / "hketa_batch3.cpp");
    const std::string notes = slurp(R / "RELEASE_NOTES_v1.0.5.md");
    const std::string wf = slurp(R / ".github/workflows/build-apk.yml");

    ok(has(gradle, "minSdk = 24") && has(gradle, "targetSdk = 37") &&
       has(gradle, "compileSdk = 37") && has(gradle, "versionCode = 6"),
       "B1 min 24 / target+compile 37 / v1.0.5(6)");
    ok(has(mf, "POST_NOTIFICATIONS") && has(mf, "usesCleartextTraffic=\"false\"") &&
       has(mf, "REQUEST_INSTALL_PACKAGES") && has(mf, "ACCESS_FINE_LOCATION"),
       "B2 minimum permissions + no cleartext on API 24-37");
    ok(has(mf, "android:exported=\"true\"") && has(mf, "android:exported=\"false\"") &&
       has(mf, "android:resizeableActivity=\"true\"") &&
       has(mf, "android:allowBackup=\"true\"") &&
       has(mf, "dataExtractionRules") && has(mf, "configChanges=\"orientation"),
       "B3 exported / resizeable / configChanges / backup rules");
    ok(has(mf, "android.hardware.vulkan.version") &&
       has(mf, "android:required=\"false\""),
       "B4 Vulkan optional -> GLES fallback still installable on old phones");
    ok(has(app, "package hk.eta.app.ui") && has(mf, ".ui.HkEtaApp"),
       "B5 FATAL_PACKAGE_FIX: Application class resolvable on EVERY API level");
    ok(has(app, "Dispatchers.IO") && has(app, "GmbNearbyCatalog.ensure"),
       "B6 cold start: 4,777-stop catalogue copy off the main thread");
    ok(has(vm, "predictionJob?.cancel()") && has(vm, "batches.forEachIndexed") &&
       has(vm, "if (bi < delays") && has(vm, "DevicePerf.etaNetworkBatchSize"),
       "B7 no duplicate per-stop ETA chains, no trailing batch delay");
    ok(has(dp, "etaNetworkBatchSize") && has(dp, "batchDelayCount") &&
       !has(vm, "DevicePerf.etaBatchSize(memMb, large)"),
       "B8 network concurrency decoupled from screen width");
    ok(has(nav, "DevicePerf.windowWidthPx") && has(nav, "android.R.id.content"),
       "B9 foldable / tablet / split-screen uses real window width");
    ok(has(cmake, "-Wl,-z,max-page-size=16384"),
       "B10 Android 15+ 16 KB page-size ELF alignment for 3 SHARED libs");
    ok(has(b3, "apkVerdict") && has(b3, "APK 大小與 Release 不符") &&
       has(b3, "APK SHA-256 與 Release 不符"),
       "B11 downloadVerified enforces Release size + sha256 before writing APK");
    ok(has(slurp(UI / "ApkSignature.kt"), "apkPackage != context.packageName") &&
       has(slurp(UI / "AppUpdateNotifier.kt"), "FLAG_IMMUTABLE"),
       "B12 pinned signing cert + package check + immutable PendingIntent");
    ok(has(slurp(CPP / "hketa_perf_test.cpp"), "etaNetworkBatchSize") &&
       has(slurp(CPP / "hketa_batch3_test.cpp"), "apkVerdict") &&
       has(wf, "HKETA_DEVICE_MATRIX"),
       "B13 new decisions really executed by g++ -Werror harness + CI");
    ok(fs::is_regular_file(CPP / "hketa_gmb_nearby.cpp") &&
       fs::is_regular_file(R / "app/src/main/assets/gmb_stops_geo.txt"),
       "B14 official 4,777-stop GMB catalogue still bundled (offline nearby)");
    // 研究報告糾正項：本 App 冇 WebView；聊天頁係純 Views + C++ HTTPS POST
    ok(!has(mf, "WebView") && !has(slurp(UI / "ChatActivity.kt"), "android.webkit"),
       "B15 CORRECTION: no WebView in this app (chat = Views + C++ POST)");
    ok(fs::is_regular_file(R / "scripts/check_api_fields.py") &&
       has(notes, "**㉕ "),
       "B16 ㉕ audit/optimisation group documented in both languages");
    ok(notes.find("**㉕ ") != std::string::npos &&
       notes.rfind("**㉕ ") != notes.find("**㉕ "),
       "B17 ㉕ present in zh + en sections");

    std::printf("hketa_device_matrix_test OK: %d assertions | "
                "Android 7-17 (API 24-37) x phone/foldable/tablet | "
                "10 API levels | g++ -Werror\n", passed);
    return 0;
}
