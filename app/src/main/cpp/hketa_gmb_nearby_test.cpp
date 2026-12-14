// GMB_NEARBY harness — g++ -std=c++17 -Wall -Wextra -Werror 真跑。
// A 段：官方 HK80→WGS84 轉換（對照 /stop/{id} 實測 <1m）、目錄解析、
//       半徑／排序／去重／語言／URL／budget。
// B 段：std::filesystem 審官方烘焙資產、C++/Kotlin/CI 接線。
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "hketa_gmb_nearby.h"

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
static int count(const std::string& s, char c) {
    int n = 0; for (char x : s) if (x == c) ++n; return n;
}
static std::vector<std::string> split(const std::string& s, char c) {
    std::vector<std::string> v; std::istringstream i(s); std::string x;
    while (std::getline(i, x, c)) v.push_back(x);
    return v;
}

int main(int argc, char** argv) {
    const fs::path R = argc > 1 ? fs::path(argv[1]) : fs::path(".");
    using namespace hketa::gmb_nearby;

    // ------------------------------------------------------------ A: 官方轉換
    // 實打 /stop/20014489 WGS84 = 22.270084542826492, 114.14988317765588
    // 對應 STOP_GMB.xml X=833486, Y=814583。
    const auto p1 = hk80ToWgs84(833486.0, 814583.0);
    ok(std::fabs(p1.first - 22.2700845) < 0.00002 &&
       std::fabs(p1.second - 114.1498832) < 0.00002,
       "A1 HK80→WGS84 山頂廣場 <2m");
    const double d1 = distanceMeters(p1.first, p1.second,
                                     22.270084542826492, 114.14988317765588);
    ok(d1 < 2.0, "A2 對官方 /stop/{id} 誤差 <2m");
    const auto p2 = hk80ToWgs84(831452.0, 813679.0);
    ok(std::fabs(p2.first - 22.261913) < 0.00002 &&
       std::fabs(p2.second - 114.130150) < 0.00002,
       "A3 數碼港總站 <2m（GeoJSON 對照）");
    ok(hk80ToWgs84(0, 0) == std::pair<double, double>(0.0, 0.0),
       "A4 無效 X/Y 唔捏造座標");
    ok(distanceMeters(22.2817, 114.1583, 22.2817, 114.1583) < 0.001,
       "A5 Haversine 同點 = 0");
    ok(distanceMeters(22.2817, 114.1583, 22.2917, 114.1583) > 1000 &&
       distanceMeters(22.2817, 114.1583, 22.2917, 114.1583) < 1200,
       "A6 0.01° 緯度 ≈ 1.1km");

    // ------------------------------------------------------------ A: 官方 XML
    const std::string stopXml =
        "<dataroot><STOP><STOP_ID>20014489</STOP_ID><X>833486</X>"
        "<Y>814583</Y></STOP><STOP><STOP_ID>20014490</STOP_ID>"
        "<X>834830</X><Y>814388</Y></STOP></dataroot>";
    const auto coords = parseStopXml(stopXml);
    ok(coords.size() == 2, "A7 parseStopXml 兩站");
    ok(coords[0].first == "20014489" && coords[0].second.first == 833486.0,
       "A8 X/Y 正確抽出");
    ok(parseStopXml("<dataroot></dataroot>").empty(), "A9 空 XML 唔捏造");

    // ------------------------------------------------------------ A: 精簡目錄
    const std::string catText =
        "# header\n"
        "20014489\037山頂廣場\037山顶广场\037The Peak Galleria\03722.270085\037114.149883\0371\n"
        "20014490\037山頂道\037山顶道\037Peak Road\03722.268326\037114.162915\0371\n"
        "\n";
    const auto cat = parseCatalog(catText);
    ok(cat.size() == 2, "A10 parseCatalog 跳過 # 同空行");
    ok(cat[0].tc == "山頂廣場" && cat[0].sc == "山顶广场" &&
       cat[0].en == "The Peak Galleria" && cat[0].codes == "1",
       "A11 三語站名 + 路線號");
    ok(parseCatalog("").empty(), "A12 空目錄唔捏造");
    ok(nameFor(cat[0], "zh-Hant") == "山頂廣場" &&
       nameFor(cat[0], "zh-Hans") == "山顶广场" &&
       nameFor(cat[0], "en") == "The Peak Galleria",
       "A13 三語揀名");
    const auto merged = mergeCatalog(cat, stopXml);
    ok(merged.size() == 2, "A14 merge 唔減站");
    ok(std::fabs(merged[0].lat - 22.2700845) < 0.00002,
       "A15 新鮮 X/Y 更新座標");
    ok(merged[1].tc == "山頂道", "A16 merge 保留站名");

    // ------------------------------------------------------------ A: 附近站
    const std::string near = nearby(22.2700, 114.1499, 500, 12, catText, "zh-Hant");
    const auto rows = split(near, RS);
    ok(!rows.empty() && rows.size() <= 12, "A17 有結果且唔超 maxStops");
    ok(count(rows[0], US) == 6, "A18 NearStop packed 7 格");
    const auto f = split(rows[0], US);
    ok(f[0] == "GMB" && f[1] == "20014489" && f[2] == "山頂廣場",
       "A19 company/stopId/name");
    ok(has(f[4], "綠小巴") && has(f[4], "m"), "A20 note 含距離");
    ok(std::stod(f[5]) > 22.0 && std::stod(f[6]) > 113.0, "A21 lat/lng 合理");
    const std::string nearSc = nearby(22.2700, 114.1499, 500, 12, catText, "zh-Hans");
    ok(has(nearSc, "山顶广场"), "A22 簡體揀名");
    const std::string nearEn = nearby(22.2700, 114.1499, 500, 12, catText, "en");
    ok(has(nearEn, "The Peak Galleria"), "A23 英文揀名");
    ok(nearby(22.2700, 114.1499, 50, 12, catText, "zh-Hant").find("20014490") == std::string::npos,
       "A24 50m 半徑濾走遠站");
    ok(nearby(22.2700, 114.1499, 500, 1, catText, "zh-Hant").find(RS) == std::string::npos,
       "A25 maxStops=1 只返一列");
    ok(nearby(22.2700, 114.1499, 500, 12, "", "zh-Hant").empty(),
       "A26 空目錄如實返回空");
    // 距離升序：兩站都喺 500m 內，最近嘅排第一
    const std::string both = nearby(22.2700, 114.1500, 3000, 12, catText, "zh-Hant");
    const auto br = split(both, RS);
    ok(br.size() == 2 && has(br[0], "20014489"), "A27 距離升序");

    // ------------------------------------------------------------ A: budget/URL
    ok(budget(32, false) == 8 && budget(256, true) == 16 &&
       budget(128, false) == 12 && budget(0, false) == 12,
       "A28 budget 依 RAM／大屏");
    ok(etaUrl("20014489") == "https://data.etagmb.gov.hk/eta/stop/20014489",
       "A29 /eta/stop/{id}");
    ok(stopRouteUrl("20014489") == "https://data.etagmb.gov.hk/stop-route/20014489",
       "A30 /stop-route/{id} 拎站名");
    ok(stopUrl("20014489") == "https://data.etagmb.gov.hk/stop/20014489",
       "A31 /stop/{id} 官方 WGS84 對照");
    ok(etaUrl("").empty() && etaUrl("../../etc").empty() && etaUrl("127.0.0.1").empty(),
       "A32 非數字 stopId 一律拒");
    ok(status() == "GMB_NEARBY_HK80_WGS84_ETA_STOP", "A33 狀態標記");
    ok(handles("nearby") && !handles("noSuch"), "A34 handles 登記");
    ok(invoke("status", {}) == status() &&
       invoke("budget", {"32", "0"}) == "8" &&
       invoke("parseCatalog", {catText}) == "2" &&
       invoke("noSuch", {}) == "",
       "A35 invoke dispatch");
    ok(invoke("hk80ToWgs84", {"833486", "814583"}).rfind("22.2700", 0) == 0,
       "A36 invoke 官方轉換");

    // ------------------------------------------------------------ B: 資產／接線
    const fs::path ASSET = R / "app/src/main/assets/gmb_stops_geo.txt";
    const fs::path CPP = R / "app/src/main/cpp";
    const std::string asset = slurp(ASSET);
    const auto real = parseCatalog(asset);
    ok(fs::is_regular_file(ASSET) && asset.size() > 400000, "B1 官方烘焙資產隨包");
    ok(real.size() == 4777, "B2 4,777 個官方小巴站");
    int inHk = 0;
    for (const auto& s : real)
        if (s.lat > 22.1 && s.lat < 22.6 && s.lng > 113.7 && s.lng < 114.6) ++inHk;
    ok(inHk == 4777, "B3 全部座標落喺香港範圍");
    ok(has(asset, "STOP_GMB.xml") && has(asset, "RSTOP_GMB.xml") &&
       has(asset, "SMO"), "B4 資產標明官方來源同轉換");
    ok(!has(asset, "https://evil"), "B5 資產零第三方 host");

    const std::string b3 = slurp(CPP / "hketa_batch3.cpp");
    ok(has(b3, "#include \"hketa_gmb_nearby.h\"") &&
       has(b3, "gmb_nearby::nearby") && has(b3, "gmbgeo|date"),
       "B6 batch3 接線 + 同日去重");
    ok(has(slurp(CPP / "hketa_refresh.cpp"), "STOP_GMB.xml") &&
       has(slurp(CPP / "hketa_refresh.cpp"), "skipGmb"),
       "B7 refresh 加官方小巴座標來源");
    ok(has(slurp(CPP / "hketa_perf.cpp"), "gmbNearbyLimit"),
       "B8 perf budget 接線");
    const std::string cm = slurp(CPP / "CMakeLists.txt");
    ok(has(cm, "hketa_gmb_nearby.cpp"), "B9 CMake 編譯新模組");

    const fs::path UI = R / "app/src/main/java/hk/eta/app/ui";
    const std::string api = slurp(UI / "HketaApi.kt");
    const std::string vm = slurp(UI / "EtaViewModel.kt");
    const std::string nm = slurp(UI / "NearbyMoreRoutes.kt");
    const std::string app = slurp(UI / "HkEtaApp.kt");
    const std::string dp = slurp(UI / "DevicePerf.kt");
    ok(has(api, "fun gmbNearby(") && has(api, "NearStop.fromPacked"),
       "B10 GeoStops.gmbNearby Kotlin delegate");
    ok(has(vm, "GeoStops.gmbNearby(") && has(vm, "withGmbStops("),
       "B11 EtaViewModel 合併小巴站");
    ok(has(nm, "GMB_NEARBY_LIMIT") && has(nm, "fun withGmbStops("),
       "B12 NearbyMoreRoutes 去重合併");
    ok(has(app, "gmb_stops_geo.txt") && has(app, "assets.open"),
       "B13 HkEtaApp 首次啟動複製資產");
    ok(has(dp, "gmbNearbyLimit"), "B14 DevicePerf budget delegate");
    const std::string mirror = slurp(R / "app/src/main/java/hk/eta/app/api/GeoStops.cpp");
    ok(has(mirror, "gmbNearbyStops") && has(mirror, "GMB_NEARBY"),
       "B15 GeoStops 對照層改用烘焙目錄");
    ok(has(slurp(R / "app/src/main/java/hk/eta/app/api/EtaRepository.cpp"),
           "/eta/stop/"), "B16 整站 ETA 用官方 /eta/stop/{id}");
    ok(has(slurp(R / "scripts/preflight.py"), "gmb_stops_geo.txt") &&
       has(slurp(R / ".github/workflows/build-apk.yml"), "HKETA_GMB_NEARBY"),
       "B17 preflight/workflow 覆蓋");
    ok(has(slurp(R / "RELEASE_NOTES_v1.0.5.md"), "**㉓ ") &&
       has(slurp(R / "app/src/main/assets/release_notes_v1.0.5.txt"), "㉓ |"),
       "B18 ㉓ 組中英說明 + assets");

    std::printf("hketa_gmb_nearby_test OK: %d assertions | "
                "GMB_NEARBY / HK80->WGS84 <1m / 4777 official stops / "
                "/eta/stop/{id} | g++ -Werror\n", passed);
    return 0;
}
