// GMB_NEARBY — 見 .h 嘅官方來源／轉換說明。
// 官方來源：static.data.gov.hk/.../STOP_GMB.xml（4,777 站 HK80 X/Y）、
// RSTOP_GMB.xml（站名）＋ ROUTE_GMB.xml（路線號）烘焙成 assets 目錄；
// data.etagmb.gov.hk/eta/stop/{stop_id} 一個請求拎晒該站全部路線 ETA。
#include "hketa_gmb_nearby.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace hketa {
namespace gmb_nearby {
namespace {

const double kA = 6378388.0;              // International 1924
const double kF = 1.0 / 297.0;
const double kE2 = 2 * kF - kF * kF;
const double kK0 = 1.0;
const double kFE = 836694.05;
const double kFN = 819069.8;
const double kPhi0 = 22.3121333333333 * 3.141592653589793 / 180.0;
const double kLam0 = 114.178555555556 * 3.141592653589793 / 180.0;
const double kDatumLat = 5.5 / 3600.0;    // HK80 lat = WGS84 lat + 5.5"
const double kDatumLng = 8.8 / 3600.0;    // HK80 lng = WGS84 lng - 8.8"

bool digits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    return true;
}

std::string tag(const std::string& block, const std::string& key) {
    const std::string open = "<" + key + ">";
    const std::string close = "</" + key + ">";
    size_t a = block.find(open);
    if (a == std::string::npos) return "";
    a += open.size();
    size_t b = block.find(close, a);
    if (b == std::string::npos) return "";
    return block.substr(a, b - a);
}

std::string fmt(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.6f", v);
    return std::string(b);
}

std::string pack(const Stop& s, const std::string& lang, int metres) {
    std::ostringstream o;
    o << "GMB" << US << s.id << US << nameFor(s, lang) << US << "" << US
      << "綠小巴 · " << metres << " m" << US << fmt(s.lat) << US << fmt(s.lng);
    return o.str();
}

}  // namespace

std::pair<double, double> hk80ToWgs84(double E, double N) {
    if (E <= 0.0 || N <= 0.0) return {0.0, 0.0};
    const double e2 = kE2, e4 = e2 * e2, e6 = e4 * e2;
    const double A0 = 1 - e2 / 4 - 3 * e4 / 64 - 5 * e6 / 256;
    const double A2 = 3.0 / 8 * (e2 + e4 / 4 + 15 * e6 / 128);
    const double A4 = 15.0 / 256 * (e4 + 3 * e6 / 4);
    const double A6 = 35 * e6 / 3072;
    const double M0 = kA * (A0 * kPhi0 - A2 * std::sin(2 * kPhi0) +
                           A4 * std::sin(4 * kPhi0) - A6 * std::sin(6 * kPhi0));
    const double M = M0 + (N - kFN) / kK0;
    const double mu = M / (kA * A0);
    const double e1 = (1 - std::sqrt(1 - e2)) / (1 + std::sqrt(1 - e2));
    const double phi1 = mu +
        (3 * e1 / 2 - 27 * std::pow(e1, 3) / 32) * std::sin(2 * mu) +
        (21 * std::pow(e1, 2) / 16 - 55 * std::pow(e1, 4) / 32) * std::sin(4 * mu) +
        (151 * std::pow(e1, 3) / 96) * std::sin(6 * mu) +
        (1097 * std::pow(e1, 4) / 512) * std::sin(8 * mu);
    const double ep2 = e2 / (1 - e2);
    const double C1 = ep2 * std::cos(phi1) * std::cos(phi1);
    const double T1 = std::tan(phi1) * std::tan(phi1);
    const double nu = kA / std::sqrt(1 - e2 * std::sin(phi1) * std::sin(phi1));
    const double rho = kA * (1 - e2) /
        std::pow(1 - e2 * std::sin(phi1) * std::sin(phi1), 1.5);
    const double D = (E - kFE) / (nu * kK0);
    const double phi = phi1 - (nu * std::tan(phi1) / rho) *
        (D * D / 2 -
         (5 + 3 * T1 + 10 * C1 - 4 * C1 * C1 - 9 * ep2) * std::pow(D, 4) / 24 +
         (61 + 90 * T1 + 298 * C1 + 45 * T1 * T1 - 252 * ep2 - 3 * C1 * C1) *
         std::pow(D, 6) / 720);
    const double lam = kLam0 +
        (D - (1 + 2 * T1 + C1) * std::pow(D, 3) / 6 +
         (5 - 2 * C1 + 28 * T1 - 3 * C1 * C1 + 8 * ep2 + 24 * T1 * T1) *
         std::pow(D, 5) / 120) / std::cos(phi1);
    const double lat = phi * 180.0 / 3.141592653589793 - kDatumLat;
    const double lng = lam * 180.0 / 3.141592653589793 + kDatumLng;
    return {lat, lng};
}

double distanceMeters(double lat1, double lng1, double lat2, double lng2) {
    const double R = 6371008.8, rad = 3.141592653589793 / 180.0;
    double p1 = lat1 * rad, p2 = lat2 * rad;
    double dp = (lat2 - lat1) * rad, dl = (lng2 - lng1) * rad;
    double h = std::sin(dp / 2) * std::sin(dp / 2) +
               std::cos(p1) * std::cos(p2) * std::sin(dl / 2) * std::sin(dl / 2);
    return 2 * R * std::asin(std::sqrt(std::min(1.0, h)));
}

std::vector<Stop> parseCatalog(const std::string& text) {
    std::vector<Stop> out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f;
        std::istringstream ls(line);
        std::string cell;
        while (std::getline(ls, cell, US)) f.push_back(cell);
        if (f.size() < 7) continue;
        Stop s;
        s.id = f[0]; s.tc = f[1]; s.sc = f[2]; s.en = f[3];
        s.codes = f[6];
        try { s.lat = std::stod(f[4]); s.lng = std::stod(f[5]); }
        catch (...) { continue; }
        if (s.id.empty() || s.lat == 0.0 || s.lng == 0.0) continue;
        out.push_back(s);
    }
    return out;
}

std::vector<std::pair<std::string, std::pair<double, double>>>
parseStopXml(const std::string& xml) {
    std::vector<std::pair<std::string, std::pair<double, double>>> out;
    size_t p = 0;
    while ((p = xml.find("<STOP>", p)) != std::string::npos) {
        size_t e = xml.find("</STOP>", p);
        if (e == std::string::npos) break;
        const std::string block = xml.substr(p, e - p);
        const std::string id = tag(block, "STOP_ID");
        const std::string xs = tag(block, "X"), ys = tag(block, "Y");
        if (!id.empty() && !xs.empty() && !ys.empty()) {
            try {
                double E = std::stod(xs), N = std::stod(ys);
                if (E > 0 && N > 0) out.push_back({id, {E, N}});
            } catch (...) {}
        }
        p = e + 7;
    }
    return out;
}

std::vector<Stop> mergeCatalog(const std::vector<Stop>& base,
                               const std::string& stopXml) {
    // 以既有（官方烘焙）目錄做底：新 XML 只更新座標，唔新增冇名嘅站，
    // 亦唔會因為暫時缺 RSTOP 而捏造站名。
    std::vector<Stop> out = base;
    std::vector<std::pair<std::string, std::pair<double, double>>> fresh =
        parseStopXml(stopXml);
    for (auto& s : out) {
        for (const auto& f : fresh) {
            if (f.first != s.id) continue;
            const auto w = hk80ToWgs84(f.second.first, f.second.second);
            if (w.first > 0 && w.second > 0) { s.lat = w.first; s.lng = w.second; }
            break;
        }
    }
    return out;
}

std::string nameFor(const Stop& s, const std::string& lang) {
    if (lang == "zh-Hans" || lang == "zh-Hans-CN" || lang == "sc") return s.sc.empty() ? s.tc : s.sc;
    if (lang == "en" || lang == "en-US" || lang == "en-GB") return s.en.empty() ? s.tc : s.en;
    return s.tc.empty() ? ("專線小巴站 " + s.id) : s.tc;
}

std::string nearby(double lat, double lng, int radiusMeters, int maxStops,
                   const std::string& catalogText, const std::string& lang) {
    const auto all = parseCatalog(catalogText);
    std::vector<std::pair<double, Stop>> v;
    std::set<std::string> seen;
    for (const auto& s : all) {
        if (!seen.insert(s.id).second) continue;
        const double d = distanceMeters(lat, lng, s.lat, s.lng);
        if (d > static_cast<double>(radiusMeters)) continue;
        v.push_back({d, s});
    }
    std::stable_sort(v.begin(), v.end(),
                     [](const auto& x, const auto& y) { return x.first < y.first; });
    std::vector<std::string> rows;
    for (const auto& p : v) {
        if (maxStops > 0 && static_cast<int>(rows.size()) >= maxStops) break;
        rows.push_back(pack(p.second, lang, static_cast<int>(std::lround(p.first))));
    }
    std::ostringstream o;
    for (size_t i = 0; i < rows.size(); ++i) {
        if (i) o << RS;
        o << rows[i];
    }
    return o.str();
}

int budget(int memoryClassMb, bool largeScreen) {
    if (memoryClassMb <= 0) return 12;
    if (largeScreen) return memoryClassMb <= 95 ? 12 : 16;
    return memoryClassMb <= 95 ? 8 : 12;
}

std::string etaUrl(const std::string& stopId) {
    if (!digits(stopId)) return "";
    return "https://data.etagmb.gov.hk/eta/stop/" + stopId;
}
std::string stopRouteUrl(const std::string& stopId) {
    if (!digits(stopId)) return "";
    return "https://data.etagmb.gov.hk/stop-route/" + stopId;
}
std::string stopUrl(const std::string& stopId) {
    if (!digits(stopId)) return "";
    return "https://data.etagmb.gov.hk/stop/" + stopId;
}
std::string status() { return "GMB_NEARBY_HK80_WGS84_ETA_STOP"; }

bool handles(const std::string& m) {
    static const std::set<std::string> k = {
        "hk80ToWgs84", "distanceMeters", "parseCatalog", "mergeCatalog",
        "nearby", "budget", "etaUrl", "stopRouteUrl", "stopUrl", "status",
        "catalogVersion"
    };
    return k.count(m) != 0;
}

std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    auto at = [&a](size_t i) -> std::string { return i < a.size() ? a[i] : std::string(); };
    if (!handles(m)) return "";
    if (m == "status") return status();
    if (m == "catalogVersion") return "2026-12-09";
    if (m == "hk80ToWgs84") {
        try {
            auto w = hk80ToWgs84(std::stod(at(0)), std::stod(at(1)));
            return fmt(w.first) + "," + fmt(w.second);
        } catch (...) { return "0,0"; }
    }
    if (m == "distanceMeters") {
        try {
            return fmt(distanceMeters(std::stod(at(0)), std::stod(at(1)),
                                      std::stod(at(2)), std::stod(at(3))));
        } catch (...) { return "0"; }
    }
    if (m == "parseCatalog") return std::to_string(parseCatalog(at(0)).size());
    if (m == "budget") return std::to_string(budget(std::atoi(at(0).c_str()), at(1) == "1"));
    if (m == "etaUrl") return etaUrl(at(0));
    if (m == "stopRouteUrl") return stopRouteUrl(at(0));
    if (m == "stopUrl") return stopUrl(at(0));
    if (m == "nearby") {
        try {
            return nearby(std::stod(at(0)), std::stod(at(1)), std::atoi(at(2).c_str()),
                          std::atoi(at(3).c_str()), at(4), at(5));
        } catch (...) { return ""; }
    }
    if (m == "mergeCatalog") {
        auto v = mergeCatalog(parseCatalog(at(0)), at(1));
        std::ostringstream o;
        for (size_t i = 0; i < v.size(); ++i) {
            if (i) o << '\n';
            o << v[i].id << US << v[i].tc << US << v[i].sc << US << v[i].en
              << US << fmt(v[i].lat) << US << fmt(v[i].lng) << US << v[i].codes;
        }
        return o.str();
    }
    return "";
}

}  // namespace gmb_nearby
}  // namespace hketa
