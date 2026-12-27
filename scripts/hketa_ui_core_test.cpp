// HKETA_CPP_UI_PHASE1 harness — g++ -std=c++17 -Werror 真跑，零 Android header。
#include "hketa_ui_core.h"

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

using namespace hketa::ui;

static int g_ok = 0, g_fail = 0;
static void ok(bool c, const std::string& name) {
    if (c) { ++g_ok; } else { ++g_fail; std::cout << "FAIL: " << name << "\n"; }
}

static Model sample() {
    Model m = initialModel(1080, 1920, 420);
    std::vector<std::string> rows = {
        "936\342\220\237KMB\342\220\237\xE9\x8A\x95\xE9\x8A\xBC\xE7\x81\xA3(\xE6\xA3\x89\xE8\x8A\xB1\xE8\xB7\xAF)\342\220\237\xE7\xA2\xA7\xE6\xB5\xB7\xE8\x97\x8D\xE5\xA4\xA9\342\220\237120",
        "12\342\220\237KMB\342\220\237\xE6\xB5\xB7\xE9\xBA\x97\xE9\x82\xA8\342\220\237\xE7\xA2\xA7\xE6\xB5\xB7\xE8\x97\x8D\xE5\xA4\xA9\342\220\237260",
        "1\342\220\237CTB\342\220\237\xE4\xB8\xAD\xE7\x92\xB0\342\220\237\xE4\xBA\xA4\xE6\x98\x93\xE5\xBB%A3\xE5\xA0\xB4\342\220\237410",
        "BAD_ROW",
        "101M\342\220\237GMB\342\220\237\xE6\x97\xBA\xE5\x9C%B0\342\220\237\xE7\xAB\x99\xE9%A0\xAD\342\220\23799999999"
    };
    return buildHome(m, rows);
}

int main() {
    // A — 建構／資料誠實
    Model m = sample();
    ok(m.page == Page::HOME, "A1 initial page HOME");
    ok(m.cards.size() == 4, "A2 4 valid rows, 1 malformed skipped");
    ok(!m.loading && m.status.find("4 routes") != std::string::npos, "A3 status shows real count");
    ok(m.status.find("1 malformed") != std::string::npos, "A4 malformed row honestly reported");
    ok(m.cards[0].route == "936" && m.cards[0].company == "KMB", "A5 ASCII fields parsed");
    ok(m.cards[0].dest.find("\xE9\x8A\x95") != std::string::npos, "A6 Chinese original preserved");
    ok(m.cards[0].stop == "\xE7\xA2\xA7\xE6\xB5\xB7\xE8\x97\x8D\xE5\xA4\xA9", "A7 stop preserved");
    ok(m.cards[0].distanceM == 120, "A8 distance parsed");
    ok(m.cards[3].distanceM == -1, "A9 implausible distance rejected");
    for (const auto& c : m.cards)
        for (int k = 0; k < 3; ++k) ok(c.eta[k] == -1, "A10 eta NEVER fabricated");

    Model empty = buildHome(initialModel(1080, 1920, 420), {});
    ok(empty.cards.empty(), "A11 empty input -> no cards");
    ok(empty.status.find("WAITING") != std::string::npos, "A12 empty -> honest waiting state");

    // B — layout
    auto d = layout(m);
    ok(!d.empty(), "B1 layout non-empty");
    int rects = 0, texts = 0, nonAscii = 0;
    for (const auto& c : d) {
        ok(std::isfinite(c.x) && std::isfinite(c.y) && std::isfinite(c.w) && std::isfinite(c.h),
           "B2 finite coords");
        if (c.kind == DrawKind::RECT) ++rects;
        if (c.kind == DrawKind::TEXT) { ++texts; if (!c.ascii) ++nonAscii; }
    }
    ok(rects >= 2 + 4, "B3 background+header+4 cards");
    ok(texts > 20, "B4 text commands emitted");
    ok(nonAscii >= 8, "B5 Chinese originals kept as non-ASCII commands, not dropped");
    ok(d[0].color == 0xFFF2F2F2, "B6 page background first");

    const float hdr = dp(m, 56.f), stat = dp(m, 24.f), nav = dp(m, 56.f);
    const float navY = 1920.f - nav - dp(m, 12.f);
    bool navFound = false;
    for (const auto& c : d)
        if (c.kind == DrawKind::RECT && std::fabs(c.y - navY) < 1.f && c.color == 0xFF2B2B2B)
            navFound = true;
    ok(navFound, "B7 nav pill at bottom, 56dp");

    // C — hit test
    const float pillW = std::min(1080.f - 2.f * dp(m, 12.f), dp(m, 520.f));
    const float pillX = (1080.f - pillW) / 2.f;
    const float cell = pillW / 6.f;
    for (int i = 0; i < 6; ++i) {
        Action a = hitTest(m, pillX + cell * i + cell / 2.f, navY + nav / 2.f, false, 0.f);
        ok(a.kind == ActionKind::SWITCH_TAB && a.index == i, "C1 nav hit " + std::to_string(i));
    }
    Action card = hitTest(m, dp(m, 200.f), hdr + stat + dp(m, 88.f) * 1.5f, false, 0.f);
    ok(card.kind == ActionKind::OPEN_DETAIL && card.index == 1 && card.route == "12",
       "C2 card hit -> detail with real route");
    Action none = hitTest(m, 0.f, 0.f, false, 0.f);
    ok(none.kind == ActionKind::NONE, "C3 header is not clickable");
    Action sc = hitTest(m, 0.f, 0.f, true, 40.f);
    ok(sc.kind == ActionKind::SCROLL && sc.index == 40, "C4 scroll event");

    // D — reduce / scroll clamp
    Model r = reduce(m, Action{ActionKind::SWITCH_TAB, 4, ""});
    ok(r.page == Page::FLIGHTS && r.scrollY == 0, "D1 tab switch");
    ok(layout(r).size() > 5, "D2 scheduled page still renders (no blank screen)");
    r = reduce(m, card);
    ok(r.page == Page::DETAIL && r.detailIndex == 1, "D3 detail page");
    ok(layout(r).size() > 5, "D4 detail renders");
    Model big = m;
    for (int i = 0; i < 60; ++i) big.cards.push_back(m.cards[0]);
    ok(maxScrollPx(big) > 0, "D5 scrollable when many cards");
    Model down = reduce(big, Action{ActionKind::SCROLL, -99999, ""});
    ok(down.scrollY == maxScrollPx(big), "D6 scroll clamped at max");
    Model up = reduce(big, Action{ActionKind::SCROLL, 99999, ""});
    ok(up.scrollY == 0, "D7 scroll clamped at 0");
    ok(maxScrollPx(m) == 0, "D8 short list not scrollable");

    // E — 版本／頁籤契約
    ok(kTabCount == 6, "E1 six tabs");
    for (int i = 0; i < 6; ++i) ok(pageForTab(i) != Page::DETAIL, "E2 tab never jumps to detail");
    ok(std::string(pageTag(Page::HOME)) == "HOME", "E3 page tag");
    ok(std::string(tabLabel(5)) == "ABOUT", "E4 tab label ASCII");

    std::cout << "hketa_ui_core_test OK: " << g_ok << " assertions, " << g_fail << " FAIL\n";
    return g_fail ? 1 : 0;
}
