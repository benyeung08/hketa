// ONLINE_CHAT_CPP — 線上聊天全部決策喺 pure C++17。
//
// 舊限制：ChatPrefs.kt / ChatActivity.kt 用平台 JSON 類別做
// history 讀寫、request body、reply 揀 key；本機只有
// 10 個 Android stub class，呢啲決策冇法子喺呢邊逐一真跑驗證。
// 本輪：自己寫一個細 JSON reader/writer（純 C++17 標準庫），所有決策
// 移入本檔，並由 hketa_chat_test.cpp 用 g++ -Werror 真跑。
//
// 網絡仍然唔喺呢度：HttpJson.postJson -> BATCH 3 C++ transport -> Android TLS。
// 本檔只決定「點樣打包／點樣解／幾時唔好偽造回覆」。
#include "hketa_chat.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <cctype>
#include <utility>
#include <vector>

namespace hketa {
namespace chat {
namespace {

constexpr size_t kMaxHistory = 100;
constexpr size_t kMaxEndpoint = 512;

bool isWs(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}
std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isWs(s[a])) ++a;
    while (b > a && isWs(s[b - 1])) --b;
    return s.substr(a, b - a);
}
bool az(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// ---------------------------------------------------------------- JSON ----
// 細而完整嘅 JSON value parser：object / array / string / number / bool / null。
// 支援 \uXXXX（BMP）、控制字元 escape、未知 key 跳過、壞輸入容錯。
struct JVal {
    enum Kind { NUL, BOOL, NUM, STR, ARR, OBJ } k = NUL;
    std::string s;                                  // STR 內容 / NUM 原文
    std::vector<JVal> a;
    std::vector<std::pair<std::string, JVal>> o;

    const JVal* get(const std::string& key) const {
        for (const auto& kv : o) if (kv.first == key) return &kv.second;
        return nullptr;
    }
    std::string str(const std::string& def = "") const {
        return k == STR ? s : def;
    }
    long long num(long long def = 0) const {
        if (k != NUM) return def;
        try { return std::stoll(s); } catch (...) { return def; }
    }
};

struct Parser {
    const std::string& in;
    size_t i;
    bool bad;
    explicit Parser(const std::string& s) : in(s), i(0), bad(false) {}

    void ws() {
        while (i < in.size() && isWs(in[i])) ++i;
    }
    bool lit(const char* p) {
        size_t n = std::strlen(p);
        if (i + n <= in.size() && in.compare(i, n, p) == 0) { i += n; return true; }
        return false;
    }
    void appendUtf8(std::string& out, unsigned cp) {
        if (cp < 0x80) {
            out += static_cast<char>(cp);
        } else if (cp < 0x800) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }
    std::string string() {
        if (i >= in.size() || in[i] != '"') { bad = true; return ""; }
        ++i;
        std::string out;
        while (i < in.size()) {
            unsigned char c = static_cast<unsigned char>(in[i++]);
            if (c == '"') return out;
            if (c == '\\') {
                if (i >= in.size()) { bad = true; break; }
                char e = in[i++];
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
                        if (i + 4 > in.size()) { bad = true; break; }
                        unsigned cp = 0;
                        for (size_t j = 0; j < 4; ++j) {
                            char h = in[i + j];
                            unsigned d = (h >= '0' && h <= '9') ? static_cast<unsigned>(h - '0')
                                       : (h >= 'a' && h <= 'f') ? static_cast<unsigned>(h - 'a' + 10)
                                       : (h >= 'A' && h <= 'F') ? static_cast<unsigned>(h - 'A' + 10)
                                       : 0u;
                            cp = (cp << 4) | d;
                        }
                        i += 4;
                        appendUtf8(out, cp);
                        break;
                    }
                    default: bad = true; break;
                }
                if (bad) break;
            } else if (c < 0x20) {
                bad = true;
                break;
            } else {
                out += static_cast<char>(c);
            }
        }
        bad = true;
        return out;
    }
    JVal value() {
        ws();
        JVal v;
        if (i >= in.size()) { bad = true; return v; }
        char c = in[i];
        if (c == '"') { v.k = JVal::STR; v.s = string(); return v; }
        if (c == '{') {
            ++i; v.k = JVal::OBJ; ws();
            if (i < in.size() && in[i] == '}') { ++i; return v; }
            for (;;) {
                ws();
                if (i >= in.size() || in[i] != '"') { bad = true; return v; }
                std::string key = string();
                ws();
                if (i >= in.size() || in[i] != ':') { bad = true; return v; }
                ++i;
                JVal x = value();
                v.o.emplace_back(key, x);
                ws();
                if (i < in.size() && in[i] == ',') { ++i; continue; }
                if (i < in.size() && in[i] == '}') { ++i; return v; }
                bad = true; return v;
            }
        }
        if (c == '[') {
            ++i; v.k = JVal::ARR; ws();
            if (i < in.size() && in[i] == ']') { ++i; return v; }
            for (;;) {
                JVal x = value();
                v.a.push_back(x);
                ws();
                if (i < in.size() && in[i] == ',') { ++i; continue; }
                if (i < in.size() && in[i] == ']') { ++i; return v; }
                bad = true; return v;
            }
        }
        if (lit("true"))  { v.k = JVal::BOOL; v.s = "1"; return v; }
        if (lit("false")) { v.k = JVal::BOOL; v.s = "0"; return v; }
        if (lit("null"))  { v.k = JVal::NUL; return v; }
        size_t b = i;
        if (i < in.size() && (in[i] == '-' || in[i] == '+')) ++i;
        while (i < in.size() && ((in[i] >= '0' && in[i] <= '9') || in[i] == '.' ||
               in[i] == 'e' || in[i] == 'E' || in[i] == '+' || in[i] == '-')) ++i;
        if (i == b) { bad = true; return v; }
        v.k = JVal::NUM; v.s = in.substr(b, i - b); return v;
    }
};

bool parse(const std::string& in, JVal& out) {
    Parser p(in);
    out = p.value();
    p.ws();
    return !p.bad && p.i == in.size();
}

std::string quote(const std::string& s) {
    std::string o = "\"";
    for (unsigned char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            case '\b': o += "\\b"; break;
            case '\f': o += "\\f"; break;
            default:
                if (c < 0x20) {
                    char b[8];
                    std::snprintf(b, sizeof b, "\\u%04x", static_cast<unsigned>(c));
                    o += b;
                } else {
                    o += static_cast<char>(c);
                }
        }
    }
    return o + "\"";
}

// ------------------------------------------------------------ endpoint ----
bool validEndpoint(const std::string& in) {
    std::string s = trim(in);
    if (s.size() > kMaxEndpoint) return false;
    if (s.rfind("https://", 0) != 0) return false;
    for (unsigned char c : s) if (c <= 0x20 || c == 0x7f) return false;
    std::string rest = s.substr(8);
    std::string auth = rest.substr(0, rest.find_first_of("/?#"));
    if (auth.empty() || auth.find('@') != std::string::npos) return false;
    if (auth.front() == '.' || auth.back() == '.') return false;
    std::string host = auth.substr(0, auth.find(':'));
    if (host.find('.') == std::string::npos || host.front() == '.' || host.back() == '.')
        return false;
    for (char c : host) if (!az(c) && c != '.' && c != '-') return false;
    // SECURITY_ENDPOINT: 拒絕內網／保留後綴，避免用戶誤填本機服務地址。
    for (const char* suf : {".local", ".internal", ".test", ".example", ".localhost"}) {
        std::string t(suf);
        if (host.size() >= t.size() &&
            host.compare(host.size() - t.size(), t.size(), t) == 0) return false;
    }
    if (host == "localhost" || host.find("..") != std::string::npos) return false;
    // 拒 IPv4 / 全數字 label（az() 接受數字，呢度要明確擋）。
    size_t seg = 0;
    while (seg < host.size()) {
        size_t dot = host.find('.', seg);
        size_t end = dot == std::string::npos ? host.size() : dot;
        bool allDigit = end > seg;
        for (size_t i = seg; i < end; ++i)
            if (!std::isdigit(static_cast<unsigned char>(host[i]))) { allDigit = false; break; }
        if (allDigit) return false;
        if (dot == std::string::npos) break;
        seg = dot + 1;
    }
    size_t colon = auth.find(':');
    if (colon != std::string::npos) {
        std::string port = auth.substr(colon + 1);
        if (port.empty()) return false;
        for (char c : port) if (c < '0' || c > '9') return false;
    }
    return true;
}

// ------------------------------------------------------------- history ----
struct Msg {
    int who;
    std::string text;
    long long at;
};

std::vector<Msg> readHistory(const std::string& raw) {
    JVal v;
    if (!parse(raw, v) || v.k != JVal::ARR) return {};
    std::vector<Msg> out;
    for (const auto& e : v.a) {
        if (e.k != JVal::OBJ) continue;
        const JVal* w = e.get("who");
        const JVal* t = e.get("text");
        const JVal* a = e.get("at");
        Msg m{2, t ? t->str() : "", a ? a->num(0) : 0};
        if (w) {
            long long q = w->num(2);
            m.who = (q >= 0 && q <= 2) ? static_cast<int>(q) : 2;
        }
        if (m.text.empty()) continue;
        out.push_back(m);
    }
    return out;
}

std::string writeHistory(const std::vector<Msg>& v) {
    std::string o = "[";
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) o += ",";
        o += "{\"who\":" + std::to_string(v[i].who) +
             ",\"text\":" + quote(v[i].text) +
             ",\"at\":" + std::to_string(v[i].at) + "}";
    }
    return o + "]";
}

// --------------------------------------------------------------- reply ----
enum class RKind { Ok, Empty, Err };

RKind classify(const std::string& raw, std::string& text) {
    if (raw.rfind("@ERR@", 0) == 0) {
        text = raw.substr(5);
        return RKind::Err;
    }
    std::string t = trim(raw);
    if (t.empty()) { text = ""; return RKind::Empty; }
    if (t[0] == '<') { text = "HTML 200 回應，唔當成功"; return RKind::Err; }
    JVal v;
    if (parse(t, v) && v.k == JVal::OBJ) {
        for (const char* k : {"reply", "message", "text", "content", "answer"}) {
            const JVal* x = v.get(k);
            if (x && x->k == JVal::STR && !trim(x->s).empty()) {
                text = x->s;
                return RKind::Ok;
            }
        }
    }
    text = t;               // 純文字回覆照登，唔當錯誤
    return RKind::Ok;
}

const std::set<std::string>& methods() {
    static const std::set<std::string> kMethods = {
        "validEndpoint", "sanitizeEndpoint", "mode", "decision", "statusKey",
        "offlineNoticeKey", "buildRequest", "replyKind", "replyText",
        "append", "historySize", "historyWho", "historyText", "historyAt"
    };
    return kMethods;
}

}  // namespace

bool handles(const std::string& method) {
    return methods().count(method) != 0;
}

std::string invoke(const std::string& method, const std::vector<std::string>& a) {
    auto at = [&a](size_t i) -> std::string {
        return i < a.size() ? a[i] : std::string();
    };
    const std::string m = method;

    if (m == "validEndpoint")   return validEndpoint(at(0)) ? "1" : "0";
    if (m == "sanitizeEndpoint") return trim(at(0));
    if (m == "mode" || m == "decision")
        return trim(at(0)).empty() ? "LOCAL" : "ONLINE";
    if (m == "statusKey")
        return trim(at(0)).empty() ? "chat_status_offline" : "chat_status_online";
    if (m == "offlineNoticeKey") return "chat_offline_notice";

    if (m == "buildRequest") {
        return "{\"message\":" + quote(at(0)) + ",\"lang\":" + quote(at(1)) + "}";
    }

    if (m == "replyKind") {
        std::string t;
        RKind k = classify(at(0), t);
        return k == RKind::Ok ? "OK" : (k == RKind::Empty ? "EMPTY" : "ERR");
    }
    if (m == "replyText") {
        std::string t;
        classify(at(0), t);
        return t;
    }

    if (m == "append") {
        std::vector<Msg> v = readHistory(at(0));
        long long now = 0;
        try { now = std::stoll(at(3)); } catch (...) { now = 0; }
        int who = 2;
        try { who = std::stoi(at(1)); } catch (...) { who = 2; }
        if (who < 0 || who > 2) who = 2;
        const std::string text = at(2);
        if (!text.empty()) v.push_back(Msg{who, text, now});
        while (v.size() > kMaxHistory) v.erase(v.begin());
        return writeHistory(v);
    }

    if (m == "historySize") return std::to_string(readHistory(at(0)).size());
    if (m == "historyWho" || m == "historyText" || m == "historyAt") {
        std::vector<Msg> v = readHistory(at(0));
        size_t idx = 0;
        try { idx = static_cast<size_t>(std::stoull(at(1))); } catch (...) { idx = 0; }
        if (idx >= v.size()) return m == "historyText" ? "" : "0";
        if (m == "historyWho") return std::to_string(v[idx].who);
        if (m == "historyText") return v[idx].text;
        return std::to_string(v[idx].at);
    }

    return "";   // 未登記嘅 method 唔靜靜地扮成功
}

bool isUserEndpoint(const std::string& url) {
    return validEndpoint(url);   // 同一 TU 嘅完整 SECURITY_ENDPOINT 檢查
}

}  // namespace chat
}  // namespace hketa
