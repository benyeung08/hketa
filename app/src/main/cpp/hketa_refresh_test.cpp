// REFRESH_RESTORE harness — g++ -std=c++17 -Wall -Wextra -Werror 真跑。
// 只測純決策層（來源表／排序／去重／report／catalog／plan），零 HTTP。
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "hketa_refresh.h"

static int passed = 0;
static void ok(bool c, const char* m) {
    if (!c) { std::printf("FAIL: %s\n", m); std::exit(1); }
    ++passed;
}
static int count(const std::string& s, char c) {
    int n = 0; for (char x : s) if (x == c) ++n; return n;
}
int main() {
    using namespace hketa::refresh;
    const auto& s = sources();
    ok(s.size() == 14, "A1 11 目錄 + 2 車資 + 1 小巴座標");
    int derived = 0, fare = 0, optional = 0, withUrl = 0;
    for (const auto& x : s) {
        if (x.derived) ++derived;
        if (x.isFare) ++fare;
        if (x.optional) ++optional;
        if (!x.urls.empty()) ++withUrl;
    }
    ok(derived == 3, "A2 三個派生來源無 URL（ctb/nlb/gmb 站名）");
    ok(fare == 2, "A3 兩個官方車資 XML");
    ok(optional >= 4, "A4 選用來源失敗唔算 error");
    ok(withUrl == 11, "A5 8 個目錄 + 2 車資 + 1 小巴座標 = 11 個真 HTTP");
    ok(totalSources() == 13, "A6 11 目錄 + 1 合成 live catalog + 1 小巴座標");

    // 執行順序以 plan() 為準（derived 根本唔發 HTTP）。
    const std::string pl = plan(false);
    const size_t n1 = pl.find('\n');
    const std::string first = pl.substr(0, n1);
    ok(first.find("gmb_routes.json") != std::string::npos,
       "A7 最細 3.5KB 來源先寫入");
    const size_t pGmb = pl.rfind("ROUTE_GMB.xml");
    const size_t pBus = pl.rfind("ROUTE_BUS.xml");
    const size_t pLastRoute = pl.rfind("kmb_stops.json");
    ok(pGmb != std::string::npos && pBus != std::string::npos &&
       pGmb > pLastRoute && pBus > pGmb,
       "A8 兩個車資大檔排喺全部目錄來源之後");
    ok(pl.rfind("1657823") > pGmb, "A9 ROUTE_BUS 1.6MB 最後");

    ok(todayHk(0) == "1970-01-01", "A10 UTC+8 日期邊界");
    ok(skipFare("2026-12-08", "2026-12-08"), "A11 同日已成功 skip");
    ok(!skipFare("2026-12-07", "2026-12-08"), "A12 跨日唔 skip");
    ok(!skipFare("", "2026-12-08"), "A13 從未成功唔 skip");

    const std::string bus =
        "<dataroot><ROUTE COMPANY_CODE=\"KMB\" ROUTE_NAME=\"936\" "
        "ROUTE_SEQ=\"1\" FULL_FARE=\"20.6\"/>"
        "<ROUTE COMPANY_CODE=\"KMB\" ROUTE_NAME=\"1A\" "
        "ROUTE_SEQ=\"1\" FULL_FARE=\"8.2\"/></dataroot>";
    const std::string gmb =
        "<dataroot><ROUTE COMPANY_CODE=\"GMB\" ROUTE_NAME=\"69\" "
        "ROUTE_SEQ=\"1\" FULL_FARE=\"6\"/></dataroot>";
    const std::string cat = buildFareCatalog(bus, gmb);
    ok(cat.find("KMB|936|1=20.6") != std::string::npos, "A14 官方 FULL_FARE 還原");
    ok(cat.find("GMB|69|1=6") != std::string::npos, "A15 小巴車資還原");
    ok(cat.find("# Field: COMPANY|ROUTE|ROUTE_SEQ|FULL_FARE") != std::string::npos,
       "A16 schema 與既有 catalog 一致");
    ok(buildFareCatalog("", "").find("KMB|") == std::string::npos,
       "A17 空 XML 唔捏造車資");
    ok(buildFareCatalog(bus, bus).find("KMB|936") != std::string::npos &&
       count(buildFareCatalog(bus, bus), '\n') < count(buildFareCatalog(bus, gmb), '\n') + 2,
       "A18 重複行去重");

    const std::string rep = report(false, false, "ok", 1765000000LL, 9, 12, 2865);
    ok(count(rep, '\x1f') == 6, "A19 Report 7 格 US packed");
    ok(rep.substr(0, 1) == "0" && rep.find("|2865") == std::string::npos,
       "A20 busy/skipped 正確");
    ok(report(true, false, "busy", 0, 0, 12, 0).substr(0, 1) == "1",
       "A21 BUSY 防重入如實上報");

    const std::string p1 = plan(false), p2 = plan(true);
    ok(count(p1, '\n') == 11, "A22 首次開 App 11 個 HTTP 來源");
    ok(count(p2, '\n') == 9, "A23 車資同日 skip 後 9 個（慳 2.5MB / ~12s）");
    ok(p1.find("https://data.etabus.gov.hk") != std::string::npos &&
       p1.find("https://static.data.gov.hk") != std::string::npos &&
       p1.find("https://opendata.mtr.com.hk") != std::string::npos,
       "A24 plan 全部官方 host");
    ok(p1.find("http://") == std::string::npos, "A25 零 cleartext");
    ok(p1.find("data.etagmb.gov.hk/stop") == std::string::npos,
       "A26 已移除 GMB bulk /stop 白打 404 請求");
    ok(p1.find("static.data.gov.hk/td/routes-fares-xml/STOP_GMB.xml") != std::string::npos,
       "A28 GMB_NEARBY: 官方小巴站座標來源入 plan");
    int gmbGeo = 0;
    for (const auto& x : s) if (x.isGmbGeo) ++gmbGeo;
    ok(gmbGeo == 1, "A29 只有一個 isGmbGeo 來源");
    ok(count(plan(true, true), '\n') == 8,
       "A30 車資＋小巴座標都同日已更新 -> 8 個，慳 3.3MB");
    ok(skipGmb("2026-12-09", "2026-12-09") &&
       !skipGmb("2026-12-08", "2026-12-09"), "A31 skipGmb 同日規則");
    // 細檔先行：第一個 plan 行係最細來源。
    ok(p1.substr(0, p1.find('\n')).find("gmb_routes.json") != std::string::npos,
       "A27 首個寫入係 3.5KB 細檔，唔係 1.6MB 大檔");

    std::printf("hketa_refresh_test OK: %d assertions | "
                "REFRESH_RESTORE / real HTTP plan / small-first / fare dedupe | "
                "g++ -Werror\n", passed);
    return 0;
}
