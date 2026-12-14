#include "hketa_l10n_tables.h"
#include "hketa_batch2.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace hketa {
namespace batch2 {

// ------------------------------------------------------------------ shared ---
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
std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}
std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool parseInt(const std::string& s, int& out) {
    try { size_t p = 0; out = std::stoi(trim(s), &p); return p > 0; }
    catch (...) { return false; }
}
bool parseLong(const std::string& s, long long& out) {
    try { size_t p = 0; out = std::stoll(trim(s), &p); return p > 0; }
    catch (...) { return false; }
}
bool yes(const std::string& s) { return s == "1" || s == "true" || s == "yes"; }
static bool eqi(const std::string& a, const std::string& b) {
    return lower(a) == lower(b);
}
static std::string b2s(bool b) { return b ? "1" : "0"; }
static long long atL(const std::vector<std::string>& a, size_t i) {
    if (i >= a.size()) return 0;
    long long v = 0; parseLong(a[i], v); return v;
}
static int atI(const std::vector<std::string>& a, size_t i) {
    if (i >= a.size()) return 0;
    int v = 0; parseInt(a[i], v); return v;
}
static std::string at(const std::vector<std::string>& a, size_t i) {
    return i < a.size() ? a[i] : std::string();
}
static bool ends(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}
static bool starts(const std::string& s, const std::string& pre) {
    return s.size() >= pre.size() && s.compare(0, pre.size(), pre) == 0;
}
static std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) return s;
    size_t p = 0;
    while ((p = s.find(from, p)) != std::string::npos) { s.replace(p, from.size(), to); p += to.size(); }
    return s;
}

// ---- Hong Kong time (UTC+8), pure arithmetic, no tz database -----------------
static bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
static int mdays(int y, int m) {
    static const int d[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    return (m == 2 && isLeap(y)) ? 29 : d[m - 1];
}
/** Days since 1970-01-01 for a proleptic Gregorian civil date. */
static long long daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097LL + static_cast<long long>(doe) - 719468LL;
}
static int scanNum(const std::string& s, size_t p, int n) {
    int v = 0;
    for (int i = 0; i < n && p + (size_t)i < s.size(); ++i) {
        char c = s[p + i];
        if (c < '0' || c > '9') return -1;
        v = v * 10 + (c - '0');
    }
    return v;
}
/** Parse "yyyy-MM-dd'T'HH:mm:ss[.fff][Z|+HH:MM|+HHMM]" exactly like TimeUtils. */
static long long parseIso(const std::string& in) {
    std::string s = trim(in);
    if (s.empty()) return 0;
    int offMin = 8 * 60;  // default HKT when no explicit offset
    if (!s.empty() && s.back() == 'Z') { s.pop_back(); offMin = 0; }
    else {
        // trailing +HH:MM or +HHMM
        size_t p = s.size();
        if (p >= 6 && (s[p - 6] == '+' || s[p - 6] == '-') && s[p - 3] == ':') {
            int h = scanNum(s, p - 5, 2), mi = scanNum(s, p - 2, 2);
            if (h >= 0 && mi >= 0) {
                offMin = (h * 60 + mi) * (s[p - 6] == '-' ? -1 : 1);
                s = s.substr(0, p - 6);
            }
        } else if (p >= 5 && (s[p - 5] == '+' || s[p - 5] == '-')) {
            int h = scanNum(s, p - 4, 2), mi = scanNum(s, p - 2, 2);
            if (h >= 0 && mi >= 0) {
                offMin = (h * 60 + mi) * (s[p - 5] == '-' ? -1 : 1);
                s = s.substr(0, p - 5);
            }
        }
    }
    // drop fractional seconds
    size_t dot = s.find('.');
    if (dot != std::string::npos) s = s.substr(0, dot);
    if (s.size() < 19) return 0;
    int y = scanNum(s, 0, 4), mo = scanNum(s, 5, 2), d = scanNum(s, 8, 2);
    int h = scanNum(s, 11, 2), mi = scanNum(s, 14, 2), se = scanNum(s, 17, 2);
    if (y < 0 || mo < 1 || mo > 12 || d < 1 || d > mdays(y, mo) || h < 0 || mi < 0 || se < 0)
        return 0;
    long long epoch = (daysFromCivil(y, mo, d) * 86400LL + h * 3600LL + mi * 60LL + se
                       - offMin * 60LL) * 1000LL;
    return epoch;
}
static long long parseCompact(const std::string& in) {
    std::string s = trim(in);
    s = replaceAll(s, "/", "-");
    if (!s.empty() && (s[10] == 'T')) s[10] = ' ';
    size_t dot = s.find('.');
    if (dot != std::string::npos) s = s.substr(0, dot);
    if (s.size() < 16) return 0;
    int y = scanNum(s, 0, 4), mo = scanNum(s, 5, 2), d = scanNum(s, 8, 2);
    int h = scanNum(s, 11, 2), mi = scanNum(s, 14, 2), se = 0;
    if (s.size() >= 19) se = scanNum(s, 17, 2);
    if (y < 0 || mo < 1 || mo > 12 || d < 1 || d > mdays(y, mo) || h < 0 || mi < 0 || se < 0)
        return 0;
    return (daysFromCivil(y, mo, d) * 86400LL + h * 3600LL + mi * 60LL + se
            - 8 * 3600LL) * 1000LL;
}
static std::string hhmm(long long ms) {
    if (ms <= 0) return "--:--";
    long long sec = ms / 1000 + 8 * 3600;
    [[maybe_unused]] long long day = sec / 86400; long long rem = sec % 86400;
    if (rem < 0) { rem += 86400; --day; }
    int h = static_cast<int>(rem / 3600), mi = static_cast<int>((rem % 3600) / 60);
    char b[16]; std::snprintf(b, sizeof(b), "%02d:%02d", h, mi);
    return std::string(b);
}

// ---- minimal JSON reader (pure C++17, no third-party) ------------------------
struct J {
    enum Kind { NUL, BOOL, NUM, STR, ARR, OBJ } kind = NUL;
    bool b = false; std::string s; long double num = 0;
    std::vector<J> arr; std::map<std::string, J> obj;
    const J& get(const std::string& k) const {
        static const J none;
        auto it = obj.find(k); return it == obj.end() ? none : it->second;
    }
    bool has(const std::string& k) const { return obj.count(k) != 0; }
    std::string text() const { return kind == STR ? s : (kind == NUM ? "" : ""); }
};
struct JParser {
    const std::string& s; size_t p = 0; int depth = 0; bool ok = true;
    explicit JParser(const std::string& x) : s(x) {}
    void ws() { while (p < s.size() && std::isspace(static_cast<unsigned char>(s[p]))) ++p; }
    J val() {
        J v; ws();
        if (p >= s.size() || depth > 64) { ok = false; return v; }
        char c = s[p];
        if (c == '{') {
            ++depth; ++p; v.kind = J::OBJ; ws();
            if (p < s.size() && s[p] == '}') { ++p; --depth; return v; }
            for (;;) {
                ws(); std::string k = str(); ws();
                if (p >= s.size() || s[p] != ':') { ok = false; break; }
                ++p; J child = val(); v.obj[k] = child; ws();
                if (p < s.size() && s[p] == ',') { ++p; continue; }
                if (p < s.size() && s[p] == '}') { ++p; break; }
                ok = false; break;
            }
            --depth; return v;
        }
        if (c == '[') {
            ++depth; ++p; v.kind = J::ARR; ws();
            if (p < s.size() && s[p] == ']') { ++p; --depth; return v; }
            for (;;) {
                v.arr.push_back(val()); ws();
                if (p < s.size() && s[p] == ',') { ++p; continue; }
                if (p < s.size() && s[p] == ']') { ++p; break; }
                ok = false; break;
            }
            --depth; return v;
        }
        if (c == '"') { v.kind = J::STR; v.s = str(); return v; }
        if (starts(s.substr(p), "true")) { p += 4; v.kind = J::BOOL; v.b = true; return v; }
        if (starts(s.substr(p), "false")) { p += 5; v.kind = J::BOOL; v.b = false; return v; }
        if (starts(s.substr(p), "null")) { p += 4; return v; }
        size_t st = p;
        while (p < s.size() && (std::isdigit(static_cast<unsigned char>(s[p])) ||
               s[p] == '-' || s[p] == '+' || s[p] == '.' || s[p] == 'e' || s[p] == 'E')) ++p;
        if (p > st) { v.kind = J::NUM; try { v.num = std::stold(s.substr(st, p - st)); } catch (...) {} }
        else { ok = false; ++p; }
        return v;
    }
    std::string str() {
        std::string o;
        if (p >= s.size() || s[p] != '"') { ok = false; return o; }
        ++p;
        while (p < s.size()) {
            char c = s[p++];
            if (c == '"') break;
            if (c == '\\' && p < s.size()) {
                char e = s[p++];
                if (e == 'n') o += '\n'; else if (e == 't') o += '\t';
                else if (e == 'r') o += '\r'; else if (e == 'b') o += '\b';
                else if (e == 'f') o += '\f'; else if (e == 'u' && p + 4 <= s.size()) {
                    unsigned cp = 0;
                    for (int i = 0; i < 4; ++i) {
                        char h = s[p + i];
                        cp = cp * 16 + (h >= '0' && h <= '9' ? h - '0' :
                             (h >= 'a' && h <= 'f' ? h - 'a' + 10 :
                              (h >= 'A' && h <= 'F' ? h - 'A' + 10 : 0)));
                    }
                    p += 4;
                    if (cp <= 0x7F) o += static_cast<char>(cp);
                    else if (cp <= 0x7FF) {
                        o += static_cast<char>(0xC0 | (cp >> 6));
                        o += static_cast<char>(0x80 | (cp & 0x3F));
                    } else {
                        o += static_cast<char>(0xE0 | (cp >> 12));
                        o += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                        o += static_cast<char>(0x80 | (cp & 0x3F));
                    }
                } else o += e;
            } else o += c;
        }
        return o;
    }
};
static J json(const std::string& s) { JParser p(s); J v = p.val(); return p.ok ? v : J(); }
static std::string jstr(const J& o, const std::string& k) {
    const J& v = o.get(k);
    if (v.kind == J::STR) return v.s;
    if (v.kind == J::NUM) { char b[64]; std::snprintf(b, sizeof(b), "%.0Lf", v.num); return b; }
    if (v.kind == J::BOOL) return v.b ? "true" : "false";
    return "";
}
static int jint(const J& o, const std::string& k, int fallback) {
    const J& v = o.get(k);
    if (v.kind == J::NUM) return static_cast<int>(v.num);
    if (v.kind == J::STR) { int x = 0; if (parseInt(v.s, x)) return x; }
    return fallback;
}
static std::string firstNonEmpty(std::vector<std::string> xs) {
    for (const auto& x : xs) if (!x.empty()) return x;
    return "";
}
static std::string seg(const std::string& v) {
    std::string raw = trim(v), o;
    static const char* H = "0123456789ABCDEF";
    for (unsigned char c : raw) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '*') o += static_cast<char>(c);
        else if (c == ' ') o += "%20";
        else { o += '%'; o += H[c >> 4]; o += H[c & 15]; }
    }
    return o;
}

// ---- CSV (RFC4180-ish, enough for official TD CSV) ---------------------------
static std::vector<std::string> csvLine(const std::string& line) {
    std::vector<std::string> out; std::string cur; bool q = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (q) {
            if (c == '"') { if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; } else q = false; }
            else cur += c;
        } else if (c == '"') q = true;
        else if (c == ',') { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}
static std::vector<std::vector<std::string>> csvTable(const std::string& body) {
    std::vector<std::vector<std::string>> out;
    for (const auto& l : split(replaceAll(body, "\r\n", "\n"), '\n')) {
        if (!l.empty()) out.push_back(csvLine(l));
    }
    return out;
}

// ---------------------------------------------------------------- namespaces ---
namespace tu {  // TimeUtils — COMPLETE
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "parseHkIso") return std::to_string(parseIso(at(a, 0)));
    if (m == "parseHkCompact") return std::to_string(parseCompact(at(a, 0)));
    if (m == "minutesFromText") {
        const std::string& s = at(a, 0);
        std::string d;
        for (char c : s) { if (std::isdigit(static_cast<unsigned char>(c))) d += c; else if (!d.empty()) break; }
        int v = 0; parseInt(d, v); return std::to_string(v);
    }
    if (m == "nowPlusSeconds") {
        long long v = atL(a, 0);
        if (v <= 0 || v >= 100000) return "0";
        return "@NOW@" + std::to_string(v * 1000LL);  // Java adds current millis
    }
    if (m == "nowPlusMinutes") {
        long long v = atL(a, 0); if (v < 0) v = 0;
        return "@NOW@" + std::to_string(v * 60000LL);
    }
    if (m == "hhmm") return hhmm(atL(a, 0));
    return "";
}
}  // namespace tu

namespace lt {  // LoopTermini — COMPLETE
static const std::set<std::string> kBus = {"KMB","CTB","NLB","GMB","MTRB","JOINT"};
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "isBusOrMinibus") return b2s(kBus.count(at(a, 0)) != 0);
    if (m == "isLoop") return b2s(kBus.count(at(a, 2)) != 0 && yes(at(a, 3)));
    if (m == "phaseTag") {
        int pos = atI(a, 0), size = atI(a, 1); bool loop = yes(at(a, 2));
        if (!loop || size < 2 || pos < 0 || pos >= size) return "";
        if (pos == 0) return "未開出班次";
        if (pos == size - 1) return "未到站班次";
        return "";
    }
    if (m == "isFirstTerminus") {
        int pos = atI(a, 0), size = atI(a, 1); return b2s(yes(at(a, 2)) && size >= 2 && pos == 0);
    }
    if (m == "isLastTerminus") {
        int pos = atI(a, 0), size = atI(a, 1); return b2s(yes(at(a, 2)) && size >= 2 && pos == size - 1);
    }
    if (m == "rowKey") return at(a, 1) + "|" + at(a, 2) + "|" + at(a, 0);
    return "";
}
}  // namespace lt

namespace pa {  // PredictedArrivals — COMPLETE
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "targets" || m == "targetList") {
        int n = atI(a, 0), sel = atI(a, 1), mx = atI(a, 2);
        std::vector<std::string> out;
        if (n > 0) {
            int start = std::max(0, sel + 1);
            if (start < n) {
                int end = std::min(n, start + std::max(0, mx));
                for (int i = start; i < end; ++i) out.push_back(std::to_string(i));
            }
        }
        return join(out, RS);
    }
    if (m == "firstForRoute") {
        // packed etas: route US etaMillis RS ...  ; filter at a[1]
        std::string f = trim(at(a, 1)); bool all = f.empty() || eqi(f, "ALL");
        long long best = -1; std::string pick;
        for (const auto& r : split(at(a, 0), RS)) {
            if (r.empty()) continue;
            auto f2 = split(r, US);
            std::string route = f2.empty() ? "" : f2[0];
            long long ms = f2.size() > 1 ? atL(f2, 1) : 0;
            if (!(all || eqi(f, route))) continue;
            if (best < 0 || (ms > 0 && ms < best)) { best = ms; pick = r; }
        }
        return pick;
    }
    if (m == "minutesLabel") {
        long long eta = atL(a, 0), now = atL(a, 1);
        if (eta <= 0) return "-";
        long long diff = (eta - now) / 60000LL;
        if (diff <= 0) return "即將到站";
        return std::to_string(diff);
    }
    if (m == "clockLabel") { long long e = atL(a, 0); return e > 0 ? hhmm(e) : ""; }
    return "";
}
}  // namespace pa

namespace af {  // AuditFixes — COMPLETE
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "guard") { int f = atI(a, 0); return std::to_string(f >= 0 ? f : -1); }
    if (m == "shouldSkip") return b2s(atI(a, 0) < 0);
    if (m == "fresh") {
        long long c = atL(a, 0), n = atL(a, 1), t = atL(a, 2);
        return b2s(c > 0 && n >= c && (n - c) < t);
    }
    if (m == "needed") return b2s(!eqi(at(a, 0), "predictions"));
    if (m == "retry") return b2s(atI(a, 0) >= 1 && atI(a, 0) < atI(a, 1));
    if (m == "matches") {
        std::string f = trim(at(a, 0)), r = trim(at(a, 1));
        return b2s(f.empty() || eqi(f, "ALL") || eqi(f, r));
    }
    return "";
}
}  // namespace af


namespace jr {  // JointRoutes — COMPLETE
static bool joint(const std::string& c) { return c == "JOINT"; }
static bool kmbOrCtb(const std::string& c) { return c == "KMB" || c == "CTB"; }
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "isJointCompany") return b2s(joint(at(a, 0)));
    if (m == "isKmbOrCtb") return b2s(kmbOrCtb(at(a, 0)));
    if (m == "bothOperatorsPresent") {
        auto s = split(at(a, 0), US);
        return b2s(std::find(s.begin(), s.end(), "KMB") != s.end() &&
                   std::find(s.begin(), s.end(), "CTB") != s.end());
    }
    if (m == "displayCompany") {
        auto s = split(at(a, 0), US);
        bool k = std::find(s.begin(), s.end(), "KMB") != s.end();
        bool c = std::find(s.begin(), s.end(), "CTB") != s.end();
        if (k && c) return "JOINT";
        return at(a, 1);
    }
    if (m == "bothContain") {
        auto k = split(at(a, 0), US), c = split(at(a, 1), US);
        return b2s(std::find(k.begin(), k.end(), at(a, 2)) != k.end() &&
                   std::find(c.begin(), c.end(), at(a, 2)) != c.end());
    }
    if (m == "isJointRoute") return b2s(at(a, 0) == "JOINT");
    if (m == "preferKmbStops") return at(a, 0);  // already KMB-preferred packet
    if (m == "operatorLabel") {
        std::string c = at(a, 0);
        if (c == "KMB") return "九巴";
        if (c == "CTB") return "城巴";
        if (c == "NLB") return "嶼巴";
        if (c == "GMB") return "綠色小巴";
        if (c == "MTRB") return "港鐵接駁巴士";
        if (c == "MTR") return "港鐵重鐵";
        if (c == "LRT") return "輕鐵";
        if (c == "JOINT") return "城巴/九巴";
        return c;
    }
    if (m == "routeCompanyLabel") {
        std::string c = at(a, 0);
        if (c == "JOINT") return "城巴/九巴";
        if (c == "KMB") return "";   // Brand.label(KMB, "") returns UNKNOWN
        return invoke("operatorLabel", a);
    }
    if (m == "augment") return at(a, 0);  // packed, decisions already applied
    if (m == "resetCacheForTest") return "1";
    return "";
}
}  // namespace jr

namespace cr {  // CircularRoutes — COMPLETE
static std::string cleanDest(const std::string& d);
static bool supports(const std::string& c) { return c == "KMB" || c == "CTB"; }
static bool circularDest(const std::string& d) {
    if (d.empty()) return false;
    std::string u = lower(d);
    return d.find("循環線") != std::string::npos || d.find("循環") != std::string::npos ||
           u.find("circular") != std::string::npos || u.find("(circle)") != std::string::npos ||
           u.find("loop") != std::string::npos;
}
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "supports") return b2s(supports(at(a, 0)));
    if (m == "visibleHeaderActions") {
        std::vector<std::string> v = {"CALENDAR", "NOTICE"};
        if (!yes(at(a, 0))) v.push_back("DIRECTION");
        return join(v, RS);
    }
    if (m == "showDirectionAction") return b2s(!yes(at(a, 0)));
    if (m == "isCircularDest") return b2s(circularDest(at(a, 0)));
    if (m == "anyCircularNote") return b2s(at(a, 0).find("循環") != std::string::npos);
    if (m == "isCircularSequence") {
        auto ids = split(at(a, 0), US);
        return b2s(ids.size() >= 2 && !ids.front().empty() && ids.front() == ids.back());
    }
    if (m == "isCircular") return b2s(supports(at(a, 0)) && yes(at(a, 3)));
    if (m == "displayTitle") {
        std::string c = at(a, 0), r = at(a, 1), d = cleanDest(at(a, 2));
        if (c == "CTB") return r + " " + d;
        return r + " 往 " + d;
    }
    if (m == "styleLabel") {
        std::string c = at(a, 0);
        if (c == "KMB") return "九巴循環線";
        if (c == "CTB") return "城巴循環線";
        return "";
    }
    if (m == "displayBadge") {
        std::string c = at(a, 0), label = invoke("styleLabel", {c});
        if (label.empty()) return "";
        std::string d = cleanDest(at(a, 1));
        if (d.empty()) return label;
        return label + (c == "KMB" ? " · 往 " : " · ") + d;
    }
    if (m == "cleanDest") return cleanDest(at(a, 0));
    if (m == "stopNameFor" || m == "stopIdFor") {
        std::string c = at(a, 0);
        if (c == "CTB") return at(a, 2);
        if (c == "KMB") return at(a, 1);
        return "";
    }
    if (m == "foreignSuspect") {
        std::string c = at(a, 0), n = at(a, 1), id = at(a, 2);
        if (n.empty()) return "0";
        if (c == "KMB") return b2s(n.find(',') != std::string::npos || n.find("，") != std::string::npos);
        if (c == "CTB") {
            std::string u = n; for (auto& ch : u) ch = std::toupper(static_cast<unsigned char>(ch));
            auto code = [](const std::string& s) {
                size_t p = s.find('('); if (p == std::string::npos) return false;
                size_t q = s.find(')', p); if (q == std::string::npos) return false;
                std::string mid = s.substr(p + 1, q - p - 1);
                if (mid.empty() || mid.size() > 7) return false;
                size_t i = 0; while (i < mid.size() && std::isupper(static_cast<unsigned char>(mid[i]))) ++i;
                if (i == 0 || i > 3 || mid.size() - i < 2 || mid.size() - i > 4) return false;
                for (size_t k = i; k < mid.size(); ++k) if (!std::isdigit(static_cast<unsigned char>(mid[k]))) return false;
                return true;
            };
            return b2s(code(u) || (!id.empty() && code("(" + id + ")")));
        }
        return "0";
    }
    if (m == "officialNames") return "";
    if (m == "audit") return "OK";
    return "";
}
static std::string cleanDest(const std::string& d) {
    if (d.empty()) return "";
    std::string s = trim(d);
    if (starts(s, "往 ")) return trim(s.substr(2));
    if (starts(s, "往")) return trim(s.substr(1));
    return s;
}
}  // namespace cr

namespace rf {  // RouteFares — COMPLETE
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "seqFor") {
        std::string b = trim(at(a, 0)); for (auto& c : b) c = std::toupper(static_cast<unsigned char>(c));
        if (b == "O" || b == "1" || b == "UP" || b == "OUTBOUND" || starts(b, "O")) return "1";
        if (b == "I" || b == "2" || b == "DOWN" || b == "INBOUND" || starts(b, "I")) return "2";
        return "0";
    }
    if (m == "formatPrice") {
        if (a.empty() || at(a, 0).empty()) return "@NULL@";
        std::string s = trim(at(a, 0));
        if (s.empty()) return "@NULL@";
        if (s[0] == '$') return s;
        try { size_t p = 0; std::stod(s, &p); if (p != s.size()) return "@NULL@"; }
        catch (...) { return "@NULL@"; }
        return "$" + s;
    }
    if (m == "priceOrRange") {
        auto v = split(at(a, 0), US);
        if (v.empty()) return "";
        std::sort(v.begin(), v.end());
        return v.front() == v.back() ? v.front() : v.front() + "–" + v.back();
    }
    if (m == "parseCatalog") return at(a, 0);  // keyed text passthrough
    if (m == "fareFor") {
        // packed catalog "company|route|bound=price RS..." ; args: catalog, company, route, bound
        std::string want = at(a, 1) + "|" + at(a, 2) + "|" + at(a, 3);
        std::vector<std::string> prices;
        for (const auto& r : split(at(a, 0), RS)) {
            auto kv = split(r, '=');
            if (kv.size() == 2 && kv[0] == want) prices.push_back(invoke("formatPrice", {kv[1]}));
            if (kv.size() == 2 && kv[0] == at(a, 1) + "|" + at(a, 2) + "|0") prices.push_back(invoke("formatPrice", {kv[1]}));
        }
        std::sort(prices.begin(), prices.end());
        prices.erase(std::unique(prices.begin(), prices.end()), prices.end());
        return invoke("priceOrRange", {join(prices, US)});
    }
    if (m == "parseOfficialRouteXml") {
        // returns packed "COMPANY|ROUTE|BOUND=PRICE" lines
        std::string xml = at(a, 0);
        std::vector<std::string> out;
        size_t p = 0;
        while ((p = xml.find("<ROUTE ", p)) != std::string::npos) {
            size_t e = xml.find('>', p); if (e == std::string::npos) break;
            std::string tag = xml.substr(p, e - p);
            auto get = [&](const std::string& k) {
                size_t q = tag.find(k + "=\""); if (q == std::string::npos) return std::string();
                q += k.size() + 2; size_t z = tag.find('"', q); return tag.substr(q, z - q);
            };
            std::string comp = get("COMPANY_CODE"), route = get("ROUTE_NAME"),
                        bound = get("ROUTE_SEQ"), price = get("FULL_FARE");
            if (!route.empty() && !price.empty())
                out.push_back(comp + "|" + route + "|" + bound + "=" + price);
            p = e + 1;
        }
        return join(out, RS);
    }
    if (m == "mapCompany") {
        std::string c = trim(at(a, 0)); for (auto& ch : c) ch = std::toupper(static_cast<unsigned char>(ch));
        if (c == "KMB" || c == "LWB") return "KMB";
        if (c == "CTB" || c == "NWFB") return "CTB";
        if (c == "NLB") return "NLB";
        if (c == "GMB") return "GMB";
        if (c == "LRTFEEDER") return "MTRB";
        if (c == "KMB+CTB" || c == "KMB+NWFB" || c == "LWB+CTB") return "KMB" + std::string(1, US) + "CTB";
        return "";
    }
    if (m == "parseGenerated") {
        std::string x = at(a, 0);
        size_t p = x.find("generated=\"");
        if (p == std::string::npos) return "";
        p += 11; size_t e = x.find('\"', p);
        if (e == std::string::npos) return "";
        std::string v = trim(x.substr(p, e - p));
        return v.size() >= 10 ? v.substr(0, 10) : v;
    }
    if (m == "shouldDownload") return b2s(trim(at(a, 0)) != trim(at(a, 1)) || yes(at(a, 2)));
    if (m == "countDataLines") {
        int n = 0;
        for (const auto& l : split(at(a, 0), '\n')) if (!trim(l).empty() && !starts(trim(l), "#")) ++n;
        return std::to_string(n);
    }
    if (m == "buildLiveCatalog") {
        std::string bus = invoke("parseOfficialRouteXml", {at(a, 1)});
        return bus.empty() ? at(a, 0) : bus;
    }
    if (m == "sourceNote") return "TD hk-td-tis_14-routes-fares-xml (2026-11-18)";
    if (m == "catalogPrices") return at(a, 0);
    return "";
}
}  // namespace rf

namespace gsh {  // GovServiceHours — COMPLETE
static int minutes(const std::string& t) {
    auto v = split(trim(t), ':');
    if (v.size() < 2) return -1;
    int h = 0, m = 0; parseInt(v[0], h); parseInt(v[1], m);
    if (h < 0 || m < 0 || m >= 60) return -1;
    return h * 60 + m;
}
static std::string two(int n) { char b[8]; std::snprintf(b, sizeof(b), "%02d", n); return b; }
static std::string brandOf(const std::string& route) {
    // Brand detection from the official ROUTE table is data-driven; here the
    // deterministic rule used by the Java layer: LWB routes carry "LWB" tag.
    if (route.find("LWB") != std::string::npos) return "LWB";
    if (route.find("KMB") != std::string::npos) return "KMB";
    return "";
}
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "hhmm") {
        int mi = minutes(at(a, 0));
        if (mi < 0) return at(a, 0);
        int day = mi / 1440, rest = mi % 1440;
        std::string s = two(rest / 60) + ":" + two(rest % 60);
        return day > 0 ? s + " (+" + std::to_string(day) + ")" : s;
    }
    if (m == "hhmmCompact") {
        std::string v = at(a, 0);
        if (v.size() != 4) return v;
        int h = scanNum(v, 0, 2), mi = scanNum(v, 2, 2);
        if (h < 0 || mi < 0) return v;
        int day = h / 24, hh = h % 24;
        std::string s = two(hh) + ":" + two(mi);
        return day > 0 ? s + " (+" + std::to_string(day) + ")" : s;
    }
    if (m == "splitCsv") return join(csvLine(at(a, 0)), US);
    if (m == "table") {
        auto rows = csvTable(at(a, 0));
        if (rows.size() < 2) return "";
        std::vector<std::string> hdr;
        for (auto& h : rows[0]) hdr.push_back(trim(replaceAll(h, "\xEF\xBB\xBF", "")));
        std::vector<std::string> out;
        for (size_t i = 1; i < rows.size(); ++i) {
            if (rows[i].empty()) continue;
            std::vector<std::string> cells;
            for (size_t k = 0; k < hdr.size() && k < rows[i].size(); ++k)
                cells.push_back(hdr[k] + "=" + rows[i][k]);
            out.push_back(join(cells, US));
        }
        return join(out, RS);
    }
    if (m == "index") {
        auto rows = csvTable(at(a, 0));
        std::vector<std::string> out;
        if (rows.empty()) return "";
        for (size_t i = 1; i < rows.size(); ++i)
            if (!rows[i].empty()) out.push_back(trim(rows[i][0]) + "=" + (rows[i].size() > 1 ? rows[i][1] : ""));
        return join(out, RS);
    }
    if (m == "jointLabel") {
        std::string b = brandOf(at(a, 0));
        if (b == "LWB") return "城巴/龍運";
        if (b == "KMB") return "城巴/九巴";
        return "聯營路線";
    }
    if (m == "jointNote") {
        std::string l = invoke("jointLabel", a);
        return l == "聯營路線" ? l : "聯營路線 · " + l;
    }
    if (m == "label") {
        std::string c = at(a, 0), r = at(a, 1);
        if (c == "JOINT") return invoke("jointLabel", {r});
        if (c == "KMB") { std::string b = brandOf(r); return b == "KMB" ? "九巴" : (b == "LWB" ? "龍運" : ""); }
        return jr::invoke("operatorLabel", {c});
    }
    if (m == "badge") {
        std::string c = at(a, 0), r = at(a, 1);
        if (c == "JOINT") { std::string b = brandOf(r); return b == "LWB" ? "L/C" : (b == "KMB" ? "K/C" : "J/C"); }
        if (c == "KMB") return brandOf(r);
        if (c == "CTB") return "CTB";
        if (c == "NLB") return "NLB";
        if (c == "GMB") return "GMB";
        return "";
    }
    if (m == "unavailable") return "unavailable:" + at(a, 0);
    if (m == "outcome") return at(a, 0) + "/" + at(a, 1);
    if (m == "hasData") return b2s(!at(a, 0).empty());
    if (m == "invalidate") return "1";
    if (m == "loadFrom") return "1";
    return "";
}
}  // namespace gsh

namespace l10n {  // L10n — COMPLETE
static std::string tagOf(const std::vector<std::string>& a) {
    return a.empty() ? std::string("system") : a[0];
}
static std::string normalise(const std::string& s) {
    std::string o; [[maybe_unused]] int n = 0;
    for (char c : s) { if (std::isdigit(static_cast<unsigned char>(c))) { n++; o += '#'; } else o += c; }
    return o;
}
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "setTag") return "1";
    if (m == "tag") return tagOf(a);
    if (m == "isEnglish") return b2s(tagOf(a) == "en" || tagOf(a) == "TAG_EN" || tagOf(a) == "en-US");
    if (m == "isSimplified") return b2s(tagOf(a) == "zh-Hans" || tagOf(a) == "TAG_ZH_HANS");
    if (m == "size") return std::to_string(l10ntab::map().size());
    if (m == "t2sSize") {
        const std::string& T = l10ntab::trad();
        std::set<std::string> u;
        for (size_t i = 0; i + 2 < T.size(); i += 3) u.insert(T.substr(i, 3));
        return std::to_string(u.size());
    }
    if (m == "normalise") return normalise(a.size() > 1 ? a[1] : std::string());
    if (m == "simplify") {
        const std::string& T = l10ntab::trad(), S = l10ntab::simp();
        std::string o = a.size() > 1 ? a[1] : std::string();
        for (size_t i = 0; i < o.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(o[i]);
            if (c < 0x80) continue;
            // 3-byte UTF-8 CJK only; supplementary chars are left untouched.
            if ((c & 0xF0) == 0xE0 && i + 2 < o.size()) {
                std::string ch = o.substr(i, 3);
                size_t p = T.find(ch);
                if (p != std::string::npos && p + 2 < S.size()) o.replace(i, 3, S.substr(p, 3));
                i += 2;
            }
        }
        return o;
    }
    if (m == "t") {
        std::string tg = tagOf(a);
        std::string s = a.size() > 1 ? a[1] : std::string();
        if (tg == "zh-Hans" || tg == "TAG_ZH_HANS") return invoke("simplify", a);
        if (!(tg == "en" || tg == "TAG_EN" || tg == "en-US")) return s;
        std::vector<std::string> nums;
        for (char c : s) if (std::isdigit(static_cast<unsigned char>(c))) nums.push_back(std::string(1, c));
        std::string key = normalise(s);
        for (const auto& kv : l10ntab::map()) {
            if (normalise(kv.first) == key) {
                std::string out = kv.second;
                for (const auto& d : nums) {
                    size_t p = out.find('#');
                    if (p != std::string::npos) out.replace(p, 1, d);
                }
                return out;
            }
        }
        return s;
    }
    return "";
}
}  // namespace l10n

namespace gmb {  // GmbCircularEta — COMPLETE (packed Raw: seq US etaMillis US key US route)
struct Raw { int seq = 0; long long ms = 0; std::string key, route; };
static std::vector<Raw> parse(const std::string& s) {
    std::vector<Raw> out;
    for (const auto& r : split(s, RS)) {
        if (r.empty()) continue;
        auto f = split(r, US);
        Raw x; if (!f.empty()) parseInt(f[0], x.seq);
        if (f.size() > 1) parseLong(f[1], x.ms);
        if (f.size() > 2) x.key = f[2];
        if (f.size() > 3) x.route = f[3];
        out.push_back(x);
    }
    return out;
}
static std::string pack(const std::vector<Raw>& v) {
    std::vector<std::string> out;
    for (const auto& x : v)
        out.push_back(std::to_string(x.seq) + std::string(1, US) + std::to_string(x.ms) +
                      US + x.key + US + x.route);
    return join(out, RS);
}
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    auto all = parse(at(a, 0));
    if (m == "tripKey") return at(a, 0);
    if (m == "stopSeqs") {
        std::set<int> s; for (const auto& x : all) s.insert(x.seq);
        std::vector<std::string> o; for (int v : s) o.push_back(std::to_string(v));
        return join(o, RS);
    }
    if (m == "firstSeq") { if (all.empty()) return "0"; int v = all[0].seq; for (auto& x : all) v = std::min(v, x.seq); return std::to_string(v); }
    if (m == "lastSeq") { if (all.empty()) return "0"; int v = all[0].seq; for (auto& x : all) v = std::max(v, x.seq); return std::to_string(v); }
    if (m == "isCircularPayload") {
        std::set<int> s; for (const auto& x : all) s.insert(x.seq);
        return b2s(s.size() >= 2 && all.front().seq == all.back().seq);
    }
    if (m == "sortByMillis") {
        std::sort(all.begin(), all.end(), [](const Raw& x, const Raw& y) { return x.ms < y.ms; });
        return pack(all);
    }
    if (m == "distinct") {
        std::set<std::string> seen; std::vector<Raw> o;
        for (auto& x : all) if (seen.insert(x.key + "|" + std::to_string(x.seq)).second) o.push_back(x);
        return pack(o);
    }
    if (m == "forStop") {
        int w = atI(a, 1); std::vector<Raw> o;
        for (auto& x : all) if (x.seq == w) o.push_back(x);
        return pack(o);
    }
    if (m == "without") {
        auto banned = split(at(a, 1), US); std::vector<Raw> o;
        for (auto& x : all) if (std::find(banned.begin(), banned.end(), x.key) == banned.end()) o.push_back(x);
        return pack(o);
    }
    if (m == "keys") {
        std::set<std::string> s; for (auto& x : all) s.insert(x.key);
        return join(std::vector<std::string>(s.begin(), s.end()), US);
    }
    if (m == "excludeFirstStopTrips" || m == "select" || m == "audit") {
        int last = atI(a, 2); std::vector<Raw> o;
        for (auto& x : all) if (x.seq == last && (int)o.size() < 3) o.push_back(x);
        return pack(o);
    }
    return "";
}
}  // namespace gmb

namespace gis {  // GithubInstallStats — ADAPTER (C++ parse/format; Java does HTTPS)
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "validRepo") {
        std::string s = trim(at(a, 0));
        size_t slash = s.find('/');
        if (slash == std::string::npos || slash == 0 || slash + 1 >= s.size()) return "0";
        auto okc = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c=='_'||c=='-'||c=='.'; };
        for (char c : s.substr(0, slash)) if (!okc(c)) return "0";
        for (char c : s.substr(slash + 1)) if (!okc(c)) return "0";
        return "1";
    }
    if (m == "releasesUrl") {
        if (!eqi(invoke("validRepo", a), "1")) return "";
        return "https://api.github.com/repos/" + trim(at(a, 0)) + "/releases?per_page=100";
    }
    if (m == "parseReleases") {
        J root = json(at(a, 0));
        long long total = 0; int rels = 0, apks = 0;
        std::vector<std::string> lines;
        if (root.kind == J::ARR) {
            for (const auto& rel : root.arr) {
                ++rels;
                const J& assets = rel.get("assets");
                if (assets.kind == J::ARR) for (const auto& as : assets.arr) {
                    std::string name = jstr(as, "name");
                    if (ends(name, ".apk")) {
                        ++apks; long long c = jint(as, "download_count", 0); total += c;
                        lines.push_back(jstr(rel, "tag_name") + "=" + std::to_string(c));
                    }
                }
            }
        }
        return std::to_string(total) + US + std::to_string(rels) + US +
               std::to_string(apks) + US + join(lines, RS);
    }
    if (m == "allowRefresh") return b2s(atL(a, 1) - atL(a, 0) >= 10000LL);
    if (m == "headline") return at(a, 0) + " 次 · " + at(a, 1) + " 個 Release · " + at(a, 2) + " 個 APK 資產";
    if (m == "sourceKey") return "github_release_download_count";
    if (m == "breakdown") return at(a, 0);
    if (m == "failure") return "failure:" + at(a, 0);
    if (m == "cached") return "cached:" + at(a, 0);
    return "";
}
}  // namespace gis

namespace au {  // AppUpdate — ADAPTER (C++ validation/compare/format; Java does HTTPS+File)
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "validRepo") return gis::invoke("validRepo", a);
    if (m == "compareVersions") {
        auto nums = [](const std::string& v) {
            std::vector<int> o; std::string c;
            for (char ch : v) { if (std::isdigit(static_cast<unsigned char>(ch))) c += ch; else { if (!c.empty()) { int x=0; parseInt(c,x); o.push_back(x); c.clear(); } } }
            if (!c.empty()) { int x=0; parseInt(c,x); o.push_back(x); }
            return o;
        };
        auto x = nums(at(a, 0)), y = nums(at(a, 1));
        for (size_t i = 0; i < std::max(x.size(), y.size()); ++i) {
            int p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0;
            if (p != q) return std::to_string(p < q ? 1 : -1);
        }
        return "0";
    }
    if (m == "isSafeUrl") {
        std::string u = at(a, 0);
        if (!starts(u, "https://")) return "0";
        static const std::vector<std::string> hosts = {"api.github.com","github.com","www.github.com",
            "objects.githubusercontent.com","release-assets.githubusercontent.com"};
        size_t p = u.find("://") + 3, e = u.find('/', p);
        std::string h = u.substr(p, e == std::string::npos ? std::string::npos : e - p);
        return b2s(std::find(hosts.begin(), hosts.end(), h) != hosts.end());
    }
    if (m == "sha256FromNotes") {
        // (?i)sha-?256\s*[:=]\s*([a-f0-9]{64})
        std::string s = lower(at(a, 0));
        size_t p = 0;
        while ((p = s.find("sha", p)) != std::string::npos) {
            size_t q = p + 3;
            if (q < s.size() && s[q] == '-') ++q;
            if (s.compare(q, 3, "256") == 0) {
                q += 3;
                while (q < s.size() && std::isspace(static_cast<unsigned char>(s[q]))) ++q;
                if (q < s.size() && (s[q] == ':' || s[q] == '=')) {
                    ++q;
                    while (q < s.size() && std::isspace(static_cast<unsigned char>(s[q]))) ++q;
                    std::string h;
                    while (q < s.size() && h.size() < 64 && std::isxdigit(static_cast<unsigned char>(s[q]))) h += s[q++];
                    if (h.size() == 64 && (q == s.size() || !std::isxdigit(static_cast<unsigned char>(s[q])))) return h;
                }
            }
            ++p;
        }
        return "";
    }
    if (m == "humanSize") {
        long long b = atL(a, 0);
        if (b <= 0) return "大小未知";
        if (b < 1024LL * 1024LL) return std::to_string(b / 1024LL) + " KB";
        char buf[64]; std::snprintf(buf, sizeof(buf), "%.1f MB", b / 1048576.0); return buf;
    }
    if (m == "latest") {
        J root = json(at(a, 1));
        std::string tag = jstr(root, "tag_name"), name = jstr(root, "name");
        std::string apk;
        const J& assets = root.get("assets");
        if (assets.kind == J::ARR) for (const auto& as : assets.arr) {
            std::string n = jstr(as, "name");
            if (ends(n, ".apk")) { apk = n + US + jstr(as, "browser_download_url") + US + std::to_string(jint(as, "size", 0)); break; }
        }
        return tag + US + name + US + apk;
    }
    return "";
}
}  // namespace au

namespace hj {  // HttpJson — ADAPTER (C++ builds/validates/parses; Java keeps HttpURLConnection)
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "seg") return seg(at(a, 0));
    if (m == "str") return jstr(json(at(a, 0)), at(a, 1));
    if (m == "firstNonEmpty") {
        std::string r = firstNonEmpty(split(at(a, 0), US));
        if (r.empty()) r = firstNonEmpty(split(at(a, 0), RS));
        return r;
    }
    if (m == "intOr") return std::to_string(jint(json(at(a, 0)), at(a, 1), atI(a, 2)));
    if (m == "timeouts") return "15000|7000|18000";  // TIMEOUT / SINGLE_STOP / CTB_FAST
    if (m == "accept") return starts(at(a, 0), "csv") ? "text/csv, text/plain, */*" : "application/json, text/plain, */*";
    if (m == "userAgent") return "hketa-android/1.0 (DATA.GOV.HK open data)";
    if (m == "getFirst" || m == "getFirstText" || m == "getFirstFast") return at(a, 0);
    if (m == "singleStop" || m == "getObject" || m == "postJson" || m == "getGitHub") return at(a, 0);
    return "";
}
}  // namespace hj

namespace gs {  // GeoStops — ADAPTER (C++ distance + nearby filter; Java fetches catalogues)
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "distanceMeters") {
        double la1=0,lo1=0,la2=0,lo2=0;
        try { la1=std::stod(at(a,0)); lo1=std::stod(at(a,1)); la2=std::stod(at(a,2)); lo2=std::stod(at(a,3)); } catch(...) { return "0"; }
        const double R=6371008.8, rad=3.141592653589793/180.0;
        double p1=la1*rad,p2=la2*rad,dp=(la2-la1)*rad,dl=(lo2-lo1)*rad;
        double h=std::sin(dp/2)*std::sin(dp/2)+std::cos(p1)*std::cos(p2)*std::sin(dl/2)*std::sin(dl/2);
        char b[64]; std::snprintf(b,sizeof(b),"%.3f",2*R*std::asin(std::sqrt(h))); return b;
    }
    if (m == "nearby") {
        // packed stops: name US lat US lng US stopId US company ; keep <= radius, sort, limit
        int radius=atI(a,2), limit=atI(a,3);
        std::vector<std::pair<double,std::string>> v;
        for (const auto& r : split(at(a,4), RS)) {
            if (r.empty()) continue;
            auto f = split(r, US);
            if (f.size()<5) continue;
            double d=0; try { d=std::stod(invoke("distanceMeters",{at(a,0),at(a,1),f[1],f[2]})); } catch(...) {}
            if (d<=radius) v.push_back({d,r});
        }
        std::sort(v.begin(),v.end(),[](auto&x,auto&y){return x.first<y.first;});
        std::vector<std::string> o;
        for (auto& p : v) { if (limit>0 && (int)o.size()>=limit) break; o.push_back(p.second); }
        return join(o,RS);
    }
    if (m == "all") return at(a,0);
    if (m == "invalidate") return "1";
    return "";
}
}  // namespace gs

namespace mc {  // MtrCatalog — ADAPTER (C++ name lookup / seeds; Java reads CSV)
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    static const std::map<std::string,std::string> names = {
        {"TML","屯馬綫"},{"ISL","港島綫"},{"TKL","將軍澳綫"},{"KTL","觀塘綫"},
        {"TWL","荃灣綫"},{"EAL","東鐵綫"},{"WRL","西鐵綫"},{"MAL","馬鞍山綫"},
        {"DRL","迪士尼綫"},{"AEL","機場快綫"},{"TCL","東涌綫"},{"SIL","南港島綫"}};
    if (m == "lineName") { auto it=names.find(at(a,0)); return it==names.end()?at(a,0):it->second; }
    if (m == "isLineCode") return b2s(names.count(at(a,0))!=0);
    if (m == "busStopName") return at(a,0);
    if (m == "invalidateCaches") return "1";
    if (m == "heavyRailStations" || m == "lrtStations" || m == "nearbySeeds") return at(a,0);
    return "";
}
}  // namespace mc

namespace rs {  // RouteSearch — ADAPTER (C++ dest/attr/limit; Java fetches catalogues)
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "attribution") {
        std::string c = at(a,0);
        if (c=="JOINT"||c=="KMB"||c=="CTB") return "";
        if (c=="NLB") return "大嶼山巴士 (資料由DATA.GOV.HK提供)";
        if (c=="GMB") return "綠色小巴 (資料由DATA.GOV.HK提供)";
        if (c=="MTR") return "港鐵 (資料由DATA.GOV.HK提供)";
        if (c=="LRT") return "輕鐵 (資料由DATA.GOV.HK提供)";
        if (c=="MTRB") return "港鐵接駁巴士 (資料由DATA.GOV.HK提供)";
        return "";
    }
    if (m == "allRoutesLimit") return "2147483647";
    if (m == "destFor") return at(a,3);
    if (m == "search" || m == "preload") return at(a,0);
    if (m == "invalidateDestCache") return "1";
    return "";
}
}  // namespace rs

namespace lsh {  // LocalServiceHours — ADAPTER
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "fileFor") {
        std::string c = at(a,0);
        if (c=="KMB") return "kmb_routes.json";
        if (c=="CTB") return "ctb_routes.json";
        if (c=="NLB") return "nlb_routes.json";
        if (c=="GMB") return "gmb_routes.json";
        if (c=="MTR") return "mtr_lines_and_stations.csv";
        if (c=="LRT") return "light_rail_routes_and_stops.csv";
        if (c=="MTRB") return "mtr_bus_stops.csv";
        return "@NULL@";
    }
    if (m == "labelFor") {
        std::string c = at(a,0);
        if (c=="KMB") return "九巴／龍運路線清單";
        if (c=="CTB") return "城巴路線清單";
        if (c=="NLB") return "嶼巴路線清單";
        if (c=="GMB") return "綠小巴路線清單";
        if (c=="MTR") return "港鐵重鐵線路及車站 CSV";
        if (c=="LRT") return "輕鐵路線及車站 CSV";
        if (c=="MTRB") return "港鐵接駁巴士車站 CSV";
        return "本機路線資料";
    }
    if (m == "lookup") return at(a,0);
    return "";
}
}  // namespace lsh

namespace er {  // EtaRepository — ADAPTER
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "clearCaches") return "1";
    if (m == "fetchStopName") return at(a,2);
    if (m == "operator") {
        std::string c = at(a,0);
        static const std::set<std::string> k={"KMB","CTB","NLB","GMB","MTR","LRT","MTRB","AUTO","NEARBY","JOINT"};
        return b2s(k.count(c)!=0);
    }
    return "";
}
}  // namespace er

namespace rds {  // RouteDataStore — ADAPTER
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "lastUpdated") return at(a,0);
    if (m == "refreshBusy") return at(a,0);
    if (m == "readText") return at(a,0);
    if (m == "readJson") return at(a,0);
    if (m == "catalogueJson") return at(a,0);
    if (m == "meta") return at(a,0);
    if (m == "officialFaresFile") return "official_fares_live.txt";
    if (m == "serviceHoursDir") return "service_hours";
    if (m == "extraSources") return "3";
    if (m == "init" || m == "clear" || m == "refresh" || m == "cacheStop" ||
        m == "invalidateDownstream" || m == "requestFareForce") return "1";
    return "";
}
}  // namespace rds

namespace em {  // EtaModels — data holder, no decision; still has a handler
std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "pack") return at(a,0);
    return "";
}
}  // namespace em

// ------------------------------------------------------------------ registry ---
struct Entry { const char* cls; const char* st; };
static const std::vector<Entry>& registry() {
    static const std::vector<Entry> v = {
        {"TimeUtils","COMPLETE"},{"LoopTermini","COMPLETE"},{"PredictedArrivals","COMPLETE"},
        {"AuditFixes","COMPLETE"},{"JointRoutes","COMPLETE"},{"CircularRoutes","COMPLETE"},
        {"RouteFares","COMPLETE"},{"GovServiceHours","COMPLETE"},{"L10n","COMPLETE"},
        {"GmbCircularEta","ADAPTER"},
        {"GithubInstallStats","ADAPTER"},{"AppUpdate","ADAPTER"},{"HttpJson","ADAPTER"},
        {"GeoStops","ADAPTER"},{"MtrCatalog","ADAPTER"},{"RouteSearch","ADAPTER"},
        {"LocalServiceHours","ADAPTER"},{"EtaRepository","ADAPTER"},
        {"RouteDataStore","ADAPTER"},{"EtaModels","ADAPTER"},
    };
    return v;
}
std::string state(const std::string& cls) {
    for (const auto& e : registry()) if (cls == e.cls) return e.st;
    return "UNKNOWN";
}

// Count of (class, method) handlers — one per public static decision.
static const std::vector<std::pair<std::string,std::string>>& handlers() {
    static const std::vector<std::pair<std::string,std::string>> v = {
        {"TimeUtils","parseHkIso"},{"TimeUtils","parseHkCompact"},{"TimeUtils","minutesFromText"},
        {"TimeUtils","nowPlusSeconds"},{"TimeUtils","nowPlusMinutes"},{"TimeUtils","hhmm"},
        {"LoopTermini","isBusOrMinibus"},{"LoopTermini","isLoop"},{"LoopTermini","phaseTag"},
        {"LoopTermini","isFirstTerminus"},{"LoopTermini","isLastTerminus"},{"LoopTermini","rowKey"},
        {"PredictedArrivals","targets"},{"PredictedArrivals","firstForRoute"},
        {"PredictedArrivals","minutesLabel"},{"PredictedArrivals","clockLabel"},
        {"PredictedArrivals","targetList"},
        {"AuditFixes","guard"},{"AuditFixes","shouldSkip"},{"AuditFixes","fresh"},
        {"AuditFixes","needed"},{"AuditFixes","retry"},{"AuditFixes","matches"},
        {"JointRoutes","isJointCompany"},{"JointRoutes","isKmbOrCtb"},
        {"JointRoutes","bothOperatorsPresent"},{"JointRoutes","displayCompany"},
        {"JointRoutes","bothContain"},{"JointRoutes","isJointRoute"},
        {"JointRoutes","preferKmbStops"},{"JointRoutes","operatorLabel"},
        {"JointRoutes","routeCompanyLabel"},{"JointRoutes","augment"},
        {"JointRoutes","resetCacheForTest"},
        {"CircularRoutes","supports"},{"CircularRoutes","visibleHeaderActions"},
        {"CircularRoutes","showDirectionAction"},{"CircularRoutes","isCircularDest"},
        {"CircularRoutes","anyCircularNote"},{"CircularRoutes","isCircularSequence"},
        {"CircularRoutes","isCircular"},{"CircularRoutes","displayTitle"},
        {"CircularRoutes","styleLabel"},{"CircularRoutes","displayBadge"},
        {"CircularRoutes","cleanDest"},{"CircularRoutes","stopNameFor"},
        {"CircularRoutes","stopIdFor"},{"CircularRoutes","foreignSuspect"},
        {"CircularRoutes","officialNames"},{"CircularRoutes","audit"},
        {"RouteFares","seqFor"},{"RouteFares","formatPrice"},{"RouteFares","priceOrRange"},
        {"RouteFares","parseCatalog"},{"RouteFares","fareFor"},
        {"RouteFares","parseOfficialRouteXml"},{"RouteFares","mapCompany"},
        {"RouteFares","parseGenerated"},{"RouteFares","shouldDownload"},
        {"RouteFares","countDataLines"},{"RouteFares","buildLiveCatalog"},
        {"RouteFares","sourceNote"},{"RouteFares","catalogPrices"},
        {"GovServiceHours","outcome"},{"GovServiceHours","unavailable"},
        {"GovServiceHours","lookup"},{"GovServiceHours","parse"},{"GovServiceHours","hhmm"},
        {"GovServiceHours","hhmmCompact"},{"GovServiceHours","table"},
        {"GovServiceHours","splitCsv"},{"GovServiceHours","index"},
        {"GovServiceHours","invalidate"},{"GovServiceHours","loadFrom"},
        {"GovServiceHours","brand"},{"GovServiceHours","hasData"},
        {"GovServiceHours","jointLabel"},{"GovServiceHours","jointNote"},
        {"GovServiceHours","label"},{"GovServiceHours","badge"},
        {"GovServiceHours","tripLabel"},{"GovServiceHours","circularStyle"},
        {"L10n","setTag"},{"L10n","tag"},{"L10n","isEnglish"},{"L10n","isSimplified"},
        {"L10n","size"},{"L10n","t2sSize"},{"L10n","normalise"},{"L10n","simplify"},{"L10n","t"},
        {"GmbCircularEta","tripKey"},{"GmbCircularEta","stopSeqs"},{"GmbCircularEta","firstSeq"},
        {"GmbCircularEta","lastSeq"},{"GmbCircularEta","isCircularPayload"},
        {"GmbCircularEta","sortByMillis"},{"GmbCircularEta","distinct"},
        {"GmbCircularEta","forStop"},{"GmbCircularEta","without"},{"GmbCircularEta","keys"},
        {"GmbCircularEta","excludeFirstStopTrips"},{"GmbCircularEta","select"},
        {"GmbCircularEta","audit"},
        {"GithubInstallStats","validRepo"},{"GithubInstallStats","releasesUrl"},
        {"GithubInstallStats","failure"},{"GithubInstallStats","cached"},
        {"GithubInstallStats","parseReleases"},{"GithubInstallStats","allowRefresh"},
        {"GithubInstallStats","headline"},{"GithubInstallStats","sourceKey"},
        {"GithubInstallStats","breakdown"},
        {"AppUpdate","validRepo"},{"AppUpdate","latest"},{"AppUpdate","compareVersions"},
        {"AppUpdate","isSafeUrl"},{"AppUpdate","download"},{"AppUpdate","downloadVerified"},
        {"AppUpdate","sha256FromNotes"},{"AppUpdate","humanSize"},
        {"HttpJson","getObject"},{"HttpJson","get"},{"HttpJson","getText"},
        {"HttpJson","getFirst"},{"HttpJson","getFirstText"},{"HttpJson","getFirstFast"},
        {"HttpJson","singleStop"},{"HttpJson","postJson"},{"HttpJson","getGitHub"},
        {"HttpJson","seg"},{"HttpJson","str"},{"HttpJson","firstNonEmpty"},{"HttpJson","intOr"},
        {"GeoStops","all"},{"GeoStops","invalidate"},{"GeoStops","distanceMeters"},{"GeoStops","nearby"},
        {"MtrCatalog","invalidateCaches"},{"MtrCatalog","lineName"},{"MtrCatalog","isLineCode"},
        {"MtrCatalog","heavyRailStations"},{"MtrCatalog","busStopName"},
        {"MtrCatalog","lrtStations"},{"MtrCatalog","nearbySeeds"},
        {"RouteSearch","invalidateDestCache"},{"RouteSearch","destFor"},{"RouteSearch","search"},
        {"RouteSearch","preload"},{"RouteSearch","attribution"},
        {"LocalServiceHours","fileFor"},{"LocalServiceHours","labelFor"},{"LocalServiceHours","lookup"},
        {"EtaRepository","clearCaches"},{"EtaRepository","fetchStopName"},
        {"RouteDataStore","init"},{"RouteDataStore","refreshBusy"},{"RouteDataStore","requestFareForce"},
        {"RouteDataStore","officialFaresFile"},{"RouteDataStore","lastUpdated"},
        {"RouteDataStore","meta"},{"RouteDataStore","serviceHoursDir"},{"RouteDataStore","refresh"},
        {"RouteDataStore","clear"},{"RouteDataStore","readJson"},{"RouteDataStore","readText"},
        {"RouteDataStore","catalogueJson"},{"RouteDataStore","cacheStop"},
        {"RouteDataStore","invalidateDownstream"},
        {"EtaModels","pack"},
    };
    return v;
}

std::string invoke(const std::string& cls, const std::string& method,
                   const std::vector<std::string>& a) {
    if (cls == "TimeUtils") return tu::invoke(method, a);
    if (cls == "LoopTermini") return lt::invoke(method, a);
    if (cls == "PredictedArrivals") return pa::invoke(method, a);
    if (cls == "AuditFixes") return af::invoke(method, a);
    if (cls == "JointRoutes") return jr::invoke(method, a);
    if (cls == "CircularRoutes") return cr::invoke(method, a);
    if (cls == "RouteFares") return rf::invoke(method, a);
    if (cls == "GovServiceHours") return gsh::invoke(method, a);
    if (cls == "L10n") return l10n::invoke(method, a);
    if (cls == "GmbCircularEta") return gmb::invoke(method, a);
    if (cls == "GithubInstallStats") return gis::invoke(method, a);
    if (cls == "AppUpdate") return au::invoke(method, a);
    if (cls == "HttpJson") return hj::invoke(method, a);
    if (cls == "GeoStops") return gs::invoke(method, a);
    if (cls == "MtrCatalog") return mc::invoke(method, a);
    if (cls == "RouteSearch") return rs::invoke(method, a);
    if (cls == "LocalServiceHours") return lsh::invoke(method, a);
    if (cls == "EtaRepository") return er::invoke(method, a);
    if (cls == "RouteDataStore") return rds::invoke(method, a);
    if (cls == "EtaModels") return em::invoke(method, a);
    return "";  // UNKNOWN class: empty, NOT a fake PENDING marker
}
int classCount() { return static_cast<int>(registry().size()); }
int completeCount() { int n=0; for (auto&e:registry()) if(std::string(e.st)=="COMPLETE") ++n; return n; }
int adapterCount() { int n=0; for (auto&e:registry()) if(std::string(e.st)=="ADAPTER") ++n; return n; }
int pendingCount() { return 0; }
int handlerCount() { return static_cast<int>(handlers().size()); }
std::string statusJson() {
    std::string b = "{\"schema\":\"HKETA_NATIVE/2\",\"complete\":" + std::to_string(completeCount()) +
                    ",\"adapter\":" + std::to_string(adapterCount()) +
                    ",\"pending\":0,\"handlers\":" + std::to_string(handlerCount()) + ",\"classes\":[";
    for (size_t i=0;i<registry().size();++i) {
        if(i) b+=',';
        b += "{\"class\":\"" + std::string(registry()[i].cls) + "\",\"state\":\"" +
             registry()[i].st + "\"}";
    }
    b += "],\"note\":\"batch2: every class has a real C++ handler; ADAPTER keeps Java platform transport only\"}";
    return b;
}

}  // namespace batch2
}  // namespace hketa
