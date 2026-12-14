#include "hk_flights.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <vector>

namespace hkflights {

const char* const kBase =
    "https://www.hongkongairport.com/flightinfo-rest/rest/flights/past";
const char* const kDataset =
    "https://data.gov.hk/en-data/dataset/aahk-team1-flight-info";
const char* const kDataspec =
    "https://www.hongkongairport.com/iwov-resources/misc/opendata/"
    "Flight_Information_DataSpec_en.pdf";
const char* const kLiveArrivals =
    "https://www.hongkongairport.com/tc/flights/arrivals/passenger.page";
const char* const kLiveDepartures =
    "https://www.hongkongairport.com/tc/flights/departures/passenger.page";
const char* const kHistoricalNote =
    "每日(更新至前一天) / Daily (updated to previous calendar day) — "
    "HISTORICAL flight records, not realtime";

namespace {

const char US = '\x1f';  // unit separator: never appears in official values

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(
        std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    auto sp = [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; };
    while (a < b && sp(s[a])) ++a;
    while (b > a && sp(s[b - 1])) --b;
    return s.substr(a, b - a);
}

void appendField(std::string& b, const char* label, const std::string& v) {
    if (v.empty()) return;
    if (!b.empty()) b += " · ";
    b += label;
    b += ' ';
    b += v;
}

std::string join(const std::vector<std::string>& xs, const char* sep) {
    std::string b;
    for (const auto& x : xs) {
        if (x.empty()) continue;
        if (!b.empty()) b += sep;
        b += x;
    }
    return b;
}

// ------------------------------------------------------------------ JSON ----
struct J {
    enum class T { Null, Bool, Num, Str, Arr, Obj } t = T::Null;
    std::string s;                 // Str value, or raw Num literal
    bool b = false;
    std::vector<J> arr;
    std::vector<std::pair<std::string, J>> obj;

    const J* get(const std::string& key) const {
        if (t != T::Obj) return nullptr;
        for (const auto& kv : obj) if (kv.first == key) return &kv.second;
        return nullptr;
    }
};

void appendUtf8(std::string& out, std::uint32_t cp) {
    if (cp <= 0x7F) out += static_cast<char>(cp);
    else if (cp <= 0x7FF) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp <= 0xFFFF) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

struct Parser {
    const std::string& s;
    size_t i = 0;
    bool ok = true;
    explicit Parser(const std::string& text) : s(text) {}

    void ws() {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t' ||
                                s[i] == '\n' || s[i] == '\r')) ++i;
    }
    bool lit(const char* p) {
        size_t n = 0; while (p[n]) ++n;
        if (s.compare(i, n, p) != 0) return false;
        i += n; return true;
    }
    std::uint32_t hex4() {
        std::uint32_t v = 0;
        for (int k = 0; k < 4; ++k) {
            if (i >= s.size()) { ok = false; return 0; }
            char c = s[i++];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= static_cast<unsigned>(c - '0');
            else if (c >= 'a' && c <= 'f') v |= static_cast<unsigned>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= static_cast<unsigned>(c - 'A' + 10);
            else { ok = false; return 0; }
        }
        return v;
    }
    std::string string() {
        std::string out;
        if (i >= s.size() || s[i] != '"') { ok = false; return out; }
        ++i;
        while (i < s.size()) {
            char c = s[i++];
            if (c == '"') return out;
            if (c != '\\') { out += c; continue; }
            if (i >= s.size()) { ok = false; return out; }
            char e = s[i++];
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    std::uint32_t cp = hex4();
                    if (!ok) return out;
                    if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < s.size() &&
                        s[i] == '\\' && s[i + 1] == 'u') {
                        i += 2;
                        std::uint32_t lo = hex4();
                        if (ok && lo >= 0xDC00 && lo <= 0xDFFF)
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                        else cp = 0xFFFD;
                    } else if (cp >= 0xD800 && cp <= 0xDFFF) cp = 0xFFFD;
                    appendUtf8(out, cp);
                    break;
                }
                default: ok = false; return out;
            }
        }
        ok = false;
        return out;
    }
    J value(int depth) {
        J v;
        if (depth > 64) { ok = false; return v; }
        ws();
        if (i >= s.size()) { ok = false; return v; }
        char c = s[i];
        if (c == '"') { v.t = J::T::Str; v.s = string(); return v; }
        if (c == '{') {
            ++i; v.t = J::T::Obj; ws();
            if (i < s.size() && s[i] == '}') { ++i; return v; }
            while (ok && i < s.size()) {
                ws();
                if (i >= s.size() || s[i] != '"') { ok = false; break; }
                std::string key = string();
                ws();
                if (i >= s.size() || s[i] != ':') { ok = false; break; }
                ++i;
                v.obj.emplace_back(std::move(key), value(depth + 1));
                ws();
                if (i < s.size() && s[i] == ',') { ++i; continue; }
                if (i < s.size() && s[i] == '}') { ++i; break; }
                ok = false; break;
            }
            return v;
        }
        if (c == '[') {
            ++i; v.t = J::T::Arr; ws();
            if (i < s.size() && s[i] == ']') { ++i; return v; }
            while (ok && i < s.size()) {
                v.arr.push_back(value(depth + 1));
                ws();
                if (i < s.size() && s[i] == ',') { ++i; continue; }
                if (i < s.size() && s[i] == ']') { ++i; break; }
                ok = false; break;
            }
            return v;
        }
        if (lit("true")) { v.t = J::T::Bool; v.b = true; return v; }
        if (lit("false")) { v.t = J::T::Bool; return v; }
        if (lit("null")) return v;
        // number (kept as raw literal so official numeric codes stay verbatim)
        size_t st = i;
        if (i < s.size() && (s[i] == '-' || s[i] == '+')) ++i;
        while (i < s.size() && ((s[i] >= '0' && s[i] <= '9') || s[i] == '.' ||
                                s[i] == 'e' || s[i] == 'E' || s[i] == '-' ||
                                s[i] == '+')) ++i;
        if (st == i) { ok = false; return v; }
        v.t = J::T::Num; v.s = s.substr(st, i - st);
        return v;
    }
};

std::string scalar(const J* v) {
    if (!v) return "";
    switch (v->t) {
        case J::T::Str: case J::T::Num: return v->s;
        case J::T::Bool: return v->b ? "true" : "false";
        default: return "";
    }
}

std::string firstNonEmpty(const J& o,
                          std::initializer_list<const char*> keys) {
    for (const char* k : keys) {
        std::string s = scalar(o.get(k));
        if (!s.empty()) return s;
    }
    return "";
}

const J* firstArray(const J& root) {
    for (const char* k : {"List", "list", "data"}) {
        const J* v = root.get(k);
        if (v && v->t == J::T::Arr) return v;
    }
    return nullptr;
}

/** Arrival uses Origin, departure uses Destination; either may be an array. */
std::string placeOf(const J& o) {
    for (const char* k : {"Origin", "origin", "Destination", "destination"}) {
        const J* v = o.get(k);
        if (!v || v->t != J::T::Arr) continue;
        std::vector<std::string> parts;
        for (const J& one : v->arr) {
            std::string s = one.t == J::T::Obj
                ? firstNonEmpty(one, {"Origin", "origin", "Destination",
                                      "destination", "name", "code"})
                : scalar(&one);
            if (!s.empty()) parts.push_back(s);
        }
        if (!parts.empty()) return join(parts, " / ");
    }
    return firstNonEmpty(o, {"Origin", "origin", "Destination", "destination"});
}

/** One flight may have several codeshare numbers; keep every official No. */
std::vector<std::string> flightNumbers(const J& o) {
    std::vector<std::string> out;
    for (const char* k : {"Flight number list", "flight", "flights",
                          "flightNoList"}) {
        const J* v = o.get(k);
        if (!v || v->t != J::T::Arr) continue;
        for (const J& one : v->arr) {
            if (one.t == J::T::Obj) {
                std::string no = firstNonEmpty(one, {"No", "no", "flightNumber"});
                std::string airline = firstNonEmpty(one, {"Airline", "airline"});
                std::string label = no.empty() ? airline
                    : (airline.empty() ? no : no + " · " + airline);
                if (!label.empty()) out.push_back(label);
            } else {
                std::string s = scalar(&one);
                if (!s.empty()) out.push_back(s);
            }
        }
        return out;
    }
    std::string one = firstNonEmpty(o, {"Flight number list", "flight",
                                        "flightNumber"});
    if (!one.empty()) out.push_back(one);
    return out;
}

// ------------------------------------------------------------- civil date ----
// Howard Hinnant's civil-date algorithms. Asia/Hong_Kong is UTC+8 with no DST,
// so "N days back" is exactly floor((epoch + 8h)/86400) - N in local days.
void civilFromDays(std::int64_t z, int& y, unsigned& m, unsigned& d) noexcept {
    z += 719468;
    const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int yy = static_cast<int>(yoe) + static_cast<int>(era * 400);
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp + (mp < 10 ? 3 : -9);
    yy += (m <= 2);
    y = yy;
}

std::int64_t floorDiv(std::int64_t a, std::int64_t b) noexcept {
    std::int64_t q = a / b, r = a % b;
    if (r != 0 && ((r < 0) != (b < 0))) --q;
    return q;
}

}  // namespace

// ------------------------------------------------------------------ Row ------
bool Row::matches(const std::string& query) const {
    if (trim(query).empty()) return true;
    std::string h;
    auto add = [&h](const std::string& s) { h += ' '; h += s; };
    add(time); add(place); add(status); add(statusCode);
    add(terminal); add(gate); add(baggage); add(stand);
    add(aisle); add(hall);
    for (const auto& f : flights) add(f);
    return lower(h).find(lower(trim(query))) != std::string::npos;
}

std::string Row::line1() const {
    std::string b = time;
    std::string f = join(flights, " / ");
    if (!f.empty()) { if (!b.empty()) b += " · "; b += f; }
    if (!place.empty()) { if (!b.empty()) b += " · "; b += place; }
    return b;
}
std::string Row::line2() const { return status; }
std::string Row::line3() const {
    std::string b;
    appendField(b, "T", terminal);
    appendField(b, "Gate", gate);
    appendField(b, "Aisle", aisle);
    appendField(b, "Belt", baggage);
    appendField(b, "Hall", hall);
    appendField(b, "Stand", stand);
    return b;
}

std::string Row::pack() const {
    std::string h;
    auto add = [&h](const std::string& s) { h += ' '; h += s; };
    add(time); add(place); add(status); add(statusCode);
    add(terminal); add(gate); add(baggage); add(stand);
    add(aisle); add(hall);
    for (const auto& f : flights) add(f);
    return line1() + US + line2() + US + line3() + US + lower(h);
}

// --------------------------------------------------------------- decisions ---
std::string langForTag(const std::string& tag) {
    if (tag == "en") return "en";
    if (tag == "zh-Hans") return "zh_CN";
    return "zh_HK";
}

bool validLang(const std::string& lang) {
    return lang == "en" || lang == "zh_HK" || lang == "zh_CN";
}

bool validDate(const std::string& date) {
    if (date.size() != 10) return false;
    for (size_t i = 0; i < 10; ++i) {
        char c = date[i];
        if (i == 4 || i == 7) { if (c != '-') return false; }
        else if (c < '0' || c > '9') return false;
    }
    int m = (date[5] - '0') * 10 + (date[6] - '0');
    int d = (date[8] - '0') * 10 + (date[9] - '0');
    return m >= 1 && m <= 12 && d >= 1 && d <= 31;
}

std::string endpoint(const std::string& date, bool arrival, bool cargo,
                     const std::string& lang) {
    if (!validDate(date) || !validLang(lang)) return "";
    return std::string(kBase) + "?date=" + date + "&lang=" + lang +
           "&cargo=" + (cargo ? "true" : "false") +
           "&arrival=" + (arrival ? "true" : "false");
}

std::string liveWebUrl(bool arrival) {
    return arrival ? kLiveArrivals : kLiveDepartures;
}

std::string dateBack(std::int64_t nowMs, int daysBack) {
    if (daysBack < 1) daysBack = 1;
    if (daysBack > kMaxDaysBack) daysBack = kMaxDaysBack;
    std::int64_t seconds = floorDiv(nowMs, 1000) + 8 * 3600;
    std::int64_t z = floorDiv(seconds, 86400) - daysBack;
    int y; unsigned m, d;
    civilFromDays(z, y, m, d);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02u-%02u", y, m, d);
    return std::string(buf);
}

std::vector<Row> parseRows(const std::string& json) {
    std::vector<Row> out;
    if (trim(json).empty()) return out;
    Parser p(json);
    J root = p.value(0);
    if (!p.ok || root.t != J::T::Obj) return out;  // HTML / WAF / bad JSON
    const J* list = firstArray(root);
    if (!list) return out;
    for (const J& o : list->arr) {
        if (o.t != J::T::Obj) continue;
        Row r;
        r.time = firstNonEmpty(o, {"Time", "time", "scheduledTime"});
        r.status = firstNonEmpty(o, {"Status", "status"});
        r.statusCode = firstNonEmpty(o, {"StatusCode", "statusCode"});
        r.terminal = firstNonEmpty(o, {"Terminal", "terminal"});
        r.aisle = firstNonEmpty(o, {"Aisle", "aisle"});
        r.gate = firstNonEmpty(o, {"Gate", "gate"});
        r.baggage = firstNonEmpty(o, {"Baggage", "baggage"});
        r.hall = firstNonEmpty(o, {"Hall", "hall"});
        r.stand = firstNonEmpty(o, {"Stand", "stand"});
        r.place = placeOf(o);
        r.flights = flightNumbers(o);
        if (r.time.empty() && r.place.empty() && r.flights.empty() &&
            r.status.empty()) continue;  // no empty shell rows
        out.push_back(std::move(r));
    }
    return out;
}

std::vector<std::string> parse(const std::string& json) {
    std::vector<std::string> out;
    for (const Row& r : parseRows(json)) out.push_back(r.pack());
    return out;
}

std::vector<std::string> filter(const std::vector<std::string>& rows,
                                const std::string& query) {
    std::vector<std::string> out;
    std::string needle = lower(trim(query));
    for (const auto& packed : rows) {
        if (needle.empty()) { out.push_back(packed); continue; }
        size_t pos = packed.rfind(US);   // last segment = haystack
        if (pos == std::string::npos) continue;
        if (packed.substr(pos + 1).find(needle) != std::string::npos)
            out.push_back(packed);
    }
    return out;
}

}  // namespace hkflights
