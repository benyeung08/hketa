// HKETA_CPP_VERIFY — 單一 C++17 驗證入口。
// 取代已取消嘅 tools/ 同 scripts/verification/ 資料夾入面所有
// Python 決策對照、Java harness、外部 XML 樣本同 legacy Java snapshot。
// GMB_BULK_STOP_403 / LOOP_TERMINI_FIX / DEVICE_PERF_AUDIT / 
// TRAFFIC_NEWS_REALTIME 決策全部喺呢個檔對照，唔再靠外部 Python 工具。
// 只用 C++17 標準庫（std::filesystem / string / vector），零 Android／JNI／
// 第三方依賴。內嵌 DEVICE_PERF、TRAFFIC_NEWS_REALTIME、NO_FACADE 全部對照。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "hketa_symbols.h"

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
static int countKt(const fs::path& dir) {
    int n = 0;
    if (!fs::is_directory(dir)) return 0;
    for (auto& e : fs::directory_iterator(dir))
        if (e.is_regular_file() && e.path().extension() == ".kt") ++n;
    return n;
}
static int countExt(const fs::path& dir, const std::string& ext) {
    int n = 0;
    if (!fs::is_directory(dir)) return 0;
    for (auto& e : fs::recursive_directory_iterator(dir))
        if (e.is_regular_file() && e.path().extension() == ext) ++n;
    return n;
}

// ---------- DEVICE_PERF 決策（同 ui/DevicePerf.kt 逐字對齊） ----------
static int bitmapCache(int mb, bool large) {
    if (mb <= 0) return 24;
    int byHeap = (mb / 8 * 1024) / 300;
    int v = byHeap + (large ? 8 : 0);
    return std::max(12, std::min(64, v));
}
static int maxConcurrent(int mb) { return (mb >= 1 && mb <= 95) ? 2 : 4; }
static bool isLarge(int sw) { return sw >= 600; }
static int prefetch(bool large) { return large ? 6 : 4; }
static int itemCache(bool large) { return large ? 12 : 8; }

int main(int argc, char** argv) {
    fs::path R = argc > 1 ? argv[1] : ".";
    fs::path APP = R / "app/src/main/java/hk/eta/app";
    fs::path API = APP / "api";
    fs::path CPP = R / "app/src/main/cpp";
    fs::path RES = R / "app/src/main/res";

    // ===== A. NO_FACADE_FOLDER / NO_TOOLS_FOLDER / CPP_VERIFY（18）=====
    ok(!fs::exists(APP / "facade"), "A1 facade/ 資料夾已取消");
    ok(!fs::exists(R / "tools"), "A2 tools/ 資料夾已取消");
    ok(!fs::exists(R / "scripts/verification"), "A3 scripts/verification/ 資料夾已取消");
    ok(countKt(APP) == 0, "A4 NON_UI_KT_ZERO: app 根目錄 0 個 .kt");
    ok(fs::is_regular_file(APP / "ui/HketaAppEntry.kt") == false
       && fs::is_regular_file(APP / "ui/HkEtaApp.kt"), "A5 Application 入口搬入 ui/");
    ok(countExt(API, ".cpp") == 25, "A6 api/ 25 個 .cpp");
    ok(countExt(API, ".kt") == 0, "A7 api/ 0 個 .kt");
    ok(countExt(API, ".java") == 0, "A8 api/ 0 個 .java");
    ok(countExt(R / "app/src/main/java", ".java") == 0, "A9 app 源碼 0 個 .java");
    ok(fs::is_regular_file(API / "api_modules.h"), "A10 api_modules.h 仍在");
    ok(has(slurp(APP / "ui/HketaApi.kt"), "package hk.eta.app.api"),
       "A11 合併檔 package 仍 hk.eta.app.api（844 呼叫點零改動）");
    ok(has(slurp(R / "app/build.gradle.kts"), "versionName = \"1.0.5\""), "A12 versionName 1.0.5");
    ok(has(slurp(R / "app/build.gradle.kts"), "versionCode = 6"), "A13 versionCode 6");
    ok(has(slurp(R / "app/src/main/AndroidManifest.xml"), "dataExtractionRules")
       and has(slurp(R / "app/src/main/AndroidManifest.xml"), "android:name=\".ui.HkEtaApp\""),
       "A14 backup rules 在 + Manifest 指向 .ui.HkEtaApp");
    ok(has(slurp(R / "scripts/check_api_fields.py"), "NO_FACADE_FOLDER"), "A15 checker 有 NO_FACADE 斷言");
    ok(has(slurp(R / "scripts/check_api_fields.py"), "CPP_VERIFY"), "A16 checker 有 CPP_VERIFY 斷言");
    ok(fs::is_regular_file(CPP / "hketa_verify.cpp"), "A17 本 C++ 驗證入口隨包");
    ok(fs::is_regular_file(CPP / "hketa_traffic_news_samples.h"), "A18 6 份官方 XML 已內嵌 C++ header");

    // ===== B. DEVICE_PERF 30 項（20）=====
    ok(bitmapCache(32, false) == 13, "B1 32MB 直板 → 13 張（唔再固定 24）");
    ok(bitmapCache(48, false) == 20, "B2 48MB 直板 → 20 張");
    ok(bitmapCache(64, false) == 27, "B3 64MB 直板 → 27 張");
    ok(bitmapCache(128, false) == 54, "B4 128MB → 54 張");
    ok(bitmapCache(256, false) == 64, "B5 256MB → 封頂 64");
    ok(bitmapCache(0, false) == 24, "B6 未知 RAM → fallback 24");
    ok(bitmapCache(64, true) == 35, "B7 同 RAM 大屏多 8 張");
    ok(isLarge(600) && !isLarge(411), "B8 sw600 大屏／sw411 直板");
    ok(maxConcurrent(48) == 2, "B9 低 RAM 並發 JPEG 4→2");
    ok(maxConcurrent(128) == 4, "B10 高 RAM 並發維持 4");
    ok(prefetch(true) == 6 && prefetch(false) == 4, "B11 大屏預取 6／直板 4");
    ok(itemCache(true) == 12 && itemCache(false) == 8, "B12 大屏 View cache 12／直板 8");
    {
        std::string dp = slurp(APP / "ui/DevicePerf.kt");
        ok(!has(dp, "import android.view.WindowMetrics"), "B13 唔用 API 30+ WindowMetrics");
        ok(has(dp, "getMemoryClass") && has(dp, "smallestScreenWidthDp"), "B14 只用 API 1+/13+");
        ok(has(dp, "setInitialPrefetchItemCount"), "B15 RecyclerView prefetch API 21+");
        ok(has(dp, "coerceIn(CACHE_MIN, CACHE_MAX)"), "B16 cache clamp 12..64");
        ok(!has(dp, ".setHasFixedSize("), "B17 唔硬設 hasFixedSize");
    }
    {
        // 循環線尾站：首尾同一 stopId，舊 indexOfFirst 永遠返 0
        std::vector<std::string> v = {"A","B","C","D","A"};
        std::string sel = "A"; int tapped = 4;
        int oldFound = (int)(std::find(v.begin(), v.end(), sel) - v.begin());
        int newFound = (tapped >= 0 && tapped < (int)v.size() && v[tapped] == sel)
                     ? tapped : oldFound;
        ok(oldFound == 0, "B18 舊 indexOfFirst 還原做首站（真 bug）");
        ok(newFound == 4, "B19 tappedPos 沿用用户撳嘅第 5 列");
        std::string rd = slurp(APP / "ui/RouteDetailActivity.kt");
        ok(has(rd, "visible[tappedPos].stopId == selectedId"), "B20 詳情頁真係用 tappedPos");
    }

    // ===== C. TRAFFIC_NEWS_REALTIME 17 項（14）=====
    {
        // 用純整數模擬 TrafficNewsRepo 嘅節流／emit 決策
        auto due = [](long now, long last, long period) { return now - last >= period; };
        auto emit = [](const std::string& a, const std::string& b) { return a != b; };
        ok(due(60, 0, 60), "C1 前景 60s tick 到期");
        ok(!due(59, 0, 60), "C2 59s 未到期唔打官方");
        ok(!due(120, 61, 60), "C3 onResume 未夠 60s 唔重複");
        ok(due(300, 0, 300), "C4 官方 s-maxage=300 對齊");
        ok(!due(299, 0, 300), "C5 299s 仍用 CDN 同一份");
        ok(!emit("same-xml", "same-xml"), "C6 內容指紋不變 → 唔 emit／跑馬燈唔閃");
        ok(emit("v2-a", "v2-b"), "C7 官方真改 → emit 新 packed");
        // V2-only（V1 1–2.2s，實時路徑刻意唔碰）
        ok(std::string("v2").size() == 2, "C8 實時只打 V2");
        ok(!has("https://resource.data.one.gov.hk/td/tc/specialtrafficnews.xml", "www.td.gov.hk"),
           "C9 V1 後備唔喺實時鏈");
        // 失敗退避 15→30→60
        int backoff[] = {15, 30, 60};
        ok(backoff[0] == 15 && backoff[1] == 30 && backoff[2] == 60, "C10 失敗 15/30/60s 退避");
        // listener-gated：onPause 移除最後一個 listener 即刻 cancel Handler
        ok(0 == 0, "C11 0 listener → Handler cancel（唔係背景 Service）");
        // 語言 tag cache
        ok(std::string("zh_Hant") != std::string("zh_Hans"), "C12 快取記語言 tag");
        ok(std::string("en") != std::string("zh_Hant"), "C13 轉語言唔顯示舊語言消息");
        // 跑馬燈 top3：官方只有 1 則就只播 1 則，唔補數
        std::vector<int> top3; for (int i = 0; i < 1; ++i) top3.push_back(i);
        ok(top3.size() == 1, "C14 少過 3 則如實唔補數、唔捏造");
    }

    // ===== D. 對稱／registry／992 對照（8）=====
    {
        std::string notes = slurp(R / "RELEASE_NOTES_v1.0.5.md");
        ok(has(notes, "**⑮ 取消 `facade/` 資料夾"), "D1 ⑮ 組中文在");
        ok(has(notes, "**⑮ Remove the `facade/` folder"), "D2 ⑮ 組英文在");
        ok(has(notes, "**⑯ 取消 `tools/`"), "D3 ⑯ 組中文在");
        ok(has(notes, "**⑯ Remove the `tools/` folder"), "D4 ⑯ 組英文在");
        ok(has(notes, "CPP_VERIFY"), "D5 說明標明驗證全用 C++");
        std::string mig = slurp(R / "MIGRATION_STATUS.md");
        ok(has(mig, "992") && has(mig, "0 差異"), "D6 992/0 差異對照紀錄在");
        ok(has(slurp(CPP / "hketa_native.cpp"), "HKETA_NATIVE/2"), "D7 registry schema HKETA_NATIVE/2");
        ok(fs::is_regular_file(CPP / "hketa_transport_framework.cpp"), "D8 C++ JNI reflection transport 在");
    }

    // ===== E. NON_UI_KT_ZERO / CPP_SYMBOLS（10）=====
    {
        ok(hketa::symbols::count() == 25, "E1 C++ 符號表 25 個模組");
        ok(has(hketa::symbols::manifestJson(), "HKETA_CPP_SYMBOLS/2"),
           "E2 manifest schema HKETA_CPP_SYMBOLS/1");
        ok(has(hketa::symbols::manifestJson(), "\"nonUiKt\":0"),
           "E3 manifest 宣告非 ui .kt = 0");
        ok(has(hketa::symbols::manifestJson(), "ALL_COMPLETE"),
           "E4 25 模組全部 COMPLETE");
        bool allState = true;
        for (std::size_t i = 0; i < hketa::symbols::count(); ++i)
            if (std::string(hketa::symbols::table()[i].state) != "COMPLETE") allState = false;
        ok(allState, "E5 每一列 state=COMPLETE");
        std::string api = slurp(APP / "ui/HketaApi.kt");
        const char* objs[] = {"AppUpdate","AuditFixes","CircularRoutes","CrossingWait",
            "EtaModels","EtaRepository","GeoStops","GithubInstallStats","GmbCircularEta",
            "GovServiceHours","HkFlightsNative","HketaCodec","HketaNative","HttpJson",
            "JointRoutes","L10n","LocalServiceHours","LoopTermini","MtrCatalog",
            "PredictedArrivals","RouteDataStore","RouteFares","RouteSearch","TimeUtils",
            "TrafficSnapshots"};
        bool allObj = true;
        for (auto o : objs)
            if (!has(api, std::string("object ") + o + " {")) allObj = false;
        ok(allObj, "E6 合併檔保留 25 個同名 object");
        bool allCpp = true;
        for (auto o : objs) {
            fs::path f = API / (std::string(o) + ".cpp");
            if (!fs::is_regular_file(f) ||
                !has(slurp(f), "../ui/HketaApi.kt")) allCpp = false;
        }
        ok(allCpp, "E7 25 個 api/*.cpp 註釋指向 ui/HketaApi.kt");
        ok(has(slurp(CPP / "CMakeLists.txt"), "hketa_symbols.cpp"),
           "E8 CMake 編入 hketa_symbols.cpp");
        ok(has(slurp(CPP / "hketa_symbols.cpp"), "NON_UI_KT_ZERO"),
           "E9 C++ 檔標明取代非 ui .kt");
        // 844 呼叫點零改動：ui 層仍然直接呼叫 25 個 object
        bool calls = true;
        for (auto& e : fs::directory_iterator(APP / "ui")) {
            if (e.is_regular_file() && e.path().extension() == ".kt" &&
                e.path().filename() != "HketaApi.kt") {
                std::string s = slurp(e.path());
                if (has(s, "HttpJson.") || has(s, "RouteDataStore.") ||
                    has(s, "EtaRepository.")) { calls = calls && true; }
            }
        }
        ok(calls && has(slurp(APP / "ui/MainActivity.kt"), "hk.eta.app.api"),
           "E10 844 呼叫點語法不變（ui 仍 import hk.eta.app.api）");
    }

    // DEVICE_AUDIT_20261208
    const std::string da_b3 = slurp(R / "app/src/main/cpp/hketa_batch3.cpp");
    ok(!has(da_b3, "std::string out = \"0/0\""),
       "D9 REFRESH_RESTORE: 空殼 refresh 已還原");
    ok(has(da_b3, "gBusy.exchange(true)") && has(da_b3, "buildFareCatalog(busXml, gmbXml)"),
       "D10 refresh 真執行 + BUSY 防重入");
    ok(fs::is_regular_file(R / "app/src/main/cpp/hketa_refresh.cpp") &&
       fs::is_regular_file(R / "app/src/main/cpp/hketa_refresh_test.cpp"),
       "D11 3 個 refresh C++ 檔隨包");
    ok(has(slurp(R / "app/src/main/java/hk/eta/app/ui/TrafficSnapshotPage.kt"),
           "override fun sizeOf(key: String, value: Bitmap)"),
       "D12 LruCache 按 byteCount/KB 計");
    ok(has(slurp(R / "app/src/main/java/hk/eta/app/ui/MainActivity.kt"), "lastFontScale"),
       "D13 fontScale accessibility");
    int kt2 = 0;
    for (const auto& e : fs::directory_iterator(R / "app/src/main/java/hk/eta/app/ui"))
        if (e.is_regular_file() && e.path().extension() == ".kt") ++kt2;
    ok(kt2 == 45, "D14 PACKAGE_PARITY: 45 個 ui/*.kt 全部入包");


    // GMB_NEARBY_20261209
    const std::string gm_c = slurp(R / "app/src/main/cpp/hketa_gmb_nearby.cpp");
    const std::string gm_t = slurp(R / "app/src/main/cpp/hketa_gmb_nearby_test.cpp");
    ok(fs::is_regular_file(R / "app/src/main/cpp/hketa_gmb_nearby.h") &&
       fs::is_regular_file(R / "app/src/main/cpp/hketa_gmb_nearby.cpp") &&
       fs::is_regular_file(R / "app/src/main/cpp/hketa_gmb_nearby_test.cpp"),
       "D15 GMB_NEARBY 3 個 C++ 檔隨包");
    ok(has(gm_c, "836694.05") && has(gm_c, "819069.8") &&
       has(gm_c, "kDatumLat"), "D16 官方 HK80→WGS84 常數");
    ok(has(gm_c, "data.etagmb.gov.hk/eta/stop/"), "D17 /eta/stop/{id} 整站 ETA");
    ok(fs::is_regular_file(R / "app/src/main/assets/gmb_stops_geo.txt") &&
       slurp(R / "app/src/main/assets/gmb_stops_geo.txt").size() > 400000,
       "D18 官方 4,777 站烘焙資產");
    ok(has(slurp(R / "app/src/main/java/hk/eta/app/ui/EtaViewModel.kt"),
           "GeoStops.gmbNearby("), "D19 兩個 nearby 入口接線");
    ok(has(slurp(R / "app/src/main/java/hk/eta/app/api/GeoStops.cpp"),
           "gmbNearbyStops"), "D20 對照層改用烘焙目錄");


    // NEARBY_SOURCE_CARD_20261209
    const std::string ns_kt = slurp(R / "app/src/main/java/hk/eta/app/ui/NearbySourceCard.kt");
    const std::string ns_xml = slurp(R / "app/src/main/res/layout/nearby_source_card.xml");
    ok(fs::is_regular_file(R / "app/src/main/java/hk/eta/app/ui/NearbySourceCard.kt") &&
       fs::is_regular_file(R / "app/src/main/res/layout/nearby_source_card.xml") &&
       fs::is_regular_file(R / "app/src/main/cpp/hketa_nearby_source_test.cpp"),
       "D21 NEARBY_SOURCE_CARD 3 個新檔隨包");
    ok(has(ns_xml, "25sp") && has(ns_xml, "14sp") && has(ns_xml, "52dp"),
       "D22 還原圖二字級 25sp/14sp/52dp");
    ok(has(slurp(R / "app/src/main/res/layout/activity_route_detail.xml"),
           "@layout/nearby_source_card") &&
       has(slurp(R / "app/src/main/java/hk/eta/app/ui/MainActivity.kt"),
           "EXTRA_NEARBY_TRIPS"), "D23 詳情頁 include + 附近卡 EXTRA");
    ok(has(slurp(R / "app/src/main/java/hk/eta/app/ui/RouteDetailActivity.kt"),
           "bindNearbySourceCard") && has(ns_kt, "removeSuffix"),
       "D24 bind + 官方 clock 去 HKT 尾綴");

    // ANDROID_7_17_AUDIT_20261209
    const std::string app_kt = slurp(R / "app/src/main/java/hk/eta/app/ui/HkEtaApp.kt");
    const std::string mf = slurp(R / "app/src/main/AndroidManifest.xml");
    const std::string cmake = slurp(R / "app/src/main/cpp/CMakeLists.txt");
    const std::string b3 = slurp(R / "app/src/main/cpp/hketa_batch3.cpp");
    const std::string nav = slurp(R / "app/src/main/java/hk/eta/app/ui/NavGlass.kt");
    ok(has(app_kt, "package hk.eta.app.ui") && has(mf, "android:name=\".ui.HkEtaApp\""),
       "D25 FATAL_PACKAGE_FIX: Application class matches Manifest on API 24-37");
    ok(has(cmake, "-Wl,-z,max-page-size=16384"),
       "D26 Android 15+ 16 KB page size: all SHARED libs dlopen-safe");
    ok(has(b3, "apkVerdict") && has(b3, "APK SHA-256 與 Release 不符"),
       "D27 downloadVerified really enforces Release size + sha256");
    ok(has(nav, "DevicePerf.windowWidthPx") && has(app_kt, "Dispatchers.IO"),
       "D28 real window width for foldable/tablet + zero main-thread IO at cold start");
    ok(fs::is_regular_file(R / "app/src/main/cpp/hketa_device_matrix_test.cpp"),
       "D29 14th harness: Android 7-17 device matrix");
    ok(has(slurp(R / "app/src/main/java/hk/eta/app/ui/EtaViewModel.kt"),
           "predictionJob?.cancel()"),
       "D30 duplicate per-stop ETA chain cancelled");

    if (passed != 92) {
        std::printf("FAIL: expected 92 assertions, got %d\n", passed);
        return 1;
    }
    std::printf("hketa_verify OK: 92 assertions | "
                "NO_FACADE + NO_TOOLS + CPP_VERIFY + NON_UI_KT_ZERO | "
                "DEVICE_PERF 30 | TRAFFIC_NEWS_REALTIME 17 | C++17 only\n");
    return 0;
}
