#include "hketa_ui_core.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace hketa {
namespace ui {
namespace {

const std::uint32_t kBrand = 0xFF2A23D2;      // #D2232A（平台層同一 RGBA 轉換）
const std::uint32_t kCardBg = 0xFFFFFFFF;
const std::uint32_t kPageBg = 0xFFF2F2F2;
const std::uint32_t kText = 0xFF000000;
const std::uint32_t kMuted = 0xFF666666;
const std::uint32_t kBlue = 0xFFFFA000;       // 分鐘數字（藍）
const std::uint32_t kNav = 0xFF2B2B2B;        // 深灰黑藥丸
const std::uint32_t kNavOn = 0xFFFFA000;

bool isAscii(const std::string& s) {
    for (unsigned char c : s) if (c > 127) return false;
    return true;
}

std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    // ␟ = U+241F -> UTF-8 E2 90 9F
    for (std::size_t i = 0; i < s.size();) {
        if (i + 2 < s.size() &&
            static_cast<unsigned char>(s[i]) == 0xE2 &&
            static_cast<unsigned char>(s[i + 1]) == 0x90 &&
            static_cast<unsigned char>(s[i + 2]) == 0x9F) {
            out.push_back(cur); cur.clear(); i += 3;
        } else {
            cur.push_back(s[i++]);
        }
    }
    out.push_back(cur);
    return out;
}

void rect(std::vector<DrawCmd>& v, float x, float y, float w, float h, std::uint32_t c) {
    DrawCmd d; d.kind = DrawKind::RECT; d.x = x; d.y = y; d.w = w; d.h = h; d.color = c;
    v.push_back(d);
}
void text(std::vector<DrawCmd>& v, float x, float y, const std::string& s,
          float px, std::uint32_t c) {
    DrawCmd d; d.kind = DrawKind::TEXT; d.x = x; d.y = y; d.textPx = px;
    d.color = c; d.text = s; d.ascii = isAscii(s);
    v.push_back(d);
}

}  // namespace

const char* pageTag(Page p) {
    switch (p) {
        case Page::HOME: return "HOME";
        case Page::SEARCH: return "SEARCH";
        case Page::CROSSING: return "CROSSING";
        case Page::SNAPSHOT: return "SNAPSHOT";
        case Page::FLIGHTS: return "FLIGHTS";
        case Page::ABOUT: return "ABOUT";
        case Page::DETAIL: return "DETAIL";
        case Page::SETTINGS: return "SETTINGS";
    }
    return "HOME";
}

const char* tabLabel(int i) {
    static const char* k[] = {"HOME", "SEARCH", "CROSS", "SNAP", "FLIGHT", "ABOUT"};
    return (i >= 0 && i < kTabCount) ? k[i] : "HOME";
}

Page pageForTab(int i) {
    static const Page k[] = {Page::HOME, Page::SEARCH, Page::CROSSING,
                             Page::SNAPSHOT, Page::FLIGHTS, Page::ABOUT};
    return (i >= 0 && i < kTabCount) ? k[i] : Page::HOME;
}

float dp(const Model& m, float v) {
    return v * static_cast<float>(m.densityDpi) / 160.f;
}

int viewportHeightPx(const Model& m) {
    // header 56dp + status 24dp + nav 56dp + nav 底距 12dp
    return std::max(1, m.heightPx - static_cast<int>(dp(m, 56 + 24 + 56 + 12)));
}

int contentHeightPx(const Model& m) {
    return std::max(0, static_cast<int>(m.cards.size()) * static_cast<int>(dp(m, 88)));
}

int maxScrollPx(const Model& m) {
    return std::max(0, contentHeightPx(m) - viewportHeightPx(m));
}

Model initialModel(int widthPx, int heightPx, int densityDpi) {
    Model m;
    m.widthPx = std::max(1, widthPx);
    m.heightPx = std::max(1, heightPx);
    m.densityDpi = std::max(1, densityDpi);
    m.page = Page::HOME;
    m.loading = true;
    m.status = "LOADING / official catalogue pending";
    return m;
}

Model buildHome(const Model& base, const std::vector<std::string>& packedRows) {
    Model m = base;
    m.cards.clear();
    int bad = 0;
    for (const auto& row : packedRows) {
        const auto f = split(row);
        if (f.size() < 4 || f[0].empty() || f[1].empty()) { ++bad; continue; }
        Card c;
        c.route = f[0];
        c.company = f[1];
        c.dest = f[2];
        c.stop = f.size() > 3 ? f[3] : "";
        if (f.size() > 4) {
            char* end = nullptr;
            long v = std::strtol(f[4].c_str(), &end, 10);
            if (end && *end == 0 && v >= 0 && v < 1000000) c.distanceM = static_cast<int>(v);
        }
        // ETA 刻意唔喺呢度填：必須由官方即時 API 回報，缺就 -1（畫「—」）。
        m.cards.push_back(c);
    }
    std::ostringstream s;
    s << m.cards.size() << " routes";
    if (bad > 0) s << " / " << bad << " malformed rows skipped";
    if (m.cards.empty()) s << " / WAITING FOR OFFICIAL DATA";
    m.status = s.str();
    m.loading = false;
    m.scrollY = std::min(m.scrollY, maxScrollPx(m));
    return m;
}

std::vector<DrawCmd> layout(const Model& m) {
    std::vector<DrawCmd> out;
    const float hdr = dp(m, 56.f);
    const float stat = dp(m, 24.f);
    const float nav = dp(m, 56.f);
    const float cardH = dp(m, 88.f);
    const float pad = dp(m, 12.f);
    const float W = static_cast<float>(m.widthPx);

    // 頁底、紅色標頭
    rect(out, 0.f, 0.f, W, static_cast<float>(m.heightPx), kPageBg);
    rect(out, 0.f, 0.f, W, hdr, kBrand);
    text(out, pad, hdr * 0.28f, "HK ETA", hdr * 0.42f, 0xFFFFFFFF);
    text(out, W - dp(m, 120.f), hdr * 0.38f, pageTag(m.page), hdr * 0.24f, 0xFFFFFFFF);

    // 狀態列：如實顯示載入／筆數／壞行，唔扮有 ETA
    text(out, pad, hdr + stat * 0.25f, m.status, stat * 0.55f, kMuted);

    const float top = hdr + stat;
    const int viewH = viewportHeightPx(m);
    const float sy = static_cast<float>(m.scrollY);

    if (m.page == Page::HOME) {
        for (std::size_t i = 0; i < m.cards.size(); ++i) {
            const float y = top + static_cast<float>(i) * cardH - sy;
            if (y + cardH < top || y > top + viewH) continue;
            const Card& c = m.cards[i];
            rect(out, pad, y, W - 2.f * pad, cardH - dp(m, 6.f), kCardBg);
            // 路線號（ASCII，第一期 renderer 可直接畫）
            text(out, pad + dp(m, 10.f), y + cardH * 0.18f, c.route, cardH * 0.34f, kText);
            // 公司（ASCII）
            text(out, pad + dp(m, 10.f), y + cardH * 0.62f, c.company, cardH * 0.16f, kMuted);
            // 中文原文保留喺 DrawCmd；ascii=false 時第一期 renderer 畫方框標示待字型 atlas
            text(out, W * 0.32f, y + cardH * 0.20f, c.dest, cardH * 0.20f, kText);
            text(out, W * 0.32f, y + cardH * 0.60f, c.stop, cardH * 0.16f, kMuted);
            // 三班次：-1 一律「-」，零捏造
            for (int k = 0; k < 3; ++k) {
                std::string v = c.eta[k] < 0 ? "-" : std::to_string(c.eta[k]);
                text(out, W - dp(m, 34.f) * (3.f - k) - pad,
                     y + cardH * 0.30f, v, cardH * 0.26f, kBlue);
            }
            if (c.distanceM >= 0) {
                text(out, W - dp(m, 70.f), y + cardH * 0.68f,
                     std::to_string(c.distanceM) + "m", cardH * 0.14f, kMuted);
            }
        }
        if (m.cards.empty()) {
            text(out, pad, top + dp(m, 30.f), "NO DATA", dp(m, 20.f), kMuted);
        }
    } else if (m.page == Page::DETAIL && m.detailIndex >= 0 &&
               static_cast<std::size_t>(m.detailIndex) < m.cards.size()) {
        const Card& c = m.cards[static_cast<std::size_t>(m.detailIndex)];
        rect(out, pad, top + dp(m, 12.f), W - 2.f * pad, dp(m, 120.f), kCardBg);
        text(out, pad + dp(m, 12.f), top + dp(m, 30.f), c.route, dp(m, 40.f), kText);
        text(out, pad + dp(m, 12.f), top + dp(m, 84.f), c.company, dp(m, 16.f), kMuted);
        text(out, W * 0.35f, top + dp(m, 40.f), c.dest, dp(m, 20.f), kText);
    } else {
        // 其餘頁：第一期只顯示頁籤同「排程中」，唔扮已完成
        text(out, pad, top + dp(m, 30.f), std::string(pageTag(m.page)) + " / PHASE SCHEDULED",
             dp(m, 18.f), kMuted);
    }

    // 底部深灰黑藥丸導航（56dp），六粒平均分
    const float navY = static_cast<float>(m.heightPx) - nav - dp(m, 12.f);
    const float pillW = std::min(W - 2.f * pad, dp(m, 520.f));
    const float pillX = (W - pillW) / 2.f;
    rect(out, pillX, navY, pillW, nav, kNav);
    const float cell = pillW / static_cast<float>(kTabCount);
    for (int i = 0; i < kTabCount; ++i) {
        const bool on = (m.page == pageForTab(i));
        text(out, pillX + cell * i + cell * 0.08f, navY + nav * 0.40f,
             tabLabel(i), nav * 0.24f, on ? kNavOn : 0xFFFFFFFF);
    }
    return out;
}

Action hitTest(const Model& m, float x, float y, bool isScroll, float dy) {
    Action a;
    if (isScroll) {
        a.kind = ActionKind::SCROLL;
        a.index = static_cast<int>(dy);
        return a;
    }
    const float nav = dp(m, 56.f);
    const float navY = static_cast<float>(m.heightPx) - nav - dp(m, 12.f);
    const float pad = dp(m, 12.f);
    if (y >= navY && y <= navY + nav) {
        const float pillW = std::min(static_cast<float>(m.widthPx) - 2.f * pad, dp(m, 520.f));
        const float pillX = (static_cast<float>(m.widthPx) - pillW) / 2.f;
        if (x >= pillX && x <= pillX + pillW) {
            int i = static_cast<int>((x - pillX) / (pillW / static_cast<float>(kTabCount)));
            i = std::max(0, std::min(kTabCount - 1, i));
            a.kind = ActionKind::SWITCH_TAB; a.index = i;
            return a;
        }
    }
    if (m.page == Page::HOME) {
        const float top = dp(m, 56.f) + dp(m, 24.f);
        const float cardH = dp(m, 88.f);
        const float rel = y - top + static_cast<float>(m.scrollY);
        if (rel >= 0) {
            int i = static_cast<int>(rel / cardH);
            if (i >= 0 && static_cast<std::size_t>(i) < m.cards.size()) {
                a.kind = ActionKind::OPEN_DETAIL;
                a.index = i;
                a.route = m.cards[static_cast<std::size_t>(i)].route;
                return a;
            }
        }
    }
    return a;  // NONE
}

Model reduce(Model m, const Action& a) {
    switch (a.kind) {
        case ActionKind::SCROLL:
            m.scrollY = std::max(0, std::min(maxScrollPx(m), m.scrollY - a.index));
            break;
        case ActionKind::SWITCH_TAB:
            m.page = pageForTab(a.index);
            m.scrollY = 0;
            if (m.page != Page::HOME) m.detailIndex = -1;
            break;
        case ActionKind::OPEN_DETAIL:
            if (a.index >= 0 && static_cast<std::size_t>(a.index) < m.cards.size()) {
                m.page = Page::DETAIL;
                m.detailIndex = a.index;
                m.scrollY = 0;
            }
            break;
        case ActionKind::OPEN_SETTINGS:
            m.page = Page::SETTINGS; m.scrollY = 0; break;
        case ActionKind::NONE:
        default: break;
    }
    return m;
}

}  // namespace ui
}  // namespace hketa
