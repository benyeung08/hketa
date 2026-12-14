// REFRESH_RESTORE — 官方路線／車站／車資自動更新嘅純 C++17 決策層。
//
// 2026-12-08 審計發現：`hketa_batch3.cpp` 嘅 rds::invoke("refresh")
// 係一個回傳 "0/0" 嘅空殼 —— 開 App「自動更新 11 個官方來源 + 車資」
// 從未真正發過任何 HTTP。呢個檔還原**來源表、排序、同日去重、
// report 組裝**，全部零 Android／JNI／第三方依賴，可由 g++ 真跑。
// 真正 HTTP 仍由 hketa_batch3.cpp 嘅 doHttp() 行 Android 平台 TLS。
#pragma once
#include <string>
#include <tuple>
#include <vector>

namespace hketa {
namespace refresh {

struct Source {
    std::string file;
    std::string label;
    std::vector<std::string> urls;
    int estBytes;      // 2026-12-08 實打大小，用嚟細檔優先
    bool optional;     // 失敗唔算 error（選用／派生來源）
    bool derived;      // 無 URL，由單站 API／其他來源派生
    bool isFare;       // 車資 ROUTE XML
    bool isGmbGeo = false;  // GMB_NEARBY: 官方 STOP_GMB.xml（HK80 座標）
};

/** 11 個官方路線／車站來源 + 2 個官方車資 XML（細→大排序）。 */
const std::vector<Source>& sources();
/** 目標檔數（11 + 1 個合成 live catalog）。 */
int totalSources();
/** 今日（香港 UTC+8）YYYY-MM-DD。 */
std::string todayHk(long long epochSeconds);
/** 車資同日已成功就 skip，慳 2.5 MB / ~12s。 */
bool skipFare(const std::string& lastDoneDate, const std::string& today);
/** GMB_NEARBY: 小巴站座標同日已成功就 skip（0.76 MB / ~3s）。 */
bool skipGmb(const std::string& lastDoneDate, const std::string& today);
/** 純函式：由兩份官方 ROUTE XML 抽 FULL_FARE，還原 catalog 文字。 */
std::string buildFareCatalog(const std::string& busXml,
                             const std::string& gmbXml);
/** HketaCodec Report.fromPacked 期望嘅 7 格 US packed。 */
std::string report(bool busy, bool skipped, const std::string& message,
                   long long updatedAt, int ok, int total, int records);
/** 只產生下載計劃、唔發 HTTP（桌面 harness 用）。 */
std::string plan(bool fareAlreadyDoneToday, bool gmbAlreadyDoneToday = false);

// ===================================================================
// REFRESH_TIMEOUT_WIRING_20261214 — 把 hketa_refresh_policy.cpp 嘅
// timeoutBudgetMs(estBytes, base) / totalBudgetMs 決策真正接落 runtime：
// 之前 hketa_batch3.cpp 嘅 refresh 循環對**每個** URL 都用固定 18000 ms，
// 而 policy 嘅 8/10/12 s 分級封頂 + 60 s 總預算只係決策規格、從未接線。
// 實打 2026-12-14：static.data.gov.hk ROUTE_BUS.xml 403、GMB 500、
// 早期 27–43 s 波動 → 固定 18 s 會令冷啟動白等；分級後細檔 8 s、
// 中檔 10 s、大檔（1.6 MB / 5.3 MB）12 s，60 s 總預算一到即停，
// 已落盤嘅快照照舊 serveCacheFirst 顯示（首屏 0 ms）。
// 平行度刻意維持串行：refreshpolicy::parallelism() 明確
// 「JNI AttachCurrentThread 未實機驗 → 串行」，唔擅自開並發。
// ===================================================================
/** 同 refreshpolicy::timeoutBudgetMs 逐值一致（兩個 harness 交叉驗證）。 */
int budgetedTimeoutMs(int estBytes, int baseMs);
/** 單一來源嘅實際 GET timeout；base 沿用既有 18000 ms。 */
int timeoutFor(const Source& s);
/** 同 refreshpolicy::totalBudgetMs 一致：60 s。 */
int totalBudgetMs();
/** 同 refreshpolicy::withinBudget 一致。 */
bool withinBudget(int elapsedMs, int budgetMs);

// ===================================================================
// APP_PRIVATE_STORE_20261209 — 「線路更新下載所有官方東西，落喺任何
// Android 7–17 (API 24–37) 裝置嘅**本 App 自己儲存**」嘅純決策層。
// 全部相對路徑以 Application.filesDir 為根（由 nativeInit 設 gRoot），
// 唔用 external storage / MediaStore / SAF / SD 卡 / 絕對路徑。
// ===================================================================

/** 儲存根種類；寫入 manifest，唔記錄絕對路徑（避免洩漏裝置私隱）。 */
const char* storeRootKind();          // "APP_PRIVATE_INTERNAL"

/** 只接受 filesDir 下三個前綴 + 交通快訊快取；其餘一律拒絕。 */
bool isAppPrivateRel(const std::string& rel);

struct OfficialArtifact {
    const char* rel;       // 相對 filesDir
    const char* origin;    // 官方來源 host / 說明
    const char* kind;      // DOWNLOADED / SYNTHESISED / DERIVED / STATE / CACHE
};
/** 全部應該喺本機私有儲存存在嘅官方產物（唔包括 manifest 自己）。 */
const std::vector<OfficialArtifact>& officialArtifacts();
/** 三個私有目錄。 */
const std::vector<std::string>& privateDirectories();

/**
 * 由「已實際落盤」嘅 (rel, bytes, sha256) 組出 official_catalog_manifest.json。
 * 純函式、零 I/O、零 Android，可由 g++ -Werror 真跑。
 */
std::string manifestJson(long long updatedAtMs,
                         const std::vector<std::tuple<std::string,long long,std::string>>& present);

}  // namespace refresh
}  // namespace hketa
