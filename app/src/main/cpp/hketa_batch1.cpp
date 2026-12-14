#include "hketa_batch1.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace hketa {
namespace batch1 {

constexpr const char* IMAGE_BASE = "https://tdcctv.data.one.gov.hk/";
constexpr const char* XML_BASE = "https://tdcctv.data.one.gov.hk/image?key=";
constexpr const char* VISITOR =
    "https://secure1.info.gov.hk/immd/mobileapps/2bb9ae17/data/CPQueueTimeV.json";
constexpr const char* RESIDENT =
    "https://secure1.info.gov.hk/immd/mobileapps/2bb9ae17/data/CPQueueTimeR.json";

const std::vector<std::string> CODES = {
    "HGP", "HYW", "HZM", "LMC", "LSC", "LWS", "MKT", "SBC", "STK"};
const std::vector<std::string> PORT_KEYS = {
    "\xe5\x8f\xa3\xe5\xb2\xb8",          // 口岸
    "\xe7\xae\xa1\xe5\x88\xb6\xe7\xab\x99", // 管制站
    "\xe8\x90\xbd\xe9\xa6\xac\xe6\xb4\xb2", // 落馬洲
    "\xe6\xb7\xb1\xe5\x9c\xb3\xe7\x81\xa3", // 深圳灣
    "\xe6\xb8\xaf\xe7\x8f\xa0\xe6\xbe\xb3", // 港珠澳
    "\xe7\xbe\x85\xe6\xb9\x96",          // 羅湖
    "\xe6\x96\x87\xe9\x8c\xa6\xe6\xb8\xa1", // 文錦渡
    "\xe6\xb2\x99\xe9\xa0\xad\xe8\xa7\x92", // 沙頭角
    "\xe9\xa6\x99\xe5\x9c\x92\xe5\x9c\x8d", // 香園圍
    "\xe7\x9a\x87\xe5\xb4\x97",          // 皇崗
    "\xe9\x82\x8a\xe5\xa2\x83"           // 邊境
};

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

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    auto ws = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (a < b && ws(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && ws(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

bool parseInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    try {
        size_t used = 0;
        long long v = std::stoll(s, &used);
        if (used != s.size()) return false;
        out = static_cast<int>(v);
        return true;
    } catch (...) { return false; }
}

static std::string join(const std::vector<std::string>& xs, char sep) {
    std::string b;
    for (const auto& x : xs) { if (!b.empty()) b += sep; b += x; }
    return b;
}
static bool yes(const std::string& s) {
    return s == "true" || s == "1" || s == "yes";
}
static std::vector<std::string> unpackRows(const std::string& packed) {
    std::vector<std::string> out;
    if (packed.empty()) return out;
    for (const auto& r : split(packed, RS)) if (!r.empty()) out.push_back(r);
    return out;
}

// ---------------------------------------------------------------------------
// Minimal JSON reader (objects / arrays / strings / numbers / booleans / null).
// Only what the two official feeds need; preserves top-level key order so
// "official adds a new control point -> keep it" behaves like JSONObject.keys().
// ---------------------------------------------------------------------------
namespace {
struct JVal {
    enum Kind { OBJ, ARR, STR, NUM, BOOL, NUL } kind = NUL;
    std::vector<std::pair<std::string, JVal>> obj;
    std::vector<JVal> arr;
    std::string s;
    long long num = 0;
    bool b = false;

    const JVal* get(const std::string& k) const {
        for (const auto& kv : obj) if (kv.first == k) return &kv.second;
        return nullptr;
    }
    bool has(const std::string& k) const { return get(k) != nullptr; }
};

struct Parser {
    const std::string& in;
    size_t i = 0;
    explicit Parser(const std::string& s) : in(s) {}

    void ws() { while (i < in.size() && std::isspace(static_cast<unsigned char>(in[i]))) ++i; }
    bool lit(const char* t) {
        size_t n = std::string(t).size();
        if (in.compare(i, n, t) != 0) return false;
        i += n; return true;
    }
    std::string str() {
        if (i >= in.size() || in[i] != '"') return {};
        ++i; std::string o;
        while (i < in.size() && in[i] != '"') {
            char c = in[i++];
            if (c == '\\' && i < in.size()) {
                char e = in[i++];
                switch (e) {
                    case 'n': o += '\n'; break;
                    case 'r': o += '\r'; break;
                    case 't': o += '\t'; break;
                    case 'b': o += '\b'; break;
                    case 'f': o += '\f'; break;
                    case 'u': {
                        if (i + 4 <= in.size()) {
                            unsigned cp = 0;
                            for (int k = 0; k < 4; ++k) {
                                char h = in[i + k];
                                cp = cp * 16 + (h >= '0' && h <= '9' ? h - '0' :
                                    (h >= 'a' && h <= 'f' ? h - 'a' + 10 :
                                     (h >= 'A' && h <= 'F' ? h - 'A' + 10 : 0)));
                            }
                            i += 4;
                            if (cp <= 0x7F) o += static_cast<char>(cp);
                            else if (cp <= 0x7FF) {
                                o += static_cast<char>(0xC0 | (cp >> 6));
                                o += static_cast<char>(0x80 | (cp & 0x3F));
                            } else {
                                o += static_cast<char>(0xE0 | (cp >> 12));
                                o += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                                o += static_cast<char>(0x80 | (cp & 0x3F));
                            }
                        }
                        break;
                    }
                    default: o += e; break;
                }
            } else o += c;
        }
        if (i < in.size() && in[i] == '"') ++i;
        return o;
    }
    JVal val(int depth = 0) {
        JVal v;
        if (depth > 64) return v;
        ws();
        if (i >= in.size()) return v;
        char c = in[i];
        if (c == '{') {
            ++i; v.kind = JVal::OBJ; ws();
            while (i < in.size() && in[i] != '}') {
                ws(); std::string k = str(); ws();
                if (i < in.size() && in[i] == ':') ++i;
                v.obj.emplace_back(k, val(depth + 1));
                ws();
                if (i < in.size() && in[i] == ',') ++i; else break;
            }
            if (i < in.size() && in[i] == '}') ++i;
        } else if (c == '[') {
            ++i; v.kind = JVal::ARR; ws();
            while (i < in.size() && in[i] != ']') {
                v.arr.push_back(val(depth + 1)); ws();
                if (i < in.size() && in[i] == ',') ++i; else break;
            }
            if (i < in.size() && in[i] == ']') ++i;
        } else if (c == '"') {
            v.kind = JVal::STR; v.s = str();
        } else if (c == 't' && lit("true"))  { v.kind = JVal::BOOL; v.b = true; }
        else if (c == 'f' && lit("false")) { v.kind = JVal::BOOL; v.b = false; }
        else if (c == 'n' && lit("null"))  { v.kind = JVal::NUL; }
        else {
            size_t a = i;
            while (i < in.size() && (std::isdigit(static_cast<unsigned char>(in[i])) ||
                   in[i] == '-' || in[i] == '+' || in[i] == '.' || in[i] == 'e' || in[i] == 'E')) ++i;
            std::string n = in.substr(a, i - a);
            if (!n.empty()) { v.kind = JVal::NUM; try { v.num = std::stoll(n); } catch (...) { v.num = 0; } }
        }
        return v;
    }
};

int optInt(const JVal& o, const std::string& key, int fallback) {
    const JVal* v = o.get(key);
    if (!v) return fallback;
    if (v->kind == JVal::NUM) return static_cast<int>(v->num);
    if (v->kind == JVal::STR) { int x = fallback; return parseInt(v->s, x) ? x : fallback; }
    return fallback;
}
}  // namespace

// ---- CrossingWait ----------------------------------------------------------
namespace crossing {

int Row::worst() const {
    return std::max(batch1::crossing::busyLevel(arrival),
                    batch1::crossing::busyLevel(departure));
}
std::string Row::pack() const {
    return join({code, nameZh, nameEn, std::to_string(arrival),
                 std::to_string(departure), reported ? "1" : "0"}, US);
}
Row Row::unpack(const std::string& s) {
    Row r; auto f = split(s, US);
    if (f.size() < 6) return r;
    r.code = f[0]; r.nameZh = f[1]; r.nameEn = f[2];
    if (!parseInt(f[3], r.arrival)) r.arrival = -1;
    if (!parseInt(f[4], r.departure)) r.departure = -1;
    r.reported = f[5] == "1";
    return r;
}

bool isVisitor(const std::string& which) { return which != "R"; }
std::string endpoint(const std::string& which) {
    return isVisitor(which) ? VISITOR : RESIDENT;
}
std::string nameZh(const std::string& c) {
    if (c == "HGP") return "\xe7\x9a\x87\xe5\xb4\x97";
    if (c == "HYW") return "\xe9\xa6\x99\xe5\x9c\x92\xe5\x9c\x8d";
    if (c == "HZM") return "\xe6\xb8\xaf\xe7\x8f\xa0\xe6\xbe\xb3\xe5\xa4\xa7\xe6\xa9\x8b";
    if (c == "LMC") return "\xe8\x90\xbd\xe9\xa6\xac\xe6\xb4\xb2";
    if (c == "LSC") return "\xe8\x90\xbd\xe9\xa6\xac\xe6\xb4\xb2\xe6\x94\xaf\xe7\xb7\x9a";
    if (c == "LWS") return "\xe7\xbe\x85\xe6\xb9\x96";
    if (c == "MKT") return "\xe6\x96\x87\xe9\x8c\xa6\xe6\xb8\xa1";
    if (c == "SBC") return "\xe6\xb7\xb1\xe5\x9c\xb3\xe7\x81\xa3";
    if (c == "STK") return "\xe6\xb2\x99\xe9\xa0\xad\xe8\xa7\x92";
    return c;
}
std::string nameEn(const std::string& c) {
    if (c == "HGP") return "Huanggang";
    if (c == "HYW") return "Heung Yuen Wai";
    if (c == "HZM") return "HK-Zhuhai-Macao Bridge";
    if (c == "LMC") return "Lok Ma Chau";
    if (c == "LSC") return "Lok Ma Chau Spur Line";
    if (c == "LWS") return "Lo Wu";
    if (c == "MKT") return "Man Kam To";
    if (c == "SBC") return "Shenzhen Bay";
    if (c == "STK") return "Sha Tau Kok";
    return c;
}
std::string label(int code, bool visitor) {
    switch (code) {
        case 0:  return visitor ? "\xe6\xad\xa3\xe5\xb8\xb8\xef\xbc\x88\xe4\xb8\x80\xe8\x88\xac\xe5\xb0\x91\xe6\x96\xbc 30 \xe5\x88\x86\xe9\x90\x98\xef\xbc\x89"
                                : "\xe6\xad\xa3\xe5\xb8\xb8\xef\xbc\x88\xe4\xb8\x80\xe8\x88\xac\xe5\xb0\x91\xe6\x96\xbc 15 \xe5\x88\x86\xe9\x90\x98\xef\xbc\x89";
        case 1:  return visitor ? "\xe7\xb9\x81\xe5\xbf\x99\xef\xbc\x88\xe4\xb8\x80\xe8\x88\xac\xe5\xb0\x91\xe6\x96\xbc 45 \xe5\x88\x86\xe9\x90\x98\xef\xbc\x89"
                                : "\xe7\xb9\x81\xe5\xbf\x99\xef\xbc\x88\xe4\xb8\x80\xe8\x88\xac\xe5\xb0\x91\xe6\x96\xbc 30 \xe5\x88\x86\xe9\x90\x98\xef\xbc\x89";
        case 2:  return visitor ? "\xe9\x9d\x9e\xe5\xb8\xb8\xe7\xb9\x81\xe5\xbf\x99\xef\xbc\x88\xe4\xb8\x80\xe8\x88\xac 45 \xe5\x88\x86\xe9\x90\x98\xe6\x88\x96\xe4\xbb\xa5\xe4\xb8\x8a\xef\xbc\x89"
                                : "\xe9\x9d\x9e\xe5\xb8\xb8\xe7\xb9\x81\xe5\xbf\x99\xef\xbc\x88\xe4\xb8\x80\xe8\x88\xac 30 \xe5\x88\x86\xe9\x90\x98\xe6\x88\x96\xe4\xbb\xa5\xe4\xb8\x8a\xef\xbc\x89";
        case 4:  return "\xe7\xb3\xbb\xe7\xb5\xb1\xe7\xb6\xad\xe8\xad\xb7\xe4\xb8\xad";
        case 99: return "\xe9\x9d\x9e\xe6\x9c\x8d\xe5\x8b\x99\xe6\x99\x82\xe9\x96\x93";
        default: return "\xe5\xae\x98\xe6\x96\xb9\xe6\x9c\xaa\xe5\x9b\x9e\xe5\xa0\xb1";
    }
}
int busyLevel(int code) {
    switch (code) { case 2: return 3; case 1: return 2; case 0: return 1; default: return 0; }
}
std::string tone(int code) {
    switch (code) { case 2: return "busy_high"; case 1: return "busy_mid";
                    case 0: return "normal"; default: return "muted"; }
}

std::vector<Row> missing() {
    std::vector<Row> out;
    for (const auto& c : CODES) out.push_back(Row{c, nameZh(c), nameEn(c), -1, -1, false});
    return out;
}

std::vector<Row> parse(const std::string& json, bool /*visitor*/) {
    // The original Java parse(json, visitor) does NOT use `visitor`; kept for
    // signature equivalence only. Never infer a minute count from it.
    if (trim(json).empty()) return missing();
    Parser p(json);
    JVal root = p.val();
    if (root.kind != JVal::OBJ) return missing();
    std::vector<Row> out;
    for (const auto& code : CODES) {
        const JVal* v = root.get(code);
        if (!v || v->kind != JVal::OBJ) {
            out.push_back(Row{code, nameZh(code), nameEn(code), -1, -1, false});
            continue;
        }
        int a = optInt(*v, "arrQueue", -1), d = optInt(*v, "depQueue", -1);
        out.push_back(Row{code, nameZh(code), nameEn(code), a, d, a >= 0 && d >= 0});
    }
    // Official adds a new control point later: keep it, never silently drop.
    for (const auto& kv : root.obj) {
        const std::string& k = kv.first;
        if (std::find(CODES.begin(), CODES.end(), k) != CODES.end()) continue;
        const JVal& v = kv.second;
        if (v.kind != JVal::OBJ) continue;
        int a = optInt(v, "arrQueue", -1), d = optInt(v, "depQueue", -1);
        out.push_back(Row{k, nameZh(k), nameEn(k), a, d,
                          v.has("arrQueue") && v.has("depQueue")});
    }
    return out;
}

int busyCount(const std::vector<Row>& rows) {
    int n = 0;
    for (const Row& r : rows) if (r.reported && r.worst() >= 2) ++n;
    return n;
}

std::string invoke(const std::string& method, const std::vector<std::string>& a) {
    auto at = [&a](size_t i) -> std::string { return i < a.size() ? a[i] : std::string(); };
    if (method == "isVisitor") return isVisitor(at(0)) ? "1" : "0";
    if (method == "endpoint")  return endpoint(at(0));
    if (method == "nameZh")    return nameZh(at(0));
    if (method == "nameEn")    return nameEn(at(0));
    if (method == "label") {
        int c = 0; parseInt(at(0), c);
        return label(c, yes(at(1)));
    }
    if (method == "busyLevel") { int c = 0; parseInt(at(0), c); return std::to_string(busyLevel(c)); }
    if (method == "tone")      { int c = 0; parseInt(at(0), c); return tone(c); }
    if (method == "missing" || method == "parse") {
        std::vector<Row> rows = method == "missing" ? missing()
                              : parse(at(0), yes(at(1)));
        std::vector<std::string> packed;
        for (const Row& r : rows) packed.push_back(r.pack());
        return join(packed, RS);
    }
    if (method == "busyCount") {
        std::vector<Row> rows;
        for (const auto& r : unpackRows(at(0))) rows.push_back(Row::unpack(r));
        return std::to_string(busyCount(rows));
    }
    return "";
}
}  // namespace crossing

// ---- TrafficSnapshots ------------------------------------------------------
namespace snapshot {

bool Camera::isPort() const { return isPortDescription(description); }
std::string Camera::pack() const {
    return join({key, region, district, description, url}, US);
}
Camera Camera::unpack(const std::string& s) {
    Camera c; auto f = split(s, US);
    if (f.size() < 5) return c;
    c.key = f[0]; c.region = f[1]; c.district = f[2];
    c.description = f[3]; c.url = f[4];
    return c;
}

bool isPortDescription(const std::string& description) {
    if (description.empty()) return false;
    for (const auto& k : PORT_KEYS)
        if (description.find(k) != std::string::npos) return true;
    return false;
}

bool isSafeKey(const std::string& key) {
    if (key.empty() || key.size() > 32) return false;
    for (unsigned char c : key) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-') continue;
        // Java Character.isLetterOrDigit also accepts non-ASCII letters.
        // Official camera keys are pure ASCII; allowing high bytes mirrors the
        // Java behaviour for any future Unicode key without widening the host.
        if (c >= 0x80) continue;
        return false;
    }
    return true;
}

std::string jpegUrl(const std::string& key) {
    return isSafeKey(key) ? std::string(IMAGE_BASE) + key + ".JPG" : "";
}
std::string xmlUrl(const std::string& key) {
    return isSafeKey(key) ? std::string(XML_BASE) + key : "";
}
std::string keyFromUrl(const std::string& url) {
    const std::string base(IMAGE_BASE);
    if (url.compare(0, base.size(), base) != 0) return "";
    std::string tail = url.substr(base.size());
    if (tail.size() < 4) return "";
    std::string ext = tail.substr(tail.size() - 4);
    if (ext != ".JPG" && ext != ".jpg") return "";
    std::string key = tail.substr(0, tail.size() - 4);
    return isSafeKey(key) ? key : "";
}

std::vector<Camera> parse(const std::string& catalog) {
    std::vector<Camera> out;
    if (catalog.empty()) return out;
    for (const auto& raw : split(catalog, '\n')) {
        std::string line = raw;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#' || trim(line).empty()) continue;
        std::vector<std::string> p = split(line, '|');
        if (p.size() < 5) continue;
        std::string key = trim(p[0]), url = trim(p[4]);
        if (!isSafeKey(key)) continue;
        if (url != jpegUrl(key)) continue;
        out.push_back(Camera{key, trim(p[1]), trim(p[2]), trim(p[3]), url});
    }
    return out;
}

std::vector<Camera> filter(const std::vector<Camera>& all, const std::string& group) {
    std::vector<Camera> out;
    bool port = group == "PORT", road = group == "ROAD";
    for (const Camera& c : all) {
        if (port && !c.isPort()) continue;
        if (road && c.isPort()) continue;
        out.push_back(c);
    }
    return out;
}
int maxConcurrent() { return 4; }
int maxRedirects() { return 5; }

std::string invoke(const std::string& method, const std::vector<std::string>& a) {
    auto at = [&a](size_t i) -> std::string { return i < a.size() ? a[i] : std::string(); };
    if (method == "isPortDescription") return isPortDescription(at(0)) ? "1" : "0";
    if (method == "isSafeKey")         return isSafeKey(at(0)) ? "1" : "0";
    if (method == "keyFromUrl")        return keyFromUrl(at(0));
    if (method == "jpegUrl")           return jpegUrl(at(0));
    if (method == "xmlUrl")            return xmlUrl(at(0));
    if (method == "maxConcurrent")     return std::to_string(maxConcurrent());
    if (method == "maxRedirects")      return std::to_string(maxRedirects());
    if (method == "parse" || method == "filter") {
        std::vector<Camera> cams;
        if (method == "parse") cams = parse(at(0));
        else for (const auto& r : unpackRows(at(0))) cams.push_back(Camera::unpack(r));
        if (method == "filter") cams = filter(cams, at(1));
        std::vector<std::string> packed;
        for (const Camera& c : cams) packed.push_back(c.pack());
        return join(packed, RS);
    }
    return "";
}
}  // namespace snapshot

}  // namespace batch1
}  // namespace hketa
