// KOTLIN_CONTRACT_20261209 — 用 g++ -Werror 真跑，審住第一次真
// compileReleaseKotlin / mergeReleaseResources 揭露出嘅全部結構性錯誤。
// 純 C++17（std::filesystem / string / vector / regex），零 Android / JNI / 第三方。
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
static int assertions = 0;
static void ck(bool ok, const std::string& what) {
    ++assertions;
    if (!ok) { std::cerr << "FAIL: " << what << "\n"; std::exit(1); }
}
static std::string rd(const fs::path& p) {
    std::ifstream f(p); std::stringstream ss; ss << f.rdbuf(); return ss.str();
}
static bool has(const fs::path& p) { std::error_code e; return fs::exists(p, e); }
static bool hex(char c) { return (c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F'); }
static bool badUnicodeEscape(const std::string& s) {
    for (size_t i=0; i+1<s.size(); ++i)
        if (s[i]=='\\' && s[i+1]=='u') {
            if (i+6>s.size()) return true;
            for (int j=0;j<4;++j) if (!hex(s[i+2+j])) return true;
        }
    return false;
}
// 逐個 data class 之後搵 constructor block 內嘅 nullable String
static bool dataClassNullableString(const std::string& k) {
    size_t p=0;
    while ((p=k.find("data class ",p)) != std::string::npos) {
        size_t open=k.find('(',p);
        if (open==std::string::npos) break;
        size_t end=k.find("companion object",open);
        size_t stop=k.find("\n    }",open);
        if (end==std::string::npos) end=open+2000;
        if (stop!=std::string::npos && stop<end) end=stop;
        if (k.substr(open,end-open).find(": String?") != std::string::npos) return true;
        p=open+1;
    }
    return false;
}

int main(int argc, char** argv) {
    fs::path root = argc > 1 ? argv[1] : ".";
    fs::path res  = root / "app/src/main/res";
    fs::path ui   = root / "app/src/main/java/hk/eta/app/ui";
    fs::path cpp  = root / "app/src/main/cpp";
    fs::path api  = root / "app/src/main/java/hk/eta/app/api";

    // ---- A. AAPT2 / mergeReleaseResources ----
    for (const char* f : {"values", "values-en", "values-zh-rCN"}) {
        fs::path p = res / f / "strings.xml";
        ck(has(p), std::string("A1 missing ") + f + "/strings.xml");
        std::string s = rd(p);
        ck(s.find("{str}") == std::string::npos, std::string("A2 literal {str} in ") + f);
        ck(!badUnicodeEscape(s), std::string("A3 invalid unicode escape in ") + f);
    }
    std::string en = rd(res / "values-en/strings.xml");
    ck(en.find("<string name=\"nav_glass_hint\" formatted=\"false\">") != std::string::npos,
       "A5 values-en nav_glass_hint must declare formatted=\"false\" (3 literal % signs)");
    ck(en.find("<string name=\"about_notes_title\">") != std::string::npos
       && en.find("What's new in v1.0.5") != std::string::npos,
       "A6 values-en about_notes_title real content (not {str})");
    ck(en.find("<string name=\"circular_name_hint\">Circular") != std::string::npos,
       "A7 values-en circular_name_hint real content");
    ck(en.find("<string name=\"search_cat_resident\">Residents") != std::string::npos,
       "A8 values-en search_cat_resident real content");

    // ---- B. Kotlin nested block comment trap ----
    std::string ext = rd(ui / "L10nExt.kt");
    ck(ext.find("var TextView.l10nText: CharSequence?") != std::string::npos,
       "B1 L10nExt declares l10nText extension property");
    ck(ext.find("ui/*.kt") == std::string::npos,
       "B2 L10nExt comment must NOT contain ui/*.kt — Kotlin nests /* comments, "
       "which swallowed the whole file and caused 138 'Unresolved reference: l10nText'");
    // 全量 ui/*.kt 掃描：註釋行內唔可以再出現 /*
    int kt_files = 0;
    for (auto& e : fs::directory_iterator(ui)) {
        if (e.path().extension() != ".kt") continue;
        ++kt_files;
        std::istringstream is(rd(e.path())); std::string line;
        while (std::getline(is, line)) {
            std::string t = line;
            size_t p = t.find_first_not_of(" \t");
            if (p == std::string::npos || t[p] != '*') continue;
            ck(t.find("/*") == std::string::npos,
               "B3 nested /* inside KDoc: " + e.path().filename().string());
        }
    }
    ck(kt_files == 45, "B4 exactly 45 ui/*.kt files (got " + std::to_string(kt_files) + ")");

    // ---- C. delegate shell contracts ----
    std::string k = rd(ui / "HketaApi.kt");
    ck(k.find("package hk.eta.app.api") != std::string::npos, "C1 HketaApi package");
    ck(k.find("fun postJson(url: String, body: String): String") != std::string::npos,
       "C2 postJson signature preserved (checker needle)");
    ck(k.find("fun get(url: String, vararg extra: Any)") != std::string::npos,
       "C3 HttpJson.get signature preserved");
    ck(k.find("operator fun invoke(): EtaRepository") != std::string::npos,
       "C4 EtaRepository invoke preserved");
    ck(k.find("fun styleLabel(company: String, route: String?)") != std::string::npos,
       "C5 CircularRoutes.styleLabel accepts 2 args (UI calls with company + route)");

    // GithubInstallStats 區塊唔可以再引用 RouteSearch.Result
    size_t gs = k.find("// ===== GithubInstallStats.kt =====");
    size_t ge = k.find("// ===== GmbCircularEta.kt =====", gs);
    ck(gs != std::string::npos && ge != std::string::npos, "C6 GithubInstallStats section");
    std::string g = k.substr(gs, ge - gs);
    ck(g.find("RouteSearch.Result") == std::string::npos,
       "C7 GithubInstallStats must return its OWN Result, not RouteSearch.Result");
    ck(g.find(": Result = HketaCodec.native<Result>") != std::string::npos,
       "C8 GithubInstallStats failure/cached/parseReleases return Result");

    // RouteSearch.Result 必須係真正嘅路線結果（唔係抄 Github 統計）
    size_t rs = k.find("// ===== RouteSearch.kt =====");
    size_t re = k.find("// ===== TimeUtils.kt =====", rs);
    std::string r = k.substr(rs, re - rs);
    for (const char* fld : {"val company: String", "val route: String", "val dest: String",
                            "val bound: String", "val serviceType: Int", "val note: String",
                            "val exact: Boolean", "val joint: Boolean", "val circular: Boolean",
                            "val style: String"}) {
        ck(r.find(fld) != std::string::npos, std::string("C9 RouteSearch.Result field ") + fld);
    }

    // data class 欄位唔可以再有 nullable String（UI 直接 .isNotEmpty()/.lowercase()）
    ck(!dataClassNullableString(k),
       "C10 nullable String? in data class -> 'Only safe calls on nullable receiver'");

    // ---- D. bad import ----
    std::string ab = rd(ui / "AboutAppPage.kt");
    ck(ab.find("import hk.eta.app.api.AppUpdatePrefs") == std::string::npos,
       "D1 AboutAppPage must NOT import AppUpdatePrefs from api (it lives in ui package)");
    ck(ab.find("AppUpdatePrefs.repo(activity)") != std::string::npos,
       "D2 AboutAppPage still uses AppUpdatePrefs (resolved from same package)");

    // ---- E. api/ 仍係 C++ only ----
    int api_cpp = 0, api_kt = 0, java = 0;
    if (has(api)) for (auto& e : fs::directory_iterator(api)) {
        if (e.path().extension() == ".cpp") ++api_cpp;
        if (e.path().extension() == ".kt") ++api_kt;
    }
    if (has(root / "app/src/main/java")) for (auto& e : fs::recursive_directory_iterator(root / "app/src/main/java")) {
        if (e.path().extension() == ".java") ++java;
    }
    ck(api_cpp == 25, "E1 api/ 25 .cpp (got " + std::to_string(api_cpp) + ")");
    ck(api_kt == 0,  "E2 api/ zero .kt");
    ck(java == 0,    "E3 zero .java app source");

    // ---- F. manifest / gradle unchanged ----
    ck(rd(root / "app/build.gradle.kts").find("versionName = \"1.0.5\"") != std::string::npos,
       "F1 versionName 1.0.5");
    ck(has(cpp / "hketa_vulkan_android.cpp"), "F2 Vulkan platform layer present");

    std::cout << "hketa_kotlin_contract OK: " << assertions
              << " assertions | AAPT2 strings + nested-comment + delegate-shell + nullability"
              << " | g++ -Werror\n";
    return 0;
}
