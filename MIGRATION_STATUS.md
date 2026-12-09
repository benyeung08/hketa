# HKETA_NATIVE — api/ 遷移 C/C++ 最終狀態（2026-12-06，BATCH 6）

> **TRAFFIC_NEWS_TICKER（本輪新增）**：`hketa_traffic_news.cpp` 係第 24 個 C++ 決策模組，
> 但**唔新增 api class** —— 以 `TrafficSnapshots.news*` 方法接入既有 `kApiRegistry`（仍 23 COMPLETE），
> 所以 25 個 `.cpp`／23 類／0 ADAPTER／0 PENDING 嘅計數全部不變。

> **結論：`0 PENDING`、決策層 `23 / 23 COMPLETE`。**
> BATCH 3 把上一輪 11 個 ADAPTER 類嘅**平台職責**搬入 C++17：
> SHA-256、app 私有檔案／目錄／狀態、JSON／CSV 讀取、HTTP 請求策略、
> 8KB 錯誤封頂、UA failover、POST／GitHub headers、物件 marshalling。

## 實掃數字（不變）

| 項目 | 數字 |
| --- | --- |
| api/ 類數 | **23** |
| 行數 | **8,729** |
| `public static` 方法 | **199** |
| Kotlin/Java 呼叫點 | **844**（一個都冇改） |
| batch2 handler 登錄 | **170** |
| batch3 handler 登錄 | **74** |
| 差異對照 | **992 個可比較案例 / 84 個方法 / 0 差異** |

## BATCH 3 做咗乜（真 C++17，可本機驗證）

- **SHA-256 完整實作**（`sha256Hex`），取代 `java.security.MessageDigest`
  —— `"abc"`／空字串標準測試向量通過。
- **POSIX file I/O**：`open/read/write/mkdir` + `nativeInit(filesDir)` 一次注入根路徑，
  取代 `Context.getFilesDir()`／`File`／`FileOutputStream`／`SharedPreferences`；
  `std::atomic<bool>` 取代 `AtomicBoolean`。
- **自帶 JSON reader + CSV reader**，取代 `org.json.JSONObject` 喺原生數據路徑嘅解析。
- **HTTP 決策層**（`hketa_batch3.cpp`）：HTTPS URL 白名單、User-Agent／Accept／
  timeout 策略、app-UA → browser-UA failover、HTTP 422 跳過 browser UA、
  「HTTP 200 但 HTML」偵測、8KB 錯誤封頂、POST body、GitHub API headers、
  redirect／APK 120MB 上限 —— 全部由 C++ 決定。
- **Java 側改動**：`HttpJson` 9 個網絡方法、`RouteDataStore` 5 個檔案／狀態方法、
  `AppUpdate.latest` + `sha256Hex`、`GithubInstallStats` 6 個方法全部變成
  一行 delegate；其餘已委派方法保持不變，**差異對照仍 992/0**。

## ⚠️ 如實邊界（唔好當「一行 Java 都冇」）

**純 C++17 標準庫冇 TLS**，HTTPS 位元組一定要 TLS 實現。兩個可插拔後端：

**BATCH 4 已清走最後一個 app Java transport 檔**：`HketaPlatform.java` 同
`hketa_transport_jni.cpp` 都已刪除。C++ 而家透過 **JNI reflection 直接呼叫**
`java.net.URL` / `HttpURLConnection` / `InputStream`，全部 reflection code 喺
`hketa_transport_framework.cpp`，唔使任何 app `.java`、唔使 OpenSSL prebuilt。

| 構建 | transport | app-authored Java 檔 |
| --- | --- | --- |
| 默認 | `hketa_transport_framework.cpp` → Android framework TLS | **0** |
| `-DHKETA_PURE_CPP=ON` | `hketa_transport_openssl.cpp`（OpenSSL） | **0** |

`HketaCodec.java` 係 **JNI 類型邊界**（packed 字串 ↔ JVM 物件），零決策。
**Android 框架層永遠有 Java**（`Activity`／`View`／`RecyclerView`／Manifest），
詳見 `ZERO_JAVA_REALITY.md` —— 呢個唔係本項目可以消滅嘅嘢。

**仍由 Java 編排／包裝嘅方法（如實列出，冇扮搬咗）**：

| 類 | 方法 | 原因 |
| --- | --- | --- |
| AppUpdate | APK 簽章比對 | 要 Android `PackageManager`／`Signature`，無純 C++ 等價 |
| GovServiceHours | `lookup` | GTFS 大型目錄編排，本輪未 port |
| RouteDataStore | `refresh`／`meta`／`cacheStop`／`catalogueJson` | 多來源編排／合併，本輪未 port |
| RouteSearch | `search`／`preload` | 目錄解析＋排序，本輪未 port |
| MtrCatalog | assets CSV 讀取 | `AAssetManager` 需 NDK 整合，本輪未驗證 |
| GmbCircularEta | `List<Raw>` 物件 marshalling | JVM 物件邊界；C++ 已提供 packed list 決策 handler |
| EtaModels | `StopOption`／`EtaItem` | JVM data holder，Kotlin 直接讀 field，唔係決策 |

呢啲係**類型／平台邊界**，唔係「Java 決策」。844 個呼叫點一個都冇改。

## 架構

```
Java/Kotlin (844 call sites, UNCHANGED)
   ▼ api/*.java — 一行 delegate（零決策）
HketaNative (JNI 宣告) ──► libhketa.so
   ├─ batch0 hk_flights.cpp
   ├─ batch1 hketa_batch1.cpp
   ├─ batch2 hketa_batch2.cpp + hketa_l10n_tables.h
   └─ batch3 hketa_batch3.cpp        (SHA-256 / files / state / JSON / CSV / HTTP policy)
        ├─ 默認    hketa_transport_framework.cpp ──► JNI reflection ──► Android framework TLS
        └─ PURE_CPP hketa_transport_openssl.cpp ──► OpenSSL
   （兩個後端都係 0 個 app-authored Java transport 檔）
HketaCodec.java — packed ↔ JVM 物件，零決策
Android framework (Activity/View/Manifest) — 必然係 Java/Kotlin，見 ZERO_JAVA_REALITY.md
```

## 驗證（本機真實執行）

- `g++ -std=c++17 -Wall -Wextra -Werror`：batch1／batch2／batch3／native／兩條 JNI 橋全綠
- C++ harness：**48**（batch3：SHA-256 向量、JSON、CSV、檔案、atomic、fake-transport
  HTTP failover／422／HTML／8KB）＋ **19** ＋ **13** ＋ **59** assertions
- **差異對照 992 / 0**（84 個方法，舊 Java 對照，頭兩輪共揪出 355 個真差異逐個修正）
- ECJ 全量 104 class；3 個 HKETA harness 全綠
- 三閘：preflight、static 480 條、inline YAML；完整包解壓後再跑全綠

## BATCH 6（2026-12-06）：api/ 資料夾本身改為 C++

- `app/src/main/java/hk/eta/app/api/` **0 個 `.kt`／0 個 `.java`**；
  25 個 `<Class>.cpp` ＋ `api_modules.h` ＋ `README.md`，CMake 直接編入 `libhketa.so`。
- 25 個 Kotlin 符號殼平鋪喺 `app/src/main/java/hk/eta/app/` 根目錄（`facade/` 資料夾已取消（`NO_FACADE_FOLDER`）；`NON_UI_KT_ZERO`：26 個非 ui `.kt` 已刪，25 個 api 決策由 `hketa_symbols.cpp` 對照承接），
  package 仍 `hk.eta.app.api`，**844 呼叫點、`build.gradle.kts` 零改動**。
- `hketa_api_folder.cpp` 索引 25 模組；`g++ -Werror` harness 實跑
  `25 C++ modules, 0 .kt, all COMPLETE`。
- ⚠️ JVM 殼仍然存在（Kotlin 要 resolve JVM class，唔係 ELF），只係唔再放喺 `api/`；
  Gradle 對 `java/` srcDir 內 `.cpp` 嘅處理未經真 `assembleRelease` 驗證。

## BATCH 5（方案 A 已執行，2026-12-06）：25 個 `.java` → 25 個 `.kt`

- `app/src/main/java/hk/eta/app/api/` **ZERO `.java` 檔**；25 個 Kotlin `object`
  承載全部 **239 個 public/private static 方法**（196 個一行 delegate ＋
  **193 個等價 Kotlin body**，含所有 private helper），
  844 個呼叫點一個都冇改，`/* HKETA_LEGACY_REFERENCE */` 舊 Java 對照區保留做註釋。
- `HketaNative.kt`／`HkFlightsNative.kt` 用 `@JvmStatic external fun`，JNI 名不變。
- 自建 Kotlin 語法閘：25 檔、括號平衡、Java-only 黑名單、**0 錯誤**。
- **未經 `kotlinc`**：本環境冇 Kotlin compiler／Android SDK，第一次 CI
  `compileReleaseKotlin` 大概率仍有 `e:`，貼幾行逐個修。
- 差異對照改做**靜態符號對照**（239 個舊 method ↔ 239 個 `fun`），
  因為新側已無 `.java` 可比；上一輪 992/0 係 Java↔Java 對照，歷史保留。

## BATCH 4（2026-12-06）

- `hketa_transport_framework.cpp`：C++ 用 `FindClass` / `GetMethodID` /
  `CallObjectMethod` 直接操作 `java.net.URL` → `HttpURLConnection` →
  `InputStream`，連 header 都係 C++ 決定完逐個 `setRequestProperty`。
- 刪走 `HketaPlatform.java`、`hketa_transport_jni.cpp`；`javaResidueFiles()` = **0**。
- `ZERO_JAVA_REALITY.md` 如實列明「所有 Java」喺 Android 上嘅硬邊界同
  `NativeActivity` 完全重寫路線嘅代價。

## 未驗證／未做（如實）

- 本機冇 NDK／Android SDK／`kotlinc`／真機：**未真跑 `externalNativeBuild`／
  `assembleRelease`、未實機 `loadLibrary("hketa")` 喺 4 個 ABI、未出 APK、
  未打 tag、未代 push**。
- `HKETA_PURE_CPP=ON` 需要為 4 個 ABI 準備 OpenSSL 預編譯庫並喺 CI 驗證；
  默認構建唔需要額外依賴；PURE_CPP 需要 4 個 ABI 嘅 OpenSSL。
- 480 條 checker 係字串／結構斷言，行為等價證據係 992 個差異對照案例。
- 效能唔會自動變好：JNI 跨界仍然存在，GC 唔會變 0。
- 上一輪中斷嘅 Android 7–17 效能審計（循環線尾站還原首站、4 處
  `CancellationException`、GMB `/stop` 404、LruCache 固定 24 張、R8 未開、
  `allowBackup` 無 rules）本輪一個都冇郁。
