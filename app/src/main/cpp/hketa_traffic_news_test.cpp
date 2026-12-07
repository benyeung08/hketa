#include "hketa_traffic_news.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

using namespace hketa::trafficnews;
static int passed = 0;
static void ok(bool c, const char* m) {
    if (!c) { std::printf("FAIL: %s\n", m); std::exit(1); }
    ++passed;
}
static std::string load(const char* p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s; s << f.rdbuf(); return s.str();
}
int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "tools/traffic_news_samples";
    // --- endpoint whitelist / language routing (real 2026-12-06 URLs) ---
    ok(endpointForTag("zh_Hant", 2) == "https://www.td.gov.hk/tc/special_news/trafficnews.xml", "v2 tc");
    ok(endpointForTag("zh_Hans", 2) == "https://www.td.gov.hk/sc/special_news/trafficnews.xml", "v2 sc");
    ok(endpointForTag("en", 2) == "https://www.td.gov.hk/en/special_news/trafficnews.xml", "v2 en");
    ok(endpointForTag("zh_Hans", 1) == "https://resource.data.one.gov.hk/td/sc/specialtrafficnews.xml", "v1 sc");
    ok(endpointForTag("en", 1) == "https://resource.data.one.gov.hk/td/en/specialtrafficnews.xml", "v1 en");
    ok(isSafeUrl(endpointForTag("zh_Hant", 2)), "v2 URL safe");
    ok(isSafeUrl(endpointForTag("zh_Hans", 1)), "v1 URL safe");
    ok(!isSafeUrl("http://www.td.gov.hk/tc/special_news/trafficnews.xml"), "cleartext rejected");
    ok(!isSafeUrl("https://evil.example/td/tc/special_news/trafficnews.xml"), "foreign host rejected");
    ok(!isSafeUrl("https://www.td.gov.hk/tc/special_news/other.xml"), "wrong path rejected");

    // --- V2 (2nd edition): 1 real message, announced date + status ---
    std::string v2tc = load((dir + "/v2_tc.xml").c_str());
    std::string v2sc = load((dir + "/v2_sc.xml").c_str());
    std::string v2en = load((dir + "/v2_en.xml").c_str());
    ok(!v2tc.empty() && v2tc.find("<list") != std::string::npos, "v2 sample loaded");
    auto r2tc = parse(v2tc, 2, "zh_Hant");
    auto r2sc = parse(v2sc, 2, "zh_Hans");
    auto r2en = parse(v2en, 2, "en");
    ok(r2tc.size() == 1, "v2 tc 1 message");
    ok(r2sc.size() == 1, "v2 sc 1 message");
    ok(r2en.size() == 1, "v2 en 1 message");
    ok(r2tc[0].id == "IN-26-08911", "v2 incident number");
    ok(r2tc[0].date == "2026-12-06T19:37:00", "v2 announcement date");
    ok(r2tc[0].status == "完結", "v2 status tc");
    ok(r2sc[0].status == "完结", "v2 status sc");
    ok(r2en[0].status == "CLOSED", "v2 status en");
    ok(r2tc[0].text.find("青山公路") != std::string::npos, "v2 tc text");
    ok(r2sc[0].text.find("较早前") != std::string::npos, "v2 sc simplified");
    ok(r2en[0].text.find("Castle Peak Road") != std::string::npos, "v2 en text");
    ok(r2tc[0].source == "TD_V2", "v2 source tag");

    // --- V1 fallback: 8 real messages, CurrentStatus MUST NOT become a status ---
    std::string v1tc = load((dir + "/v1_tc.xml").c_str());
    std::string v1sc = load((dir + "/v1_sc.xml").c_str());
    std::string v1en = load((dir + "/v1_en.xml").c_str());
    auto r1tc = parse(v1tc, 1, "zh_Hant");
    auto r1sc = parse(v1sc, 1, "zh_Hans");
    auto r1en = parse(v1en, 1, "en");
    ok(r1tc.size() == 8, "v1 tc 8 messages");
    ok(r1sc.size() == 8, "v1 sc 8 messages");
    ok(r1en.size() == 8, "v1 en 8 messages");
    ok(r1tc[0].status.empty() && r1sc[0].status.empty() && r1en[0].status.empty(),
       "CurrentStatus never exposed as event status");
    ok(r1tc[0].id == "288352", "v1 msgID");
    ok(r1tc[0].date == "2026/12/6 下午 08:49:46", "v1 ReferenceDate");
    ok(r1tc[0].text.find("渡輪服務") != std::string::npos, "v1 tc text");
    ok(r1sc[0].text.find("渡轮服务") != std::string::npos, "v1 sc simplified");
    ok(r1en[0].text.find("ferry services") != std::string::npos, "v1 en text");
    ok(r1tc[0].source == "TD_V1", "v1 source tag");

    // --- pack / unpack round trip, headline, full text ---
    std::string p = pack(r1tc);
    auto back = unpack(p);
    ok(back.size() == r1tc.size(), "pack round trip count");
    ok(back[0].text == r1tc[0].text, "pack round trip text");
    ok(!headline(r1tc).empty() && headline(r1tc).size() <= 160, "headline capped");
    ok(headline({}).empty(), "empty rows -> empty headline (no fake news)");
    std::string full = fullText(r1tc);
    ok(full.find("1. ") == 0 && full.find("8. ") != std::string::npos, "full text numbered 1..8");
    ok(fullText({}).empty(), "empty rows -> empty full text");

    // --- dispatch entry points ---
    ok(invoke("newsEndpoint", {"zh_Hans", "1"}) == endpointForTag("zh_Hans", 1), "dispatch endpoint");
    ok(invoke("newsIsSafeUrl", {"https://evil.example/x"}) == "0", "dispatch reject");
    ok(invoke("newsParse", {v2tc, "2", "zh_Hant"}) == pack(r2tc), "dispatch parse");
    ok(invoke("newsCount", {p}) == "8", "dispatch count");
    ok(invoke("newsHeadline", {p}) == headline(r1tc), "dispatch headline");
    ok(invoke("newsFullText", {p}) == full, "dispatch fullText");
    ok(invoke("newsThrottleMs", {}) == "300000", "dispatch throttle s-maxage=300");
    ok(!invoke("newsNote", {}).empty(), "dispatch note");
    ok(invoke("newsUnknown", {}).empty(), "unknown method -> empty, never fake");
    ok(handles("newsParse") && !handles("parse"), "handles only news* methods");
    ok(parse("", 2, "zh_Hant").empty() && parse("<html>404</html>", 2, "zh_Hant").empty(),
       "HTML/empty body -> no rows (WAF guard)");

    // --- TRAFFIC_NEWS_MARQUEE: newest 3 official headlines, RS-separated ---
    std::string m8 = invoke("newsMarquee", {p, "3"});
    std::vector<std::string> mi8;
    {
        size_t a = 0;
        for (;;) {
            size_t b = m8.find(RS, a);
            mi8.push_back(m8.substr(a, b == std::string::npos ? std::string::npos : b - a));
            if (b == std::string::npos) { break; }
            a = b + 1;
        }
    }
    ok(mi8.size() == 3, "marquee caps V1 8 messages at 3");
    ok(!mi8[0].empty() && !mi8[1].empty() && !mi8[2].empty(), "3 marquee items non-empty");
    ok(mi8[0].size() <= 130 && mi8[2].size() <= 130, "marquee items capped for one line");
    ok(mi8[0].rfind("[", 0) != 0 &&
       mi8[0].find(r1tc[0].text.substr(0, 30)) != std::string::npos,
       "marquee item 0 = newest V1 text, CurrentStatus NOT prefixed");
    std::string m2 = invoke("newsMarquee", {pack(r2tc), "3"});
    ok(m2.find(RS) == std::string::npos && m2.find("[完結]") == 0, "marquee V2 1 item with official status prefix");
    ok(invoke("newsMarquee", {"", "3"}).empty(), "marquee empty rows -> empty (no fake news)");
    ok(invoke("newsMarquee", {p, "1"}).find(RS) == std::string::npos, "marquee max=1");
    ok(invoke("newsThrottleMs", {}) == "300000", "throttle aligned to s-maxage=300");

    if (passed != 58) { std::printf("FAIL: expected 58 assertions, got %d\n", passed); return 1; }
    std::printf("hketa_traffic_news_test OK: 58 assertions | V2 1 msg x3 lang, V1 8 msg x3 lang\n");
    return 0;
}
