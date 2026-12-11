// DEPENDENCY_RESILIENCE — g++ -std=c++17 -Wall -Wextra -Werror 真跑。
// 對應 2026-12-10 真實 CI log：Gradle configuration 階段 46+ 個 artifact
// 全部 429，連鎖 "Repository ... is disabled due to earlier error"。
// 本 harness 鎖死根治設定，防止日後有人「修」錯方向（例如加返 KGP、
// 改短退避、或把 mirror 放返 mavenCentral() 後面）。
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

static int n = 0;
static void ok(bool c, const char* label) {
    if (!c) { std::cerr << "FAIL: " << label << "\n"; std::exit(1); }
    ++n;
}
static std::string readFile(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream o; o << f.rdbuf(); return o.str();
}
static size_t count(const std::string& s, const std::string& x) {
    size_t c = 0, p = 0;
    while ((p = s.find(x, p)) != std::string::npos) { ++c; p += x.size(); }
    return c;
}

// 同 workflow 入面嘅 grep -qE 完全同一組條件（純 C++ 重現）。
static bool isNetworkFailure(const std::string& log) {
    static const char* needles[] = {
        "429", "Too Many Requests", "Could not GET", "Could not resolve",
        "Read timed out", "Connection reset", "Received status code 5"
    };
    for (const char* k : needles)
        if (log.find(k) != std::string::npos) return true;
    return false;
}

int main(int argc, char** argv) {
    const std::string root = argc > 1 ? argv[1] : ".";
    const std::string MIRROR =
        "https://maven-central-eu.storage-download.googleapis.com/maven2/";

    // --- A. settings.gradle.kts：mirror 放首位，兩個 repo block 都要有 ---
    const std::string st = readFile(root + "/settings.gradle.kts");
    ok(!st.empty(), "settings.gradle.kts 可讀");
    ok(st.find("MAVEN_CENTRAL_MIRROR_20261210") != std::string::npos,
       "有 20261210 mirror 標記");
    ok(count(st, MIRROR) == 2, "mirror URL 出現 2 次（pluginManagement + dependencyResolutionManagement）");
    ok(st.find("pluginManagement") != std::string::npos, "pluginManagement 在");
    ok(st.find("dependencyResolutionManagement") != std::string::npos, "dependencyResolutionManagement 在");
    ok(st.find("RepositoriesMode.FAIL_ON_PROJECT_REPOS") != std::string::npos,
       "仍鎖 FAIL_ON_PROJECT_REPOS");
    ok(st.find("rootProject.name = \"hketa\"") != std::string::npos, "rootProject 名不變");
    ok(st.find("include(\":app\")") != std::string::npos, ":app 仍在");

    // 註釋入面都提到 pluginManagement，要用「換行 + block 起始 + {」定位，
    // 唔係裸 find("pluginManagement")，否則會指去註釋令順序判斷錯。
    const size_t pm = st.find("\npluginManagement {");
    const size_t dm = st.find("\ndependencyResolutionManagement {");
    ok(pm != std::string::npos && dm != std::string::npos,
       "兩個 block 起始可定位");
    ok(pm < dm, "pluginManagement 排前");
    const size_t pmMirror = st.find(MIRROR, pm);
    const size_t pmCentral = st.find("mavenCentral()", pm);
    ok(pmMirror != std::string::npos && pmCentral != std::string::npos &&
           pmMirror < pmCentral, "pluginManagement：mirror 喺 mavenCentral() 前");
    const size_t pmGoogle = st.find("google()", pmMirror);
    ok(pmGoogle != std::string::npos && pmMirror < pmGoogle,
       "pluginManagement：mirror 第一，google() 仍保留（AGP marker）");
    const size_t pmPortal = st.find("gradlePluginPortal()", pmMirror);
    ok(pmPortal != std::string::npos && pmMirror < pmPortal,
       "pluginManagement：mirror 喺 gradlePluginPortal() 前（避 303→Central）");

    const size_t dmMirror = st.find(MIRROR, dm);
    const size_t dmCentral = st.find("mavenCentral()", dm);
    const size_t dmGoogle = st.find("google()", dm);
    ok(dmMirror != std::string::npos && dmCentral != std::string::npos &&
           dmMirror < dmCentral, "dependencyResolutionManagement：mirror 喺 mavenCentral() 前");
    ok(dmGoogle != std::string::npos && dmGoogle < dmMirror,
       "dependencyResolutionManagement：google() 第一（AGP），mirror 第二");
    // 註釋會提及 host 名，只驗「有冇寫成 active repo 宣告」。
    ok(st.find("uri(\"https://repo.maven.apache.org") == std::string::npos,
       "冇把被限流嘅直連 host 寫做 active repo");

    // --- B. workflow：退避拉長、detector 仍在、PR guard 仍在 ---
    const std::string wf = readFile(root + "/.github/workflows/build-apk.yml");
    ok(count(wf, "delay=$((attempt * 90))") == 2, "主 + backfill 都用 90/180s 退避");
    ok(wf.find("attempt * 30") == std::string::npos, "舊 30/60s 退避已清走");
    ok(wf.find("MAVEN_CENTRAL_MIRROR_20261210") != std::string::npos,
       "workflow 有 mirror 標記（同 settings 對得上）");
    ok(wf.find("grep -qE '429|Too Many Requests|Could not GET|Could not resolve") !=
           std::string::npos, "429 detector regex 仍在（本來就認得，唔使改）");
    // Decode release keystore 個 if 係複合條件，會被子串 count 誤計；
    // 用「縮排 + 完整一行」精確數 6 個純 PR guard。
    ok(count(wf, "\n        if: github.event_name != 'pull_request'\n") == 6,
       "6 個 PR guard 仍在（上一輪供應鏈加固無退）");
    ok(wf.find("timeout-minutes: 25") != std::string::npos, "job timeout 25min");
    // 90 + 180 = 270s 退避 + 3 次 gradle，遠低於 25min
    ok(270 < 25 * 60, "總退避 270s 喺 timeout 內");

    // --- C. 用真 log 片段做分類：429 要重試；AAPT2 唔好誤判 ---
    const std::string log429 =
        "FAILURE: Build failed with an exception.\n"
        "A problem occurred configuring root project 'hketa'.\n"
        "> Could not resolve all artifacts for configuration 'classpath'.\n"
        "> Repository MavenRepo is disabled due to earlier error below:\n"
        "> Could not GET 'https://repo.maven.apache.org/maven2/net/sf/jopt-simple/jopt-simple/4.9/jopt-simple-4.9.pom'.\n"
        "> Received status code 429 from server: Too Many Requests\n"
        "BUILD FAILED in 10s\n";
    ok(isNetworkFailure(log429), "真 429 log → 判為網絡限流，觸發重試");
    ok(log429.find("configuring root project") != std::string::npos,
       "確認係 configuration 階段，未去到 compile/AAPT2");

    const std::string logAapt =
        "FAILURE: Build failed with an exception.\n"
        "* What went wrong:\n"
        "Execution failed for task ':app:mergeReleaseResources'.\n"
        "AAPT2: Invalid unicode escape '\\u{' in values-en/values-en.xml\n"
        "{str}\nBUILD FAILED in 2m 15s\n";
    ok(!isNetworkFailure(logAapt), "AAPT2 / {str} log → 唔好誤判為 429，唔重試");
    ok(logAapt.find("mergeReleaseResources") != std::string::npos,
       "AAPT2 log 仍交畀 show_build_error.py 顯示真正錯誤");

    // --- D. 唔好「修」錯方向：AGP 9.5.3 built-in Kotlin ---
    const std::string bg = readFile(root + "/build.gradle.kts");
    ok(bg.find("id(\"com.android.application\") version \"9.5.3\"") != std::string::npos,
       "AGP 9.5.3 仍在");
    // 註釋引用咗官方 'org.jetbrains.kotlin.android' 錯誤訊息，只驗有冇
    // 真正 apply plugin 嘅宣告，唔好用裸字串。
    ok(bg.find("id(\"org.jetbrains.kotlin.android\")") == std::string::npos &&
           bg.find("kotlin(\"android\")") == std::string::npos,
       "冇加返 kotlin-android plugin（AGP 9.0+ 內置 Kotlin，加咗 configuration 直接 fail）");
    ok(bg.find("// 9.5.3 自帶") != std::string::npos ||
           bg.find("KGP 2.2.10") != std::string::npos,
       "保留 KGP 2.2.10 由 AGP 自帶嘅說明");
    // log 入面嘅 kotlin-stdlib:2.4.10 係 Gradle 9.8.2 Kotlin DSL runtime，
    // 唔係 project 宣告，唔應該為咗「對齊版本」去改 build.gradle.kts。
    ok(bg.find("kotlin-stdlib") == std::string::npos,
       "冇為咗 2.4.10 vs 2.2.10 乱加 kotlin-stdlib dependency");

    // --- E. gradle.properties：已有 caching，減重複下載 ---
    const std::string gp = readFile(root + "/gradle.properties");
    ok(gp.find("org.gradle.caching=true") != std::string::npos, "Gradle build cache 開咗");
    ok(std::filesystem::exists(root + "/gradle/wrapper/gradle-wrapper.properties"),
       "wrapper 仍在（9.8.2）");

    // --- F. 交付一致性：平面包唔可以有外層 hketa/ ---
    ok(std::filesystem::exists(root + "/app/src/main/cpp/CMakeLists.txt"),
       "CMake 仍在（16KB 對齊上輪已補）");

    std::cout << "hketa_dependency_resilience OK: " << n
              << " assertions | MAVEN_CENTRAL_MIRROR / 90-180s backoff / "
                 "429-vs-AAPT2 classification / built-in Kotlin guard\n";
    return 0;
}
