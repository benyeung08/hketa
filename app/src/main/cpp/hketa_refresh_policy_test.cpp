// REFRESH_LOAD_POLICY harness — g++ -std=c++17 -Wall -Wextra -Werror 真跑。
// 同時用 std::filesystem 審 CMake / workflow / 三語字串檔，防止 drift。
#include "hketa_refresh_policy.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace fs = std::filesystem;
using hketa::refreshpolicy::Action;

static int n = 0;
static void ok(bool c, const char* label) {
    if (!c) {
        std::cerr << "FAIL: " << label << "\n";
        std::exit(1);
    }
    ++n;
}

static std::string readFile(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

int main(int argc, char** argv) {
    const std::string root = argc > 1 ? argv[1] : ".";
    using namespace hketa::refreshpolicy;

    // --- A. 官方 cache-control 對齊 ---
    ok(revalidateIntervalSec(2) == 300, "V2 s-maxage=300");
    ok(revalidateIntervalSec(1) == 60, "V1 s-maxage=60");
    ok(revalidateIntervalSec(0) == 300, "unknown generation conservative");
    ok(revalidateIntervalSec(9) == 300, "future generation conservative");
    ok(revalidateIntervalSec(2) != revalidateIntervalSec(1), "兩代唔可混用");

    // --- B. 三語英文复用（實打三份 CONTENT_EN 完全一致） ---
    const std::string en = "Part of the lanes of Tsuen Wan Road (Tsim Sha Tsui bound)";
    ok(reuseEnglishPayload(en, en), "tc/en CONTENT_EN 相同可复用");
    ok(!reuseEnglishPayload(en, en + " near Chun Shek"), "內容唔同唔可复用");
    ok(!reuseEnglishPayload("", ""), "空內容唔可复用");
    ok(!reuseEnglishPayload(en, ""), "缺一份唔可复用");

    // --- C. timeout 預算：封頂，唔會超過既有 15 s base ---
    ok(timeoutBudgetMs(3535, 15000) == 8000, "細檔 8 s");
    ok(timeoutBudgetMs(100 * 1024, 15000) == 10000, "100 KiB 中檔 10 s");
    ok(timeoutBudgetMs(764465, 15000) == 10000, "STOP_GMB 764 KB 10 s");
    ok(timeoutBudgetMs(1657823, 15000) == 12000, "ROUTE_BUS 1.6 MB 12 s");
    ok(timeoutBudgetMs(5312400, 15000) == 12000, "RSTOP_GMB 5.3 MB 12 s");
    ok(timeoutBudgetMs(1657823, 7000) == 7000, "base 較細時尊重 base");
    ok(timeoutBudgetMs(0, 0) == 0, "base=0 直接 0");
    ok(timeoutBudgetMs(1657823, 15000) < 27000, "唔會等到實打 27–43 s timeout");

    // --- D. 總預算 / 降級 ---
    ok(totalBudgetMs() == 60000, "串行總預算 60 s");
    ok(withinBudget(0, totalBudgetMs()), "未開始可跑");
    ok(withinBudget(59999, totalBudgetMs()), "59.999 s 仍可跑");
    ok(!withinBudget(60000, totalBudgetMs()), "到 60 s 即停");
    ok(!withinBudget(-1, totalBudgetMs()), "負數視為失效");
    ok(!withinBudget(0, 0), "零預算即停");
    ok(onFailure(true, false, 1) == Action::STALE, "有 cache → stale");
    ok(onFailure(true, true, 3) == Action::STALE, "cache 優先於 optional");
    ok(onFailure(false, true, 1) == Action::SKIP, "選用來源跳過");
    ok(onFailure(false, false, 1) == Action::RETRY, "第一次重試");
    ok(onFailure(false, false, 2) == Action::RETRY, "第二次重試");
    ok(onFailure(false, false, 3) == Action::ABORT, "第三次放棄");
    ok(backoffMs(1) == 15000 && backoffMs(2) == 30000 && backoffMs(3) == 60000,
       "15/30/60 s 退避");
    ok(backoffMs(99) == 60000, "退避封頂");

    // --- E. 並行只食 RAM，唔食螢幕；JNI 未驗一律串行 ---
    ok(parallelism(32, false) == 1, "低 RAM 直板串行");
    ok(parallelism(256, false) == 1, "平板都唔因大屏開並發");
    ok(parallelism(1024, false) == 1, "高 RAM 大屏仍串行");
    ok(parallelism(32, true) == 1, "OpenSSL 低 RAM 仍串行");
    ok(parallelism(128, true) == 2, "OpenSSL 中 RAM 2");
    ok(parallelism(256, true) == 4, "OpenSSL 高 RAM 4");
    ok(serveCacheFirst(true), "有 cache 即渲染");
    ok(!serveCacheFirst(false), "無 cache 要等網絡");
    ok(smallFirst(3535, 1657823), "細檔先");
    ok(!smallFirst(1657823, 3535), "大檔唔插隊");

    // --- F. 靜態 drift 檢查（針對本輪實錯） ---
    const std::string enXml =
        readFile(root + "/app/src/main/res/values-en/strings.xml");
    ok(enXml.find("{str}") == std::string::npos, "values-en 無 {str}");
    ok(enXml.find("name=\"nav_glass_hint\" formatted=\"false\"") !=
           std::string::npos,
       "nav_glass_hint 有 formatted=false（含 % 唔炸 AAPT2）");
    ok(enXml.find("name=\"about_notes_title\"") != std::string::npos,
       "about_notes_title 在");
    ok(enXml.find("name=\"search_cat_resident\"") != std::string::npos,
       "search_cat_resident 在");

    const std::string cmake = readFile(root + "/app/src/main/cpp/CMakeLists.txt");
    ok(cmake.find("max-page-size=16384") != std::string::npos,
       "CMake 有 max-page-size 16 KB");
    ok(cmake.find("common-page-size=16384") != std::string::npos,
       "CMake 有 common-page-size 16 KB（本輪補）");

    const std::string wf = readFile(root + "/.github/workflows/build-apk.yml");
    ok(wf.find("CI_SUPPLY_CHAIN_GUARD") != std::string::npos,
       "workflow 有 PR guard 標記");
    const char* guarded[] = {
        "HKETA_CXX_SELFHEAL (uploaded C++ replaces stale Java/.kt)",
        "Normalize uploaded tree (web-upload friendly)",
        "HKETA_ALWAYS_REPAIR (embedded contract, upload-independent)",
        "HKETA_VALUES_EN_GUARD (unconditional rewrite)",
        "Repair content drift (asset + stale root .kt)",
        "Sanitize stray uploaded res XML",
    };
    for (const char* name : guarded) {
        const std::string marker = std::string("- name: ") + name;
        size_t p = wf.find(marker);
        ok(p != std::string::npos, name);
        if (p == std::string::npos) continue;
        size_t e = wf.find("\n      - name:", p);
        std::string block = wf.substr(p, e == std::string::npos ? 400 : e - p);
        ok(block.find("if: github.event_name != 'pull_request'") !=
               std::string::npos,
           "PR guard on step");
    }
    ok(std::filesystem::exists(
           root + "/app/src/main/cpp/hketa_refresh_policy.cpp"),
       "policy cpp 在包內");

    std::cout << "hketa_refresh_policy OK: " << n << " assertions\n";
    return 0;
}
