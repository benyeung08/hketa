#include "hketa_traffic_news.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace hketa { namespace trafficnews {

namespace {

const char* kV2Host = "https://www.td.gov.hk/";
const char* kV1Host = "https://resource.data.one.gov.hk/td/";

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string trim(std::string s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}
std::string unescape(std::string s) {
    const char* ents[][2] = {
        {"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""},
        {"&apos;", "'"}, {"&nbsp;", " "}, {"&#10;", " "}, {"&#13;", " "},
        {"&hellip;", "..."}, {"&mdash;", "-"}, {"&ndash;", "-"}
    };
    for (auto& e : ents) {
        size_t p;
        while ((p = s.find(e[0])) != std::string::npos) s.replace(p, std::string(e[0]).size(), e[1]);
    }
    // numeric entities (decimal + hex), e.g. &#160;
    size_t p = 0;
    while ((p = s.find("&#", p)) != std::string::npos) {
        size_t q = s.find(';', p + 2);
        if (q == std::string::npos || q - p > 10) { p += 2; continue; }
        std::string body = s.substr(p + 2, q - p - 2);
        long cp = 0;
        if (!body.empty() && (body[0] == 'x' || body[0] == 'X'))
            cp = std::strtol(body.c_str() + 1, nullptr, 16);
        else cp = std::strtol(body.c_str(), nullptr, 10);
        std::string out;
        if (cp > 0 && cp < 0x80) out = static_cast<char>(cp);
        else if (cp == 0x3000) out = "\xe3\x80\x80";      // ideographic space
        else out = " ";                                    // keep it lossless-ish but readable
        s.replace(p, q - p + 1, out);
        p += out.size();
    }
    return s;
}
std::string flatten(std::string s) {
    // CDATA -> plain text; newlines/tabs -> single spaces for the one-line ticker.
    const std::string open = "<![CDATA[", close = "]]>";
    size_t p;
    while ((p = s.find(open)) != std::string::npos) {
        size_t q = s.find(close, p + open.size());
        if (q == std::string::npos) { s.erase(p, open.size()); break; }
        std::string inner = s.substr(p + open.size(), q - p - open.size());
        s.replace(p, q + close.size() - p, inner);
    }
    for (char& c : s) if (c == '\r' || c == '\n' || c == '\t') c = ' ';
    // collapse runs of spaces (but keep ONE space between Chinese words)
    std::string out;
    bool sp = false;
    for (char c : s) {
        if (c == ' ') { if (!sp) { out += ' '; sp = true; } }
        else { out += c; sp = false; }
    }
    return trim(out);
}

std::string field(const std::string& block, const std::string& name) {
    std::string open = "<" + name + ">";
    size_t a = block.find(open);
    if (a == std::string::npos) {
        // self-closing <NAME/> or <NAME />
        std::string self = "<" + name;
        size_t s = block.find(self);
        if (s == std::string::npos) return "";
        size_t e = block.find('>', s);
        if (e == std::string::npos) return "";
        std::string tag = block.substr(s, e - s + 1);
        return tag.find('/') != std::string::npos ? std::string() : std::string();
    }
    size_t b = block.find("</" + name + ">", a + open.size());
    if (b == std::string::npos) return "";
    return unescape(trim(block.substr(a + open.size(), b - a - open.size())));
}

std::vector<std::string> blocks(const std::string& xml) {
    std::vector<std::string> out;
    size_t p = 0;
    for (;;) {
        size_t a = xml.find("<message>", p);
        if (a == std::string::npos) break;
        size_t b = xml.find("</message>", a + 9);
        if (b == std::string::npos) break;
        out.push_back(xml.substr(a + 9, b - a - 9));
        p = b + 10;
    }
    return out;
}

long long numericId(const std::string& s) {
    long long v = 0;
    for (char c : s) if (c >= '0' && c <= '9') v = v * 10 + (c - '0');
    return v;
}

std::string cut(const std::string& s, size_t maxBytes) {
    if (s.size() <= maxBytes) return s;
    // never cut a UTF-8 continuation byte
    size_t n = maxBytes;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n) + "...";
}

}  // namespace

bool handles(const std::string& method) {
    return method.rfind("news", 0) == 0;
}

std::string endpointForTag(const std::string& tag, int generation) {
    // 4-state L10n tag -> official language path. Never invent a translation.
    std::string lang = "tc";
    std::string t = lower(tag);
    if (t.rfind("en", 0) == 0 || t.find("english") != std::string::npos) lang = "en";
    else if (t == "zh_hans" || t == "zh_cn" || t == "zh_sg" ||
             t.find("hans") != std::string::npos || t.find("simplified") != std::string::npos) lang = "sc";
    if (generation == 1) return std::string(kV1Host) + lang + "/specialtrafficnews.xml";
    return std::string(kV2Host) + lang + "/special_news/trafficnews.xml";
}

bool isSafeUrl(const std::string& url) {
    if (url.rfind("https://", 0) != 0) return false;   // cleartext is disabled app-wide
    const std::string v2 = kV2Host, v1 = kV1Host;
    if (url.rfind(v2, 0) == 0) {
        std::string rest = url.substr(v2.size());
        return (rest == "tc/special_news/trafficnews.xml" ||
                rest == "sc/special_news/trafficnews.xml" ||
                rest == "en/special_news/trafficnews.xml");
    }
    if (url.rfind(v1, 0) == 0) {
        std::string rest = url.substr(v1.size());
        return (rest == "tc/specialtrafficnews.xml" ||
                rest == "sc/specialtrafficnews.xml" ||
                rest == "en/specialtrafficnews.xml");
    }
    return false;
}

std::vector<Row> parse(const std::string& xml, int generation, const std::string& tag) {
    std::vector<Row> rows;
    if (xml.empty() || xml.find("<message>") == std::string::npos) return rows;
    bool english = lower(tag).rfind("en", 0) == 0;
    for (const std::string& b : blocks(xml)) {
        Row r;
        if (generation == 1) {
            r.id     = field(b, "msgID");
            r.date   = field(b, "ReferenceDate");
            // CurrentStatus has NO official semantic and was observed to drift
            // with identical text (2 <-> 3). Honest: never show it as a status.
            r.status = "";
            r.text   = flatten(english ? field(b, "EngText") : field(b, "ChinText"));
            if (r.text.empty()) r.text = flatten(english ? field(b, "EngShort") : field(b, "ChinShort"));
            r.source = "TD_V1";
        } else {
            r.id     = field(b, "INCIDENT_NUMBER");
            if (r.id.empty()) r.id = field(b, "ID");
            r.date   = field(b, "ANNOUNCEMENT_DATE");
            r.status = english ? field(b, "INCIDENT_STATUS_EN") : field(b, "INCIDENT_STATUS_CN");
            r.text   = flatten(english ? field(b, "CONTENT_EN") : field(b, "CONTENT_CN"));
            r.source = "TD_V2";
        }
        if (r.id.empty() || r.text.empty()) continue;   // no fabricated row
        rows.push_back(r);
    }
    // V2 announcement dates are ISO strings -> lexicographic = chronological.
    // V1 "2026/12/6 下午 08:49:46" is NOT lexicographically sortable, so use
    // the numeric msgID (higher = more recent) and say so in the notes.
    std::stable_sort(rows.begin(), rows.end(), [&](const Row& x, const Row& y) {
        if (generation == 1) return numericId(x.id) > numericId(y.id);
        return x.date > y.date;
    });
    return rows;
}

std::string pack(const std::vector<Row>& rows) {
    std::string out;
    for (const Row& r : rows) {
        if (!out.empty()) out += RS;
        out += r.id + US + r.date + US + r.status + US + r.text + US + r.source;
    }
    return out;
}

std::vector<Row> unpack(const std::string& packed) {
    std::vector<Row> rows;
    size_t a = 0;
    for (;;) {
        size_t b = packed.find(RS, a);
        std::string rec = packed.substr(a, b == std::string::npos ? std::string::npos : b - a);
        if (!rec.empty()) {
            std::vector<std::string> f;
            size_t p = 0;
            for (;;) {
                size_t q = rec.find(US, p);
                f.push_back(rec.substr(p, q == std::string::npos ? std::string::npos : q - p));
                if (q == std::string::npos) break;
                p = q + 1;
            }
            while (f.size() < 5) f.push_back("");
            rows.push_back(Row{f[0], f[1], f[2], f[3], f[4]});
        }
        if (b == std::string::npos) break;
        a = b + 1;
    }
    return rows;
}

std::string headline(const std::vector<Row>& rows) {
    if (rows.empty()) return "";
    const Row& r = rows[0];
    std::string s = r.text;
    if (!r.status.empty()) s = "[" + r.status + "] " + s;
    return cut(s, 150);   // ~50 CJK chars on the one-line ticker
}

std::string marquee(const std::vector<Row>& rows, int maxItems) {
    if (maxItems < 1) maxItems = 1;
    if (maxItems > 10) maxItems = 10;          // never flood the ticker
    std::string out;
    for (int i = 0; i < static_cast<int>(rows.size()) && i < maxItems; ++i) {
        const Row& r = rows[i];
        std::string s = r.text;
        if (!r.status.empty()) s = "[" + r.status + "] " + s;
        s = cut(s, 120);                       // ~40 CJK chars per marquee item
        if (!out.empty()) out += RS;
        out += s;
    }
    return out;
}

std::string fullText(const std::vector<Row>& rows) {
    std::string out;
    for (size_t i = 0; i < rows.size(); ++i) {
        if (i) out += "\n\n";
        const Row& r = rows[i];
        out += std::to_string(i + 1) + ". ";
        if (!r.status.empty()) out += "[" + r.status + "] ";
        out += r.text;
        if (!r.date.empty()) out += "\n   " + r.date;
    }
    return out;
}

int refreshThrottleMs() {
    // V2 official header: cache-control: s-maxage=300 -> the CDN itself serves
    // the identical document for 5 minutes. Polling faster only downloads the
    // same bytes. Aligned with the publisher, not invented.
    return 300 * 1000;
}

std::string invoke(const std::string& method, const std::vector<std::string>& a) {
    auto at = [&a](size_t i) -> std::string { return i < a.size() ? a[i] : std::string(); };
    if (method == "newsEndpoint") {
        int gen = 2;
        try { gen = std::stoi(at(1)); } catch (...) { gen = 2; }
        return endpointForTag(at(0), gen);
    }
    if (method == "newsIsSafeUrl")   return isSafeUrl(at(0)) ? "1" : "0";
    if (method == "newsParse") {
        int gen = 2;
        try { gen = std::stoi(at(1)); } catch (...) { gen = 2; }
        return pack(parse(at(0), gen, at(2)));
    }
    if (method == "newsHeadline")    return headline(unpack(at(0)));
    if (method == "newsFullText")    return fullText(unpack(at(0)));
    if (method == "newsCount")       return std::to_string(unpack(at(0)).size());
    if (method == "newsThrottleMs")  return std::to_string(refreshThrottleMs());
    if (method == "newsMarquee") {
        int n = 3;                              // TRAFFIC_NEWS_MARQUEE: newest 3
        try { n = std::stoi(at(1)); } catch (...) { n = 3; }
        return marquee(unpack(at(0)), n);
    }
    if (method == "newsNote") {
        return "運輸署「特別交通消息」官方實時 XML；第二代含宣布日期／事故情況，"
               "第一代為後備。官方欄位 CurrentStatus 無公開語義且實測會漂移，"
               "本版唔當佢係事件狀態、唔顯示、唔解讀。消息原文照登，唔翻譯、唔改寫、唔補估計。";
    }
    return "";   // unknown news* method -> empty, never a fake result
}

} }  // namespace hketa::trafficnews
