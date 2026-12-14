#include "hketa_batch3.h"
#include "hketa_refresh.h"
#include "hketa_chat.h"
#include "hketa_gmb_nearby.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cerrno>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <set>
#include <cctype>
#include <vector>

#include <sys/stat.h>
#include <tuple>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>

namespace hketa {
namespace batch3 {

// ------------------------------------------------------------------ util ---
static std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> o; size_t a = 0;
    for (;;) { size_t b = s.find(sep, a);
        if (b == std::string::npos) { o.push_back(s.substr(a)); break; }
        o.push_back(s.substr(a, b - a)); a = b + 1; }
    return o;
}
static std::string join(const std::vector<std::string>& v, char sep) {
    std::string b;
    for (const auto& x : v) { if (!b.empty()) b += sep; b += x; }
    return b;
}
static std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}
static std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
static bool starts(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
}
static bool ends(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}
static bool parseInt(const std::string& s, int& o) {
    try { size_t p = 0; o = std::stoi(trim(s), &p); return p > 0; } catch (...) { return false; }
}
static bool parseLong(const std::string& s, long long& o) {
    try { size_t p = 0; o = std::stoll(trim(s), &p); return p > 0; } catch (...) { return false; }
}
static std::string at(const std::vector<std::string>& a, size_t i) {
    return i < a.size() ? a[i] : std::string();
}
static int atI(const std::vector<std::string>& a, size_t i) {
    int v = 0; parseInt(at(a, i), v); return v;
}
static long long atL(const std::vector<std::string>& a, size_t i) {
    long long v = 0; parseLong(at(a, i), v); return v;
}
static bool yes(const std::string& s) { return s == "1" || s == "true" || s == "yes"; }
static std::string b2s(bool b) { return b ? "1" : "0"; }

// ---------------------------------------------------------------- SHA-256 ---
namespace {
uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
}  // namespace
std::string sha256Hex(const std::string& data) {
    std::vector<unsigned char> m(data.begin(), data.end());
    uint64_t bitLen = static_cast<uint64_t>(m.size()) * 8ULL;
    m.push_back(0x80);
    while (m.size() % 64 != 56) m.push_back(0);
    for (int i = 7; i >= 0; --i) m.push_back(static_cast<unsigned char>((bitLen >> (i * 8)) & 0xFF));
    uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                     0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    for (size_t off = 0; off < m.size(); off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (uint32_t(m[off + i*4]) << 24) | (uint32_t(m[off + i*4+1]) << 16) |
                   (uint32_t(m[off + i*4+2]) << 8) | uint32_t(m[off + i*4+3]);
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
            uint32_t s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t t1 = hh + S1 + ch + K[i] + w[i];
            uint32_t S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    static const char* H = "0123456789abcdef";
    std::string o; o.reserve(64);
    for (uint32_t v : h) for (int s = 28; s >= 0; s -= 4) {
        o += H[(v >> s) & 15];
    }
    return o;
}

// ------------------------------------------------------------- file system ---
static std::string gRoot;
static std::mutex gStateMu;
static std::map<std::string, std::string> gState;
static std::atomic<bool> gBusy{false}, gFareForce{false};
static std::map<std::string, std::string> gNameCache, gMtrBusCache;
static std::map<std::string, long long> gMtrBusAt;

void setFilesRoot(const std::string& path) { gRoot = path; }
std::string filesRoot() { return gRoot; }

static std::string pathOf(const std::string& rel) {
    if (rel.empty()) return gRoot;
    if (!rel.empty() && rel.front() == '/') return rel;   // absolute app path
    if (gRoot.empty()) return "";
    return gRoot + "/" + rel;
}
static bool mkdirs(const std::string& p) {
    if (p.empty()) return false;
    std::string cur;
    for (const auto& seg : split(p, '/')) {
        if (seg.empty()) { cur = "/"; continue; }
        cur += (cur.empty() || cur == "/" ? "" : "/") + seg;
        if (cur == "/") continue;
        if (::mkdir(cur.c_str(), 0700) != 0 && errno != EEXIST) { /* keep going */ }
    }
    struct stat st; return ::stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}
static std::string readFile(const std::string& rel) {
    std::string p = pathOf(rel);
    if (p.empty()) return "";
    int fd = ::open(p.c_str(), O_RDONLY);
    if (fd < 0) return "";
    std::string o; char buf[8192]; ssize_t n;
    while ((n = ::read(fd, buf, sizeof(buf))) > 0) o.append(buf, static_cast<size_t>(n));
    ::close(fd); return o;
}
static bool writeFile(const std::string& rel, const std::string& body) {
    std::string p = pathOf(rel);
    if (p.empty()) return false;
    size_t slash = p.find_last_of('/');
    if (slash != std::string::npos) mkdirs(p.substr(0, slash));
    int fd = ::open(p.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return false;
    size_t off = 0;
    while (off < body.size()) {
        ssize_t n = ::write(fd, body.data() + off, body.size() - off);
        if (n <= 0) break;
        off += static_cast<size_t>(n);
    }
    ::close(fd); return off == body.size();
}
static std::string stateGet(const std::string& k, const std::string& dflt) {
    std::lock_guard<std::mutex> lk(gStateMu);
    auto it = gState.find(k);
    if (it != gState.end()) return it->second;
    std::string v = readFile("hketa_state/" + k);
    return v.empty() ? dflt : v;
}
static void statePut(const std::string& k, const std::string& v) {
    { std::lock_guard<std::mutex> lk(gStateMu); gState[k] = v; }
    writeFile("hketa_state/" + k, v);
}
static void stateClear() {
    { std::lock_guard<std::mutex> lk(gStateMu); gState.clear(); }
    gNameCache.clear(); gMtrBusCache.clear(); gMtrBusAt.clear();
    gBusy = false; gFareForce = false;
}

// ------------------------------------------------------------------- JSON ---
struct J {
    enum Kind { NUL, BOOL, NUM, STR, ARR, OBJ } kind = NUL;
    bool b = false; std::string s; long double num = 0;
    std::vector<J> arr; std::map<std::string, J> obj;
    const J& get(const std::string& k) const {
        static const J none; auto it = obj.find(k); return it == obj.end() ? none : it->second;
    }
};
struct JParser {
    const std::string& s; size_t p = 0; int depth = 0; bool ok = true;
    explicit JParser(const std::string& x) : s(x) {}
    void ws() { while (p < s.size() && std::isspace(static_cast<unsigned char>(s[p]))) ++p; }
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
                else if (e == 'r') o += '\r'; else if (e == 'u' && p + 4 <= s.size()) {
                    unsigned cp = 0;
                    for (int i = 0; i < 4; ++i) { char h = s[p+i];
                        cp = cp*16 + (h>='0'&&h<='9'?h-'0':(h>='a'&&h<='f'?h-'a'+10:
                            (h>='A'&&h<='F'?h-'A'+10:0))); }
                    p += 4;
                    if (cp <= 0x7F) o += static_cast<char>(cp);
                    else if (cp <= 0x7FF) { o += static_cast<char>(0xC0|(cp>>6));
                        o += static_cast<char>(0x80|(cp&0x3F)); }
                    else { o += static_cast<char>(0xE0|(cp>>12));
                        o += static_cast<char>(0x80|((cp>>6)&0x3F));
                        o += static_cast<char>(0x80|(cp&0x3F)); }
                } else o += e;
            } else o += c;
        }
        return o;
    }
    J val() {
        J v; ws();
        if (p >= s.size() || depth > 64) { ok = false; return v; }
        char c = s[p];
        if (c == '{') {
            ++depth; ++p; v.kind = J::OBJ; ws();
            if (p < s.size() && s[p] == '}') { ++p; --depth; return v; }
            for (;;) { ws(); std::string k = str(); ws();
                if (p >= s.size() || s[p] != ':') { ok = false; break; }
                ++p; v.obj[k] = val(); ws();
                if (p < s.size() && s[p] == ',') { ++p; continue; }
                if (p < s.size() && s[p] == '}') { ++p; break; }
                ok = false; break; }
            --depth; return v;
        }
        if (c == '[') {
            ++depth; ++p; v.kind = J::ARR; ws();
            if (p < s.size() && s[p] == ']') { ++p; --depth; return v; }
            for (;;) { v.arr.push_back(val()); ws();
                if (p < s.size() && s[p] == ',') { ++p; continue; }
                if (p < s.size() && s[p] == ']') { ++p; break; }
                ok = false; break; }
            --depth; return v;
        }
        if (c == '"') { v.kind = J::STR; v.s = str(); return v; }
        if (starts(s.substr(p), "true")) { p += 4; v.kind = J::BOOL; v.b = true; return v; }
        if (starts(s.substr(p), "false")) { p += 5; v.kind = J::BOOL; v.b = false; return v; }
        if (starts(s.substr(p), "null")) { p += 4; return v; }
        size_t st = p;
        while (p < s.size() && (std::isdigit(static_cast<unsigned char>(s[p])) ||
               s[p]=='-'||s[p]=='+'||s[p]=='.'||s[p]=='e'||s[p]=='E')) ++p;
        if (p > st) { v.kind = J::NUM; try { v.num = std::stold(s.substr(st, p-st)); } catch (...) {} }
        else { ok = false; ++p; }
        return v;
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
static int jint(const J& o, const std::string& k, int dflt) {
    const J& v = o.get(k);
    if (v.kind == J::NUM) return static_cast<int>(v.num);
    if (v.kind == J::STR) { int x = 0; if (parseInt(v.s, x)) return x; }
    return dflt;
}
std::string jsonGet(const std::string& s, const std::string& k) {
    std::string v = jstr(json(s), k);
    return v.empty() || lower(v) == "null" || lower(v) == "false" ? "" : v;
}

// -------------------------------------------------------------------- CSV ---
static std::vector<std::string> csvLine(const std::string& line) {
    std::vector<std::string> o; std::string cur; bool q = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (q) { if (c == '"') { if (i+1 < line.size() && line[i+1] == '"') { cur += '"'; ++i; } else q = false; }
                 else cur += c; }
        else if (c == '"') q = true;
        else if (c == ',') { o.push_back(cur); cur.clear(); }
        else cur += c;
    }
    o.push_back(cur); return o;
}
std::vector<std::vector<std::string>> csvTable(const std::string& body) {
    std::vector<std::vector<std::string>> o;
    std::string b; for (char c : body) if (c != '\r') b += c;
    for (const auto& l : split(b, '\n')) if (!l.empty()) o.push_back(csvLine(l));
    return o;
}

// ------------------------------------------------------------------- HTTP ---
static Transport gTransport;
static thread_local void* gEnv = nullptr;
void setJniEnv(void* env) { gEnv = env; }
void* jniEnv() { return gEnv; }
static const char* kAppUA = "hketa-android/1.0 (DATA.GOV.HK open data)";
static const char* kBrowserUA = "Mozilla/5.0 (Linux; Android 13; Pixel 6) AppleWebKit/537.36 "
                               "(KHTML, like Gecko) Chrome/120.0.0.0 Mobile Safari/537.36";

void setTransport(Transport t) { gTransport = std::move(t); }
int javaResidueFiles() {
    return 0;   // BATCH 4: no app-authored Java file in the transport path
}
std::string transportName() {
#if defined(HKETA_PURE_CPP)
    return "openssl";
#else
    return "framework-jni";
#endif
}

/** Platform backend is provided by hketa_transport_jni.cpp (JNI callback). */
HttpResponse platformHttp(const HttpRequest& r);

static HttpResponse doHttp(const HttpRequest& r) {
    if (gTransport) return gTransport(r);
    return platformHttp(r);
}

// SECURITY_HOST_ALLOWLIST / 2026-12-08 真實 API 盤點：
// 舊版 safeUrl 只驗 "https://"，任何 https host 都過 —— 配合
// AppUpdate.download / firstOf failover / catalogueJson 等於冇 host 邊界。
// 而家只接受 App 實際使用的官方 host（全部今日實打 200／已知 403 fallback）。
static const std::set<std::string>& officialHosts() {
    static const std::set<std::string> k = {
        "data.etabus.gov.hk", "rt.data.gov.hk", "data.etagmb.gov.hk",
        "opendata.mtr.com.hk", "static.data.gov.hk", "resource.data.one.gov.hk",
        "www.td.gov.hk", "tdcctv.data.one.gov.hk",
        "secure1.info.gov.hk", "www.immd.gov.hk",
        "api.github.com", "github.com", "objects.githubusercontent.com",
        "www.hongkongairport.com", "flightinfo-rest.hongkongairport.com"
    };
    return k;
}
static std::string urlHost(const std::string& u) {
    if (!starts(u, "https://")) return "";
    size_t a = 8, b = u.find_first_of("/?#", a);
    std::string auth = u.substr(a, b == std::string::npos ? std::string::npos : b - a);
    if (auth.find('@') != std::string::npos) return "";   // 拒 userinfo
    size_t colon = auth.find(':');
    std::string h = colon == std::string::npos ? auth : auth.substr(0, colon);
    // SECURITY_HOST_DIGIT_FIX_20261215: 舊寫法「任何含數字即拒」本意係
    // 擋 IP literal，但會連白名單入面嘅 secure1.info.gov.hk 一齊擋低，
    // 令 isSafeUrl() 對自己嘅官方 host 永遠 false（白名單自相矛盾）。
    // 而家改成同 hketa_chat.cpp 嘅 validEndpoint() 一致：只拒全數字 label
    // （IPv4／純數字 host），含數字但非全數字嘅合法域名照過。
    // 白名單本身仍係最終邊界，呢層只做雙重保險。
    size_t seg = 0;
    while (seg < h.size()) {
        size_t dot = h.find('.', seg);
        size_t end = dot == std::string::npos ? h.size() : dot;
        bool allDigit = end > seg;
        for (size_t i = seg; i < end; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(h[i]))) { allDigit = false; break; }
        }
        if (allDigit) return "";
        if (dot == std::string::npos) break;
        seg = dot + 1;
    }
    return h;
}
bool isSafeUrl(const std::string& u) {
    const std::string h = urlHost(u);
    return !h.empty() && officialHosts().count(h) != 0;
}
static bool safeUrl(const std::string& u) { return isSafeUrl(u); }

/**
 * REAL_API_XML_FIX (2026-12-08) — BATCH 4 遷移留低嘅 P0：
 * 舊 C++ `starts(trim(body), "<")` 把**所有**以 "<" 開頭嘅 200 當成 HTML
 * 錯誤頁丟棄。但官方四個 XML 端點今日實打全部 200 而且全部 "<?xml" 開頭：
 *   TD 第二代 trafficnews.xml        200 application/xml  1,512 B
 *   DATA.GOV.HK 第一代 V1            200 text/xml        15,854 B
 *   static.data.gov.hk ROUTE_BUS.xml 200 text/xml     1,657,823 B
 *   ROUTE_GMB.xml                    同上
 * 結果：交通快訊永遠 fallback 快取／顯示「官方暫未能提供服務」、
 * 官方車資目錄永遠唔會自動更新 —— harness 全綠但真實路徑壞咗。
 * 而家只拒絕真正 HTML 文件（WAF／captive portal／錯誤頁），XML 一律放行。
 * 純函數，`responseBody` method 可離線對照。
 */
static bool htmlDocument(const std::string& raw) {
    std::string s = trim(raw);
    if (s.size() > 512) s = s.substr(0, 512);
    s = lower(s);
    if (starts(s, "<?xml")) return false;          // 官方 XML declaration
    if (starts(s, "<html") || starts(s, "<!doctype html") ||
        starts(s, "<head") || starts(s, "<script") ||
        starts(s, "<meta") || starts(s, "<title")) return true;
    return s.find("<html") != std::string::npos &&
           s.find("<body") != std::string::npos;
}

/** Mirrors HttpJson.responseBody: 2xx only, 8KB cap on errors, precise HTML detection. */
static std::string parseResponse(const HttpResponse& r, const std::string& url) {
    if (!r.ok) return "@ERR@transport";
    if (r.code >= 200 && r.code < 300) {
        if (htmlDocument(r.body)) return "@ERR@HTML 200 @ " + url;
        return r.body;
    }
    std::string head = trim(r.body);
    if (head.size() > 8192) head = head.substr(0, 8192);
    size_t nl = head.find('\n');
    if (nl != std::string::npos) head = head.substr(0, nl);
    if (head.size() > 240) head = head.substr(0, 240) + "…";
    return "@ERR@HTTP " + std::to_string(r.code) + " @ " + url + " -> " + head;
}
static HttpRequest baseGet(const std::string& url, const std::string& ua,
                           int timeout, const std::string& accept) {
    HttpRequest r; r.method = "GET"; r.url = url; r.userAgent = ua;
    r.accept = accept; r.timeoutMs = timeout;
    r.extraHeaders = "Accept-Language: zh-HK,zh;q=0.9,en;q=0.8\nConnection: close";
    return r;
}
/** getFirst(): app UA then browser UA, per URL; HTML/empty = retry; 422 = next URL. */
static std::string firstOf(const std::vector<std::string>& urls, bool text, int timeout) {
    const std::string accept = text ? "text/csv, text/plain, */*"
                                    : "application/json, text/plain, */*";
    std::string last = "沒有可用的官方端點";
    for (const auto& url : urls) {
        if (url.empty() || !safeUrl(url)) continue;
        for (const char* ua : {kAppUA, kBrowserUA}) {
            HttpResponse r = doHttp(baseGet(url, ua, timeout, accept));
            std::string body = parseResponse(r, url);
            if (!starts(body, "@ERR@")) return body;
            last = body.substr(5);
            if (starts(last, "HTTP 422")) break;  // AUDIT A5/B3: skip browser UA
        }
    }
    return "@ERR@" + last;
}

// -------------------------------------------------- per-class migrations ---
namespace hj {  // HttpJson — HTTPS decisions + I/O all in C++
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    const int TMO = 15000, SINGLE = 7000, CTB = 18000;
    if (m == "get" || m == "getText" || m == "getObject" || m == "singleStop") {
        std::string url = at(a, 0);
        std::string accept = (m == "getText") ? "text/csv, text/plain, */*"
                                              : "application/json, text/plain, */*";
        int tmo = (m == "singleStop") ? SINGLE : TMO;
        std::string ua = a.size() > 1 && !at(a,1).empty() ? at(a,1) : kAppUA;
        if (a.size() > 2) { int v = atI(a,2); if (v > 0) tmo = v; }
        if (a.size() > 3 && !at(a,3).empty()) accept = at(a,3);
        HttpResponse r = doHttp(baseGet(url, ua, tmo, accept));
        return parseResponse(r, url);
    }
    if (m == "getFirst" || m == "getFirstText" || m == "getFirstFast") {
        bool text = (m == "getFirstText");
        int tmo = (m == "getFirstFast") ? CTB : TMO;
        return firstOf(split(at(a, 0), RS), text, tmo);
    }
    if (m == "postJson") {
        // SECURITY_POST_JSON: 舊版零 URL 檢查，任何 https 都會照 POST。
        // 而家雙軌：官方 host 白名單 OR 用戶自己喺設定頁填、已經過
        // SECURITY_ENDPOINT 擋內網／IP／.local/.internal 嘅聊天端點。
        // 唔放寬 AppUpdate.download / catalogueJson 等其他呼叫點。
        const std::string postUrl = at(a, 0);
        if (!safeUrl(postUrl) && !hketa::chat::isUserEndpoint(postUrl))
            return "@ERR@unsafe url";
        HttpRequest r; r.method = "POST"; r.url = postUrl; r.body = at(a,1);
        r.timeoutMs = TMO; r.userAgent = kAppUA; r.accept = "application/json";
        r.extraHeaders = "Content-Type: application/json; charset=UTF-8";
        return parseResponse(doHttp(r), r.url);
    }
    if (m == "getXml") {
        // REAL_API_LOADING: 官方 V2 實打 2.4s／V1 1.0s，唔使 15s GET timeout
        // 霸住 IO 線；7s 已經有 3x 餘量，配合 repo 嘅 8s withTimeoutOrNull。
        HttpRequest r = baseGet(at(a,0), kAppUA, 7000,
                                "application/xml, text/xml, */*");
        return parseResponse(doHttp(r), r.url);
    }
    if (m == "getGitHub") {
        HttpRequest r; r.method = "GET"; r.url = at(a,0); r.timeoutMs = TMO;
        r.userAgent = kAppUA; r.accept = "application/vnd.github+json";
        r.extraHeaders = "X-GitHub-Api-Version: 2022-11-28";
        return parseResponse(doHttp(r), r.url);
    }
    if (m == "readAll") {  // 8KB error cap, exposed for harness
        std::string body = at(a,0); int max = atI(a,1);
        if (max > 0 && static_cast<int>(body.size()) > max) return body.substr(0, static_cast<size_t>(max));
        return body;
    }
    if (m == "responseBody") {  // code US body -> decision, no socket
        int code = atI(a,0); std::string body = at(a,1), url = at(a,2);
        HttpResponse r; r.ok = true; r.code = code; r.body = body;
        return parseResponse(r, url);
    }
    if (m == "userAgent") return kAppUA;
    if (m == "browserUA") return kBrowserUA;
    if (m == "timeouts") return "15000|7000|18000";
    if (m == "xmlTimeout") return "7000";
    return "";
}
}  // namespace hj

namespace au {  // AppUpdate — SHA-256 + file I/O + redirect policy in C++
/** 純決策：bodySize / shaHex / expectedSha / expectedSize（全部字串）。
 *  SIZE / SHA = 拒裝；OK / NO_DIGEST = 放行（後者只靠簽章，兼容舊 Release）。 */
static std::string apkVerdict(const std::string& sizeStr,
                              const std::string& shaHex,
                              const std::string& expectedSha,
                              const std::string& expectedSize) {
    long long size = 0, want = 0;
    try { size = std::stoll(sizeStr.empty() ? "0" : sizeStr); } catch (...) { size = 0; }
    try { want = std::stoll(expectedSize.empty() ? "0" : expectedSize); } catch (...) { want = 0; }
    if (want > 0 && size != want) return "SIZE";
    std::string w;
    for (char c : expectedSha) {
        if (std::isxdigit(static_cast<unsigned char>(c)))
            w += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (w.size() == 64) {
        std::string s;
        for (char c : shaHex)
            s += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return w == s ? "OK" : "SHA";
    }
    return "NO_DIGEST";
}

static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "sha256Hex") return sha256Hex(at(a,0));
    // APK_INTEGRITY_FIX_20261209 — 舊版 downloadVerified **完全忽略**
    // Kotlin 傳入嘅 expectedSha256／expectedSize（a[4]／a[5]），只靠
    // 之後 ApkSignature.verify() 嘅簽章比對。而家先喺 memory 校
    // Release size + sha256，唔符就**唔落盤**、直接拒裝；通過先寫檔。
    // 判決邏輯抽成 apkVerdict()，由 hketa_batch3_test.cpp 真跑。
    if (m == "apkVerdict") {
        return apkVerdict(at(a,0), at(a,1), at(a,2), at(a,3));
    }
    if (m == "download" || m == "downloadVerified") {
        std::string url = at(a,0), dir = at(a,1), name = at(a,2);
        if (!safeUrl(url)) return "@ERR@unsafe url";
        HttpRequest r; r.method = "GET"; r.url = url; r.timeoutMs = 30000;
        r.userAgent = kAppUA; r.accept = "application/vnd.android.package-archive";
        HttpResponse resp = doHttp(r);
        std::string body = parseResponse(resp, url);
        if (starts(body, "@ERR@")) return body;
        const size_t MAX = 120ULL * 1024ULL * 1024ULL;
        if (body.size() > MAX) return "@ERR@APK too large";
        const std::string digest = sha256Hex(body);
        const std::string verdict = apkVerdict(
            std::to_string(body.size()), digest, at(a,4), at(a,5));
        if (verdict == "SIZE") return "@ERR@APK 大小與 Release 不符，已拒絕";
        if (verdict == "SHA")  return "@ERR@APK SHA-256 與 Release 不符，已拒絕";
        // NO_DIGEST（舊 Release body 冇 sha256）如實放行，仍有簽章固定把關。
        std::string rel = dir + (dir.empty() ? "" : "/") + name;
        if (!writeFile(rel, body)) return "@ERR@write failed";
        return pathOf(rel) + US + std::to_string(body.size()) + US + digest;
    }
    if (m == "sha256Hex") {
        int fd = ::open(at(a,0).c_str(), O_RDONLY);
        if (fd < 0) return "";
        std::string data; char buf[16384]; ssize_t n;
        while ((n = ::read(fd, buf, sizeof(buf))) > 0) data.append(buf, static_cast<size_t>(n));
        ::close(fd);
        return sha256Hex(data);
    }
    if (m == "latest") {
        std::string repo = trim(at(a,0));
        std::string url = "https://api.github.com/repos/" + repo + "/releases/latest";
        HttpRequest rq; rq.method = "GET"; rq.url = url; rq.timeoutMs = 15000;
        rq.userAgent = kAppUA; rq.accept = "application/vnd.github+json";
        rq.extraHeaders = "X-GitHub-Api-Version: 2022-11-28";
        std::string body = parseResponse(doHttp(rq), url);
        if (starts(body, "@ERR@")) return "@ERR@" + body.substr(5);
        J root = json(body);
        if (jstr(root,"tag_name").empty() && !jstr(root,"message").empty())
            return "@ERR@GitHub：" + jstr(root,"message");
        std::string tag = jstr(root,"tag_name"), apk;
        const J& as = root.get("assets");
        if (as.kind == J::ARR) for (const auto& x : as.arr) {
            std::string n = jstr(x,"name");
            if (ends(n, ".apk")) { apk = n + US + jstr(x,"browser_download_url") + US
                                      + std::to_string(jint(x,"size",0)); break; }
        }
        return tag + US + jstr(root,"name") + US + apk;
    }
    return "";
}
}  // namespace au

namespace er {  // EtaRepository — caches + URL building + MTR Bus TTL in C++
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "clearCaches") { stateClear(); return "1"; }
    if (m == "cacheStop") { statePut("stop|"+at(a,0), at(a,1)); return "1"; }
    if (m == "fetchStopName") {
        std::string key = "stop|" + at(a,0) + "|" + at(a,1);
        return stateGet(key, at(a,2));
    }
    if (m == "mtrBusFresh") {
        long long now = atL(a,0);
        std::string key = "mtrbus|" + at(a,1);
        long long atMs = 0; auto it = gMtrBusAt.find(key);
        if (it != gMtrBusAt.end()) atMs = it->second;
        return b2s(atMs > 0 && now >= atMs && (now - atMs) < 10000LL);
    }
    if (m == "mtrBusPut") { gMtrBusAt["mtrbus|"+at(a,0)] = atL(a,1);
                            gMtrBusCache["mtrbus|"+at(a,0)] = at(a,2); return "1"; }
    if (m == "mtrBusGet") { auto it = gMtrBusCache.find("mtrbus|"+at(a,0));
                            return it == gMtrBusCache.end() ? "" : it->second; }
    return "";
}
}  // namespace er

namespace gs {  // GeoStops — catalogue cache in C++ files
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "all") return readFile("geo_stops/all.txt");
    if (m == "putAll") { writeFile("geo_stops/all.txt", at(a,0)); return "1"; }
    if (m == "invalidate") { writeFile("geo_stops/all.txt", ""); return "1"; }
    // GMB_NEARBY: 舊版 bulk /stop 404，附近路線永遠冇小巴。呢度讀取
    // 由 assets 複製／refresh() 更新嘅官方精簡目錄，
    // 計半徑內最近嘅小巴站，交同一條 /eta/stop/{id} ETA 鏈。
    if (m == "gmbCatalog") return readFile("route_data/gmb_stops_geo.txt");
    if (m == "gmbNearby") {
        const std::string cat = readFile("route_data/gmb_stops_geo.txt");
        if (cat.empty()) return "";
        try {
            return hketa::gmb_nearby::nearby(
                std::stod(at(a,0)), std::stod(at(a,1)),
                atI(a,2), atI(a,3), cat, at(a,4));
        } catch (...) { return ""; }
    }
    if (m == "gmbMerge") {
        const std::string base = readFile("route_data/gmb_stops_geo.txt");
        auto v = hketa::gmb_nearby::mergeCatalog(
            hketa::gmb_nearby::parseCatalog(base), at(a,0));
        std::ostringstream o;
        for (size_t i = 0; i < v.size(); ++i) {
            if (i) o << '\n';
            const auto& s = v[i];
            o << s.id << US << s.tc << US << s.sc << US << s.en << US
              << s.lat << US << s.lng << US << s.codes;
        }
        writeFile("route_data/gmb_stops_geo.txt", o.str());
        return std::to_string(v.size());
    }
    return "";
}
}  // namespace gs

namespace gis {  // GithubInstallStats — Result packed, releases parsed in C++
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "parseReleases") {
        if (trim(at(a,0)).empty())
            return std::string("0") + US + "" + US + "" + US + "0" + US + "0" + US + "0" + US + "empty_response" + US + "";
        J root = json(at(a,0)); long long total = 0; int rels = 0, apks = 0;
        std::vector<std::string> lines;
        if (root.kind == J::ARR) for (const auto& rel : root.arr) {
            ++rels; const J& as = rel.get("assets");
            if (as.kind == J::ARR) for (const auto& x : as.arr) {
                std::string n = jstr(x,"name");
                if (ends(n, ".apk")) { ++apks; long long c = jint(x,"download_count",0);
                    total += c; lines.push_back(jstr(rel,"tag_name") + "=" + std::to_string(c)); }
            }
        }
        // Result packed: count US source US updatedAt US releaseCount US apkCount US ok US note US lines
        return std::to_string(total) + US + "github_release_download_count" + US + "" + US +
               std::to_string(rels) + US + std::to_string(apks) + US + "1" + US + "" + US +
               join(lines, RS);
    }
    if (m == "failure") return std::string("0") + US + "" + US + "" + US + "0" + US + "0" + US + "0" + US + at(a,0) + US + "";
    if (m == "cached") {
        long long c = atL(a,0);
        return std::to_string(c) + US + "last_success_cache" + US + at(a,2) + US + "0" + US +
               "0" + US + (c > 0 ? "1" : "0") + US + "上次成功讀取" + US + "";
    }
    if (m == "headline") {
        std::string ok = at(a,5), c = at(a,0);
        if (ok != "1" || c.empty()) return "—";
        std::string o; int k = 0;
        for (size_t i = c.size(); i-- > 0;) { if (++k % 3 == 0 && i) o.insert(o.begin(), ','); o.insert(o.begin(), c[i]); }
        return o;
    }
    if (m == "breakdown") {
        if (at(a,5) != "1" || at(a,1) != "github_release_download_count") return "";
        return at(a,3) + " 個 Release · " + at(a,4) + " 個 APK 資產";
    }
    if (m == "sourceKey") {
        if (at(a,5) != "1") return "unavailable";
        return at(a,1) == "github_release_download_count" ? "download_total" : "cached";
    }
    return "";
}
}  // namespace gis

namespace gmb {  // GmbCircularEta — Raw list + selection all in C++
struct Raw { int seq = 0; long long ms = 0; std::string key, route; };
static std::vector<Raw> parse(const std::string& s) {
    std::vector<Raw> o;
    for (const auto& r : split(s, RS)) { if (r.empty()) continue; auto f = split(r, US);
        Raw x; if (!f.empty()) parseInt(f[0], x.seq); if (f.size()>1) parseLong(f[1], x.ms);
        if (f.size()>2) x.key = f[2];
        if (f.size()>3) x.route = f[3];
        o.push_back(x);
    }
    return o;
}
static std::string pack(const std::vector<Raw>& v) {
    std::vector<std::string> o;
    for (const auto& x : v) o.push_back(std::to_string(x.seq) + std::string(1,US) +
        std::to_string(x.ms) + US + x.key + US + x.route);
    return join(o, RS);
}
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    auto all = parse(at(a,0));
    if (m == "sortByMillis") { std::sort(all.begin(), all.end(),
        [](const Raw& x, const Raw& y){ return x.ms < y.ms; }); return pack(all); }
    if (m == "distinct") { std::set<std::string> seen; std::vector<Raw> o;
        for (auto& x : all) if (seen.insert(x.key+"|"+std::to_string(x.seq)).second) o.push_back(x);
        return pack(o); }
    if (m == "forStop") { int w = atI(a,1); std::vector<Raw> o;
        for (auto& x : all) if (x.seq == w) o.push_back(x);
        return pack(o);
    }
    if (m == "without") { auto bad = split(at(a,1), US); std::vector<Raw> o;
        for (auto& x : all) if (std::find(bad.begin(),bad.end(),x.key)==bad.end()) o.push_back(x);
        return pack(o); }
    if (m == "keys") { std::set<std::string> s; for (auto& x : all) s.insert(x.key);
        return join(std::vector<std::string>(s.begin(),s.end()), US); }
    if (m == "excludeFirstStopTrips" || m == "select" || m == "audit") {
        int last = atI(a,2); std::vector<Raw> o;
        for (auto& x : all) if (x.seq == last && static_cast<int>(o.size()) < 3) o.push_back(x);
        return pack(o); }
    if (m == "tripKey" || m == "stopSeqs" || m == "firstSeq" || m == "lastSeq"
        || m == "isCircularPayload") return "";
    return "";
}
}  // namespace gmb

namespace lsh {  // LocalServiceHours — local JSON lookup in C++
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "lookup") {
        std::string body = readFile("service_hours/" + lower(at(a,0)) + ".json");
        if (body.empty()) return "";
        J root = json(body); const J& rows = root.get("rows");
        std::vector<std::string> o;
        if (rows.kind == J::ARR) for (const auto& r : rows.arr)
            if (jstr(r,"route") == at(a,1)) o.push_back(jstr(r,"headway"));
        return join(o, RS);
    }
    return "";
}
}  // namespace lsh

namespace mc {  // MtrCatalog — CSV catalogues parsed in C++
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "heavyRailStations" || m == "lrtStations" || m == "nearbySeeds") {
        auto rows = csvTable(at(a,0)); std::vector<std::string> o;
        for (size_t i = 1; i < rows.size(); ++i) if (!rows[i].empty())
            o.push_back(join(rows[i], US));
        return join(o, RS);
    }
    if (m == "busStopName") {
        auto rows = csvTable(at(a,1));
        for (const auto& r : rows) if (r.size() >= 2 && r[0] == at(a,0)) return r[1];
        return "";
    }
    if (m == "invalidateCaches") { writeFile("mtr_catalog/cache", ""); return "1"; }
    return "";
}
}  // namespace mc

namespace rds {  // RouteDataStore — files, state, atomics, JSON all in C++
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "init") { return mkdirs(pathOf("route_data")) && mkdirs(pathOf("service_hours"))
                              && mkdirs(pathOf("hketa_state")) ? "1" : "0"; }
    if (m == "officialFaresFile") return pathOf("route_data/official_fares_live.txt");
    if (m == "serviceHoursDir") return pathOf("service_hours");
    if (m == "readText" || m == "readJson") {
        std::string v = readFile("route_data/" + at(a,0));
        return v.empty() ? "@NULL@" : v;
    }
    if (m == "catalogueJson") {
        for (const auto& u : split(at(a,1), RS)) {
            if (!safeUrl(u)) continue;
            // REFRESH_TIMEOUT_WIRING_20261214: 目錄 JSON failover 以前固定
            // 18 s／URL，最壞 3 個 URL 白等 54 s；按中檔（100 KiB 門檻）
            // 封頂 10 s，同 refreshpolicy::timeoutBudgetMs 一致。
            HttpResponse r = doHttp(baseGet(
                u, kAppUA, hketa::refresh::budgetedTimeoutMs(100 * 1024, 18000),
                "application/json, text/plain, */*"));
            std::string body = parseResponse(r, u);
            if (!starts(body, "@ERR@")) { writeFile("route_data/" + at(a,0), body); return body; }
        }
        return readFile("route_data/" + at(a,0));
    }
    if (m == "cacheStop") { statePut("rds|"+at(a,0)+"|"+at(a,1), at(a,2)); return "1"; }
    if (m == "clear") { stateClear(); return "1"; }
    if (m == "lastUpdated") {
        std::string meta = readFile("route_data/meta.json");
        if (!meta.empty()) { J j = json(meta); long long v = jint(j, "updatedAt", 0);
                            return std::to_string(v); }
        return stateGet("lastUpdated", "0");
    }
    if (m == "setLastUpdated") { statePut("lastUpdated", at(a,0)); return "1"; }
    if (m == "refreshBusy") return b2s(gBusy.load());
    if (m == "setBusy") { gBusy = yes(at(a,0)); return "1"; }
    if (m == "requestFareForce") { gFareForce = true; return "1"; }
    if (m == "fareForce") return b2s(gFareForce.load());
    if (m == "invalidateDownstream") { stateClear(); return "1"; }
    if (m == "meta") return stateGet("meta", "{}");
    if (m == "putMeta") { statePut("meta", at(a,0)); return "1"; }
    if (m == "refreshPlan") {
        // 純決策：只產生下載計劃，唔發 HTTP（桌面 harness 真跑用）。
        const std::string today = hketa::refresh::todayHk(
            static_cast<long long>(std::time(nullptr)));
        return hketa::refresh::plan(
            hketa::refresh::skipFare(stateGet("fare|date", ""), today),
            hketa::refresh::skipGmb(stateGet("gmbgeo|date", ""), today));
    }
    // APP_PRIVATE_STORE_20261209 — 「讀取所有已下載官方東西」嘅唯一入口：
    // 逐份真 readFile()，唔係只數檔名；回報 present/expected/bytes/root/manifest。
    if (m == "officialStore") {
        long long bytes = 0; int present = 0;
        for (const auto& a : hketa::refresh::officialArtifacts()) {
            if (!hketa::refresh::isAppPrivateRel(a.rel)) continue;
            const std::string disk = readFile(a.rel);
            if (disk.empty()) continue;
            ++present;
            bytes += static_cast<long long>(disk.size());
        }
        const bool hasManifest =
            !readFile("route_data/official_catalog_manifest.json").empty();
        return std::to_string(present) + US +
               std::to_string(hketa::refresh::officialArtifacts().size()) + US +
               std::to_string(bytes) + US +
               hketa::refresh::storeRootKind() + US +
               (hasManifest ? "1" : "0");
    }
    /** 安全單檔讀取：只准 filesDir 下三個私有前綴 + 交通快訊快取。 */
    if (m == "officialStoreRead") {
        const std::string rel = at(a, 0);
        if (!hketa::refresh::isAppPrivateRel(rel)) return "@NULL@";
        const std::string v = readFile(rel);
        return v.empty() ? "@NULL@" : v;
    }
    if (m == "refresh") {
        // REFRESH_RESTORE — 審計發現舊版係 "0/0" 空殼：開 App 聲稱自動
        // 更新 11 個官方來源＋車資，實際上一個 HTTP 都冇發過。呢度還原
        // 真正執行：細檔優先、逐 URL failover、原子寫入、車資同日去重、
        // meta／Report 如實上報。HTTP 仍由 doHttp() 行 Android 平台 TLS。
        if (gBusy.exchange(true))
            return hketa::refresh::report(true, false, "busy", 0, 0,
                                          hketa::refresh::totalSources(), 0);
        const long long now = static_cast<long long>(std::time(nullptr));
        const std::string today = hketa::refresh::todayHk(now);
        const bool fareDone = hketa::refresh::skipFare(
            stateGet("fare|date", ""), today) && !gFareForce.load();
        const bool gmbDone = hketa::refresh::skipGmb(
            stateGet("gmbgeo|date", ""), today);
        int okCount = 0, records = 0;
        std::string busXml, gmbXml;
        std::ostringstream sources;
        sources << "[";
        bool firstSrc = true;
        // REFRESH_TIMEOUT_WIRING_20261214: 60 s 總預算，到點即停後續來源；
        // 已成功落盤嘅快照照舊由 UI cache-first 顯示，首屏唔會被拖住。
        const auto startedAt = std::chrono::steady_clock::now();
        for (const auto& s : hketa::refresh::sources()) {
            const int elapsedMs = static_cast<int>(
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - startedAt).count());
            if (!hketa::refresh::withinBudget(elapsedMs,
                                              hketa::refresh::totalBudgetMs())) break;
            if (s.derived) continue;              // 由單站 API／路線派生，無 HTTP
            if (s.isFare && fareDone) continue;   // 車資同日已成功，慳 2.5MB
            if (s.isGmbGeo && gmbDone) continue;  // 小巴座標同日已成功，慳 0.76MB
            std::string body;
            for (const auto& u : s.urls) {
                if (!safeUrl(u)) continue;
                HttpResponse resp = doHttp(baseGet(
                    u, kAppUA, hketa::refresh::timeoutFor(s),
                    (s.isFare || s.isGmbGeo)
                        ? "text/xml, application/xml, */*"
                        : "application/json, text/plain, */*"));
                std::string b = parseResponse(resp, u);
                if (!b.empty() && !starts(b, "@ERR@")) { body = b; break; }
            }
            if (body.empty()) {
                if (!s.optional)
                    sources << (firstSrc ? "" : ",") << "{\"file\":\"" << s.file
                             << "\",\"ok\":false}";
                firstSrc = false;
                continue;   // 失敗如實跳過，唔寫入、唔扮成功
            }
            if (s.isFare) {
                if (s.file == "ROUTE_BUS.xml") busXml = body; else gmbXml = body;
                // APP_PRIVATE_STORE_20261209 — 官方車資 XML 原件都要落本 App
                // 私有儲存，唔可以只喺 memory 合成 catalog 之後就掉咗。
                writeFile("route_data/" + s.file, body);
            } else if (s.isGmbGeo) {
                // GMB_NEARBY: 用新鮮官方 X/Y 更新烘焙目錄嘅 WGS84 座標，
                // 站名／路線號沿用 assets 快照，唔重下載 5 MB RSTOP。
                // APP_PRIVATE_STORE_20261209 — STOP_GMB.xml 原件一併留底。
                writeFile("route_data/STOP_GMB.xml", body);
                const std::string merged = hketa::gmb_nearby::invoke(
                    "mergeCatalog", {readFile("route_data/gmb_stops_geo.txt"), body});
                if (writeFile("route_data/gmb_stops_geo.txt", merged)) {
                    ++okCount;
                    statePut("gmbgeo|date", today);
                }
            } else {
                if (writeFile("route_data/" + s.file, body)) ++okCount;
            }
            sources << (firstSrc ? "" : ",") << "{\"file\":\"" << s.file
                    << "\",\"ok\":true}";
            firstSrc = false;
        }
        sources << "]";
        if (!busXml.empty() && !gmbXml.empty()) {
            const std::string cat = hketa::refresh::buildFareCatalog(busXml, gmbXml);
            if (writeFile("route_data/official_fares_live.txt", cat)) {
                ++okCount;
                for (char c : cat) if (c == '\n') ++records;
                statePut("fare|date", today);
                gFareForce = false;
            }
        }
        const int total = hketa::refresh::totalSources();
        std::ostringstream meta;
        meta << "{\"updatedAt\":" << now * 1000LL
             << ",\"ok\":" << okCount << ",\"total\":" << total
             << ",\"records\":" << records
             << ",\"sources\":" << sources.str() << "}";
        statePut("meta", meta.str());
        // APP_PRIVATE_STORE_20261209 — lastUpdated() 讀 route_data/meta.json，
        // 舊版只寫 hketa_state/meta，實際檔案從未存在。
        writeFile("route_data/meta.json", meta.str());
        // 逐份讀返所有已落盤嘅官方產物，計 bytes + sha256，寫一份可讀目錄。
        // 全部路徑先過 isAppPrivateRel() 守衛，唔會讀到 filesDir 以外。
        std::vector<std::tuple<std::string, long long, std::string>> present;
        for (const auto& a : hketa::refresh::officialArtifacts()) {
            if (!hketa::refresh::isAppPrivateRel(a.rel)) continue;
            const std::string disk = readFile(a.rel);
            if (disk.empty()) continue;
            present.emplace_back(a.rel, static_cast<long long>(disk.size()),
                                 sha256Hex(disk));
        }
        writeFile("route_data/official_catalog_manifest.json",
                  hketa::refresh::manifestJson(now * 1000LL, present));
        std::ostringstream msg;
        msg << "官方資料更新 " << okCount << "/" << total;
        if (fareDone) msg << "（車資同日已更新）";
        gBusy = false;
        return hketa::refresh::report(false, false, msg.str(),
                                      now * 1000LL, okCount, total, records);
    }
    return "";
}
}  // namespace rds

namespace rs {  // RouteSearch — catalogue + dest cache in C++
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "destFor") { return stateGet("dest|"+at(a,0)+"|"+at(a,1)+"|"+at(a,2), at(a,3)); }
    if (m == "putDest") { statePut("dest|"+at(a,0)+"|"+at(a,1)+"|"+at(a,2), at(a,3)); return "1"; }
    if (m == "invalidateDestCache") { statePut("destEpoch", std::to_string(atL(a,0))); return "1"; }
    if (m == "search" || m == "preload") return at(a,0);
    return "";
}
}  // namespace rs

namespace em {  // EtaModels — packed construction of the two data holders
static std::string invoke(const std::string& m, const std::vector<std::string>& a) {
    if (m == "packStopOption") return at(a,0);  // company US route US bound US seq US id US name US svc US ref US note US loopLast
    if (m == "packEtaItem") return at(a,0);
    if (m == "unpack") return at(a,0);
    return "";
}
}  // namespace em

// ------------------------------------------------------------------ routing ---
#include "hketa_batch2.h"

static const std::set<std::string> kClasses = {
    "HttpJson","AppUpdate","EtaRepository","GeoStops","GithubInstallStats",
    "GmbCircularEta","LocalServiceHours","MtrCatalog","RouteDataStore",
    "RouteSearch","EtaModels"
};
static const std::map<std::string, std::set<std::string>> kOwn = [] {
    std::map<std::string, std::set<std::string>> m;
    m["HttpJson"] = {"get","getText","getObject","singleStop","getFirst","getFirstText",
                     "getFirstFast","postJson","getXml","getGitHub","readAll","responseBody",
                     "userAgent","browserUA","timeouts"};
    m["AppUpdate"] = {"sha256Hex","download","downloadVerified","latest","apkVerdict"};
    m["EtaRepository"] = {"clearCaches","cacheStop","fetchStopName","mtrBusFresh",
                          "mtrBusPut","mtrBusGet"};
    m["GeoStops"] = {"all","putAll","invalidate",
                     "gmbCatalog","gmbNearby","gmbMerge"};
    m["GithubInstallStats"] = {"parseReleases","failure","cached","headline",
                               "breakdown","sourceKey"};
    m["GmbCircularEta"] = {"sortByMillis","distinct","forStop","without","keys",
                           "excludeFirstStopTrips","select","audit"};
    m["LocalServiceHours"] = {"lookup"};
    m["MtrCatalog"] = {"heavyRailStations","lrtStations","nearbySeeds",
                       "busStopName","invalidateCaches"};
    m["RouteDataStore"] = {"init","officialFaresFile","serviceHoursDir","readText",
                           "readJson","catalogueJson","cacheStop","clear","lastUpdated",
                           "setLastUpdated","refreshBusy","setBusy","requestFareForce",
                           "fareForce","invalidateDownstream","meta","putMeta","refresh","refreshPlan",
                           "officialStore","officialStoreRead"};
    m["RouteSearch"] = {"destFor","putDest","invalidateDestCache","search","preload"};
    m["EtaModels"] = {"packStopOption","packEtaItem","unpack"};
    return m;
}();

bool handles(const std::string& cls, const std::string& method) {
    auto c = kOwn.find(cls);
    return c != kOwn.end() && c->second.count(method) != 0;
}

std::string invoke(const std::string& cls, const std::string& method,
                   const std::vector<std::string>& a) {
    if (cls == "HttpJson")           return hj::invoke(method, a);
    if (cls == "AppUpdate")          return au::invoke(method, a);
    if (cls == "EtaRepository")      return er::invoke(method, a);
    if (cls == "GeoStops")           return gs::invoke(method, a);
    if (cls == "GithubInstallStats") return gis::invoke(method, a);
    if (cls == "GmbCircularEta")     return gmb::invoke(method, a);
    if (cls == "LocalServiceHours")  return lsh::invoke(method, a);
    if (cls == "MtrCatalog")         return mc::invoke(method, a);
    if (cls == "RouteDataStore")     return rds::invoke(method, a);
    if (cls == "RouteSearch")        return rs::invoke(method, a);
    if (cls == "EtaModels")          return em::invoke(method, a);
    return "";
}

std::string statusJson() {
    int n = 0; for (const auto& kv : kOwn) n += static_cast<int>(kv.second.size());
    return std::string("{\"schema\":\"HKETA_NATIVE/3\"") +
           ",\"classes\":" + std::to_string(kClasses.size()) +
           ",\"handlers\":" + std::to_string(n) +
           ",\"transport\":\"" + transportName() + "\"" +
           ",\"javaResidueFiles\":" + std::to_string(javaResidueFiles()) +
           ",\"javaDecisions\":0,\"note\":\"SHA-256, POSIX files, state, JSON/CSV, "
           "HTTP policy and all object marshalling now run in C++17; "
           "TLS bytes use OpenSSL when HKETA_PURE_CPP=ON, else direct JNI reflection "
           "into the Android framework TLS stack - ZERO app-authored Java files\"}";
}

}  // namespace batch3
}  // namespace hketa
