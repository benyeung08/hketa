// DEVICE_PERF_CPP harness — g++ -std=c++17 -Wall -Wextra -Werror 真跑。
// A 段：純決策。B 段：C++ filesystem 直接審 Kotlin glue 同 CI。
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
static std::string call(const std::string& m,
                        std::initializer_list<std::string> a = {}) {
    return hketa::perf::invoke(m, std::vector<std::string>(a));
}

int main(int argc, char** argv) {
    const fs::path ROOT = argc > 1 ? fs::path(argv[1]) : fs::path(".");
    const fs::path CPP = ROOT / "app/src/main/cpp";
    const fs::path UI = ROOT / "app/src/main/java/hk/eta/app/ui";
    const fs::path RES = ROOT / "app/src/main/res";

    // ---- A: 圖片解碼取樣 ----
    ok(call("jpegSampleSize", {"3200","2400","800","600"}) == "4", "A1 4x sample");
    ok(call("jpegSampleSize", {"1600","1200","800","600"}) == "2", "A2 2x sample");
    ok(call("jpegSampleSize", {"800","600","800","600"}) == "1", "A3 唔放大");
    ok(call("jpegSampleSize", {"640","480","800","600"}) == "1", "A4 細圖原尺寸");
    ok(call("jpegSampleSize", {"0","0","800","600"}) == "1", "A5 壞 bounds 容錯");
    ok(call("jpegSampleSize", {"100000","100000","1","1"}) == "64", "A6 sample 上限 64");
    ok(call("jpegSampleSize", {"3200","100","800","600"}) == "1", "A7 兩邊都要滿足");
    // ---- A: 位元組上限 + 低 RAM ----
    ok(call("jpegMaxBytes", {"64"}) == "2097152", "A8 低 RAM 2MB cap");
    ok(call("jpegMaxBytes", {"95"}) == "2097152", "A9 邊界 95");
    ok(call("jpegMaxBytes", {"96"}) == "4194304", "A10 正常 4MB cap");
    ok(call("jpegMaxBytes", {"256"}) == "4194304", "A11 平板 4MB cap");
    ok(call("jpegMaxBytes", {"0"}) == "4194304", "A12 未知 memory class fallback");
    ok(call("jpegUse565", {"64"}) == "1", "A13 低 RAM RGB_565 慳一半記憶體");
    ok(call("jpegUse565", {"96"}) == "0", "A14 正常 ARGB_8888");
    ok(call("jpegUse565", {"0"}) == "0", "A15 未知唔降質");
    ok(call("imageGateWaitMs") == "1500", "A16 semaphore 有界等待");
    ok(call("imageTimeoutMs") == "12000", "A17 連線 timeout 不變");
    // ---- A: 視窗尺寸優先（摺疊／分割畫面）----
    ok(call("windowWidthPx", {"1080","720"}) == "720", "A18 split-screen 用視窗闊度");
    ok(call("windowWidthPx", {"1080","0"}) == "1080", "A19 未量度 fallback DisplayMetrics");
    ok(call("windowHeightPx", {"1920","1100"}) == "1100", "A20 視窗高度優先");
    ok(call("windowHeightPx", {"1920","0"}) == "1920", "A21 高度 fallback");
    ok(call("windowSizeClass", {"400"}) == "1" &&
       call("windowSizeClass", {"600"}) == "2" &&
       call("windowSizeClass", {"840"}) == "3", "A22 官方窗口大小類別");
    ok(call("bottomInsetDp", {"800","400"}) == "200" &&
       call("bottomInsetDp", {"1200","720"}) == "240", "A23 大屏底部預留對齊");
    // ---- A: 玻璃昂貴探測快取 ----
    ok(call("probeCacheMs") == "30000", "A24 probe 30s epoch");
    ok(call("probeEpoch", {"29999"}) == "0" &&
       call("probeEpoch", {"30000"}) == "1" &&
       call("probeEpoch", {"60000"}) == "2", "A25 epoch 邊界");
    ok(!hketa::perf::handles("noSuchMethod") &&
       hketa::perf::handles("jpegSampleSize"), "A26 method 白名單");

    // ---- B: Kotlin glue / CI 靜態審計（C++ 直接做，唔靠 Python）----
    const std::string dp = slurp(UI / "DevicePerf.kt");
    const std::string snap = slurp(UI / "TrafficSnapshotPage.kt");
    const std::string glass = slurp(UI / "NavGlass.kt");
    const std::string main = slurp(UI / "MainActivity.kt");
    const std::string repo = slurp(UI / "TrafficNewsRepo.kt");
    const std::string batch3 = slurp(CPP / "hketa_batch3.cpp");
    const std::string transport = slurp(CPP / "hketa_transport_framework.cpp");
    const std::string nat = slurp(CPP / "hketa_native.cpp");
    const std::string cmake = slurp(CPP / "CMakeLists.txt");
    const std::string wf = slurp(ROOT / ".github/workflows/build-apk.yml");
    const std::string br = slurp(RES / "xml/backup_rules.xml");
    const std::string der = slurp(RES / "xml/data_extraction_rules.xml");
    const std::string prefs = slurp(UI / "ChatPrefs.kt");
    const std::string chatAct = slurp(UI / "ChatActivity.kt");

    ok(has(dp, "HketaNative.invoke(\"Perf\"") &&
       has(dp, "fun jpegSampleSize") && has(dp, "fun jpegMaxBytes") &&
       has(dp, "fun windowWidthPx"), "B1 DevicePerf delegate 去 C++ Perf");

    ok(has(snap, "tryAcquire") && has(snap, "readCapped") &&
       has(snap, "inJustDecodeBounds") && has(snap, "inSampleSize") &&
       has(snap, "inPreferredConfig") &&
       has(transport, "setUseCaches") && has(transport, "JNI_FALSE"),
       "B2 圖片載入 bounded + sampled decode");
    ok(!has(snap, "gate.acquire()"), "B3 無界 acquire 已移除");
    ok(has(snap, "CancellationException") && has(snap, "throw e"),
       "B4 協程取消照舊 propagate");

    ok(has(glass, "private fun cheapKey(") && has(glass, "lastCheapKeys") &&
       has(glass, "NavGlassCompat.materialProbe(activity)") &&
       has(glass, "DevicePerf.windowWidthPx"),
       "B5 玻璃兩段去重 + 視窗尺寸");
    ok(has(glass, "fun prepareSelection") && has(main, "NavGlass.prepareSelection(this)"),
       "B6 selectTab 7 次 Settings 讀合併做 1 次");

    ok(has(repo, "\"HttpJson\", \"getXml\"") && has(batch3, "m == \"getXml\"") &&
       has(batch3, "htmlDocument") && has(batch3, "starts(s, \"<?xml\")"),
       "B7 官方 XML 路徑修復接入");
    ok(has(transport, "DeleteLocalRef(urlCls)") &&
       has(transport, "DeleteLocalRef(c)") &&
       has(transport, "kMaxBody"), "B8 JNI local ref + body cap");
    ok(has(nat, "cls == \"Perf\"") && has(cmake, "hketa_perf.cpp") &&
       has(wf, "HKETA_PERF_CPP"), "B9 Perf 接入 native/CMake/CI");

    ok(has(prefs, "\"hketa_chat\"") &&
       has(br, "hketa_chat.xml") && has(der, "hketa_chat.xml") &&
       has(chatAct, "chat(\"validEndpoint\", endpoint)"),
       "B10 聊天本機資料唔再備份 + 傳送前覆核端點");

    // DEVICE_PERF_2 / LOAD_ADAPTIVE_ETA_BATCH
    ok(call("etaBatchSize", {"32", "0"}) == "6" &&
       call("etaBatchSize", {"32", "1"}) == "8", "adaptive batch: low RAM");
    ok(call("etaBatchSize", {"128", "0"}) == "12" &&
       call("etaBatchSize", {"128", "1"}) == "16", "adaptive batch: normal / large");
    ok(call("etaBatchSize", {"0", "0"}) == "12", "adaptive batch: unknown RAM keeps legacy 12");
    ok(call("etaBatchDelayMs", {"32", "0"}) == "160" &&
       call("etaBatchDelayMs", {"128", "1"}) == "80" &&
       call("etaBatchDelayMs", {"128", "0"}) == "120", "adaptive batch delay");

    // NETWORK_BUDGET_DECOUPLED_20261209 — 直板 / 摺疊 / 平板共用網絡預算
    ok(call("etaNetworkBatchSize", {"32"}) == "6" &&
       call("etaNetworkBatchSize", {"128"}) == "12" &&
       call("etaNetworkBatchSize", {"0"}) == "12",
       "network batch: low RAM 6 / normal 12 / unknown 12");
    ok(call("etaNetworkDelayMs", {"32"}) == "160" &&
       call("etaNetworkDelayMs", {"128"}) == "120" &&
       call("etaNetworkDelayMs", {"0"}) == "120",
       "network delay: RAM only");
    ok(call("etaNetworkBatchSize", {"32", "1"}) == call("etaNetworkBatchSize", {"32"}) &&
       call("etaNetworkBatchSize", {"128", "1"}) == call("etaNetworkBatchSize", {"128"}) &&
       call("etaNetworkDelayMs", {"32", "1"}) == call("etaNetworkDelayMs", {"32"}) &&
       call("etaNetworkDelayMs", {"128", "1"}) == call("etaNetworkDelayMs", {"128"}),
       "large-screen flag MUST NOT raise official ETA API concurrency");
    ok(call("batchDelayCount", {"0"}) == "0" &&
       call("batchDelayCount", {"1"}) == "0" &&
       call("batchDelayCount", {"3"}) == "2" &&
       call("batchDelayCount", {"7"}) == "6",
       "delay only BETWEEN batches, last batch never waits");
    ok(call("windowSizeClass", {"400"}) == "1" &&
       call("windowSizeClass", {"600"}) == "2" &&
       call("windowSizeClass", {"840"}) == "3",
       "COMPACT / MEDIUM / EXPANDED thresholds 600 / 840");


    // LRU_CACHE_KILOBYTES: 以 KB 計，唔再係「張數」。
    ok(hketa::perf::invoke("bitmapCacheKb", {"32", "0"}) == "4096", "KB1 低 RAM 直板 4MB");
    ok(hketa::perf::invoke("bitmapCacheKb", {"256", "1"}) == "24576", "KB2 大屏 clamp 24MB");
    ok(hketa::perf::invoke("bitmapCacheKb", {"0", "0"}) == "4096", "KB3 無資料 fallback");
    ok(hketa::perf::invoke("bitmapCacheKb", {"16", "0"}) == "2048", "KB4 極低 RAM 下限");
    ok(std::stoi(hketa::perf::invoke("bitmapCacheKb", {"64", "1"})) >
       std::stoi(hketa::perf::invoke("bitmapCacheKb", {"64", "0"})), "KB5 大屏多過直板");


    // GMB_NEARBY: 附近小巴站數量依 RAM／大屏動態化，慳官方 429。
    ok(hketa::perf::invoke("gmbNearbyLimit", {"32", "0"}) == "8", "GM1 低 RAM 直板 8 個站");
    ok(hketa::perf::invoke("gmbNearbyLimit", {"256", "1"}) == "16", "GM2 大屏平板 16 個站");
    ok(hketa::perf::invoke("gmbNearbyLimit", {"0", "0"}) == "12", "GM3 無資料 fallback 12");
    ok(std::stoi(hketa::perf::invoke("gmbNearbyLimit", {"256", "1"})) >=
       std::stoi(hketa::perf::invoke("gmbNearbyLimit", {"256", "0"})), "GM4 大屏唔少過直板");

    // NETWORK_BUDGET_DECOUPLED / LAST_BATCH_NO_DELAY Kotlin 接線
    const std::string vm2 = slurp(UI / "EtaViewModel.kt");
    ok(has(dp, "etaNetworkBatchSize") && has(dp, "etaNetworkDelayMs") &&
       has(dp, "batchDelayCount"), "B30 DevicePerf 三個新 wrapper");
    ok(has(vm2, "DevicePerf.etaNetworkBatchSize(memMb)") &&
       has(vm2, "predictionJob?.cancel()") &&
       has(vm2, "batches.forEachIndexed") &&
       has(vm2, "if (bi < delays"), "B31 EtaViewModel 新網絡鏈 + 取消舊 job + 尾批唔等");
    ok(!has(vm2, "DevicePerf.etaBatchSize(memMb, large)") &&
       !has(vm2, "DevicePerf.etaBatchDelayMs(memMb, large)"),
       "B32 舊「大屏加大並發」入口已由網絡鏈移除");
    if (passed != 57) {
        std::printf("FAIL: expected 57 assertions, got %d\n", passed);
        return 1;
    }
    std::printf("hketa_perf_test OK: %d assertions | "
                "DEVICE_PERF_CPP / NETWORK_BUDGET_DECOUPLED / APK_INTEGRITY / REAL_API_XML_FIX / "
                "Android 7-17 phone-foldable-tablet | g++ -Werror\n", passed);
    return 0;
}
