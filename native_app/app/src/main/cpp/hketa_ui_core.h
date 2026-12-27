// HKETA_CPP_UI_PHASE1 — 純 C++17 自繪 UI 決策層。
//
// 零 Android header、零 JNI、零 Java/Kotlin、零第三方庫。
// Android 平台層（hketa_ui_platform_android.cpp）只負責：
//   ANativeActivity 生命週期 / EGL+GLES2 / touch 事件 / 執行 DrawCmd。
// 「畫咩、點排、撳邊度去邊頁」全部喺呢個檔決定，可以本機 g++ -Werror 真跑。
//
// 如實：第一期只做主頁（附近路線）＋六粒導航；其餘頁面係 roadmap 排程。
#ifndef HKETA_UI_CORE_H
#define HKETA_UI_CORE_H

#include <cstdint>
#include <string>
#include <vector>

namespace hketa {
namespace ui {

// 六粒導航 ＋ 兩個由卡片／設定進入嘅頁。
enum class Page : int {
    HOME = 0, SEARCH, CROSSING, SNAPSHOT, FLIGHTS, ABOUT, DETAIL, SETTINGS
};
constexpr int kTabCount = 6;

const char* pageTag(Page p);
const char* tabLabel(int i);
Page pageForTab(int i);

enum class ActionKind : int { NONE = 0, OPEN_DETAIL, SWITCH_TAB, SCROLL, OPEN_SETTINGS };

struct Action {
    ActionKind kind = ActionKind::NONE;
    int index = -1;
    std::string route;
};

// 一張附近路線卡。中文原文完整保留（dest/stop），唔掉資料。
// eta[i] == -1 代表「官方未回報／冇班次」，renderer 畫「—」，絕不捏造分鐘。
struct Card {
    std::string route;
    std::string company;
    std::string dest;
    std::string stop;
    int eta[3] = {-1, -1, -1};
    int distanceM = -1;
};

struct Model {
    Page page = Page::HOME;
    int widthPx = 1080;
    int heightPx = 1920;
    int densityDpi = 420;
    int scrollY = 0;
    bool loading = true;
    std::string status;
    std::vector<Card> cards;
    int detailIndex = -1;
};

enum class DrawKind : int { RECT = 0, TEXT = 1, LINE = 2 };

struct DrawCmd {
    DrawKind kind = DrawKind::RECT;
    float x = 0.f, y = 0.f, w = 0.f, h = 0.f;
    std::uint32_t color = 0xFF000000;  // 0xAABBGGRR 唔重要，平台層同一轉換
    std::string text;
    float textPx = 0.f;
    bool ascii = true;  // false = 含非 ASCII，第一期 renderer 以方框標示
};

// dp → px，160 dpi 為基準。
float dp(const Model& m, float v);
int contentHeightPx(const Model& m);
int viewportHeightPx(const Model& m);
int maxScrollPx(const Model& m);

Model initialModel(int widthPx, int heightPx, int densityDpi);

// packed row: route␟company␟dest␟stop␟distanceM
// 錯誤／缺欄位一律跳過並記入 status，唔補假資料。
Model buildHome(const Model& base, const std::vector<std::string>& packedRows);

std::vector<DrawCmd> layout(const Model& m);
Action hitTest(const Model& m, float x, float y, bool isScroll, float dy);
Model reduce(Model m, const Action& a);

}  // namespace ui
}  // namespace hketa

#endif  // HKETA_UI_CORE_H
