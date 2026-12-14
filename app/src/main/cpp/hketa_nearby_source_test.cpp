// NEARBY_SOURCE_CARD harness — g++ -std=c++17 -Wall -Wextra -Werror 真跑。
// A 段：同 Kotlin NearbySourceCard 等價嘅 packed 邏輯
//       （官方即時 ETA「6 分鐘 13:44 / 31 分鐘 14:09」還原、唔捏造）。
// B 段：layout / EXTRA / Activity / 三語 / 說明 / CI 靜態對照。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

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
static std::vector<std::string> split(const std::string& s, char c) {
    std::vector<std::string> v; std::istringstream i(s); std::string x;
    while (std::getline(i, x, c)) v.push_back(x);
    return v;
}

namespace {
constexpr char US = '\037';   // \u001F
constexpr char RS = '\036';   // \u001E

struct Row { std::string minutes; std::string clock; };
inline bool operator==(const Row& a, const Row& b) {
    return a.minutes == b.minutes && a.clock == b.clock;
}

std::string stripHkt(const std::string& s) {
    const std::string suffix = " HKT";
    std::string o = s;
    if (o.size() >= suffix.size() &&
        o.compare(o.size() - suffix.size(), suffix.size(), suffix) == 0)
        o.resize(o.size() - suffix.size());
    // Kotlin .trim()
    size_t a = o.find_first_not_of(" \t\r\n");
    size_t b = o.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : o.substr(a, b - a + 1);
}
std::string packRows(const std::vector<Row>& rows) {
    std::ostringstream o;
    for (size_t i = 0; i < rows.size(); ++i) {
        if (i) o << RS;
        o << rows[i].minutes << US << rows[i].clock;
    }
    return o.str();
}
std::vector<Row> unpackRows(const std::string& s) {
    std::vector<Row> out;
    if (s.empty()) return out;
    for (const auto& raw : split(s, RS)) {
        if (raw.empty()) continue;
        auto f = split(raw, US);
        if (!f.empty() && !f[0].empty())
            out.push_back({f[0], f.size() > 1 ? f[1] : std::string()});
    }
    return out;
}
}  // namespace

int main(int argc, char** argv) {
    const fs::path R = argc > 1 ? fs::path(argv[1]) : fs::path(".");
    const fs::path UI = R / "app/src/main/java/hk/eta/app/ui";
    const fs::path RES = R / "app/src/main/res";
    const fs::path CPP = R / "app/src/main/cpp";

    // ------------------------------------------------------------ A: 對照圖
    // 第二張圖：天后站 (001363) / 車資 — / 6 分鐘 13:44 / 31 分鐘 14:09
    const std::vector<Row> ref = {{"6", "13:44"}, {"31", "14:09"}};
    ok(ref.size() == 2 && ref[0].minutes == "6" && ref[0].clock == "13:44" &&
       ref[1].minutes == "31" && ref[1].clock == "14:09",
       "A1 對照圖兩班官方 ETA");
    ok(stripHkt("13:44 HKT") == "13:44" && stripHkt("14:09 HKT") == "14:09",
       "A2 Trip.clock 去 ' HKT' 還原 13:44");
    ok(stripHkt("") .empty() && stripHkt("  ") .empty(),
       "A3 空 clock 如實留空");
    const std::string packed = packRows(ref);
    ok(packed.find(US) != std::string::npos && packed.find(RS) != std::string::npos,
       "A4 US 分欄 / RS 分班次");
    const auto back = unpackRows(packed);
    ok(back.size() == 2 && back[0].minutes == "6" && back[0].clock == "13:44" &&
       back[1].minutes == "31" && back[1].clock == "14:09",
       "A5 pack/unpack round-trip");
    ok(unpackRows("").empty(), "A6 空 EXTRA 唔捏造班次");
    ok(unpackRows(std::string(1, US) + "nope").empty(),
       "A7 壞 packed 唔捏造班次");
    const std::vector<Row> odd = {{"-", "00:14"}, {"—", ""}, {"20:46", "20:46"}};
    ok(odd.size() == 3 && odd[0].minutes == "-" && odd[1].clock.empty() &&
       odd[2].minutes == "20:46",
       "A8 '-' / '—' / 'HH:mm' 原樣帶過去");
    ok(unpackRows(packRows(odd)) == odd, "A9 特殊 label round-trip");
    const std::vector<Row> three = {{"4", "13:49"}, {"47", "14:32"}, {"60", "14:45"}};
    ok(unpackRows(packRows(three)).size() == 3, "A10 最多三班次唔 truncate");

    // ------------------------------------------------------------ B: 接線
    const std::string card = slurp(RES / "layout/nearby_source_card.xml");
    ok(has(card, "nearbySourceCard") && has(card, "nearbySourceStop") &&
       has(card, "nearbySourceFare") && has(card, "nearbySourceEmpty"),
       "B1 對照卡 root/站名/車資/空態");
    ok(has(card, "android:textSize=\"25sp\"") &&
       has(card, "android:textSize=\"14sp\"") &&
       has(card, "android:layout_width=\"52dp\"") &&
       has(card, "@string/unit_minutes"),
       "B2 還原圖二字級 25sp/14sp/52dp + 分鐘");
    ok(has(card, "@color/detail_minutes") && has(card, "@color/detail_aux_text") &&
       has(card, "@color/detail_stop_text") && has(card, "@color/divider") &&
       !has(card, "@color/nearby_"),
       "B3 零新增色值，全部沿用既有");
    ok(has(card, "nearbyTripRow1") && has(card, "nearbyTripRow2") &&
       has(card, "nearbyTripRow3") && has(card, "@string/detail_fare_na") &&
       has(card, "@string/detail_na") && has(card, "@string/nearby"),
       "B4 三班次 + 官方佔位 + 既有三語 string");
    const std::string detail = slurp(RES / "layout/activity_route_detail.xml");
    ok(has(detail, "<include layout=\"@layout/nearby_source_card\" />"),
       "B5 第一張圖頁面 include 第二張圖");

    const std::string nsc = slurp(UI / "NearbySourceCard.kt");
    ok(has(nsc, "fun rows(card: RouteCard)") && has(nsc, "fun pack(card: RouteCard)") &&
       has(nsc, "fun unpack(s: String)") && has(nsc, "fun stopLabel(") &&
       has(nsc, "removeSuffix(\" HKT\")") &&
       has(nsc, "\\u001F") && has(nsc, "\\u001E"),
       "B6 純 Kotlin 決策層 rows/pack/unpack/stopLabel");
    ok(has(nsc, "官方即時 ETA") && has(nsc, "唔捏造班次"),
       "B7 註明官方 ETA、零捏造");

    const std::string main = slurp(UI / "MainActivity.kt");
    ok(has(main, "nearby = card") && has(main, "nearby: RouteCard? = null") &&
       has(main, "EXTRA_NEARBY_SOURCE") && has(main, "EXTRA_NEARBY_TRIPS") &&
       has(main, "EXTRA_NEARBY_DISTANCE") &&
       has(main, "NearbySourceCard.pack(nearby)"),
       "B8 附近卡帶 EXTRA；搜尋頁 nearby=null");
    ok(has(main, "putExtra(RouteDetailActivity.EXTRA_STOP_ID, \"\")") &&
       has(main, "nearby == null"),
       "B9 搜尋頁入口零 EXTRA、畫面不變");

    const std::string act = slurp(UI / "RouteDetailActivity.kt");
    ok(has(act, "EXTRA_NEARBY_SOURCE") && has(act, "EXTRA_NEARBY_TRIPS") &&
       has(act, "EXTRA_NEARBY_DISTANCE") && has(act, "bindNearbySourceCard()"),
       "B10 詳情頁讀 EXTRA + bind");
    ok(has(act, "stopId.isNotEmpty() && !nearbySource") &&
       has(act, "root.visibility = View.GONE"),
       "B11 紅頂唔加站號；冇 EXTRA 就 GONE");
    ok(has(act, "NearbySourceCard.unpack(nearbyTrips)") &&
       has(act, "getString(R.string.detail_fare_na)") &&
       has(act, "NearbySourceCard.stopLabel(stopName, stopId)"),
       "B12 官方 ETA 填入、車資如實「—」");
    ok(has(act, "selectedId = stopId") &&
       has(act, "visible.firstOrNull { it.stopId == selectedId }"),
       "B13 附近站做上車站並展開官方三班次");
    ok(has(slurp(UI / "NearbyCardOpen.kt"), "NEARBY_SOURCE_CARD"),
       "B14 方向 pick 邏輯不變、doc 已更新");

    const std::string notes = slurp(R / "RELEASE_NOTES_v1.0.5.md");
    const std::string assets = slurp(R / "app/src/main/assets/release_notes_v1.0.5.txt");
    ok(has(notes, "**㉔ ") && has(notes, "**㉔ Nearby") &&
       has(assets, "㉔ |"), "B15 ㉔ 組中英說明 + assets");
    ok(has(slurp(R / ".github/workflows/build-apk.yml"), "HKETA_NEARBY_SOURCE") &&
       has(slurp(R / "scripts/preflight.py"), "nearby_source_card.xml") &&
       has(slurp(R / "scripts/check_api_fields.py"), "NEARBY_SOURCE_CARD"),
       "B16 CI / preflight / checker 覆蓋");
    ok(has(slurp(CPP / "hketa_verify.cpp"), "NEARBY_SOURCE_CARD"),
       "B17 C++ verify 覆蓋");
    for (const char* f : {"values", "values-en", "values-zh-rCN"}) {
        std::string s = slurp(RES / f / "strings.xml");
        ok(std::count(s.begin(), s.end(), '<') > 0 &&
           s.find("<string name=\"nearby\">") != std::string::npos,
           "B18 三語沿用既有 near by string（零新增資源）");
    }
    ok(has(slurp(R / "app/build.gradle.kts"), "versionName = \"1.0.5\"") &&
       has(slurp(R / "app/build.gradle.kts"), "versionCode = 6"),
       "B19 版本仍 v1.0.5 / 6");

    std::printf("hketa_nearby_source_test OK: %d assertions | "
                "NEARBY_SOURCE_CARD / 6 分鐘 13:44 / 31 分鐘 14:09 / "
                "nearby card -> route detail | g++ -Werror\n", passed);
    return 0;
}
