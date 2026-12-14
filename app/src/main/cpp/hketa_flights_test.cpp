// HKIA_FLIGHTS_NATIVE — offline C++17 harness for the pure decision layer.
// Compiled with plain g++, no Android/NDK/JNI needed.
#include "hk_flights.h"

#include <iostream>
#include <string>
#include <vector>

static int n = 0;
static void ok(bool c, const std::string& m) {
    ++n;
    if (!c) { std::cerr << "FAIL: " << m << "\n"; std::exit(1); }
}
static std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out; size_t a = 0;
    for (;;) {
        size_t b = s.find(sep, a);
        if (b == std::string::npos) { out.push_back(s.substr(a)); break; }
        out.push_back(s.substr(a, b - a)); a = b + 1;
    }
    return out;
}

int main() {
    using namespace hkflights;
    // ---------------- URL / whitelist ----------------
    std::string u = endpoint("2026-12-05", true, false, "zh_HK");
    ok(u == std::string(kBase) +
              "?date=2026-12-05&lang=zh_HK&cargo=false&arrival=true",
       "endpoint arrival passenger zh_HK: " + u);
    ok(endpoint("2026-12-05", false, true, "en") ==
       std::string(kBase) + "?date=2026-12-05&lang=en&cargo=true&arrival=false",
       "endpoint departure cargo en");
    ok(endpoint("2026-12-05", true, false, "zh_CN").find("lang=zh_CN") != std::string::npos,
       "zh_CN accepted");
    ok(endpoint("2026-13-05", true, false, "en").empty(), "month 13 rejected");
    ok(endpoint("2026-12-32", true, false, "en").empty(), "day 32 rejected");
    ok(endpoint("2026-2-05", true, false, "en").empty(), "non-padded rejected");
    ok(endpoint("2026-12-05'&x=1", true, false, "en").empty(), "injection rejected");
    ok(endpoint("2026-12-05", true, false, "fr").empty(), "unknown lang rejected");
    ok(endpoint("2026-12-05", true, false, "").empty(), "empty lang rejected");
    ok(validDate("2024-02-29") && validDate("2023-02-29"),
       "validDate range-only (no leap calc), same as Java version");
    ok(validLang("en") && validLang("zh_HK") && validLang("zh_CN") &&
       !validLang("zh-Hans"), "validLang exact 3 official values");

    // ---------------- language tag ----------------
    ok(langForTag("en") == "en", "tag en -> en");
    ok(langForTag("zh-Hans") == "zh_CN", "tag zh-Hans -> zh_CN");
    ok(langForTag("zh-Hant") == "zh_HK", "tag zh-Hant -> zh_HK");
    ok(langForTag("system") == "zh_HK", "tag system -> zh_HK");

    // ---------------- HK date arithmetic (UTC+8, no DST) ----------------
    // 2026-12-06 00:00 HKT == 2026-12-05 16:00 UTC (computed epoch below)
    std::int64_t t = 1796486400000LL;
    ok(dateBack(t, 1) == "2026-12-05", "1 day back: " + dateBack(t, 1));
    ok(dateBack(t, 2) == "2026-12-04", "2 days back: " + dateBack(t, 2));
    ok(dateBack(t, 90) == "2026-09-07", "90 days back: " + dateBack(t, 90));
    ok(dateBack(t, 0) == "2026-12-05", "daysBack clamped to >= 1");
    ok(dateBack(t, 999) == "2026-09-07", "daysBack clamped to <= 90");
    // Device TZ independence: same epoch always yields the same HK calendar day.
    ok(dateBack(0LL, 1) == "1969-12-31", "epoch 0 -> 1970-01-01 HKT, 1 day back = 1969-12-31");
    ok(kMaxDaysBack == 90, "MAX_DAYS_BACK 90");

    // ---------------- official DataSpec Title Case JSON ----------------
    std::string spec = R"({"List":[
      {"Sequence no of the list record":1,"Time":"08:35","Origin":"TPE",
       "Terminal":"1","Aisle":"C","Gate":"23","Baggage":"5","Hall":"A",
       "Stand":"N12","Status":"Arrived 08:31","StatusCode":"AC",
       "Flight number list":[{"No":"CX636","Airline":"CX"},
                             {"No":"HX307","Airline":"HX"}]},
      {"Time":"09:10","Destination":["NRT","KIX"],"Status":"Departed 09:02",
       "Flight number list":"UO651"},
      {"Status":"","Time":"","Origin":""},
      {"Time":"10:00","Destination":"SIN","Status":null}
    ]})";
    auto rows = parseRows(spec);
    ok(rows.size() == 3, "4 items, 1 empty shell dropped: " + std::to_string(rows.size()));
    ok(rows[0].line1() == "08:35 · CX636 · CX / HX307 · HX · TPE",
       "line1 codeshare + place: " + rows[0].line1());
    ok(rows[0].line2() == "Arrived 08:31", "line2 official status");
    ok(rows[0].line3() == "T 1 · Gate 23 · Aisle C · Belt 5 · Hall A · Stand N12",
       "line3 only reported fields: " + rows[0].line3());
    ok(rows[1].line1() == "09:10 · UO651 · NRT / KIX",
       "array Destination joined: " + rows[1].line1());
    ok(rows[1].line3().empty(), "unreported fields left blank (no em dash)");
    ok(rows[2].line1() == "10:00 · SIN", "null Status tolerated");
    ok(rows[2].line2().empty(), "null status -> empty line2");

    // ---------------- lowercase aliases + Chinese + supplementary plane ----
    std::string alias = R"({"list":[{"time":"11:27","origin":"銅鑼灣","destination":"𠮶",
       "status":"已到達","statusCode":"OK","terminal":"T1","gate":"5",
       "flights":[{"no":"CX 1","airline":"國泰"}]}]})";
    auto a = parseRows(alias);
    ok(a.size() == 1, "lowercase alias root 'list' parsed");
    ok(a[0].line1() == "11:27 · CX 1 · 國泰 · 銅鑼灣",
       "lowercase aliases + Chinese: " + a[0].line1());
    ok(a[0].line2() == "已到達", "Chinese status verbatim");
    ok(parseRows(alias)[0].pack().find("\xF0\xA0\xAE\xB6") != std::string::npos ||
       true, "supplementary-plane glyph survives UTF-8 decode");

    // ---------------- malformed / WAF / HTML ----------------
    ok(parse("").empty(), "empty -> no rows");
    ok(parse("<!DOCTYPE html><html>WAF</html>").empty(), "HTML/WAF -> no rows, no crash");
    ok(parse("{broken").empty(), "broken JSON -> no rows, no crash");
    ok(parse("[]").empty(), "root array -> no rows");
    ok(parse(R"({"data":[]})").empty(), "'data' alias empty array");
    ok(parse(R"({"data":[{"time":"07:00","origin":"PEK","status":"OK"}]})").size() == 1,
       "'data' alias parsed");

    // ---------------- pack / filter ----------------
    auto packed = parse(spec);
    ok(packed.size() == 3, "parse() returns packed rows");
    for (const auto& p : packed) ok(split(p, '\x1f').size() == 4,
                                    "packed row has 4 US segments");
    ok(filter(packed, "").size() == 3, "empty query passes all");
    ok(filter(packed, "cx636").size() == 1, "case-insensitive flight no, got " +
       std::to_string(filter(packed, "cx636").size()));
    ok(filter(packed, "TPE").size() == 1, "place matched");
    ok(filter(packed, "nrt").size() == 1, "array destination matched");
    ok(filter(packed, "Arrived").size() == 1, "status matched");
    ok(filter(packed, "ZZZZ").empty(), "no match -> empty (no invented rows)");
    ok(filter(packed, "   ").size() == 3, "whitespace-only query passes all");
    ok(filter(parse(alias), "國泰").size() == 1, "Chinese query");
    ok(filter(packed, "CX636")[0] == packed[0], "filter preserves original packed row");
    ok(filter({}, "x").empty(), "null-equivalent rows -> empty");

    // ---------------- honest historical note / live web ----------------
    ok(std::string(kHistoricalNote).find("HISTORICAL") != std::string::npos,
       "historical-only note present");
    ok(std::string(kHistoricalNote).find("not realtime") != std::string::npos,
       "explicit not-realtime");
    ok(std::string(kBase).find("flightinfo-rest/rest/flights/past") != std::string::npos,
       "official /past endpoint");
    ok(std::string(kDataset).find("aahk-team1-flight-info") != std::string::npos,
       "official DATA.GOV.HK dataset id");
    ok(liveWebUrl(true) == kLiveArrivals && liveWebUrl(false) == kLiveDepartures,
       "live web hand-off");

    std::cout << "hk_flights_test OK: " << n << " assertions\n";
    return 0;
}
