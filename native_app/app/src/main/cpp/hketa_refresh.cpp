// REFRESH_RESTORE — 官方目錄／車資自動更新決策層（2026-12-08 審計還原）。
#include "hketa_refresh.h"

#include <algorithm>
#include <tuple>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace hketa {
namespace refresh {
namespace {

const char RS = '\x1e';
const char US = '\x1f';
const char* MTR = "https://opendata.mtr.com.hk/data/";

std::vector<Source> makeSources() {
    std::vector<Source> s = {
        // file, label, urls, estBytes(實打 2026-12-08), optional, derived, isFare
        {"gmb_routes.json", "綠小巴路線清單",
         {"https://data.etagmb.gov.hk/route", "https://data.etagmb.gov.hk/route/"},
         3535, false, false, false},
        {"nlb_routes.json", "嶼巴路線清單",
         {"https://rt.data.gov.hk/v2/transport/nlb/route.php?action=list"},
         19181, false, false, false},
        {"mtr_lines_and_stations.csv", "港鐵重鐵線路及車站 CSV",
         {std::string(MTR) + "mtr_lines_and_stations.csv"}, 12000, false, false, false},
        {"light_rail_routes_and_stops.csv", "輕鐵路線及車站 CSV",
         {std::string(MTR) + "light_rail_routes_and_stops.csv"}, 16000, false, false, false},
        {"mtr_bus_stops.csv", "港鐵接駁巴士車站 CSV",
         {std::string(MTR) + "mtr_bus_stops.csv"}, 9000, false, false, false},
        {"ctb_routes.json", "城巴路線清單",
         {"https://rt.data.gov.hk/v2/transport/citybus/route/CTB/",
          "https://rt.data.gov.hk/v2/transport/citybus/route/CTB",
          "https://rt.data.gov.hk/v1/transport/citybus-nwfb/route/CTB/"},
         112752, false, false, false},
        {"kmb_routes.json", "九巴／龍運路線清單",
         {"https://data.etabus.gov.hk/v1/transport/kmb/route/",
          "https://data.etabus.gov.hk/v1/transport/kmb/route"},
         343433, false, false, false},
        {"kmb_stops.json", "九巴／龍運全量站點（選用）",
         {"https://data.etabus.gov.hk/v1/transport/kmb/stop",
          "https://data.etabus.gov.hk/v1/transport/kmb/stop/"},
         1048602, true, false, false},
        // 兩個「派生／選用」來源：無 URL，唔計入 HTTP，但計入 meta 狀態。
        {"ctb_stops.json", "城巴站名快取（單站 API 按需）", {}, 0, true, true, false},
        {"nlb_stops.json", "嶼巴站點（由 66 條路線派生）", {}, 0, true, true, false},
        {"gmb_stops.json", "綠小巴站點索引（單站 API 按需）", {}, 0, true, true, false},
        // 官方車資兩個 ROUTE XML（實打 4.82s + 7.16s，同日去重慳 ~12s）。
        {"ROUTE_GMB.xml", "官方小巴全程車資 XML",
         {"https://static.data.gov.hk/td/routes-fares-xml/ROUTE_GMB.xml"},
         888367, false, false, true},
        {"ROUTE_BUS.xml", "官方巴士全程車資 XML",
         {"https://static.data.gov.hk/td/routes-fares-xml/ROUTE_BUS.xml"},
         1657823, false, false, true},
        // GMB_NEARBY: 4,777 個小巴站嘅 HK80 X/Y。bulk /stop 係 404，
        // 呢份官方 XML 先至係唯一全量座標來源（0.76 MB / ~3s）。
        {"STOP_GMB.xml", "官方專線小巴站座標（HK80）",
         {"https://static.data.gov.hk/td/routes-fares-xml/STOP_GMB.xml"},
         764465, false, false, false, true},
    };
    // LOAD_ORDER: 細檔先寫入，令搜尋頁／站名快取早啲有得用；
    // 大檔（KMB stop 1 MB、車資 1.6 MB）排後，唔阻塞首屏可用資料。
    std::stable_sort(s.begin(), s.end(), [](const Source& a, const Source& b) {
        if (a.isFare != b.isFare) return a.isFare < b.isFare;       // 車資最慢，排最後
    if (a.isGmbGeo != b.isGmbGeo) return a.isGmbGeo < b.isGmbGeo; // GMB 座標都排後
        if (a.derived != b.derived) return a.derived < b.derived;   // 派生來源唔發 HTTP
        return a.estBytes < b.estBytes;                              // 其餘細→大
    });
    return s;
}

std::string tagAttr(const std::string& tag, const std::string& key) {
    const std::string needle = key + "=\"";
    size_t q = tag.find(needle);
    if (q == std::string::npos) return "";
    q += needle.size();
    size_t z = tag.find('"', q);
    return z == std::string::npos ? "" : tag.substr(q, z - q);
}

std::vector<std::string> parseRouteXml(const std::string& xml) {
    std::vector<std::string> out;
    size_t p = 0;
    while ((p = xml.find("<ROUTE", p)) != std::string::npos) {
        size_t e = xml.find('>', p);
        if (e == std::string::npos) break;
        const std::string tag = xml.substr(p, e - p);
        const std::string comp  = tagAttr(tag, "COMPANY_CODE");
        const std::string route = tagAttr(tag, "ROUTE_NAME");
        const std::string seq   = tagAttr(tag, "ROUTE_SEQ");
        const std::string fare  = tagAttr(tag, "FULL_FARE");
        if (!route.empty() && !fare.empty())
            out.push_back(comp + "|" + route + "|" + seq + "=" + fare);
        p = e + 1;
    }
    return out;
}

}  // namespace

const std::vector<Source>& sources() {
    static const std::vector<Source> k = makeSources();
    return k;
}

int totalSources() {
    // 11 個目錄來源（含 3 個派生）＋ 1 個合成 live catalog ＋ 1 個小巴座標。
    return static_cast<int>(sources().size()) - 2 /* 兩個車資 XML 合成一個 */ + 1;
}

std::string todayHk(long long epoch) {
    std::time_t t = static_cast<std::time_t>(epoch + 8LL * 3600LL);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    std::ostringstream o;
    o << (tm.tm_year + 1900) << '-'
      << (tm.tm_mon + 1 < 10 ? "0" : "") << (tm.tm_mon + 1) << '-'
      << (tm.tm_mday < 10 ? "0" : "") << tm.tm_mday;
    return o.str();
}

bool skipFare(const std::string& lastDoneDate, const std::string& today) {
    return !lastDoneDate.empty() && lastDoneDate == today;
}

bool skipGmb(const std::string& lastDoneDate, const std::string& today) {
    return skipFare(lastDoneDate, today);   // 同一條「同日已成功」規則
}

std::string buildFareCatalog(const std::string& busXml,
                             const std::string& gmbXml) {
    std::ostringstream o;
    o << "# Rebuilt from official FULL_FARE by hketa_refresh.buildFareCatalog().\n"
      << "# Field: COMPANY|ROUTE|ROUTE_SEQ|FULL_FARE\n";
    auto a = parseRouteXml(busXml);
    auto b = parseRouteXml(gmbXml);
    std::set<std::string> seen;
    for (const auto* v : {&a, &b})
        for (const auto& line : *v)
            if (seen.insert(line).second) o << line << "\n";
    return o.str();
}

std::string report(bool busy, bool skipped, const std::string& message,
                   long long updatedAt, int ok, int total, int records) {
    std::ostringstream o;
    o << (busy ? "1" : "0") << US
      << (skipped ? "1" : "0") << US
      << message << US
      << updatedAt << US
      << ok << US << total << US << records;
    return o.str();
}

// REFRESH_TIMEOUT_WIRING_20261214 — 純決策層，零 HTTP／零 Android，
// 數值同 hketa_refresh_policy.cpp 嘅 timeoutBudgetMs / totalBudgetMs /
// withinBudget 逐值一致；兩邊各自被 g++ -Werror harness 真跑對照。
int budgetedTimeoutMs(int estBytes, int baseMs) {
    if (baseMs <= 0) return 0;
    const int KiB = 100 * 1024;
    const int MiB = 1024 * 1024;
    int cap;
    if (estBytes < KiB)      cap = 8000;
    else if (estBytes < MiB) cap = 10000;
    else                     cap = 12000;
    return std::min(baseMs, cap);
}

int timeoutFor(const Source& s) { return budgetedTimeoutMs(s.estBytes, 18000); }

int totalBudgetMs() { return 60000; }

bool withinBudget(int elapsedMs, int budgetMs) {
    if (elapsedMs < 0 || budgetMs <= 0) return false;
    return elapsedMs < budgetMs;
}

std::string plan(bool fareAlreadyDoneToday, bool gmbAlreadyDoneToday) {
    std::ostringstream o;
    for (const auto& s : sources()) {
        if (s.derived) continue;
        if (s.isFare && fareAlreadyDoneToday) continue;
        if (s.isGmbGeo && gmbAlreadyDoneToday) continue;
        o << s.file << US << s.label << US << s.estBytes << US;
        for (size_t i = 0; i < s.urls.size(); ++i) {
            if (i) o << RS;
            o << s.urls[i];
        }
        o << '\n';
    }
    return o.str();
}


// ===================================================================
// APP_PRIVATE_STORE_20261209
// ===================================================================
const char* storeRootKind() { return "APP_PRIVATE_INTERNAL"; }

bool isAppPrivateRel(const std::string& rel) {
    if (rel.empty() || rel.front() == '/' || rel.find("..") != std::string::npos)
        return false;
    static const char* kBad[] = {"external", "sdcard", "storage/",
                                 "Android/data", "://", "\\", ":"};
    for (const char* b : kBad)
        if (rel.find(b) != std::string::npos) return false;
    const auto has = [&rel](const char* p) {
        return rel.rfind(p, 0) == 0;
    };
    return has("route_data/") || has("service_hours/") ||
           has("hketa_state/") || rel == "traffic_news_cache.txt";
}

const std::vector<OfficialArtifact>& officialArtifacts() {
    static const std::vector<OfficialArtifact> k = {
        // --- 11 個真·HTTP 下載嘅官方目錄（refresh() 逐個寫入） ---
        {"route_data/gmb_routes.json",               "data.etagmb.gov.hk/route",                        "DOWNLOADED"},
        {"route_data/nlb_routes.json",               "rt.data.gov.hk/v2/transport/nlb/route.php",       "DOWNLOADED"},
        {"route_data/mtr_lines_and_stations.csv",    "opendata.mtr.com.hk/data/",                       "DOWNLOADED"},
        {"route_data/light_rail_routes_and_stops.csv","opendata.mtr.com.hk/data/",                      "DOWNLOADED"},
        {"route_data/mtr_bus_stops.csv",              "opendata.mtr.com.hk/data/",                       "DOWNLOADED"},
        {"route_data/ctb_routes.json",               "rt.data.gov.hk/v2/transport/citybus/route/CTB/",  "DOWNLOADED"},
        {"route_data/kmb_routes.json",               "data.etabus.gov.hk/v1/transport/kmb/route/",      "DOWNLOADED"},
        {"route_data/kmb_stops.json",                "data.etabus.gov.hk/v1/transport/kmb/stop",        "DOWNLOADED"},
        // --- 三份官方 XML 原件：舊版只喺 memory 合成、掉咗；而家照存 ---
        {"route_data/ROUTE_BUS.xml",                 "static.data.gov.hk/td/routes-fares-xml/",          "DOWNLOADED"},
        {"route_data/ROUTE_GMB.xml",                 "static.data.gov.hk/td/routes-fares-xml/",          "DOWNLOADED"},
        {"route_data/STOP_GMB.xml",                  "static.data.gov.hk/td/routes-fares-xml/",          "DOWNLOADED"},
        // --- 由官方原件合成／合併，同樣只落喺私有儲存 ---
        {"route_data/official_fares_live.txt",       "ROUTE_BUS.xml + ROUTE_GMB.xml (FULL_FARE)",         "SYNTHESISED"},
        {"route_data/gmb_stops_geo.txt",             "STOP_GMB.xml (HK80→WGS84) + assets 站名快照",       "SYNTHESISED"},
        {"route_data/meta.json",                     "refresh() 本機狀態",                                "STATE"},
        // --- 按需單站 API 派生快取（唔係每次 HTTP 下載，但都係官方資料） ---
        {"route_data/ctb_stops.json",                "rt.data.gov.hk 單站 API 按需",                      "DERIVED"},
        {"route_data/nlb_stops.json",                "NLB 66 條路線派生",                                  "DERIVED"},
        {"route_data/gmb_stops.json",                "data.etagmb.gov.hk 單站 API 按需",                  "DERIVED"},
        // --- 其他官方快訊快取（由 TrafficNewsRepo 寫，唔屬線路更新 HTTP 下載） ---
        {"traffic_news_cache.txt",                   "td.gov.hk / resource.data.one.gov.hk 特別交通消息",  "CACHE"},
    };
    return k;
}

const std::vector<std::string>& privateDirectories() {
    static const std::vector<std::string> k = {
        "route_data", "service_hours", "hketa_state"};
    return k;
}

static std::string jsonEscape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else if (c == '\t') o += "\\t";
        else o += c;
    }
    return o;
}

std::string manifestJson(long long updatedAtMs,
                         const std::vector<std::tuple<std::string,long long,std::string>>& present) {
    std::ostringstream o;
    o << "{\"schema\":\"HKETA_OFFICIAL_STORE/1\","
      << "\"rootKind\":\"" << storeRootKind() << "\","
      << "\"root\":\"Application.filesDir (app-private, API 24-37)\","
      << "\"updatedAt\":" << updatedAtMs << ","
      << "\"artifactCount\":" << officialArtifacts().size() << ","
      << "\"presentCount\":" << present.size() << ","
      << "\"manifest\":\"route_data/official_catalog_manifest.json\","
      << "\"directories\":[";
    const auto& dirs = privateDirectories();
    for (size_t i = 0; i < dirs.size(); ++i)
        o << (i ? "," : "") << "\"" << dirs[i] << "\"";
    o << "],\"files\":[";
    long long totalBytes = 0;
    bool first = true;
    for (const auto& a : officialArtifacts()) {
        long long bytes = 0; std::string sha; bool ok = false;
        for (const auto& p : present) {
            if (std::get<0>(p) == a.rel) {
                bytes = std::get<1>(p); sha = std::get<2>(p); ok = true; break;
            }
        }
        if (ok) totalBytes += bytes;
        o << (first ? "" : ",") << "{\"rel\":\"" << jsonEscape(a.rel)
          << "\",\"origin\":\"" << jsonEscape(a.origin)
          << "\",\"kind\":\"" << a.kind
          << "\",\"present\":" << (ok ? "true" : "false")
          << ",\"bytes\":" << bytes
          << ",\"sha256\":\"" << sha << "\"}";
        first = false;
    }
    o << "],\"totalBytes\":" << totalBytes << "}";
    return o.str();
}

}  // namespace refresh
}  // namespace hketa
