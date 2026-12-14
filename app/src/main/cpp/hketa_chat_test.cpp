// ONLINE_CHAT_CPP harness — g++ -std=c++17 -Wall -Wextra -Werror 真跑。
//
// A 段：hketa_chat.cpp 全部決策（URL 白名單、JSON 讀寫、100 條上限、
//       request body、reply 分類、本機模式唔偽造回覆）。
// B 段：用 C++ filesystem 直接審 ui/*.kt 同 CI，取代上一輪靠
//       Python 靜態對帳／Android stub 先驗證到嘅限制。
// 只用 C++17 標準庫，零 Android／JNI／第三方依賴。
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "hketa_chat.h"

namespace fs = std::filesystem;
static int passed = 0;
static void ok(bool c, const char* m) {
    if (!c) { std::printf("FAIL: %s\n", m); std::exit(1); }
    ++passed;
}
static std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s; s << f.rdbuf(); return s.str();
}
static bool has(const std::string& h, const std::string& n) {
    return h.find(n) != std::string::npos;
}
static int occurrences(const std::string& h, const std::string& n) {
    int c = 0; size_t p = 0;
    while ((p = h.find(n, p)) != std::string::npos) { ++c; p += n.size(); }
    return c;
}
static std::string call(const std::string& m,
                        std::initializer_list<std::string> a = {}) {
    return hketa::chat::invoke(m, std::vector<std::string>(a));
}

int main(int argc, char** argv) {
    const fs::path ROOT = argc > 1 ? fs::path(argv[1]) : fs::path(".");
    const fs::path CPP = ROOT / "app/src/main/cpp";
    const fs::path UI  = ROOT / "app/src/main/java/hk/eta/app/ui";
    const fs::path RES = ROOT / "app/src/main/res";

    // ================================================================ A ===
    // A1..A12 — HTTPS-only endpoint 白名單
    ok(hketa::chat::handles("validEndpoint"), "A1 handles 登記");
    ok(!hketa::chat::handles("noSuchMethod"), "A1b 未登記 method 唔受理");
    ok(call("validEndpoint", {"https://chat.example.com/api"}) == "1",
       "A2 正常 HTTPS 端點接受");
    ok(call("validEndpoint", {"https://chat.example.com:8443/api?x=1"}) == "1",
       "A3 帶 port／query 接受");
    ok(call("validEndpoint", {"http://chat.example.com"}) == "0",
       "A4 http cleartext 拒絕");
    ok(call("validEndpoint", {"https://user:pw@chat.example.com"}) == "0",
       "A5 @ userinfo 拒絕");
    ok(call("validEndpoint", {"https://chat example.com"}) == "0",
       "A6 空白拒絕");
    ok(call("validEndpoint", {"https://localhost"}) == "0",
       "A7 無 dot 嘅 host 拒絕");
    ok(call("validEndpoint", {"https://.example.com"}) == "0",
       "A8 前導 dot 拒絕");
    ok(call("validEndpoint", {"https://example.com."}) == "0",
       "A9 尾隨 dot 拒絕");
    ok(call("validEndpoint", {"https://example.com:abc"}) == "0",
       "A10 非數字 port 拒絕");
    ok(call("validEndpoint", {"https://" + std::string(600, 'a') + ".com"}) == "0",
       "A11 >512 字拒絕");
    ok(call("validEndpoint", {""}) == "0" &&
       call("sanitizeEndpoint", {"  https://a.example.com  "}) == "https://a.example.com",
       "A12 空白 trim／空值如實");

    // A13..A18 — 本機模式：絕不偽造對方回覆
    ok(call("mode", {""}) == "LOCAL", "A13 空端點 = LOCAL");
    ok(call("mode", {"https://a.example.com"}) == "ONLINE", "A14 有端點 = ONLINE");
    ok(call("decision", {""}) == "LOCAL", "A15 decision 本機模式");
    ok(call("decision", {"https://a.example.com"}) == "ONLINE", "A16 decision 線上");
    ok(call("statusKey", {""}) == "chat_status_offline", "A17 本機狀態 key");
    ok(call("offlineNoticeKey") == "chat_offline_notice",
       "A18 本機 notice key 由 C++ 出，唔生成 PEER 回覆");

    // A19..A24 — request body JSON marshalling（自己做 escaping）
    const std::string body = call("buildRequest", {"你好 \"世界\"\n第二行", "zh-Hant"});
    ok(has(body, "\"message\":"), "A19 body 有 message");
    ok(has(body, "\\\"世界\\\""), "A20 引號 escape");
    ok(has(body, "\\n"), "A21 換行 escape");
    ok(has(body, "\"lang\":\"zh-Hant\""), "A22 lang 原樣");
    ok(call("buildRequest", {"", "en"}) == "{\"message\":\"\",\"lang\":\"en\"}",
       "A23 空訊息都係合法 JSON");
    ok(has(call("buildRequest", {"a\u0001b", "tc"}), "\\u0001"),
       "A24 控制字元 escape");

    // A25..A34 — reply 分類（5 個 key／純文字／@ERR@／HTML／空）
    ok(call("replyKind", {"{\"reply\":\"收到\"}"}) == "OK", "A25 reply key");
    ok(call("replyText", {"{\"reply\":\"收到\"}"}) == "收到", "A26 reply 內容");
    for (const char* k : {"message", "text", "content", "answer"}) {
        std::string raw = std::string("{\"") + k + "\":\"ok\"}";
        ok(call("replyText", {raw}) == "ok", "A27 其餘 4 個 key");
    }
    ok(call("replyKind", {"純文字回覆"}) == "OK" &&
       call("replyText", {"純文字回覆"}) == "純文字回覆",
       "A31 純文字照登唔當錯誤");
    ok(call("replyKind", {"@ERR@HTTP 503 @ https://x"}) == "ERR",
       "A32 @ERR@ 分類");
    ok(call("replyText", {"@ERR@HTTP 503 @ https://x"}) == "HTTP 503 @ https://x",
       "A33 @ERR@ 內容如實");
    ok(call("replyKind", {"<html>200</html>"}) == "ERR", "A34 HTML-200 唔當成功");
    ok(call("replyKind", {"   "}) == "EMPTY" && call("replyText", {"   "}) == "",
       "A35 空回覆 = EMPTY");
    ok(call("replyKind", {"{\"reply\":\"\" , \"answer\":\"後備\"}"}) == "OK" &&
       call("replyText", {"{\"reply\":\"\" , \"answer\":\"後備\"}"}) == "後備",
       "A36 空首 key 落下一 key");

    // A37..A46 — history 讀寫／100 條上限／壞 JSON 容錯
    std::string hist = "";
    ok(call("historySize", {hist}) == "0", "A37 空歷史 = 0");
    hist = call("append", {hist, "0", "第一句", "1000"});
    ok(call("historySize", {hist}) == "1", "A38 append 後 1 條");
    ok(call("historyWho", {hist, "0"}) == "0" &&
       call("historyText", {hist, "0"}) == "第一句" &&
       call("historyAt", {hist, "0"}) == "1000",
       "A39 who/text/at 逐格由 C++ 讀");
    hist = call("append", {hist, "2", "有 \"引號\" 同\n換行", "2000"});
    ok(call("historyText", {hist, "1"}) == "有 \"引號\" 同\n換行",
       "A40 JSON round-trip 保留特殊字元");
    ok(call("historySize", {"[garbage"}) == "0", "A41 壞 JSON 容錯唔爆");
    ok(call("historySize", {"[{\"who\":9,\"text\":\"x\",\"at\":1}]"}) == "1" &&
       call("historyWho", {"[{\"who\":9,\"text\":\"x\",\"at\":1}]", "0"}) == "2",
       "A42 非法 who 夾到 SYSTEM");
    for (int i = 0; i < 130; ++i)
        hist = call("append", {hist, "1", "m" + std::to_string(i), std::to_string(3000 + i)});
    ok(call("historySize", {hist}) == "100", "A43 上限 100 條");
    ok(call("historyText", {hist, "0"}) == "m32" ||
       call("historyText", {hist, "0"}) == "m30" ||
       call("historyText", {hist, "0"}) == "m31",
       "A44 由最舊一條開始丟");
    ok(call("historyText", {hist, "99"}) == "m129", "A45 最新一條保留");
    ok(call("historyText", {hist, "999"}) == "", "A46 越界回空唔爆");

    // ================================================================ B ===
    // B 段：C++ 直接審 Kotlin glue 同 CI，唔再靠 Python／Android stub。
    const std::string prefs = slurp(UI / "ChatPrefs.kt");
    const std::string act   = slurp(UI / "ChatActivity.kt");
    const std::string chatCpp = slurp(CPP / "hketa_chat.cpp");
    const std::string native = slurp(CPP / "hketa_native.cpp");
    const std::string cmake  = slurp(CPP / "CMakeLists.txt");
    const std::string wf     = slurp(ROOT / ".github/workflows/build-apk.yml");

    ok(!prefs.empty() && !act.empty(), "B1 兩個 Kotlin glue 檔存在");
    ok(!has(prefs, "org.json") && !has(prefs, "JSONObject") &&
       !has(prefs, "JSONArray"), "B2 ChatPrefs 零 org.json");
    ok(!has(act, "org.json") && !has(act, "JSONObject") &&
       !has(act, ".put(\"message\""), "B3 ChatActivity 零 org.json／JSONObject");
    ok(has(prefs, "HketaNative.invoke(\"Chat\"") &&
       has(act, "HketaNative.invoke(\"Chat\""),
       "B4 兩檔都 delegate 去 C++ Chat 模組");
    ok(has(act, "HttpJson.postJson(endpoint, body)"),
       "B5 網絡仍交既有 BATCH 3 C++ transport");
    ok(has(act, "chat_offline_notice") && has(act, "本機模式"),
       "B6 本機模式如實標示唔偽造回覆");
    ok(has(chatCpp, "kMaxHistory = 100") && has(chatCpp, "https://") &&
       has(chatCpp, "@ERR@"), "B7 C++ 承載上限／白名單／錯誤決策");
    for (const char* m : {"validEndpoint", "buildRequest", "replyKind",
                          "replyText", "append", "historySize", "historyWho",
                          "historyText", "historyAt", "decision", "statusKey",
                          "offlineNoticeKey", "sanitizeEndpoint", "mode"}) {
        ok(has(chatCpp, std::string("\"") + m + "\"") && hketa::chat::handles(m),
           "B8 14 個 method 全部登記");
    }
    ok(has(native, "chat::invoke(method, args)") && has(native, "#include \"hketa_chat.h\""),
       "B22 native dispatch 接入 Chat");
    ok(has(cmake, "hketa_chat.cpp"), "B23 CMake 編入 libhketa.so");
    ok(has(wf, "HKETA_CHAT_CPP") && has(wf, "hketa_chat_test.cpp"),
       "B24 workflow 真跑 g++ -Werror harness");

    // B25..B28 — Kotlin 括號平衡（移除註釋／字串後）
    auto balanced = [](const std::string& s) {
        std::string t;
        bool inBlock = false, inLine = false, inStr = false;
        for (size_t i = 0; i < s.size(); ++i) {
            char c = s[i];
            char n = i + 1 < s.size() ? s[i + 1] : '\0';
            if (inLine) { if (c == '\n') { inLine = false; t += c; } continue; }
            if (inBlock) { if (c == '*' && n == '/') { inBlock = false; i++; } continue; }
            if (inStr) {
                if (c == '\\') { i++; continue; }
                if (c == '"') inStr = false;
                continue;
            }
            if (c == '/' && n == '/') { inLine = true; i++; continue; }
            if (c == '/' && n == '*') { inBlock = true; i++; continue; }
            if (c == '"') { inStr = true; continue; }
            t += c;
        }
        int b = 0, p = 0;
        for (char c : t) {
            if (c == '{') ++b; else if (c == '}') --b;
            else if (c == '(') ++p; else if (c == ')') --p;
            if (b < 0 || p < 0) return false;
        }
        return b == 0 && p == 0;
    };
    int ktCount = 0, ktOk = 0;
    for (const auto& e : fs::directory_iterator(UI)) {
        if (e.is_regular_file() && e.path().extension() == ".kt") {
            ++ktCount;
            if (balanced(slurp(e.path()))) ++ktOk;
        }
    }
    ok(ktCount == 45, "B25 ui/ 45 個 .kt");
    ok(ktOk == ktCount, "B26 全部 ui/*.kt 括號平衡");

    // B27..B30 — 三語對稱 + R.* 資源對帳（全部 C++ 真掃，唔靠 Python）
    auto nameChar = [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               (c >= '0' && c <= '9') || c == '_';
    };
    std::set<std::string> ids;
    for (const auto& e : fs::recursive_directory_iterator(RES)) {
        if (!e.is_regular_file()) continue;
        const std::string s = slurp(e.path());
        size_t p = 0;
        while ((p = s.find("@+id/", p)) != std::string::npos) {
            size_t q = p + 5;
            while (q < s.size() && nameChar(s[q])) ++q;
            ids.insert(s.substr(p + 5, q - (p + 5)));
            p = q;
        }
    }
    for (const char* d : {"drawable", "layout", "xml"}) {
        fs::path dir = RES / d;
        if (!fs::is_directory(dir)) continue;
        for (const auto& e : fs::directory_iterator(dir))
            if (e.is_regular_file()) ids.insert(e.path().stem().string());
    }
    for (const char* f : {"values", "values-en", "values-zh-rCN"}) {
        const std::string s = slurp(RES / f / "strings.xml");
        size_t p = 0;
        while ((p = s.find("<string name=\"", p)) != std::string::npos) {
            size_t q = p + 14;
            while (q < s.size() && nameChar(s[q])) ++q;
            ids.insert(s.substr(p + 14, q - (p + 14)));
            p = q;
        }
    }
    for (const char* f : {"colors.xml", "values-night/colors.xml"}) {
        const std::string s = slurp(RES / "values" / fs::path(f).filename().string());
        size_t p = 0;
        while ((p = s.find("<color name=\"", p)) != std::string::npos) {
            size_t q = p + 13;
            while (q < s.size() && nameChar(s[q])) ++q;
            ids.insert(s.substr(p + 13, q - (p + 13)));
            p = q;
        }
    }
    ok(ids.count("tabChat") == 1 && ids.count("chatMessages") == 1 &&
       ids.count("etChatEndpoint") == 1, "B27 C++ 掃到 3 個新 id");

    // 逐個 Kotlin 檔對 R.*；android.R.* 系統資源略過。
    int missingRefs = 0;
    for (const char* f : {"ChatActivity.kt", "ChatPrefs.kt",
                          "MainActivity.kt", "SettingsActivity.kt"}) {
        const std::string s = slurp(UI / f);
        for (const char* pre : {"R.id.", "R.string.", "R.drawable.",
                                "R.color.", "R.layout."}) {
            const std::string pat = std::string(pre);
            size_t p = 0;
            while ((p = s.find(pat, p)) != std::string::npos) {
                if (p >= 8 && s.compare(p - 8, 8, "android.") == 0) { p += pat.size(); continue; }
                size_t q = p + pat.size();
                while (q < s.size() && nameChar(s[q])) ++q;
                if (!ids.count(s.substr(p + pat.size(), q - (p + pat.size())))) ++missingRefs;
                p = q;
            }
        }
    }
    ok(missingRefs == 0, "B28 4 個 Kotlin 檔 R.* 資源 0 缺");

    // 三個 layout 嘅 @string / @drawable / @color 對帳
    int missingXml = 0;
    for (const char* f : {"activity_chat.xml", "activity_main.xml",
                          "activity_settings.xml"}) {
        const std::string s = slurp(RES / "layout" / f);
        for (const char* pre : {"@string/", "@drawable/", "@color/"}) {
            const std::string pat = std::string(pre);
            size_t p = 0;
            while ((p = s.find(pat, p)) != std::string::npos) {
                size_t q = p + pat.size();
                while (q < s.size() && nameChar(s[q])) ++q;
                if (!ids.count(s.substr(p + pat.size(), q - (p + pat.size())))) ++missingXml;
                p = q;
            }
        }
    }
    ok(missingXml == 0, "B29 3 個 layout XML 資源 0 缺");

    for (const char* f : {"values", "values-en", "values-zh-rCN"}) {
        const std::string s = slurp(RES / f / "strings.xml");
        ok(occurrences(s, "<string name=\"") == 366, "B30 三語 366:366:366");
    }
    ok(has(slurp(ROOT / "app/src/main/AndroidManifest.xml"), ".ui.ChatActivity"),
       "B33 ChatActivity 仍註冊");
    ok(occurrences(slurp(RES / "layout/activity_main.xml"), "@color/nav_tab_muted") == 6,
       "B34 玻璃欄 7 粒（1 active + 6 muted）");

    // SECURITY_ENDPOINT (2026-12-08)
    for (const char* u : {"https://chat.local/send", "https://svc.internal/api",
                          "https://a.test/x", "https://x.example/y",
                          "https://a..b.com/x", "https://127.0.0.1/x"}) {
        ok(hketa::chat::invoke("validEndpoint", {u}) == "0", "endpoint rejects internal host");
    }
    ok(hketa::chat::invoke("validEndpoint", {"https://api.example.com/v1/chat"}) == "1",
       "endpoint accepts normal public https host");

    std::printf("hketa_chat_test OK: %d assertions | "
                "ONLINE_CHAT_CPP pure C++17 | "
                "A decisions + B Kotlin/CI audit | g++ -Werror\n", passed);
    return 0;
}
