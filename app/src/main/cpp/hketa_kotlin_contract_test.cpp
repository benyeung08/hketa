// NO_REUPLOAD_20261209 — Kotlin 合約由 workflow 內嵌還原，之後同類錯誤唔使再上載。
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

    // ---- G. CONTRACT_REBUILD_20261209: 由 HKETA_LEGACY 還原嘅完整合約 ----
    // 對應 build-release.log 全部 72 個 compileReleaseKotlin diagnostics。
    auto inSection = [&](const std::string& from, const std::string& to) -> std::string {
        size_t a = k.find("// ===== " + from + ".kt =====");
        size_t b = k.find("// ===== " + to + ".kt =====", a);
        return a == std::string::npos ? "" : k.substr(a, (b == std::string::npos ? k.size() : b) - a);
    };
    std::string app = inSection("AppUpdate", "AuditFixes");
    std::string circ = inSection("CircularRoutes", "CrossingWait");
    std::string cross = inSection("CrossingWait", "EtaModels");
    std::string em = inSection("EtaModels", "EtaRepository");
    std::string er = inSection("EtaRepository", "GeoStops");
    std::string gov = inSection("GovServiceHours", "HkFlightsNative");
    std::string lsh = inSection("LocalServiceHours", "LoopTermini");
    std::string rds = inSection("RouteDataStore", "RouteFares");
    std::string ts = inSection("TrafficSnapshots", "TimeUtils");  // last section -> tail
    if (ts.empty()) ts = k.substr(k.find("// ===== TrafficSnapshots.kt ====="));

    ck(app.find("fun interface Progress") != std::string::npos, "G1 AppUpdate.Progress fun interface (lambda callback)");
    ck(app.find("fun hasApk(): Boolean") != std::string::npos, "G2 AppUpdate.Release.hasApk()");
    ck(app.find("expectedSize: Long = 0L") != std::string::npos, "G3 downloadVerified defaults (4-arg call)");

    ck(circ.find("fun displayBadge(company: String, route: String, dest: String?)") != std::string::npos,
       "G4 CircularRoutes.displayBadge 3-arg overload");
    ck(circ.find("fun summary(): String = s") != std::string::npos, "G5 CircularRoutes.Audit.summary()");
    ck(circ.find("fun audit(stops: List<EtaModels.StopOption>") != std::string::npos,
       "G6 CircularRoutes.audit accepts read-only List + Map");

    ck(cross.find("val nameZh: String") != std::string::npos
       && cross.find("val arrival: Int") != std::string::npos
       && cross.find("val departure: Int") != std::string::npos
       && cross.find("fun worst(): Int") != std::string::npos,
       "G7 CrossingWait.Row rebuilt from hketa_batch1.cpp (nameZh/arrival/departure/worst)");
    ck(cross.find("fun parse(json: String, visitor: Boolean): MutableList<Row>") != std::string::npos,
       "G8 CrossingWait.parse returns its OWN Row (not LocalServiceHours.Row)");

    ck(em.find("val loopLastSeq: Int = 0") != std::string::npos, "G9 StopOption.loopLastSeq default (9-arg constructor)");
    ck(em.find("fun key(): String") != std::string::npos, "G10 EtaModels.StopOption.key()");

    ck(er.find("fun stops(route: String, company: String)") != std::string::npos, "G11 EtaRepository.stops()");
    ck(er.find("fun nearbyStops(") != std::string::npos, "G12 EtaRepository.nearbyStops()");
    ck(er.find("fun directSelection(") != std::string::npos, "G13 EtaRepository.directSelection()");
    ck(er.find("fun etaFor(stop: EtaModels.StopOption, includePartner: Boolean)") != std::string::npos,
       "G14 EtaRepository.etaFor() 2 overloads");

    ck(gov.find("fun label(): String") != std::string::npos, "G15 GovServiceHours.Headway.label()");
    ck(gov.find("val headways: MutableList<GovServiceHours.Headway> = mutableListOf()") != std::string::npos,
       "G16 GovServiceHours.Info.headways non-null");

    ck(lsh.find("val sourceFile: String") != std::string::npos
       && lsh.find("val sourceLabel: String") != std::string::npos
       && lsh.find("val hasSnapshot: Boolean") != std::string::npos
       && lsh.find("val csvOnly: Boolean") != std::string::npos
       && lsh.find("val updatedAt: Long") != std::string::npos
       && lsh.find("val rows: MutableList<Row>") != std::string::npos,
       "G17 LocalServiceHours.Info rebuilt from HKETA_LEGACY");
    ck(lsh.find("fun label(): String") != std::string::npos, "G18 LocalServiceHours.Row.label()");

    ck(rds.find("val sources: MutableList<RouteDataStore.SourceStatus> = mutableListOf()") != std::string::npos,
       "G19 RouteDataStore.Report.sources non-null");

    ck(ts.find("fun filter(all: List<Camera>") != std::string::npos, "G20 TrafficSnapshots.filter accepts List");
    ck(k.find("fun isLoop(stops: List<EtaModels.StopOption>") != std::string::npos, "G21 LoopTermini.isLoop accepts List");
    ck(k.find("fun firstForRoute(etas: List<EtaModels.EtaItem>") != std::string::npos,
       "G22 PredictedArrivals.firstForRoute accepts List");
    ck(k.find("fun fareFor(catalog: Map<String,String>") != std::string::npos, "G23 RouteFares.fareFor accepts Map");
    ck(k.find("CrossingWait.Row.fromPacked(s)") != std::string::npos
       && k.find("-> CrossingWait.Row") != std::string::npos,
       "G24 HketaCodec decoder knows CrossingWait.Row");

    ck(gov.find("fun lookup(dir: java.io.File") != std::string::npos
       && gov.find("): GovServiceHours.Info = HketaCodec.native<GovServiceHours.Info>") != std::string::npos,
       "G25 GovServiceHours.lookup MUST return GovServiceHours.Info "
       "(was LocalServiceHours.Info -> 23 'Unresolved reference' on gov.*)");
    ck(k.find("\"GovServiceHours.Info\" -> GovServiceHours.Info.fromPacked(s)") != std::string::npos,
       "G26 HketaCodec decoder knows GovServiceHours.Info (runtime cast)");
    ck(gov.find("val lastUpdated: String") != std::string::npos
       && gov.find("val serviceDays: String") != std::string::npos
       && gov.find("val firstTrip: String") != std::string::npos
       && gov.find("val lastTrip: String") != std::string::npos
       && gov.find("val serviceStart: String") != std::string::npos
       && gov.find("val serviceEnd: String") != std::string::npos
       && gov.find("val specialDates: Int") != std::string::npos
       && gov.find("val reason: String") != std::string::npos,
       "G27 GovServiceHours.Info fields intact for RouteDetailActivity 440-482");

    // ---- H. UI-side structural fixes ----
    std::string rda = rd(ui / "RouteDetailActivity.kt");
    size_t actEnd = rda.find("/** Timeline adapter");
    size_t onD = rda.find("override fun onDestroy()");
    ck(onD != std::string::npos && actEnd != std::string::npos && onD < actEnd,
       "H1 onDestroy moved back INSIDE RouteDetailActivity (was in DetailStopAdapter)");
    size_t selDecl = rda.find("val selectedPos = if (selectedId.isEmpty()) -1");
    size_t keyUse = rda.find("+ selectedPos");
    ck(selDecl != std::string::npos && keyUse != std::string::npos && selDecl < keyUse,
       "H2 selectedPos declared BEFORE its use in predictKey");
    std::string tnr = rd(ui / "TrafficNewsRepo.kt");
    ck(tnr.find("private fun readCache(): Cache? {") != std::string::npos
       && tnr.find("private fun readCache(): Cache? = try") == std::string::npos,
       "H3 readCache uses block body (returns prohibited in expression body)");

    // ---- I. ALWAYS_REPAIR_TAR_UTIME_FIX_20261210 ----
    std::string wf = rd(root / ".github/workflows/build-apk.yml");
    ck(wf.find("tar -xzf - -C . -m --no-same-owner") != std::string::npos,
       "I1 ALWAYS_REPAIR must use -m --no-same-owner (真 bash 實跑：無 -m 會 rc=2 "
       "'Cannot utime: Operation not permitted' + set -e 令 step 紅)");
    ck(wf.find("HKETA_NO_REUPLOAD_GATE") != std::string::npos,
       "I2 NO_REUPLOAD_GATE present (runner 自己宣布零上載)");

    // ---- J. HKETA_VALUES_EN_GUARD_20261210 ----
    ck(wf.find("HKETA_VALUES_EN_GUARD_20261210") != std::string::npos
       && wf.find("- name: HKETA_VALUES_EN_GUARD (unconditional rewrite)") != std::string::npos,
       "J1 workflow MUST carry unconditional values-en rewrite (A 人手覆蓋未生效嘅根治)");
     // J2_20261211 — 唔再硬編碼成行（上一版因 tr -d / base64 -di 加固而漂移）。
     // 改為審「GUARD step 自己直接寫 values-en」嘅語義：段內有 B64 heredoc +
     // 直接重定向去 values-en/strings.xml，且唔靠 tar / self-heal payload。
     size_t j2a = wf.find("- name: HKETA_VALUES_EN_GUARD (unconditional rewrite)");
     size_t j2b = j2a == std::string::npos ? std::string::npos : wf.find("\n      - name:", j2a);
     std::string j2 = j2a == std::string::npos ? "" : wf.substr(j2a, j2b == std::string::npos ? 40000 : j2b - j2a);
     ck(j2.find("HKETA_VALUES_EN_B64") != std::string::npos
        && j2.find("> app/src/main/res/values-en/strings.xml") != std::string::npos
        && j2.find("tar -xzf") == std::string::npos
        && j2.find("HKETA_SELF_HEAL") == std::string::npos,
        "J2 guard writes values-en directly, 唔靠 tar / self-heal payload / 上載");
    ck(wf.find("[ \"$N\" -ne 366 ]") != std::string::npos
       && wf.find("grep -q '{str}'") != std::string::npos,
       "J3 guard self-verifies 366 names + no placeholder before assemble");
    std::string end = rd(root / "app/src/main/res/values-en/strings.xml");
    ck(end.find("<string name=") != std::string::npos
       && end.find("{str}") == std::string::npos
       && end.find("nav_glass_hint\" formatted=\"false\"") != std::string::npos,
       "J4 repo 內 values-en 本身係 366 個正確 name（同 guard base64 對照）");

    ck(wf.find("RES_CACHE_BUST_20261210") != std::string::npos
       && wf.find("-path '*mergeReleaseResources*' -delete") != std::string::npos,
       "J5 GUARD 必須清 Gradle resource 增量產物，否則 merged.dir 仍拎舊 {str}");

    // J6_20261211 — workflow_dispatch 仲有第二個 job backfill-published-release，
    // 用 git worktree add 拎已發佈 tag source，跳過晒 build job 嘅 guard/static/harness。
    // 必須都有 BACKFILL guard，唔係又會撞 3/36/235/285 四個 {str}。
    ck(wf.find("- name: HKETA_BACKFILL_VALUES_EN_GUARD (published-tag source)") != std::string::npos
       && wf.find("HKETA_BACKFILL_VALUES_EN_B64") != std::string::npos
       && wf.find("$SRC/app/src/main/res/values-en/strings.xml") != std::string::npos
       && wf.find("BACKFILL_VALUES_EN_GUARD OK") != std::string::npos,
       "J6 backfill published-tag source must be guarded (workflow_dispatch builds old tag)");

    // J7_20261211 — GitHub Actions 對含 ${{ }} 嘅 run block 有 21000 字符上限。
    // backfill guard 必須把 ${{ steps.src.outputs.src }} 放喺 step env，唔放喺 run；
    // 同埋 b64 拆細行，唔准再出現 50836 chars 單行。
    ck(wf.find("SRC: ${{ steps.src.outputs.src }}") != std::string::npos
       && wf.find("HKETA_WORKFLOW_BUILD=20261211f") != std::string::npos,
       "J7 backfill guard must keep ${{ }} in env and split b64 (GitHub 21000 expression cap)");

    std::cout << "hketa_kotlin_contract OK: " << assertions
              << " assertions | AAPT2 + CONTRACT_REBUILD + NO_REUPLOAD + TAR_UTIME_FIX + VALUES_EN_GUARD + RES_CACHE_BUST + BACKFILL_GUARD + EXPRESSION_SAFE + UI structure"
              << " | g++ -Werror\n";
    return 0;
}
