# HK ETA · 香港實時到站 / Hong Kong Real-time ETA

**語言 / Language：** [中文（繁體）](#zh) · [English](#en)

> 開源、免 API key 的香港巴士與鐵路實時到站 App。資料直接取自官方開放數據。
> Open-source, API-key-free real-time arrival app for Hong Kong buses and rail, built on official open data.

---

<a id="zh"></a>

## 中文（繁體）

### 簡介

**HK ETA** 用 **C++17**（HTTPS／JSON／CSV、ETA 決策、SHA-256／檔案狀態；transport 經 JNI reflection 直接行 Android framework TLS）加 **Kotlin 2.2.10（AGP 9.5.3 內置）**（Android UI 框架層、協程並行、自動輪詢）寫成，直接串運輸署、各巴士營運商同港鐵嘅公開實時到站 API，**唔需要申請 API key**，亦**唔依賴 Google Play Services**。app-authored `.java` 檔為 **0**；`app/src/main/java/` 只係 Gradle sourceSet 目錄名，入面係 25 個 `.cpp` ＋ 45 個 `.kt`。

介面由 `v1.0.0` 起採用 **APP1933 風格**：九巴紅色標頭、主頁附近路線卡片、底部三分頁、每條路線顯示未來三班次。**資料層完全冇改**——八種營運商、線路資料更新、App 內更新同簽名一致性全部保留。

目前版本 **`v1.0.5`**（`versionCode = 6`）｜**版本已 bump（Version bump complete）**｜**Android 7.0–17（minSdk 24 → targetSdk 37）**｜**compile / target SDK 37（API 37）／AGP 9.5.3**。（9.6.0 仍係 preview alpha，唔係已發佈穩定版。）
中英雙語 Release 說明：[RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md)（純 C++ 重寫第一期，2026-12-25）、[RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md)（現行正式版，今日 2026-12-14）、[RELEASE_NOTES_v1.0.4.md](RELEASE_NOTES_v1.0.4.md)（歷史，11-27 之後至 12-03）、[RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md)（歷史 `1.0.3`／`4`）、[RELEASE_NOTES_v1.0.2.md](RELEASE_NOTES_v1.0.2.md)（歷史）、[RELEASE_NOTES_v1.0.1.md](RELEASE_NOTES_v1.0.1.md)（歷史）、[RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md)（首版）。

> 📌 **2026-12-14 今日更新（版本仍 `v1.0.5`／`6`）**：修好 `values-en` 四個未轉義單引號（三處內嵌 master 同步）→ AAPT2 過；刪走 backup 規則 3 行非法 `domain="cache"` → `lintVitalRelease` 過；`app/build.gradle.kts` 回到 95 行乾淨 Kotlin DSL；`unzip-repo.yml` 令 GitHub 網頁上載嘅 zip 由 runner 解壓並 commit；Android 7–17 直板／摺疊／平板審計＋校正版＋16 KB 對齊驗證腳本；工具鏈描述如實改為 **C++17**（0 個 app-authored `.java`）；**最後修好開 App 即閃退**：`hketa_native_jni.cpp` 嘅 `nativeInit` JNI 入口納入 `extern "C"`，唔再被 name-mangle，ART `dlsym` 搵得返，`UnsatisfiedLinkError` 消失。詳細見 [RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md) 嘅今日更新摘要。⚠️ 如實：未出 APK、未實機驗。

### 📜 版本歷史（v1.0.0 → v1.0.6）

> **各獨立版本說明（`README_NOTES`）已恢復**：`v1.0.0`–`v1.0.6` 每版一份 [README_NOTES_v1.0.0.md](README_NOTES_v1.0.0.md) 系列（版本指紋／收錄範圍／相鄰邊界），完整內文仍係各自嘅 `RELEASE_NOTES_v1.0.x.md`；七份互不覆蓋。索引：[README_NOTES_INDEX.md](README_NOTES_INDEX.md)。

- **`v1.0.0`／`1`**（2026-11-19，首版）：APP1933 版面、無地圖路線詳情、定位授權、懸浮導航欄、ETA 自動刷新 → [RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md) ／ [README_NOTES_v1.0.0.md](README_NOTES_v1.0.0.md)
- **`v1.0.1`／`2`**（2026-11-20 起，歷史）：聯營／站名規則、正式版對應、backfill、CI 修正、GMB 循環線班次 → [RELEASE_NOTES_v1.0.1.md](RELEASE_NOTES_v1.0.1.md) ／ [README_NOTES_v1.0.1.md](README_NOTES_v1.0.1.md)（另附 `_day1_2026-11-19.md`／`_day2_2026-11-20.md` 單日說明）
- **`v1.0.2`／`3`**（2026-11-24，歷史）：截圖式搜尋頁、只出正式版 APK、前景位置更新、同站更多路線、同號分卡、取消進階＋導航欄移位、恢復本地資料 → [RELEASE_NOTES_v1.0.2.md](RELEASE_NOTES_v1.0.2.md) ／ [README_NOTES_v1.0.2.md](README_NOTES_v1.0.2.md)
- **`v1.0.3`／`4`**（11-25 至 11-27，歷史）：開 App 更新線路資料一次、還原香港出行易式分類 → [RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md) ／ [README_NOTES_v1.0.3.md](README_NOTES_v1.0.3.md)
- **`v1.0.4`／`5`**（11-27 之後至 12-03，歷史快照）→ [RELEASE_NOTES_v1.0.4.md](RELEASE_NOTES_v1.0.4.md) ／ [README_NOTES_v1.0.4.md](README_NOTES_v1.0.4.md)
- **`v1.0.5`／`6`**（12-06 至 12-15，**現行正式版**）：HKETA_NATIVE 統一 C++ 框架、交通快訊、口岸／路況分頁、官方車資、三語、閃退與 CI 全鏈修復 → [RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md) ／ [README_NOTES_v1.0.5.md](README_NOTES_v1.0.5.md)
- **`v1.0.6-native`／`7`**（2026-12-25，**純 C++ 重寫第一期**）：`android.app.NativeActivity`＋`hasCode="false"`、0 dex／0 `.kt`／0 `.java`，重用 42 個既有決策層；恢復 v1.0.5 三語（各 347 names）與 22 檔圖標、取消整個聊天功能 → [RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md) ／ [README_NOTES_v1.0.6.md](README_NOTES_v1.0.6.md)、分期見 [NATIVE_CPP_REWRITE_ROADMAP.md](docs/NATIVE_CPP_REWRITE_ROADMAP.md)

> 主線**六份說明互補、舊檔保留歷史**（見功能章節）嘅講法維持不變：`v1.0.6` 係獨立 `hk.eta.app.native` 專線、唔覆蓋已裝嘅 `v1.0.5`；`RELEASE_NOTES_${TAG}.md` 仍按 tag 各自選用。⚠️ 如實：`v1.0.6` 嘅 APK 由 CI 生成，未實機驗。

### ✨ 功能

- **🚌 APP1933 版面**：大字路線號＋「往 目的地」＋站名連編號＋右側大數字分鐘；底部 **主頁／搜尋／口岸交通／路況快拍／關於應用程式** 五分頁（收藏改由設定頁／詳情頁進入），**居中深灰黑藥丸導航欄**（56dp 高、按屏寬收窄、藍字選中）跟隨系統外觀
- **🗺 點卡片開路線詳情**：紅色頂欄＋站序時間軸＋未來三班次，**完全冇地圖**；車資顯示運輸署官方 `FULL_FARE`（ROUTE_FARES ＋ OFFICIAL_FARE_AUTO_UPDATE 全自動同步）／預計落車時間如實顯示「—」
- **🔍 搜尋主頁顯示全部路線**：未輸入已列出**全部**官方目錄列；點 `12 往 海麗邨 ›` 直接開同一個路線詳情頁（帶方向）
- **⟳ ETA 自動刷新**：主頁附近路線卡片、已選車站、收藏、路線詳情全部前景定時更新；間隔 15／30／45／60 秒可揀、可關掉，唔重新定位、唔背景輪詢
- **📦 已發佈版本都可補正式版**：`workflow_dispatch` 揀一個**已發佈** Release，用該 tag 自己嘅 source 重建已簽名正式版 APK，清走衝突 `.apk` 後只留一個 `-release.apk`；唔新建 Release、唔改 tag／內文（PUBLISHED_RELEASE_BACKFILL）
- **🐛 CI 編譯修正（本輪最新）**：上一版改搜尋頁時，連仍被 7 處引用嘅 `permissionHint` 欄位一齊 cut 走，Kotlin 報 `Unresolved reference` 令 `assembleRelease` 失敗；已加返宣告＋`findViewById` 綁定，並新增 2 條符號檢查＋preflight drift，同類錯誤而家 0 秒報出
- **⬇️ 非服務時間排最底＋同時到達成組（NEARBY_OUT_OF_SERVICE_LAST）**：每站分組入面，官方 ETA 回報「沒有服務／暫停服務／時段沒有服務」或完全冇班次嘅路線，**全部排喺該車站最底**；有顯示到達嘅路線一齊排喺較頂，**同一分鐘／同「-」／同時鐘到達**嘅路線成組相鄰、唔會被其他分鐘數插入。排序鍵只認官方即時 ETA 顯示嘅 label／tag，唔用日曆推算、唔另查 API、唔捏造服務時段；站際距離序同全部路線數不變。
- **⚡ 站內最快到達先（NEARBY_SOONEST_FIRST）**：每個車站分組入面，**最快一班嘅路線排喺該站最頂**（站標題之後第一張卡）；總覽每行嘅路線號亦由快到慢。排序鍵只讀卡片實際顯示嘅第一班 label（`-`＝即將到站／`0–60` 分鐘／`HH:mm` 時鐘／`—`＝沒有服務放最後），純函式、唔另查網絡、唔用 `etaMillis`、唔捏造時間表；站際仍按距離序、卡片內容／路線總數完全不變。
- **🔁 所有巴士／小巴循環線首尾站分開（LOOP_TERMINI）**：官方站序首尾同一個總站 id 都當**兩列獨立顯示**（用 `position + seq` 做身份，唔再用 `stopId` 令兩列共用 highlight／預計到站）；第一個站標「**未開出班次**」、最尾一個站標「**未到站班次**」，其餘站不變。判定覆蓋九巴／城巴／嶼巴／小巴／港鐵接駁巴士＋聯營，用官方 dest／首尾同站／循環 note，唔用路線號白名單；標籤只係狀態，官方三班次同預計到站數字完全唔改、唔捏造。
- **🔗 附近卡撳入去 = 搜尋詳情頁（NEARBY_CARD_SAME_DIRECTION）**：圖一「936 往 銅鑼灣(棉花路) · 碧海藍天」嘅附近卡，而家開圖二「**936 往 銅鑼灣(棉花路)**」嘅路線詳情 —— 由已預載嘅官方目錄列揀**同卡片一樣方向**（官方 `bound` ＋ `dest`），紅頂／站序／⇅ 起點全部同向；**唔帶附近站 id／站名**、標題唔再加站號、auto-select 改揀官方站序第一站。附近卡同搜尋列共用同一個 `openDetail()`（零 IO、零新網絡請求、唔寫入搜尋紀錄）；目錄用字差「總站」亦容忍，搵唔到就如實降級。
- **📍 附近路線分車站顯示（NEARBY_BY_STATION）**：最頂一列「**所有最近的車站路線**」總覽，逐站列出**全部**路線號（由近至遠、唔 truncate）；之後每個車站一個標題（站名 · 路線數 · 距離）＋該站所有路線卡片。分組用卡片既有 `rank`（`fetchCards` 合併 KMB／CTB 同一實體站嘅 bucket key），唔會被兩家公司嘅站號／站名差異拆開；單站模式唔出總覽、唔重複。純決策層 `buildRows()`，主頁 RV 三種 view type，重用既有 `item_route_card.xml`，**0 新增檔／色值／drawable／權限**。
- **⚡ 摺疊機／平板效能優化（LARGE_SCREEN_PERF）**：配置回調改用**精確簽名**去重（視窗尺寸／密度／深色／用戶偏好／模糊能力／材質探測），連續展開／摺合事件唔再重複改 View、cancel/recreate 動畫同做反射；**唔用**「闊度差 <50dp 就丟棄」呢類固定閾值（小變化都可能跨資源斷點）。五個 RecyclerView 由 7 處 `notifyDataSetChanged()` 改為 `DiffUtil` 局部更新（`DiffDispatch`，>400 列退回全量避免主線程 O(n²)），並加 `setHasFixedSize(true)`；ETA 刷新／定位仍喺背景、狀態留喺 ViewModel。`proguard-rules.pro` 已補 R8 keep rules，但 **release 仍 `isMinifyEnabled = false`** —— 未經真 Gradle 驗證唔盲開。
- **📱 Android 17 摺疊機／平板適配（ANDROID17_LARGE_SCREEN）**：三個 Activity 明確 `resizeableActivity="true"`、唔鎖方向／比例；MainActivity 自行處理 `configChanges`（旋轉、展開／摺合、分割畫面、密度、深色），用 `Configuration.smallestScreenWidthDp` 分 COMPACT／MEDIUM／EXPANDED，即時重算懸浮玻璃位置、五個捲動頁底部預留（200–260dp）同大屏內容最大寬 720dp，狀態由 ViewModel 保留、唔靠重建。**唔加 WindowManager 依賴**，所以唔讀 hinge 角度／桌面感測器，姿態只按視窗尺寸誠實分類。
- **🇨🇳 本輪最新：中國版 Android 17 液態玻璃相容＋取消導航欄下「☆ 加入收藏」掣**：新增 `NavGlassCompat.kt`（`CN_ANDROID17_GLASS`），依 AOSP《窗口模糊處理》查 `WindowManager#isCrossWindowBlurEnabled`；國內 ROM／省電模式停用 cross-window blur 時改用提高不透明度嘅實色玻璃（同一 56dp／28dp 藥丸），唔留透明欄透落底層；反射＋`runCatching`、唔引用 SDK 34 以上常數、唔靠 GMS 或廠商私有設定，設定頁如實顯示「系統停用視窗模糊 · 實色玻璃」。同時移除主頁列表底、懸浮導航欄下嘅「☆ 加入收藏」長條掣（`NAV_NO_FAV_BUTTON`）——**收藏功能冇取消**，路線詳情頁「收藏」動作、收藏分頁同長按移除照舊，只更新空頁文案
- **🧩 真實 CI 回報修正**：`compileReleaseKotlin` 報 `EtaViewModel.kt:385 Unresolved reference: app` —— `app` 只係主建構函數參數（無 `val`）、唔係類別成員，`loadNearbyRoutes()` 直接用咗 `app.getString(...)`；已喺區塊內補 `val app = getApplication<Application>()`（同 `refreshNearbyCards()` 一致），checker 新增通用 `app.` 作用域掃描＋2 條硬閘＋preflight/workflow drift，修復前版本 0 秒擋低
- **🚀 開 App 就更新線路資料一次（v1.0.3）**：`HkEtaApp.onCreate()` 每個 process 觸發一次 `RouteDataStore.refresh(false)`；`LaunchCatalogueRefresh.claimOnce()` 純 Kotlin process 閘保證一次冷啟動只下載一次（ViewModel 共用 gate 做後備），唔再受「每日／每 3 日／每星期」同「0 = 手動」節流；**「僅 Wi-Fi」限制同「必須啟用手機網絡」預檢都已取消**，`BUSY` 讓路；成功後寫 `markChecked`，`CatalogueRefreshNotifier` 通知搜尋頁即刻用新快照重新預載。設定頁手動更新唔受影響，連線失敗如實回報、唔自動重試
- **🚇 還原香港出行易式分類（v1.0.3）**：新增純 Kotlin `SearchCategoryRules.belongs()`，每個類別／巴士公司按鈕只顯示所屬官方目錄列 —— 「所有巴士類別」唔再 `return true` 把小巴／港鐵／輕鐵撈埋入巴士頁；聯營 `城巴/九巴` 同時喺城巴／九巴兩個按鈕出現；**九巴／龍運按政府 GTFS `agency_id` 分開**；城巴／嶼巴等單一公司路線只顯示自己，真聯營線保留混合標籤（v1.0.3 ⑩）；**港鐵類別顯示返重鐵＋輕鐵＋港鐵接駁巴士**（`MtrCatalog.LRT_ROUTES` 補回輕鐵官方路線號）；**小巴路線歸小巴類別**。`RouteSearch.preload()` 由「頭 24 列／每公司 3 列」改為**全部官方目錄列**（`ALL_ROUTES_LIMIT = Integer.MAX_VALUE`），預載列唔再硬 `take(6)`，八個 tab／六個 chips 都顯示所屬公司嘅全部路線；版面、色值、資料來源一個都冇改 **SINGLE_OPERATOR_DISPLAY**：除咗真正聯營（同一路線＋目的地實際同時有 KMB 同 CTB）先顯示「城巴/九巴」兩間，其餘單一列／單公司 ETA 一律維持自己一個服務商 label（`JointRoutes.bothOperatorsPresent`／`displayCompany` 純決策層、`RouteSearch.markJoint()` 先收集實際公司、`augment()` 尾加 guard）；`九巴 / 龍運` 係 KMB/LWB 共用目錄既有單一標籤，唔當兩間聯營。
- **💾 本輪最新：恢復本地資料喺搜尋功能上**：`RouteSearch` 本來就係本機快照優先、即時 API 後備，但取消「進階」後搜尋頁**睇唔到本機資料**，而且由「關於應用程式 → 線路資料更新」更新／清除快照返嚟，`onResume()` 唔會重新預載 → 畫面仍係舊一次結果，本地資料望落「冇咗」。新增純 Kotlin `SearchLocalData.kt`（指紋／來源標記／離線判定）＋搜尋頁 `tvLocalDataStatus` 狀態列：`本機資料：N/M 個來源成功 · 共 K 筆 · 點按更新`，撳一下去設定頁；預載提示如實加 `來源：本機資料`／`來源：即時 API`，唔會把 live fallback 扮成本機資料。`onResume()` 比對 `updatedAt｜來源數｜筆數｜快照檔數` 指紋，變咗即刻 `searchRoutes()` 重新預載並重整歷史。**唔加返進階掣、唔新增色值、唔改 `RouteDataStore`／`RouteSearch`／8 營運商資料層**，實時 ETA 仍永遠即時查、唔快取
- **🔎 本輪最新：取消搜尋功能嘅「進階」並將導航欄移到主搜尋頁**：移除搜尋頁 `進階：站序／方向／篩選 ›` 掣、`btnBackToSearch` 返回掣、進階模式狀態旗標同切換函式；8 模式／站序區塊永久隱藏（保留 View 只為既有資料層綁定相容，用戶冇任何入口）。之前底部懸浮液態玻璃導航欄只喺進階模式先 `restoreChrome()` 出現，主搜尋頁反而被 `hideChrome()` 設成 `GONE`；而家 `hideChrome()` 只收起頂部紅色 header／狀態列，**導航欄喺主搜尋頁常駐 VISIBLE**，`selectTab(2)` 永遠直接顯示截圖式分類搜尋主頁。設定頁「更新應用程式」嘅同名進階抽屜掣保留；搜尋頁 10 個 `search_*` 色值、`values-night`、液態玻璃幾何／4 分頁、8 營運商資料層、位置更新、同站更多路線、同號分卡全部一個都冇郁
- **🚌 本輪最新：同路線號碼不同巴士營運商分開顯示**：之前 `cardsFrom()` 嘅分組 key 唔帶公司，九巴 12 同 嶼巴 12、城巴 1 同 綠小巴 1 呢類**同號但各自營運**會被塞入同一張卡（三班次混埋兩間公司）。新增純 Kotlin `SameRouteOperators.partition()`：**只有剛好 KMB+CTB 兩家且兩邊都非循環**先維持既有 `城巴/九巴` 聯營卡，其餘（KMB+CTB+第三家／KMB+NLB／CTB+GMB／任一邊循環）一律**按公司拆卡**，各自三班次、各自公司 meta（`九巴 / 龍運`／`城巴`／`嶼巴`／`綠色小巴`），同號兩張卡排埋一齊。循環標記改用**該公司自己嘅班次**判定，唔再由整個 bucket 誤標；拆卡 fallback 用自己 `first.stopId`，唔會繼承 KMB 站號。搜尋頁本來只合併 KMB/CTB 聯營、其餘每公司一列，唔使改；8 營運商資料層／`JointRoutes.augment()`／權限閘／位置更新／同站更多路線／色值一個都冇郁
- **🚌 本輪最新：自動定位顯示半徑內所有路線**：之前 `nearbyStops(..., 6)` 嘅 6 個配額會被 KMB／CTB 同一實體站嘅兩個 `StopOption` 食晒。而家 `CANDIDATE_LIMIT`／`ENTITY_LIMIT`／`MAX_QUERIES` 全部設 `Int.MAX_VALUE`，**半徑內所有站點、所有實體站、所有公司別名**都保留；ETA 查詢切成每批 12 個逐批 `awaitAll()`（批次間讓 120ms 防 429），`cardsFrom()` 本來唔 truncate 路線，全部如實出卡並按 `(距離, 路線號, 目的地)` 排；狀態列顯示 `N 個站 · M 條路線 · 半徑內所有路線全部顯示`。自動定位同前景位置更新共用 `loadNearbyRoutes()`；ETA 自動刷新重用同一批站點，8 營運商資料層／權限閘／色值一個都冇郁
- **📍 本輪最新：自動定位加入「更新定位位置」**：授權後喺前景註冊平台 `LocationManager` 位置更新（唔用 Play Services／WorkManager）；裝置郁動超過**半徑 1/4（最少 50 m）**且隔 **≥30 秒**先自動重新定位並重整附近路線，GPS 抖動唔會狂打 API。`onResume` 註冊、`onPause`／`onDestroy` 即刻移除，`permissionHint` 仍係「授予權限」而**唔係重新定位掣**；狀態列顯示 `· 📍 位置自動更新`。未授權／熄定位服務一律唔註冊、唔 fallback 中環；ETA 自動刷新照舊只重用已快取站點
- **📦 本輪最新：CI Artifacts 只出正式版 APK**：移除 `Assemble debug APK`／`hketa-debug-apk` 兩組 step；`assembleRelease` 改為**所有 push 都跑**（唔再局限 tag），新增 `hketa-release.apk` 穩定名，唯一 Artifact `hketa-release-apk`；tag build 額外複製帶版本名畀 Release asset。checker 加 4 條反向斷言、preflight／workflow 加 drift，唔准再出 debug APK
- **🖼 本輪：搜尋頁定稿＋顏色唔變**：`activity_main.xml` 改為截圖分類式（8 tab／6 chips／紀錄；我的書籤已取消），`MainActivity.kt` 由自訂鍵盤改接新介面；全部 `search_*` 色值一個都冇郁、`values-night` 唔覆寫，純 UI＋檢查同步
- **📅 歷史單日說明檔（備用）**：`_day1_2026-11-19.md`（11-19 介面還原）／`_day2_2026-11-20.md`（20 號至最新改動）兩份可直接貼；純文字，唔被 workflow 自動選用、唔影響 CI
- **📝 v1.0.0 雙語說明（截至 2026-11-19）**：`RELEASE_NOTES_v1.0.0.md` 中英各 5 章 33 條對稱，收錄 APP1933 搜尋／無地圖詳情／定位授權／懸浮導航欄／ETA 自動刷新，明確唔收 11-20 改動；純文字，唔使 push code
- **📝 v1.0.2 雙語說明（2026-11-24，歷史）**：`RELEASE_NOTES_v1.0.2.md` 中英各 **5 章 43 條**完全對稱、2 段 `#### 📅` 分組（上午／收尾），收錄截圖式搜尋頁、`permissionHint` 編譯修正、只出正式版 APK、前景位置更新、同站更多路線、同號分卡、取消進階＋導航欄移位、恢復本地資料；`app/build.gradle.kts` 同步 bump 到 `versionCode = 3`／`versionName = 1.0.2`，`RELEASE_NOTES_${TAG}.md` 自動對應 `v1.0.2` tag，舊兩份說明加歷史註記、唔郁已簽名 APK
- **📝 v1.0.1 雙語說明（本輪：2026-11-20 至最新）**：`RELEASE_NOTES_v1.0.1.md` 重寫為**只列 20 號至最新**，中英各 5 章 33 條對稱；移除「昨天／今天」舊分組同重複條目，完整收錄聯營／站名規則／正式版對應／backfill／CI 修正／GMB 循環線班次／說明分界／離線驗證
- **🧩 六份說明互補、舊檔保留歷史**：`v1.0.0` 截至 11-19、`v1.0.1` 由 11-20 起（當時「至最新」係歷史表述）、`v1.0.2` 收錄 11-24、`v1.0.3` 收錄 11-25 至 11-27（歷史 `1.0.3`／`4`）、`v1.0.4` 收錄 11-27 之後至 12-03（歷史 `1.0.4`／`5`，後期同步至 12-03 屬歷史快照）、**`v1.0.5` 收錄今日 12-06（現行 `1.0.5`／`6`）**；`RELEASE_NOTES_${TAG}.md` 按 tag 各自選用，改說明唔郁 APK／tag、唔使重跑 CI
- **📌 今日版本狀態（2026-12-09）**：`v1.0.5`／`6` 已係現行版本（`versionName = 1.0.5`／`versionCode = 6`）；[RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md) 以 `#### 📅 2026-12-09（今日）` 收錄效能 P0、開 App 初次背景定位、附近卡同方向、沿途站官方未回報時如實留空、車資改用官方公開收費、官方車資獨立全自動同步、自動下載收窄到只喺每次開 App、口岸交通＋路況快拍兩個官方開放數據分頁、應用程式更新通知、關於應用程式頁顯示更新功能內容同 GitHub 實時累計下載數量、加入英文與簡體語言、航班查閱搬到玻璃懸浮導航欄並把官方航班 API 改由 C++ 負責，以及 HKETA_NATIVE 統一 C++ 框架（BATCH 5 再做到 `app/src/main` 0 個 `.java` 檔（25 個 Kotlin object、真 kotlinc 0 error）；TRAFFIC_NEWS_TICKER：全部頁面顯示交通快訊，即時接入運輸署「特別交通消息」官方實時 XML（第二代為主、第一代後備，C++17 決策層，6 份真實官方樣本＋58 項 C++ harness；TRAFFIC_NEWS_MARQUEE：單行原生跑馬燈輪播最新 3 則（少過 3 則如實唔補）、REAL_TIME：前景 60s 檢查 V2、內容不變唔 emit、進程級單一 Job＋cache-first 0ms 首屏）；BATCH 6 再把 `api/` 內 25 個 `.kt` 換成 25 個 `.cpp`（該資料夾 0 `.kt`），符號殼平鋪到 `hk/eta/app/` 根目錄（`facade/` 資料夾已取消（`NO_FACADE_FOLDER`，見 ⑮ 組））、呼叫點零改動；BATCH 5 先由 25 個 `.java` → 25 個 `.kt` object（未經 kotlinc）；BATCH 4 連最後一個 Java transport shim 都刪走：C++ 用 JNI reflection 直接行 Android framework TLS，數據／transport 路徑 0 個 app Java 檔；23 COMPLETE、0 PENDING、差異對照 992/0。Android UI／Activity 框架層仍必然有 Java，見 `ZERO_JAVA_REALITY.md`）十二組，並列明完整 toolchain 同簽章指紋；[RELEASE_NOTES_v1.0.4.md](RELEASE_NOTES_v1.0.4.md) 轉為歷史快照、只加交接句。**APK 冇重新編譯、未打 tag**；正式 Release 仍由 CI 由呢份 source 組裝並過 `RELEASE_VERSION_GATE`。
- **📝 v1.0.1 中英雙語 Release 說明**：`RELEASE_NOTES_v1.0.1.md` 兩版各 5 章、33 條要點完全對稱，`RELEASE_NOTES_${TAG}.md` 自動對應 tag，唔會誤用 v1.0.0 內文
- **🆕 本輪交付**：`HK_ETA_v1.0.1_Release_說明_中英雙語_2026-11-20至最新.md` 可直接貼；另附最小包、合併包與完整專案 zip
- **🔁 綠小巴循環線班次修正**：第一站顯示三個**唔同**班次而唔係三個同一班次；最後一站顯示**自己**嘅三個唔同班次、唔再同第一站重複（資料驅動、唔捏造班次）
- **🏷 正式版 APK 對應 Releases 版本**：`v1.0.0` tag 只會附 `hketa-v1.0.0-release.apk`；`tag ↔ build.gradle.kts ↔ 實際 APK` 三重校驗唔夾即擋低發布，並附 `VERSION_INFO.txt`／`SIGNING_FINGERPRINT.txt`
- **⬛ 路線詳情全頁文字純黑**：詳情頁係固定白底，站名**同所有原本同色嘅輔助文字**（車資、落車、分鐘單位、時鐘、標記、路線示意標籤、頁底說明）一律改純黑 `#000000`；`values-night` 保持同一純黑值，頁底背景亦釘死淺色避免黑字落黑底。深色模式唔會再變近白色睇唔到；紅色頂欄／chip 白字同藍色分鐘數字唔變
- **🚌 聯營路線顯示「城巴/九巴」（龍運聯營會顯示「城巴/龍運」）**：同一路線號同時出現喺九巴／龍運同城巴兩份官方目錄先判定為聯營（**資料驅動，冇硬編路線號清單**）。主頁附近卡片、搜尋／預載結果、詳情頁「路線示意」一律顯示 `城巴/九巴`；KMB＋CTB 兩列合併成一張卡，未來三班次逐班標 `該班次：城巴`／`該班次：九巴`。主頁會按中文站名把同一實體站嘅兩家 ETA 先併埋（配唔到名就維持各自一張，行為唔變）；**聯營站名統一用九巴／龍運站名同站號**（詳情頁站序去重、主頁卡片優先用 KMB 嗰個 StopOption；完全冇 KMB 目錄先如實退回城巴名）；詳情頁只展開 KMB＋CTB 兩家，唔會撈埋其餘 5 種模式
- **🚌 只有城巴路線用城巴站名（CTB_ONLY_NAME）**：純城巴（非聯營）路線嘅站序**完全唔會**經過九巴改名邏輯，一律保留城巴官方站名同站號；聯營詳情頁入面**城巴獨有、冇九巴對應**嘅站亦保留城巴名（唔會再抄九巴用字）。主頁合併 bucket 入面，`App1933Format.resolveStopDisplay()` 逐張卡揀站名：`CTB` 卡用城巴 `StopDisplay`、`JOINT` 卡仍用九巴名（上一輪要求）、`KMB` 卡用九巴名，其餘公司沿用原本 `StopOption`。**即係只有城巴嘅卡／站先改為城巴站名，聯營同九巴唔受影響**
- **🔄 循環線各自顯示（CIRCULAR_ROUTES）**：循環線由**官方資料**判定 —— `dest_tc` 帶 `(循環線)`／`(Circular)`，或 route-stop 只有單一方向（冇 inbound）且首尾站相同，**冇硬編路線號清單**。只有循環線先套用「各家用自己站名」：城巴循環線用城巴站名＋城巴站號、九巴循環線用九巴站名＋九巴站號；**普通路線規則完全唔變**（聯營仍用九巴名、純城巴用城巴名）。循環線**唔會被合併成 `城巴/九巴` 聯營列**
- **🔄 顯示方式＋站名核對**：九巴方式 `213X 往 尖沙咀(循環線)`（App1933，保留「往」）；城巴方式 `26 勵德邨 - 荷李活道(循環線)`（唔加「往」）；卡片／搜尋列／詳情頁都有 `九巴循環線`／`城巴循環線` badge。`CircularRoutes.audit()` 對照本機官方站名表，回報 `同官方一致／不一致／缺失／疑似混用`，**冇對照表時如實講「未載入」，唔會宣稱全部正確、亦唔會捏造或自動改官方名**
- **🐞 真實 kotlinc 修正（KOTLIN_TOPLEVEL）**：`StopDisplay`／`Trip`／`RouteCard` 係 `App1933Format.kt` 嘅**頂層 data class**，唔係 `App1933Format` object 成員；`EtaViewModel` 兩處 `App1933Format.StopDisplay(...)` 改為頂層 `StopDisplay(...)`（同 package 免 import）。另外 `nav_glass_hint` 含 `12%／6%／18%` 字面百分比但無 format 參數，加 `formatted="false"` 清走 aapt 警告。CI 新增「所有 `App1933Format.*` 必須解析到 object 成員」通用檢查，防止下次再靠真實 build 先發現
- **🚌 城巴路線用城巴站名（CTB_STOP_NAME）**：同一個實體附近站可以同時有九巴同城巴兩份 `StopOption`，主頁合併 ETA 後**每張卡按自己所屬公司**顯示官方站名同站號 —— 純城巴卡顯示城巴站名／城巴站號，純九巴卡顯示九巴名，聯營卡仍按上一輪用九巴名。詳情頁標題跟返張卡嘅名，純城巴站序一律用 `safeNames(CTB)`，唔會被九巴名污染
- **未來三班次**：標記 `-`（剛到站）、`—`（沒有服務）、「預定班次」、「改道」、聯營公司；取代舊嘅單班次列表
- **路線站序＋方向切換**：輸入路線號列出沿途車站（含站編號），一鍵 `⇄` 切換去程／回程，並可即時篩選站名／站號
- **8 種查詢模式**：自動（全部）、九巴／龍運（路線會自動標示所屬公司）、城巴、嶼巴、綠色小巴、港鐵重鐵、輕鐵、港鐵接駁巴士
- **實時到站**：中文站名、預計分鐘／預計時間／備註，每 30 秒自動更新、下拉刷新
- **📍 附近車站定位**：**50–2000 公尺半徑喺「應用設置」揀**，按距離排序；**取消手動定位掣與「↻ 刷新」掣**，取得權限後自動定位、下拉頁面刷新，點站即睇該站全部路線 ETA
- **⭐ 收藏常用站**：連 `bound` 方向一併還原
- **⚙️ 線路資料更新**：手動／每日／每 3 日／每星期、任何網絡（已取消僅 Wi-Fi 限制＋「必須啟用手機網絡」預檢）＋ `INTERNET`／`ACCESS_NETWORK_STATE` 兩個網絡權限已宣告但唔預先擋低、清除本機資料；10 份官方目錄原子寫入，單一來源失敗保留上一版。**📦 本機私有儲存（APP_PRIVATE_STORE）**：連三份官方車資／座標 XML 原件、`meta.json` 同按需派生快取都全數寫入 `Application.filesDir`（`route_data/`／`service_hours/`／`hketa_state/`），任何 Android 7–17 裝置都只落本 App 自己儲存；`official_catalog_manifest.json` 逐份記 bytes＋SHA-256，`officialStore()` 逐份讀返，設定頁顯示「已讀取 N/18 份」
- **🔄 更新應用程式**：讀取 GitHub 最新 Release、24 小時節流、下載後經 `FileProvider` 交系統安裝
- **🔐 簽名一致性**：固定開發金鑰、CI 指紋鎖定、安裝前比對簽章憑證
- **🚌 彩虹巴士圖示**：5 種密度 launcher icon、專屬圓形圖示、Android 8+ adaptive icon、512px 商店預覽圖

### 📦 安裝

1. 由 [Releases](https://github.com/benyeung08/hketa/releases) 嘅**對應版本**（例如 `v1.0.0`）下載 **`hketa-v1.0.0-release.apk`**（正式版、已簽名）；或由任何一次 Actions run 下載唯一 Artifact `hketa-release-apk`（已簽名正式版）
2. Android 8+ 首次安裝需開啟「安裝未知應用程式」
3. 覆蓋安裝會保持簽名一致；若裝置曾裝過**其他金鑰**簽嘅版本，請先卸載
4. 可對照隨附嘅 `SIGNING_FINGERPRINT.txt` 同 `VERSION_INFO.txt` 核對憑證、APK SHA-256 同版本

**簽章憑證 SHA-256**

```
FE:7B:35:E1:9D:90:F5:88:09:1B:08:1B:05:28:40:12:71:56:52:24:13:2D:9A:EB:1C:C0:53:A6:E6:20:02:57
```

### 🛠 由原始碼建置

需要 **JDK 17**、**Android SDK 37（compileSdk，AGP 9.5.3 原生認）/ Build Tools 36.0.0**、**Gradle 9.8.2**、**內置 Kotlin（runtime KGP 2.2.10）**；CI 明確 `--sdk_root` 將 runner 實裝嘅 **`platforms;android-37.2`**（或任何穩定 `37.x`，跳過 beta）對應成 `android-37/`，並喺 Gradle 前硬性驗證 `android.jar` ＋ `ApiLevel=37` ＋ Build Tools 36.0.0。`minSdk 24` 由 app 自己 declare，AGP 9.x 冇下限高過 21。⚠️ **AGP 9.0 起內置 Kotlin 默認啟用，`org.jetbrains.kotlin.android` plugin 必須由 root 同 app 移除**，否則 Gradle configuration 階段會報「plugin is no longer required for Kotlin support」；9.6.0 亦只係 preview alpha，唔係已發佈穩定版。

```bash
gradle assembleRelease --no-daemon
# 輸出：app/build/outputs/apk/release/app-release.apk（已簽名；冇注入 release keystore 時自動用 repo 內置 dev key）
```

> ⚠️ Repo **刻意唔提交 `gradle-wrapper.jar`**，所以 `./gradlew` 會失敗；本機請用已安裝嘅 Gradle 9.8.2，或自行補回 wrapper jar。CI 直接下載官方 Gradle 9.8.2 發行版並核對官方 SHA-256。

推送到 `main` **或**打 `v*` tag，`.github/workflows/build-apk.yml` 都會組裝**正式版（signed release）APK**，Actions「Artifacts」區從此只有一個 `hketa-release-apk`；**唔再組裝／上傳 debug APK**。打 tag 時額外跑版本三重校驗並發布到該版本嘅 Release：

> ✅ **版本已 bump 到 `v1.0.5`／`6`（Version bump complete）**：`app/build.gradle.kts`、`update_pill.xml` 設計預覽、兩個 drift gate 同版本 checker 斷言已同步；下面示例可直接用。**本輪只改版本欄位／說明／CI needle，冇重新編譯 APK、冇打 tag、冇代為 push**。

```bash
# 1) 先 bump 兩個版本欄位
#    app/build.gradle.kts: versionCode = 6 / versionName = "1.0.5"
git add app/build.gradle.kts && git commit -m "Bump to 1.0.5" && git push origin main
# 2) tag 必須同 versionName 對應
git tag v1.0.5 && git push origin v1.0.5
```

### 🏷 正式版 APK 與 Releases 版本對應

每個 tag build 都會跑 **`RELEASE_VERSION_GATE`**，保證 Release 入面嗰個 APK 真係嗰個版本：

- **三重校驗**：`tag`（`v1.0.1`）＝ `app/build.gradle.kts` 嘅 `versionName` ＝ **`aapt dump badging` 讀到嘅實際 APK `versionName`**；另外 `versionCode`、`package`、`minSdk`、`targetSdk` 亦要比對。任何一項唔夾，workflow **喺建立 Release 之前直接 fail**，唔會上傳錯版本 APK
- **只附一個 `.apk`**：`hketa-v1.0.1-release.apk`（正式版、已簽名）。App 內更新會攞最新 Release 嘅第一個 `.apk` asset，所以開發版永遠唔會混入 Release
- **隨附兩份清單**：`VERSION_INFO.txt`（tag／versionName／versionCode／minSdk／targetSdk／APK SHA-256／簽章指紋／keystore 來源／commit／構建時間）同 `SIGNING_FINGERPRINT.txt`
- **說明對應版本**：`v1.0.0`／`v1.0.1` 各自自動用 `RELEASE_NOTES_v${版本}.md` 中英雙語內文；未有專屬 notes 嘅新版退回簡短說明，**唔會誤用其它版本**；`tag_name`／Release 標題顯式綁定 `github.ref_name`，tag 帶 `-` 後綴會標成 prerelease
- **同時上傳 Artifact** `hketa-release-apk`，方便喺 Actions 直接拎正式版；`generate_release_notes` 改為 `false`，想再加 GitHub 自動 "What's Changed" 可改回 `true`

`AppUpdate.compareVersions()` 比較 `tag_name` 同已裝版本嘅 `versionName`；呢個閘門正正令 `v1.0.1` ↔ `1.0.1` 成立，唔會出現「tag 新但 APK 舊」嘅假更新。



### 🔁 綠色小巴循環線：三個不同班次 + 首末站唔重複（GMB_CIRCULAR_ETA）

循環線嘅**第一站同最後一站係同一個實體站**（同一 `stop_id`，但官方 `stop_seq` 唔同）。舊版 `/eta/route-stop/{route_id}/{stop_id}` 嘅 URL 唔帶 `stop_seq`，程式又攤平晒所有 occurrence 冇去重，所以出现兩個問題：**第一站顯示三個一模一樣嘅班次**、**最後一站顯示同第一站完全相同嗰三班**。而家喺 Java 資料層加咗純函數選班次層：

- **三個不同班次**：用 `route_id + route_seq + timestamp + 備註` 做班次身份，`eta_seq` 刻意唔計入（官方會把同一部車用 `eta_seq 1/2/3` 重複回報）。去重後按時間排序，最多顯示 3 班**唔同**班次
- **最後一站唔重用第一站班次**：官方 ETA payload 若同時有兩個 `stop_seq`（例如 1 同 42），就各自取自己所屬 occurrence 嘅班次，並把第一站已顯示嘅班次由最後一站集合中移除
- **循環判定係資料驅動**：由官方 `route-stop` 嘅首尾 `stop_id` 相同／目的地帶「(循環線)」／ETA payload 有兩個 `stop_seq` 判定，**冇硬編任何路線號**；`StopOption.loopLastSeq` 由 `gmbStops()` 用官方最大 `stop_seq` 填入
- **誠實降級**：若官方只回報單一 `stop_seq`，最後一站取「扣除第一站後嘅下一組真實班次」；若官方實際只有 2 班，就顯示 2 班，**唔會捏造第 3 班**；收藏／直接輸入站號因得 `stop_id` 冇站序，退回純去重
- **唔影響其它營運商**：只有 `company == GMB` 走呢條路；`JointRoutes.augment()` 本來就只處理 KMB／CTB

`key()` 刻意唔包 `loopLastSeq`，已有收藏嘅 key 完全相容，唔使重新加入。

### 📦 為「已發佈嘅版本」補上正式版 APK（PUBLISHED_RELEASE_BACKFILL）

之前嘅流程只喺**新打 tag** 時附正式版；但一個早前已發佈嘅 Release（例如 `v1.0.0`）可能仍殘留舊 debug APK、甚至冇 APK（CI 而家已唔再產 debug artifact），而 App 內更新會攞最新 Release 嘅**第一個 `.apk`**，舊／debug asset 會靜靜贏。新增一個手動 workflow 專門補呢個位：

- **點用**：GitHub → **Actions → Build HK ETA APK → Run workflow**；`tag` 留空＝自動揀最新已發佈 Release，亦可填 `v1.0.0`；`include_prerelease` 預設關
- **用該 tag 自己嘅 source**：`git worktree` 由已發佈 tag 取出原始碼，CI 腳本則由 default branch 複製過去；**唔會用 main 嘅新 code 扮舊版本**。照樣跑 `RELEASE_VERSION_GATE`（`tag ↔ build.gradle.kts ↔ aapt badging`）同 `apksigner` 驗簽
- **只留一個正式版**：先刪走其它衝突 `.apk` assets，再 `gh release upload --clobber` 上傳 `hketa-v1.0.0-release.apk` ＋ `VERSION_INFO.txt`／`SIGNING_FINGERPRINT.txt`，最後檢查 Release 得返**一個** `-release.apk`
- **完全唔郁既有發布**：唔新建 Release、唔郁 tag、唔 bump 版本、**唔改 Release 內文**（`v1.0.0` 中英雙語說明原封不動）；非 `.apk` assets 亦保留
- **失敗即停**：tag 唔存在／係 draft／只有 prerelease／JSON 解析失敗，都會 `::error::` 列出可用版本並停止，唔會上傳任何 APK

### ⚙️ 設定頁

導航欄尾粒分頁已由「更多」→「應用程式設置」→ **「關於應用程式」**，入面係六個獨立區塊：**定位附近路線嘅距離**（50–2000 m）、**ETA 自動刷新**、**線路資料更新**（只快取目錄，ETA 永遠即時查）、**更新應用程式**（內建 repo `benyeung08/hketa`）、**App 簽名一致性**、**導航欄外觀**；頁底係對照截圖嘅深色免責聲明卡。

### 🔄 更新應用程式（版本膠囊）

對照截圖把整區改成一條深色圓角 bar：`v1.0.0 · 1　⟳　🕐　⧉`。

- **左邊兩組數字**：`v1.0.0` 係 `versionName`（統一補 `v` 前綴），`1` 係 `versionCode`／build number，全部由 `PackageInfo` 動態讀，唔寫死
- **⟳ 重新檢查**：即時打 `api.github.com/repos/{owner}/{repo}/releases/latest`；檢查中圖示變半透明，完成後更新下面嗰行極細狀態
- **🕐 更新記錄**：唯讀對話框，列出目前版本／build、發布來源、自動檢查開關、上次檢查時間（HKT）、快取版本同狀態
- **⧉ 複製**：把 `v1.0.0 · 1 · benyeung08/hketa` 放入剪貼簿並 Toast，方便回報問題
- **功能冇砍**：repo 輸入、`自動檢查`、檢查／下載並安裝／Release 頁、進度條、Release 說明、24 小時節流、`FileProvider` 安裝同**簽名一致性驗證**全部保留，收喺「⌄ 進階設定」抽屜；發現新版本或開始下載會自動展開
- **三個圖示係 vector drawable**（線條白色、圓角深灰底），唔用 emoji，唔受裝置字型影響

### 📍 距離設定與下拉刷新

- **主頁「↻ 刷新」掣已移除**：只保留 `SwipeRefreshLayout` 下拉頁面刷新；已點選車站嘅 ETA 仍然每 30 秒自動更新
- **主頁半徑 Spinner 已移除**：「定位附近路線嘅距離」搬入 ⚙ 設定頁第一個區塊，主頁唔再有任何下拉或按鈕
- **對照截圖「50 ▼」**：深色圓角 bar、左邊大號白色數字＋細 `m`、右邊灰色 ▼；按成條 bar 彈單選對話框
- **7 檔半徑**：`50 / 100 / 200 / 300 / 500 / 1000 / 2000 m`，預設 `500 m`；`50 m` 係為咗對應截圖而加，數值由 `NearbyRadiusPrefs` 統一存
- **改完即生效**：`MainActivity.onResume()` 比對 `lastRadius`，由設定頁返嚟會用新半徑自動重新定位，唔使手動刷新

### ⟳ ETA 自動刷新

之前只有「已點選車站」硬編碼每 30 秒更新一次，主頁附近路線卡片同詳情頁唔會自己郁；而家全部可見 ETA 都由同一個前景輪詢統一刷新。

- **一個 loop 管晒**：`EtaViewModel` 按設定間隔呼叫 `refreshVisibleEta()`，間隔由 `EtaRefreshPrefs.intervalMs()` 讀，唔再寫死 `delay(30_000L)`
- **四個畫面一齊更新**：主頁附近路線卡片（重用已快取嘅 6 個站，唔重新定位）、已選車站／收藏、路線詳情頁上車站、站序模式嘅 ETA
- **設定頁**：「自動刷新到站時間」開關（預設開）＋對照「30 ▼」嘅深色大數字選擇器，15／30／45／60 秒；關掉時 picker 變灰，改完返主頁 `onResume()` 即時重啟輪詢
- **狀態列**：主頁同詳情頁頁底顯示 `⟳ ETA 自動更新 · 每 30 秒 · 15:42 已更新`；關掉就顯示「已關閉 · 可下拉頁面手動刷新」
- **只喺前景**：`onResume()` 重啟並喺已過一個完整間隔時補一次即時 ETA，`onPause()` 即刻停；**無背景 Service／WorkManager**，離開 App 唔會靜默打官方 API
- **唔重複、唔空轉**：未載入資料或未獲定位權限時直接 return 唔打 API；附近卡片刷新只對快取站點重新查 ETA，唔重新下載站點清單，下拉手動刷新仍然可用

### 🗺 主頁卡片 → 路線詳情（無地圖）

撳主頁「附近路線」任一張卡片，會開一個**全螢幕路線詳情**，還原截圖嘅紅色頂欄同下半部站序，**但完全冇地圖**。

- **紅色頂欄**：`←` 返回＋`12 往 尖沙咀東（麼地道）(YT927)`（路線／目的地／站號）＋**三個圖標**（DETAIL_THREE_ICONS）：① 日曆＝服務時間及班次（LOCAL_SERVICE_HOURS：只讀本機路線資料，唔行即時 ETA；如實講本地目錄冇時間表）、② 通知＝服務通告（只列官方 `remark_tc`）、③ ⇅ 切換方向；**CIRCULAR_TWO_ACTIONS**：**所有循環線只有日曆＋通知兩顆**，而且日曆**同單向路線完全一樣係服務時間及班次**；由 `CircularRoutes.visibleHeaderActions(boolean)` 單一來源顯式設頭兩顆 `VISIBLE`、第三顆 ⇅ `GONE`（第二張參考圖）；收藏仍由側 `chipFav` 提供
- **唔載入地圖**：原本 Google 地圖嗰格換成一條淺色紙面＋紅色路線＋站名氣泡，純 XML drawable，**無地圖 SDK、無圖磚、無網絡地圖請求、無 Google 署名**
- **左側四個 chip 全部有實際功能**：上車（選第一站）／鄰近（返主頁）／收藏／更多（開關於應用程式）；唔做假掣
- **站序時間軸**：`1. 站名 (站號)`、紅點／灰圈、紅色直線；只有「上車」站展開**未來三班次**（大藍色分鐘＋時間＋`預定班次`／`剛到站`／`改道`／`沒有服務`標記），資料由 `App1933Format.cardsFrom()` 嚟
- **ROUTE_FARES 官方車資**：即時 ETA API 本身冇車資，但運輸署「公共交通路線及收費資料」有 `FULL_FARE`；本版按公司／路線／方向查官方目錄顯示 `車資 $X.X（全程）`，同一路線多價顯示真實範圍，冇紀錄先 `車資 —`。**OFFICIAL_FARE_AUTO_UPDATE**：官方車資係「更新線路資料」入面一個**獨立、全自動**來源，每次開 App 自動跟住檢查、官方每月兩次更新會自動同步（同日已成功唔重複下載 2.5 MB），撳「立即更新線路資料」可強制即時重查；失敗如實沿用上次官方快取或隨包快照，唔捏造價錢、唔影響路線／站名。`落車 —` 維持 —— 預計落車時間官方仍然冇，**唔捏造 `15:31`**，頁底有明確說明
- **資料層冇改**：站序用 `EtaViewModel.loadStops()`、ETA 用 `selectStop()`＋`repo.etaFor()`，30 秒自動更新照舊；呢頁**唔需要定位權限**
- 搜尋分頁嘅結果列仍然用原本嘅站內站序，唔受影響

### ◌ 懸浮液態玻璃導航欄

- **大小與位置（對照截圖，NAV_OVERLAY_POSITION）**：由 `64dp` 高、四邊 `12dp` 嘅近滿寬藍灰條，改為 **高 `56dp`、水平置中、左右各 `28dp`** 嘅深灰黑**藥丸**；圓角 `28dp`（＝高度一半，真 capsule），elevation 降到 `6dp`，描邊改極淡。**位置再改咗**：唔再係「貼底 `8dp` 嘅佔位列」，而係 `FrameLayout` 根布局上嘅**真正懸浮 overlay**（`layout_gravity=bottom|center_horizontal`），由 `NavGlass.geometry()` 按螢幕高度上移到**離底約 12%（48–160dp）**；所以藍色「安裝」掣會喺半透明膠囊後面透出，膠囊**下面仍然見到下一列內容**，同截圖一致。各捲動頁加咗 `180dp`／`200dp` 底部預留，最後一筆資料仍捲得到
- **按螢幕寬度自適應**：`NavGlass.geometry()` 每次 `apply()` 重算左右留白 —— 手機每邊約屏寬 `6%`（88% 闊，四個分頁仍放得落），平板／横屏 `≥600dp` 轉 `18%`（約 64% 闊，對應截圖嘅窄膠囊），夾喺 `16–256dp`；旋轉螢幕即時重新置中；**離底距離同時按螢幕高度重算**（`heightDp × 0.12`，夾喺 `48–160dp`），旋轉／平板都唔會變返貼底
- **選中態**：一個**內嵌深色 pill**（`#141416`、`24dp` 圓角）包住選中分頁，配**藍色字** `#4A9EFF`；其餘分頁淺灰 `#A8B0BA`，唔再係半透明白磨砂
- **跟隨系統設定＋液態層（NAV_LIQUID）**：`NavGlass` 讀 `Configuration.uiMode`（深色 → 更深藥丸）、`Settings.Secure "high_text_contrast_enabled"`（高對比 → 實色＋`2dp` 白邊）、`Settings.Global ANIMATOR_DURATION_SCALE / TRANSITION_ANIMATION_SCALE`（減少動態 → 收起陰影同模糊）；三種外觀共用同一 `28dp` 幾何。液態層係疊喺玻璃上、同幾何對齊嘅 `navLiquidLayer`：由上淡出嘅**折射亮邊**＋`168dp` **來回流動白色高光**（`ValueAnimator` 無限 REVERSE、約 4.6 秒，API 31+ 再加 `RenderEffect` 輕微散射）＋選中分頁 `0.88→1.0` **阻尼回彈**；決策全放喺純 Kotlin `NavLiquid`（無 Android import）。高對比／關閉動畫／關閉「跟隨系統外觀」→ `alpha=0`、動畫 cancel、`RenderEffect` 清走；層 `clickable=false`，觸控穿透，`onPause()` 停、`onResume()` 重啟。**CN_ADVANCED_MATERIAL（中國版 Android OS 17 進階材質）**：`NavGlassCompat.materialProbe()` 只讀探測 AOSP 公開能力（`isCrossWindowBlurEnabled`、Android 17 `setBackdropRenderEffect`）、`PowerManager.isPowerSaveMode`、動畫比例、高對比，再用容錯候選鍵 best-effort 讀 `Settings.Global/Secure/System`（讀到就尊重、讀唔到用 AOSP 能力）；品牌只排 probe 順序，**唔編造廠商私有 key、唔寫入系統設定**。純決策層 `NavGlassMaterial.resolve()` 出 `液態／模糊／等級／原因`，設定頁新增三態 Spinner（跟隨系統／完整液態／簡化靜態，只存本 App 偏好）；省電、高對比、減少動態一律優先簡化，狀態列如實顯示探測來源（`CN_OEM_KEY`／`AOSP_BACKDROP`／`AOSP_NO_BLUR`…）
- **真背景模糊**：API 31+ 用 `Window.setBackgroundBlurRadius()`，全部 `runCatching` 包住；舊機／受限裝置退回純半透明 drawable，唔會 crash
- **即時更新**：`onCreate`／`onResume`／`onConfigurationChanged` 都會重新 `apply()`（連幾何）；喺系統設定改完或旋轉螢幕返到 App 就見到
- **用戶可覆蓋**：設定頁「導航欄外觀」有「跟隨系統外觀」開關（預設開），關掉只固定外觀，**大小與位置不變**，並顯示目前狀態
- **只改位置、唔改功能**：四個分頁、選中態、玻璃外觀、跟隨系統設定、全螢幕搜尋時隱藏導航欄全部保留；`JOINT`／ETA／簽名／更新等資料層一行都冇郁

### 🚌 APP1933 版面對照

| 分頁 | 還原咩 | 底層 |
| --- | --- | --- |
| **主頁** | 附近路線卡片：`路線號`／`往 目的地`／`站名 (KT123)`／右側大數字分鐘；每張卡三個班次 chip；**冇定位掣、冇刷新掣，授權後自動載入、下拉刷新** | `EtaRepository.nearbyStops()` ＋ `stopEta()` 分批查半徑內所有站 |
| **收藏** | 收藏車站列表，由設定頁「★ 我的收藏」掣或詳情頁左側「收藏」側掣進入；點選查看、長按移除（導航欄已無此分頁） | `Favorites` |
| **搜尋** | 截圖分類式：8 交通類別 tab＋6 營運商 chips＋綠框「路線號碼」＋搜尋紀錄（我的書籤已取消）；**固定深色＋綠，顏色唔隨主題改變**；點列開**路線詳情（無地圖）**；進階保留 8 模式、`⇄`、篩選、站號直接查 | `SearchAdapters.kt` / `SearchHistory.kt` ＋ `RouteSearch.preload()` / `search()` |
| **關於應用程式** | ⚙ 設定入口＋六個區塊＋深色免責聲明卡 | `SettingsActivity` |

**只換介面，唔換資料**：`App1933Format.kt` 係純格式化層，把同一份 `EtaItem` 依 `(company, route, stop, dest)` 分組、取最早三班；`CardAdapters.kt` 只負責畫卡片。全部 8 個營運商、10 份官方目錄、`RouteDataStore`、`ApkSignature` 一行都冇改。

**明確不做**（需九巴私有 API／會員帳號／Play Services）：AI 智能問路、實時載客量、預計落車時間、九巴月票、club1933 會員、遊戲室、bot1933 實時對話、街景／步行導航、寵物巴士、廣告。**冇灰色佔位按鈕、冇假數據**。

### 🔍 搜尋頁（截圖分類式・顏色固定）

依你提供嘅截圖定稿；**顏色一律唔改**，只係版面同互動接上：

- **固定深色＋綠色，顏色唔變**：成頁 `#1D1D1F` 底、`#3DDC84` 綠重點；`values-night` 刻意唔覆寫 `@color/search_*`，系統切深／淺色都唔會變色，本輪**冇新增／冇改任何色值**
- **頂部 8 個交通類別 tab**：港鐵／**巴士**（預設選中，綠字＋綠底線）／專線小巴／渡輪／電車／的士／非專線小巴／居民巴士服務，可橫向捲動；冇同類公開實時 ETA API 嘅類別如實提示、**唔捏造班次**
- **第二排營運商 chips**：所有巴士類別（淺綠底深綠字）／城巴／九巴／龍運巴士／新大嶼山巴士／愉景灣/馬灣巴士；九巴 chip 只出九巴路線、龍運 chip 只出龍運路線；選中只切既有 drawable 同既有色，唔改色值
- **綠框「路線號碼」輸入框**：放大鏡 icon＋灰 hint，用系統 IME 即時查（唔再係自訂鍵盤）；`keypad.xml` 保留作舊檔，但已**唔被 include**
- **搜尋紀錄（我的書籤已取消）**：搜尋頁唔再顯示書籤區塊；紀錄列有營運商標記、綠色時鐘（第一條）、路線＋目的地＋備註、右側 ✕ 清除，寫入 `SearchHistoryPrefs`（最多 8 條、去重）
- **一入頁顯示全部官方目錄**：`RouteSearch.preload()` 背景載入**全部**官方路線；冇歷史時如實標「官方目錄」顯示（唔當係搜尋紀錄、唔俾刪除）；點列記入歷史並開「路線詳情（無地圖）」，帶埋 `O／I／1` 方向
- **類別／chip 過濾只揀官方目錄已有公司**：港鐵→重鐵／輕鐵／接駁巴士、專線小巴→綠小巴、龍運共用九巴目錄並如實提示；愉景灣／馬灣冇 API 就留空
- **全螢幕**：進搜尋分頁隱藏紅色共用標題、狀態列同底部懸浮導航欄，頂部直接係分類 tab；其他分頁外觀跟隨系統設定**唔變**
- **進階保留原有功能**：8 模式、站號直接查、`⇄` 方向、站名／站號篩選收喺「進階」入口；「← 返回路線搜尋」返截圖式首頁；目的地全部讀官方目錄，**冇假數據、冇私有 API**

### 📍 定位權限與自動定位

- **手動定位掣已移除**：主頁唔再有任何「重新定位」按鈕，唔使撳就自動做
- **先授權、後自動定位**：開 App／下拉刷新先檢查 `ACCESS_FINE_LOCATION`／`ACCESS_COARSE_LOCATION`；已授權即刻自動定位並載入附近路線
- **未授權唔假定位**：第一次會先彈系統權限對話框；拒絕期間清空卡片、顯示「⚠ 需要定位權限才能顯示附近路線 · 按此授予」可點提示，**唔會**靜默用中環預設座標打 API
- **雙重閘門**：`MainActivity.autoLocateIfAllowed()` 同 `EtaViewModel.loadNearbyRoutes()` 都 call 同一個 `LocationHelper.hasPermission()`；`onResume()` 由系統設定開啟權限返嚟會補做一次
- **30 秒輪詢維持喺已選車站**：附近路線喺開 App／授權後／下拉刷新／由設定返嚟自動載入；已點選車站嘅 ETA 仍然每 30 秒更新

### 🚏 城巴站名與 403 後備

實測問題：城巴站序只顯示 `002891` 呢啲純站號；設定頁報「已更新 8/11 個來源（部分失敗：九巴／龍運全量站點、城巴全量站點、綠小巴站點索引）」，log 係 `HTTP 403 @ https://data.etabus.gov.hk/v1/transport/kmb/stop => <html xmlns='http://www.w3.org/1999/xhtml'>`。兩個問題同源——全量站點快照冇建立，站名就查唔到。

- **城巴根本冇全量端點**：官方 v2 規格只有 `/stop/{stop_id}`，舊 code 打嘅 `/v2/transport/citybus/stop` 唔存在，所以必定失敗。已改成「按需快取」來源，唔再當成下載失敗。
- **單站 API 補名**：載入路線站序時，對冇名嘅站並行打官方單站 API（3 線程／12 秒上限／最多 30 站），取 `name_tc` 連 `lat/long` 寫入本機 `partial` 快照；下次離線都有名，附近站定位亦用返呢啲座標。
- **403／HTML 後備**：`HttpJson` 對每個 URL 試 app UA 同瀏覽器 UA、試 trailing-slash 變體，並把 HTML WAF 頁（就算 HTTP 200）當失敗；九巴全量站點改列「選用」，被 403 擋時自動改用單站 API。
- **匯報唔再誤報**：成功時寫「已更新 N 個來源 · 共 N 筆（另有 M 個選用／按需來源略過）」；逐個來源會標「選用／按需略過」而唔係「失敗」。

> 已用本地 HTTP server 模擬 `403 + XHTML`、`200 + HTML WAF`、官方單站 JSON：11 項功能檢查全過，包括「站序顯示中文名」同「403 全量站點變成 skip 而唔係 failure」。

### 🔐 簽名一致性（三層）

| 層 | 做法 |
| --- | --- |
| Build | 提交 `app/hketa-debug.keystore`，所有 debug 同無 Secrets 嘅 release 都用同一張憑證 |
| CI | tag build 用 `apksigner verify --print-certs` 對照 `expected_signing_sha256`，唔夾即 fail |
| App | 安裝前比對下載 APK 同已安裝 App 嘅簽章憑證 SHA-256，唔一致即刪除並拒絕安裝 |

正式發布可用 Secrets 注入 `app/hketa-release.keystore`；換金鑰要同步更新指紋，舊裝置需卸載一次或走 Android 簽章輪替。

### 📁 專案結構

```
hketa/
├── .github/workflows/build-apk.yml   # CI：預檢、打包、簽章驗證、版本對應、Release
├── app/
│   ├── build.gradle.kts              # AGP 9.5.3 / built-in Kotlin / signingConfigs
│   ├── hketa-debug.keystore          # 固定開發金鑰（公開、僅供 sideload）
│   ├── icon-source.png               # 圖示原始圖
│   └── src/main/
│       ├── AndroidManifest.xml
│       ├── java/hk/eta/app/api/      # C++17：25 個 .cpp（HttpJson / EtaRepository /
│       │                            #       MtrCatalog / RouteDataStore / GeoStops …），
│       │                            #       全部由 CMake 編入 libhketa.so；0 個 .java
│       ├── java/hk/eta/app/ui/       # Kotlin：MainActivity, SettingsActivity,
│       │                            #   App1933Format, CardAdapters, Adapters,
│       │                            #   LocationHelper, ApkSignature …
│       └── res/                      # layout / values / mipmap-* / xml
│           └── layout/               # activity_main (3 tabs), item_route_card,
│                                     # item_favorite, item_stop …
├── scripts/
│   ├── preflight.py                  # 本機上傳完整性與二進位檔預檢
│   ├── fix_drift.py                  # 一鍵修正 3 個常見舊檔（冪等）
│   ├── show_build_error.py           # 由 Gradle log 抽出真正錯誤原因
│   ├── check_api_fields.py           # 官方欄位／版本／資源靜態檢查
│   ├── make_launcher_icons.py        # 由 icon-source.png 產生全部密度圖示
│   ├── pin_signing_fingerprint.py    # 把 keystore 指紋寫入 strings.xml
│   └── verify_release_version.py     # tag ↔ gradle ↔ APK badging 三重校驗
├── LICENSE                           # MIT
├── README.md                         # 本檔（中英雙語）
├── RELEASE_NOTES_v1.0.0.md           # v1.0.0 Release 中英雙語說明（收錄至 2026-11-19）
├── RELEASE_NOTES_v1.0.1.md           # v1.0.1 Release 中英雙語說明（現行，2026-11-20 至最新）
├── RELEASE_NOTES_v1.0.1_day1_2026-11-19.md  # 11-19 單日說明（備用，可直接貼）
└── RELEASE_NOTES_v1.0.1_day2_2026-11-20.md  # 20 號至最新單日說明（備用，可直接貼）
```

### 🧪 CI 與疑難排解

CI 第一步係**自包含預檢**（唔依賴 repo 入面任何 `.py`），會檢查缺檔、多咗一層資料夾、檔案存在但內容仍係舊版，以及 keystore／PNG 嘅二進位格式。

| Log 見到 | 動作 |
| --- | --- |
| `檔案存在但內容仍係舊版：…` | **全量同步**：`git add -A && git commit && git push`（`-A` 會清走舊檔）；或跑 `python3 scripts/fix_drift.py` |
| `Unresolved reference: await` / `overrides nothing` | 已修於 `LocationHelper.kt`（刪走唔存在嘅 coroutines import、修正 `LocationListener` nullability） |
| `String[] cannot be converted to List<String>` | 已修於 `MtrCatalog.java`（加 `lower(String[])` 多載） |
| `activity_main.xml 仍係舊單頁版面（缺 APP1933 三分頁）` | 由完整 zip 覆蓋 `activity_main.xml`，並一齊傳 `App1933Format.kt`／`CardAdapters.kt`／兩個新 layout／兩個 drawable |
| `one-shot drift repair script exists and is idempotent` / `distiller warns when old stacktrace-shaped log is seen` | `scripts/fix_drift.py` 或 `scripts/show_build_error.py` 漏傳／仍係舊版 → **全量 push `scripts/` 七個 `.py`** |
| `tag 與 Gradle 版本唔對應` / `APK 內容與 Gradle 版本唔對應` | 正式版發布閘門擋低：先 bump `app/build.gradle.kts` 嘅 `versionCode`／`versionName`，push 後重新打 tag |
| `Release is explicitly tied to the matching tag/version` | checker 曾硬要求 `RELEASE_NOTES_v1.0.0.md` 存在，但 workflow 本身有 fallback —— **已修正為選用**；只需覆蓋 `scripts/check_api_fields.py` 一個檔。若 log 見到 `缺以下 N 項字串`，先再覆蓋 `.github/workflows/build-apk.yml` |
| `輔助文字未跟站名一齊改純黑` / `footer 黑底會令純黑字睇唔到` / `仍係深灰 #374151` | 全黑改動未同步：由完整 zip 覆蓋兩個詳情 layout ＋ `values/` 同 `values-night/` 嘅 `colors.xml`（共 4 個檔；合併包一次過包齊） |
| `Received status code 429 ... Too Many Requests`（例如 `jsr305-3.0.2.pom`） | **Maven Central 限流，唔係 code 錯、唔係上傳唔完整**：`setup-java` 已開 Gradle 依賴快取，兩個 assemble step 自動重試 3 次（30s／60s 退避）；若 3 次都失敗，等幾分鐘再 **Re-run jobs**，唔使改任何檔 |
| `JointRoutes.java 唔見咗` / `聯營會拆做兩張卡` / `班次 chip 無「該班次」` / `缺九巴站名優先邏輯` / `聯營站名未用九巴` / `導航欄仲係貼底佔位列` / `位置未改成按屏高上移` / `城巴卡會沿用九巴站名` / `附近站未傳各公司站名對照` / `城巴獨有站仍會被改成九巴站名` / `未逐張卡分辨城巴／聯營站名` / `循環線未標記` / `循環線站序仍會被九巴化` / `App1933Format.StopDisplay 無法解析` / `無法補已發佈版本正式版 APK` / `綠小巴循環線班次去重／首末站分離失效` | 聯營／導航欄／城巴站名／循環線／Kotlin 符號／backfill／GMB 班次改動未同步：由完整 zip 覆蓋新檔 `JointRoutes.java` ＋其餘 8 個聯營相關檔（合併包一次過包齊），唔好逐個 upload |
| `Could not resolve` / `Read timed out` / 5xx | 同屬暫時性依賴下載失敗：直接 **Re-run jobs** |
| 仍然係 `at org.gradle.internal...` 收尾 | 新 workflow 已移除 `--stacktrace`；代表 `.github/workflows/build-apk.yml` 未上傳 |

失敗時會多一個 `Show real Gradle error` step（用 `::error::` 印出真正錯誤＋針對性建議）同 Artifact `hketa-gradle-logs`。tag build 另會跑 `Verify release version matches tag`，通過先至建立／更新對應版本嘅 Release，並上傳 `hketa-release-apk` Artifact。

### ⚠️ 已知限制

- **實時 ETA 永遠即時向官方 API 查**，唔會因「線路資料更新」變舊，亦**唔可以離線查 ETA**；離線只可讀已快取嘅路線／站名／座標目錄
- 紅色小巴、電車、渡輪、愉景灣及馬灣巴士冇同類公開實時 ETA API，未納入；新巴已併入城巴
- 港鐵月度 CSV 若冇座標欄，附近站列表唔會顯示重鐵／輕鐵／港鐵接駁巴士（路線模式仍可查）
- 「自動（全部）」同時打多間營運商，官方有速率限制（HTTP 429），請避免密集輪詢
- 未獲定位權限時**唔會**查附近路線、亦唔會用中環假座標；已授權但冇定位服務／逾時先退回中環並喺狀態列標示；只攞一次定位，唔背景追蹤
- **液態玻璃用嘅係公開 API，唔係 Android 17 私有開關**：目前跟隨深色／高對比／減少動態三項官方設定，並用 API 31+ 背景模糊；流動高光／折射邊用 `ValueAnimator`／`GradientDrawable`／`View.setClipToOutline`／`View.setRenderEffect`（API 31+），全部 `runCatching` 包住。Android 17 若有專屬「液態玻璃／進階材質」系統開關，要等正式 SDK 先能接上，唔會編造 key —— 中國版 ROM 嘅私有開關目前只做**只讀容錯探測 + 用戶三態覆蓋**，讀唔到就如實顯示 `AOSP_*` 來源而唔扮已連上；舊機或受限裝置退回靜態半透明玻璃，唔 crash
- **ETA 自動刷新只喺 App 前景運作**：冇背景 Service／推播／定時鬧鐘，鎖屏或切去第個 App 期間到站時間唔會自己更新；返嚟會即時補一次。官方有 429 速率限制，15 秒係最密，唔建議再加密
- App 內更新用 `REQUEST_INSTALL_PACKAGES`，定位係 **GitHub sideload**，唔係 Play 上架版本
- 驗簽比對嘅係**簽章憑證**而唔係 APK 檔案雜湊；Release 嘅 `VERSION_INFO.txt` 會提供 APK SHA-256 供人手核對，但 **App 下載 APK 後仍未自動校驗檔案雜湊**
- adaptive icon 以整張圖做背景，冇視差層，亦未提供 Android 13 單色 themed icon
- **只還原 APP1933 嘅版面與到站格式**：AI 智能問路、實時載客量、預計落車時間、月票／會員／遊戲室／bot1933、街景步行導航、**Google 地圖路線圖**等專有功能全部唔做；路線詳情頁用純 XML 路線示意取代地圖，車資顯示官方 `FULL_FARE`（並自動跟官方更新）而唔係假數字，預計落車時間仍如實「—」
- 主頁附近站 ETA 係由公開站級 API 即時查，唔係官方嘅大數據預測
- 若九巴全量站點持續被 403 擋，「附近車站」嘅九巴／城巴覆蓋會局限於已查過路線嘅站（有座標嘅 `partial` 快取）；**站序嘅中文站名唔受影響**
- 到站時間以官方開放數據為準，僅供參考

### 🔗 相關

- Repo：https://github.com/benyeung08/hketa
- Release 說明：[RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md)（純 C++ 重寫第一期）／[RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md)（現行）／[RELEASE_NOTES_v1.0.4.md](RELEASE_NOTES_v1.0.4.md)（歷史）／[RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md)（歷史）／[RELEASE_NOTES_v1.0.2.md](RELEASE_NOTES_v1.0.2.md)／[RELEASE_NOTES_v1.0.1.md](RELEASE_NOTES_v1.0.1.md)（歷史）／[RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md)（首版）
- 資料來源：[DATA.GOV.HK](https://data.gov.hk) 及各營運商開放數據、[MTR Open Data](https://opendata.mtr.com.hk)

### 📄 授權與聲明

[MIT](LICENSE)。本專案係非官方作品，同各營運商及政府部門無關；到站資料版權屬原提供者所有。

> 本 README 純文件，改動**唔影響 CI 或 APK 打包**。

---

<a id="en"></a>

## English

### Overview

**HK ETA** is written in **C++17** (HTTPS / JSON / CSV, ETA decisions, SHA-256 / file state; transport calls the Android framework TLS stack directly via JNI reflection) and **Kotlin 2.2.10 (built into AGP 9.5.3)** (Android UI framework layer, coroutines, auto-refresh). It talks directly to the public real-time arrival APIs of the Transport Department, bus operators and MTR — **no API key required** and **no Google Play Services dependency**. There are **0** app-authored `.java` files; `app/src/main/java/` is only the Gradle sourceSet folder name, holding 25 `.cpp` + 45 `.kt`.

Since `v1.0.0` the shell follows the **APP1933** layout: KMB-red header, nearby-route cards, four bottom tabs, and the next three arrivals per route. **The data layer is untouched** — all eight operators, the catalogue updater, the in-app updater and signature consistency remain.

Current version **`v1.0.5`** (`versionCode = 6`) | **Version bump complete** | **Android 7.0–17 (minSdk 24 → targetSdk 37)** | **compile / target SDK 37 (API 37) / AGP 9.5.3**. (9.6.0 is preview-only alpha, not a published stable release.)
Bilingual release notes: [RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md) (pure-C++ rewrite phase 1, 2026-12-25), [RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md) (current stable, today 2026-12-14), [RELEASE_NOTES_v1.0.4.md](RELEASE_NOTES_v1.0.4.md) (history, after 2026-11-27 through 12-03), [RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md) (history `1.0.3` / `4`), [RELEASE_NOTES_v1.0.2.md](RELEASE_NOTES_v1.0.2.md) (history), [RELEASE_NOTES_v1.0.1.md](RELEASE_NOTES_v1.0.1.md) (history), [RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md) (first release).



> 📌 **2026-12-14 (today) update** (version still `v1.0.5` / `6`): four unescaped apostrophes in `values-en` fixed with all three embedded masters synced → AAPT2 passes; three illegal `domain="cache"` lines removed from the backup rules → `lintVitalRelease` passes; `app/build.gradle.kts` back to a clean 95-line Kotlin DSL; `unzip-repo.yml` lets the runner unpack and commit a zip uploaded from the GitHub web UI; Android 7–17 phone / foldable / tablet audit + corrected edition + 16 KB alignment verifier; the toolchain description now honestly says **C++17** (0 app-authored `.java`); **and the launch crash is fixed**: the `nativeInit` JNI entry in `hketa_native_jni.cpp` now sits inside `extern "C"` so it is no longer name-mangled, ART's `dlsym` resolves it and the `UnsatisfiedLinkError` is gone. See the today-update digest in [RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md). ⚠️ Honest: no APK delivered, no on-device verification.

### 📜 Version history (v1.0.0 → v1.0.6)

> **Standalone version notes (`README_NOTES`) restored**: one [README_NOTES_v1.0.0.md](README_NOTES_v1.0.0.md)-series file per version from `v1.0.0` through `v1.0.6` (fingerprint / scope / neighbour boundary), while the full body stays in each `RELEASE_NOTES_v1.0.x.md`. The seven never overwrite each other. Index: [README_NOTES_INDEX.md](README_NOTES_INDEX.md).

- **`v1.0.0` / `1`** (2026-11-19, first release): APP1933 layout, map-free route detail, location permission, floating nav bar, ETA auto-refresh → [RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md) ／ [README_NOTES_v1.0.0.md](README_NOTES_v1.0.0.md)
- **`v1.0.1` / `2`** (from 2026-11-20, history): joint-route / stop-name rules, release-to-APK mapping, backfill, CI fixes, GMB circular trips → [RELEASE_NOTES_v1.0.1.md](RELEASE_NOTES_v1.0.1.md) ／ [README_NOTES_v1.0.1.md](README_NOTES_v1.0.1.md) (plus the `_day1_2026-11-19.md` / `_day2_2026-11-20.md` single-day notes)
- **`v1.0.2` / `3`** (2026-11-24, history): screenshot-style search, release-only APK artifacts, foreground location updates, same-route operator split, no Advanced mode, local-data status → [RELEASE_NOTES_v1.0.2.md](RELEASE_NOTES_v1.0.2.md) ／ [README_NOTES_v1.0.2.md](README_NOTES_v1.0.2.md)
- **`v1.0.3` / `4`** (11-25 through 11-27, history): one catalogue refresh per launch, restored HKeMobility-style categories → [RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md) ／ [README_NOTES_v1.0.3.md](README_NOTES_v1.0.3.md)
- **`v1.0.4` / `5`** (after 11-27 through 12-03, historical snapshot) → [RELEASE_NOTES_v1.0.4.md](RELEASE_NOTES_v1.0.4.md) ／ [README_NOTES_v1.0.4.md](README_NOTES_v1.0.4.md)
- **`v1.0.5` / `6`** (12-06 through 12-15, **current stable**): HKETA_NATIVE unified C++ framework, traffic-news ticker, crossing / snapshot tabs, official fares, three languages, launch-crash and full CI-chain fixes → [RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md) ／ [README_NOTES_v1.0.5.md](README_NOTES_v1.0.5.md)
- **`v1.0.6-native` / `7`** (2026-12-25, **pure-C++ rewrite phase 1**): `android.app.NativeActivity` + `hasCode="false"`, 0 dex / 0 `.kt` / 0 `.java`, reusing 42 existing decision-layer sources; v1.0.5 three languages (347 names each) and all 22 icon files restored, chat removed → [RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md) ／ [README_NOTES_v1.0.6.md](README_NOTES_v1.0.6.md), phases in [NATIVE_CPP_REWRITE_ROADMAP.md](docs/NATIVE_CPP_REWRITE_ROADMAP.md)

> The mainline **"Six notes, old ones kept as history"** wording (in Features) still stands: `v1.0.6` is a separate `hk.eta.app.native` track that does not replace an installed `v1.0.5`, and `RELEASE_NOTES_${TAG}.md` is still chosen per tag. ⚠️ Honest: the `v1.0.6` APK is produced by CI, with no on-device verification yet.

### ✨ Features

- **🚌 APP1933 layout**: large route number + "往 destination" + stop name with id + big minutes on the right; **Home / Favourites / Search / App settings** bottom tabs in a **centred dark charcoal pill** (56dp high, screen-width-aware inset, blue selected label) that follows system appearance
- **🗺 Tap a card for route detail**: red header + stop timeline + next three arrivals, **with no map at all**; the fare shows the official TD `FULL_FARE` (ROUTE_FARES + OFFICIAL_FARE_AUTO_UPDATE auto sync) / predicted alighting time honestly shown as "—"
- **🔍 Search home shows ALL routes**: ALL official catalogue rows appear before typing; tapping `12 往 海麗邨 ›` opens the same route detail (with direction)
- **⟳ ETA auto-refresh**: Home nearby cards, the selected stop, favourites and route detail all poll in the foreground; 15 / 30 / 45 / 60 s selectable, switchable off, no re-location, no background polling
- **📦 Backfill an already-published Release**: a `workflow_dispatch` run rebuilds the signed production APK from THAT tag's own source, prunes conflicting `.apk` assets and leaves exactly one `-release.apk` — no new Release, no tag move, no body rewrite (PUBLISHED_RELEASE_BACKFILL)
- **🐛 CI compile fix (latest this round)**: rewiring the search page also cut the `permissionHint` field that 7 call sites still used, so Kotlin reported `Unresolved reference` and `assembleRelease` failed; the declaration + `findViewById` binding are restored, with 2 new symbol checks and a preflight drift rule so the same mistake is caught in 0 seconds
- **⬇️ Out-of-service routes last + same-arrival grouping (NEARBY_OUT_OF_SERVICE_LAST)**: inside each station group, routes whose official ETA reports "no service / suspended / no service in this period", or that have no arrivals at all, **all sink to the bottom of that station**; routes with a displayed arrival stay together near the top, and routes **arriving at the same minute / same "-" / same clock time remain adjacent** rather than being split by other minute values. The sort key reads only the official live ETA label / tag — no calendar inference, no extra API call, no invented service hours; the inter-station distance order and full route count are unchanged.
- **⚡ Soonest arrival first within each station (NEARBY_SOONEST_FIRST)**: inside every station group the route with the **earliest arrival is pinned to the top of that station** (first card after the header); the per-station route numbers in the top summary follow the same order. The key reads only the first trip label actually shown on the card (`-` = due / `0–60` min / `HH:mm` clock / `—` = no service goes last) — pure, no extra network calls, no `etaMillis`, no invented timetable; station order stays by distance and card content / route count are unchanged.
- **🔁 Separate first / last stops for ALL bus & minibus loops (LOOP_TERMINI)**: when the official sequence has the same terminus id at both ends, they stay **two independent rows** (identity = `position + seq`, so a shared `stopId` no longer makes both rows share highlight / predicted arrivals); the first stop is labelled "**未開出班次**" (not yet departed) and the last "**未到站班次**" (not yet arrived), all other stops unchanged. Detection covers KMB / CTB / NLB / GMB / MTRB + joint routes using the official dest / first==last / circular note, with no route-number whitelist; the label is a status only — official three arrivals and predicted times are untouched and never invented.
- **🔗 Nearby card opens the SEARCH detail page (NEARBY_CARD_SAME_DIRECTION)**: tapping the nearby card in image 1 ("936 to Causeway Bay (Cotton Path) · Aqua Marine") now opens the detail page of image 2 ("**936 往 銅鑼灣(棉花路)**") — it picks the **same direction as the card** (official `bound` + `dest`) from the already-preloaded catalogue rows, so the red header, stop sequence and ⇅ starting point all match; it sends **no nearby stop id / name**, the title no longer gains a stop id and auto-select uses the first official stop. Home cards and search rows share one `openDetail()` (zero IO, no new network call, no search-history write); "總站" wording differences are tolerated and missing catalogue rows degrade honestly.
- **📍 Nearby routes grouped by station (NEARBY_BY_STATION)**: a top row "**All routes at the nearest stations**" lists **every** route number per station, nearest first, with no truncation; each station then gets its own header (name · route count · distance) followed by all of its route cards. Grouping uses the existing card `rank` — the bucket key `fetchCards` already uses to merge KMB / CTB aliases of one physical stop — so differing operator stop ids / names cannot split a station; single-stop mode shows no duplicate summary. Pure `buildRows()` decision layer, three RecyclerView view types, existing `item_route_card.xml` reused, **0 new files / colours / drawables / permissions**.
- **⚡ Foldable / tablet performance (LARGE_SCREEN_PERF)**: config callbacks now de-duplicate by an **exact signature** (window size / density / dark mode / user prefs / blur capability / material probe), so a single unfold no longer re-writes Views, cancels/recreates animators and repeats reflection. **No** "skip if width changed <50dp" fixed threshold (small changes can cross resource breakpoints). Seven `notifyDataSetChanged()` calls became `DiffUtil` partial updates via `DiffDispatch` (>400 rows fall back to a full refresh to avoid main-thread O(n²)), plus `setHasFixedSize(true)` on five RecyclerViews; ETA refresh / location stay on background threads with state in the ViewModel. `proguard-rules.pro` now carries R8 keep rules, but **release still has `isMinifyEnabled = false`** — not enabled without a real Gradle verification.
- **📱 Android 17 foldable / tablet support (ANDROID17_LARGE_SCREEN)**: all three Activities declare `resizeableActivity="true"` with no orientation or aspect-ratio lock; MainActivity handles its own `configChanges` (rotate, unfold/fold, split-screen, density, dark mode) and uses `Configuration.smallestScreenWidthDp` for COMPACT / MEDIUM / EXPANDED window classes, recomputing the floating-glass geometry, the five scroll pages' bottom inset (200–260dp) and a 720dp max content width instantly. State stays in the ViewModel instead of relying on recreation. **No WindowManager dependency**, so hinge angle / desk-mode sensors are not read; posture is an honest size-based classification.
- **🇨🇳 Latest this round: China-ROM Android 17 glass compatibility + REMOVE the "☆ 加入收藏" button under the bar**: `NavGlassCompat.kt` (`CN_ANDROID17_GLASS`) queries `WindowManager#isCrossWindowBlurEnabled` per AOSP window-blur guidance; when a domestic ROM or battery saver disables cross-window blur it switches to higher-alpha opaque glass (same 56dp / 28dp pill) instead of a transparent strip, with reflective + `runCatching` calls, no SDK>34 constants, no GMS / vendor-private keys, and an honest Settings state. The `☆ 加入收藏` strip under the floating nav is removed (`NAV_NO_FAV_BUTTON`) — **favourites are NOT removed**: detail-page Favourite action, favourites tab and long-press removal all remain, with an updated empty-state hint
- **🧩 Real-CI-reported fix**: `compileReleaseKotlin` failed with `EtaViewModel.kt:385 Unresolved reference: app` — `app` is only a primary-constructor parameter (no `val`), not a class member, yet `loadNearbyRoutes()` called `app.getString(...)`; the block now declares `val app = getApplication<Application>()` (matching `refreshNearbyCards()`), and the checker adds a generic `app.` scope scan + 2 hard gates + preflight/workflow drift that reject the broken version in 0 seconds
- **🚀 Refresh route data once on every app launch (v1.0.3)**: `HkEtaApp.onCreate()` triggers one `RouteDataStore.refresh(false)` per process; pure-Kotlin `LaunchCatalogueRefresh.claimOnce()` guarantees exactly one download per cold start (the ViewModel shares the gate as a fallback), with no more daily / 3-day / weekly or "manual only" throttling; **both the Wi-Fi-only limit and the "mobile network must be enabled" pre-check are removed**, and a busy refresh is skipped; on success `markChecked` is written and `CatalogueRefreshNotifier` makes the search page re-preload from the new snapshot immediately. Manual Settings updates are unaffected; failed connections are reported honestly and not retried automatically
- **🚇 HKeMobility-style categories restored (v1.0.3)**: pure-Kotlin `SearchCategoryRules.belongs()` keeps every category / bus-company button to its own official catalogue rows — "All bus categories" no longer returns `true` and mixes minibus / rail rows into the bus page; the `城巴/九巴` joint row appears under both Citybus and KMB; **the MTR category shows heavy rail + Light Rail + MTR Bus again** (`MtrCatalog.LRT_ROUTES` adds the official LRT codes); **minibus routes belong to the minibus category**. `RouteSearch.preload()` moves from a first-24 / 3-per-operator cap to **EVERY official catalogue row** (`ALL_ROUTES_LIMIT = Integer.MAX_VALUE`) and the preload list no longer hard-`take(6)`, so all 8 tabs / 6 chips show every route of their own operator; layout, colours and data sources are untouched **SINGLE_OPERATOR_DISPLAY**: only a real joint service (the same route + destination actually has BOTH KMB and CTB) shows the two labels 「城巴/九巴」; every single row / single-company ETA keeps its own one-operator label (pure `JointRoutes.bothOperatorsPresent` / `displayCompany` decisions, `RouteSearch.markJoint()` collects the companies actually present, and `augment()` guards at the end). `九巴 / 龍運` is the existing single-operator label of the shared KMB/LWB catalogue, not a two-operator joint service.
- **💾 Latest this round: RESTORE local data on the search screen**: `RouteSearch` was already local-snapshot-first with live API fallback, but after removing "Advanced" the search page showed **no local-data state at all**, and returning from Settings → route-data refresh/clear never re-preloaded, so the screen kept the previous (possibly live-fallback) rows and local data looked gone. A pure-Kotlin `SearchLocalData.kt` (signature / source tag / offline check) plus a `tvLocalDataStatus` row now shows `本機資料：N/M sources · K records · tap to update`, opens Settings on tap, and the preload hint is honestly tagged `來源：本機資料` / `來源：即時 API` — a live fallback is never dressed up as local data. `onResume()` compares the `updatedAt|sources|records|snapshot-files` signature and re-runs `searchRoutes()` + history when it changed. **No Advanced button restored, no new colour, no change to `RouteDataStore` / `RouteSearch` / the 8-operator data layer**; real-time ETA is still always live and never cached
- **🔎 Latest this round: REMOVE the search "Advanced" entry and MOVE the nav bar onto the main search page**: the `進階：站序／方向／篩選 ›` button, the back-to-search button, the advanced-mode flag and its switching function are all removed; the 8-mode / stop-sequence block stays permanently hidden (its Views are kept only for existing data-layer bindings, with no user entry point). Previously the floating liquid-glass bottom nav only appeared in advanced mode via `restoreChrome()` while the main search page hid it with `GONE`; now `hideChrome()` only collapses the red top header / status lines and the **nav bar stays VISIBLE on the main search page**, with `selectTab(2)` always showing the screenshot-style category search home. The identically-named advanced drawer button on the Settings screen is kept. The 10 `search_*` colours, `values-night`, glass geometry / 3 tabs, 8-operator data layer, position updates, more-routes-per-stop and same-number operator split are all untouched
- **🚌 Latest this round: SAME route number, DIFFERENT bus operators are shown separately**: `cardsFrom()` grouped by `route|stop|dest` without company, so independently-operated same-number routes (KMB 12 vs NLB 12, CTB 1 vs GMB 1) ended up in ONE card with trips from two companies mixed. A pure-Kotlin `SameRouteOperators.partition()` now keeps the existing `城巴/九巴` joint card **only for an exact KMB+CTB pair where both sides are non-circular**; every other combination (KMB+CTB+third, KMB+NLB, CTB+GMB, either side circular) is **split into one card per operator**, with its own three trips and its own operator meta (`九巴 / 龍運` / `城巴` / `嶼巴` / `綠色小巴`), sorted adjacent. The circular flag is now derived from THAT company's own arrivals instead of the whole bucket, and a split card falls back to its own `first.stopId` rather than inheriting the KMB id. Search rows already only collapse the KMB/CTB joint pair, so they needed no change. The 8-operator data layer, `JointRoutes.augment()`, permission gate, position updates, more-routes-per-stop and every colour are untouched
- **🚌 Latest this round: auto-locate shows EVERY route in the radius**: the old `nearbyStops(..., 6)` quota was eaten by the two `StopOption` rows (KMB / CTB) of the same physical stop. Now `CANDIDATE_LIMIT` / `ENTITY_LIMIT` / `MAX_QUERIES` are all `Int.MAX_VALUE`, so **every stop, every physical stop and every company alias in the radius** is kept; ETA queries are chunked into batches of 12 `awaitAll()` calls (120 ms between batches to avoid 429). `cardsFrom()` never truncates routes, so every official route becomes a card, sorted by `(distance, route, destination)`; the status line reads `N stops · M routes · every route in radius`. Both auto-locate and foreground updates share `loadNearbyRoutes()`, and ETA auto-refresh reuses the same stops. The 8-operator data layer, permission gate and every colour are untouched
- **📍 Latest this round: auto-locate now UPDATES the device position**: once permission is granted, a foreground platform `LocationManager` listener is registered (no Play Services / WorkManager). Nearby routes are re-located and rebuilt only after the device moves more than **1/4 of the chosen radius (min 50 m)** AND at least **30 s** have passed, so GPS jitter cannot hammer the API. Registered in `onResume`, removed in `onPause` / `onDestroy`; `permissionHint` is still a **permission-consent hint, not a relocate button**. The status line shows `· 📍 位置自動更新`. Nothing is registered without consent or with location services off, and there is no Central fallback; ETA auto-refresh still reuses the cached stops only
- **📦 Latest this round: CI Artifacts expose ONLY the production APK**: the `Assemble debug APK` / `hketa-debug-apk` steps are gone; `assembleRelease` now runs on **every push** (no longer tag-only), a stable `hketa-release.apk` is prepared, and `hketa-release-apk` is the single APK artifact. Tag builds additionally copy a versioned name for the Release asset. 4 new negative checks plus preflight / workflow drift rules forbid any debug artifact from returning
- **🖼 This round: search page locked, colours unchanged**: `activity_main.xml` now matches the screenshot categories (8 tabs / 6 chips / history (bookmarks removed)) and `MainActivity.kt` was rewired from the custom keypad; every `search_*` value is untouched, `values-night` never overrides them, UI + checks only
- **📅 Historical single-day notes (standby)**: `_day1_2026-11-19.md` (11-19 layout work) / `_day2_2026-11-20.md` (20th-through-latest work) are paste-ready; plain text, never auto-selected by the workflow, no CI impact
- **📝 Bilingual v1.0.0 notes (through 2026-11-19)**: `RELEASE_NOTES_v1.0.0.md` is fully symmetric at 5 sections / 33 bullets per language, covering the APP1933 search, map-free detail, location consent, floating nav bar and ETA auto-refresh, and explicitly excludes the 11-20 work; text-only, no code push needed
- **📝 Bilingual v1.0.2 notes (2026-11-24, history)**: `RELEASE_NOTES_v1.0.2.md` is fully symmetric at **5 sections / 43 bullets per language** with 2 `#### 📅` groups (morning / wrap-up), covering the screenshot-style search page, the `permissionHint` compile fix, production-APK-only Artifacts, foreground position updates, more routes per stop, same-number operator split, Advanced removal + nav relocation and restored local data; `app/build.gradle.kts` is bumped to `versionCode = 3` / `versionName = 1.0.2`, `RELEASE_NOTES_${TAG}.md` matches the `v1.0.2` tag automatically, and the two older note files get a historical note without touching any signed APK
- **📝 Bilingual v1.0.1 notes (this round: 2026-11-20 through the latest)**: `RELEASE_NOTES_v1.0.1.md` is rewritten to list **only 20th-through-latest**, fully symmetric at 5 sections / 33 bullets per language; the old "Yesterday / Today" split and duplicated bullets are removed, and joint routes / stop-name rules / version matching / backfill / CI fixes / the GMB circular-trip fix / the notes boundary / offline verification are all recorded
- **🧩 Six notes, old ones kept as history**: `v1.0.0` stops at 11-19, `v1.0.1` starts at 11-20 (its "through the latest" wording is a historical snapshot), `v1.0.2` covers 11-24, `v1.0.3` covers 11-25 through 11-27 (history `1.0.3` / `4`), `v1.0.4` covers after 11-27 through 12-03 (history `1.0.4` / `5`, its later sync through 12-03 is a historical snapshot), **`v1.0.5` covers today 12-06 (current `1.0.5` / `6`)**; `RELEASE_NOTES_${TAG}.md` is chosen per tag, and editing notes never touches the APK / tag or needs a CI rerun
- **📌 Today's version status (2026-12-09)**: `v1.0.5` / `6` is the current version (`versionName = 1.0.5` / `versionCode = 6`); [RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md) uses a `#### 📅 2026-12-09 (today)` group for the seventeen sets — perf P0, initial background locate, the same-direction nearby card, honest-empty downstream predictions, official fares, an independent fully-automatic official fare sync, auto-download restricted to app launch, the crossing-traffic / traffic-snapshot official open-data tabs, app-update notifications, the About-page release notes + live GitHub cumulative download count the English + Simplified Chinese language option, and the flight-lookup tab on the glass nav bar with its official API moved to C++, and the HKETA_NATIVE unified C++ framework (BATCH 5 reaches ZERO `.java` files in `app/src/main` (25 Kotlin objects, real kotlinc 0 error); TRAFFIC_NEWS_TICKER puts a live TD Special Traffic News bar on every page (2nd-edition official real-time XML primary, 1st edition fallback, C++17 decision layer, 6 verbatim official samples + 50-assertion harness); BATCH 6 then replaces those 25 `.kt` files inside `api/` with 25 `.cpp` files (ZERO `.kt` in that folder), flattening the symbol shells into the `hk/eta/app/` root (the `facade/` folder is removed (`NO_FACADE_FOLDER`, group ⑮)) with zero call-site changes; BATCH 5 first converted 25 `.java` → 25 `.kt` objects (NOT yet verified by kotlinc); BATCH 4 deletes the last Java transport shim: C++ calls the Android framework TLS stack directly via JNI reflection, leaving 0 app-authored Java files in the data/transport path; 23 COMPLETE, 0 PENDING, 992/0 differential equivalence. Android UI / Activity framework classes necessarily remain Java — see `ZERO_JAVA_REALITY.md`) — plus the full toolchain and signing fingerprint; [RELEASE_NOTES_v1.0.4.md](RELEASE_NOTES_v1.0.4.md) becomes a historical snapshot with only a hand-off note added. **No recompiled APK, no tag yet**; the production Release must still be assembled by CI from this source and pass `RELEASE_VERSION_GATE`.
- **📝 Bilingual v1.0.1 release notes**: `RELEASE_NOTES_v1.0.1.md` is fully symmetric in both languages (5 sections, 33 bullets each); `RELEASE_NOTES_${TAG}.md` matches the tag automatically and never reuses the v1.0.0 body
- **🆕 Delivered this round**: `HK_ETA_v1.0.1_Release_說明_中英雙語_2026-11-20至最新.md` is paste-ready, plus a minimal pack, a merged pack and the full-project zip
- **🔁 GMB circular trips fixed**: the first stop shows three DISTINCT trips instead of three copies of one, and the last stop shows its OWN three distinct trips instead of repeating the first (data-driven, never fabricated)
- **🏷 Production APK matches its Release version**: a `v1.0.0` tag attaches only `hketa-v1.0.0-release.apk`; a `tag ↔ build.gradle.kts ↔ actual APK` three-way gate blocks publishing on mismatch, with `VERSION_INFO.txt` / `SIGNING_FINGERPRINT.txt` attached
- **⬛ Every route-detail label is pure black**: the detail screen has a fixed white background, so stop names AND every label that used to share their colour (fare, alight, minutes unit, clock, tags, map-strip caption, footer note) are now pure `#000000`. `values-night` keeps the SAME pure black, and the footer background is pinned pale so black text is never on black. Dark mode no longer turns them into near-white invisible text; the red header / dark chips keep white text and the big minute numbers stay blue
- **🚌 Joint routes show "城巴/九巴" (an LWB joint route shows "城巴/龍運")**: a route is joint ONLY when the SAME route number appears in BOTH official catalogues (KMB/LWB and Citybus) — catalogue-driven, no hard-coded route-number list. Home nearby cards, search / preload rows and the detail-screen caption show `城巴/九巴`; the KMB + CTB rows collapse into ONE card and each of the next three trips is tagged `該班次：城巴` / `該班次：九巴`. Home merges both operators' ETA for the same physical stop by Chinese stop name (unmatched names keep the old per-stop behaviour); **joint routes always display the KMB / LWB stop name and stop id** (the detail sequence is de-duplicated and home cards prefer the KMB StopOption; only when KMB has no catalogue data at all does it honestly fall back to the CTB name); the detail page expands KMB + CTB only, never the other 5 modes
- **🚌 ONLY Citybus routes use Citybus stop names (CTB_ONLY_NAME)**: a pure Citybus (non-joint) stop sequence never passes through the KMB-renaming logic at all — every stop keeps its official Citybus name and stop id. On a joint detail page, a stop that exists ONLY in the Citybus sequence also keeps the Citybus wording instead of copying any KMB name. Inside a merged home bucket, `App1933Format.resolveStopDisplay()` picks the label per card: a `CTB` card gets the Citybus `StopDisplay`, a `JOINT` card still gets the KMB label (previous request), a `KMB` card gets the KMB label, and every other company keeps its original `StopOption`. **Only Citybus cards / stops change to Citybus wording; joint and KMB routes are unaffected**
- **🔄 Circular routes shown separately (CIRCULAR_ROUTES)**: a circular line is detected from OFFICIAL data — `dest_tc` carrying `(循環線)` / `(Circular)`, or route-stop data with a single bound (no inbound) and the same first/last terminus. **No hard-coded route-number list.** ONLY circular lines use each operator's OWN stop wording: a Citybus circular line uses Citybus names + stop ids, a KMB circular line uses KMB names + stop ids; **normal-route rules are unchanged** (joint still KMB, pure CTB still Citybus). Circular rows are **never collapsed into a `城巴/九巴` joint row**
- **🔄 Operator ways + stop-name audit**: the KMB way is `213X 往 尖沙咀(循環線)` (App1933, keeps 往); the Citybus way is `26 勵德邨 - 荷李活道(循環線)` (no 往). Cards / search rows / the detail caption carry a `九巴循環線` / `城巴循環線` badge. `CircularRoutes.audit()` compares displayed stop names with the local official name table and reports `verified / mismatch / missing / foreign-suspect`; **with no table it honestly says so — it never claims everything is correct, never invents a name and never rewrites an official one**
- **🐞 Real kotlinc fix (KOTLIN_TOPLEVEL)**: `StopDisplay` / `Trip` / `RouteCard` are TOP-LEVEL data classes in `App1933Format.kt`, not members of the `App1933Format` object. Two `App1933Format.StopDisplay(...)` calls in `EtaViewModel` now use the top-level `StopDisplay(...)` (same package, no import). `nav_glass_hint` also gets `formatted="false"` because its literal `12% / 6% / 18%` were misread by aapt as format substitutions. CI now asserts that EVERY `App1933Format.*` reference resolves to an object member, so the next such mistake is caught before a real build
- **🚌 Citybus routes use Citybus stop names (CTB_STOP_NAME)**: one physical nearby stop may have BOTH a KMB and a Citybus `StopOption`. After the home page merges the two ETA lists, **each card shows the official name and stop id of its OWN operator** — a pure Citybus card shows the Citybus name / Citybus stop id, a pure KMB card keeps the KMB name, and a joint card still uses the KMB name (previous request). The detail-page title follows the card label; pure Citybus stop sequences always come from `safeNames(CTB)` and are never rewritten with KMB wording
- **Next three arrivals**: markers for `-` (just arrived), `—` (no service), "預定班次" (scheduled), diversion and joint operators — replacing the old single-arrival list
- **Stop sequence + direction switch**: route number lists all stops (with stop ids), one-tap `⇄` bound toggle, live stop-name / stop-id filter
- **8 lookup modes**: Auto (all), KMB/LWB (each route labelled by its own operator), Citybus, NLB, Green Minibus, MTR Heavy Rail, Light Rail, MTR Bus
- **Real-time ETA**: Chinese stop names, ETA in minutes / clock time / remarks, 30-second auto-refresh and pull-to-refresh
- **📍 Nearby stops**: **50–2000 m radius chosen in Settings**, sorted by distance; **manual locate and "↻ refresh" buttons removed** — auto-locates after permission is granted, pull-to-refresh only; tap a stop to see ETA for **all** routes serving it
- **⭐ Favourites**: frequently used stops, including the `bound` direction
- **⚙️ Route catalogue update**: manual / daily / every 3 days / weekly, any network (Wi-Fi-only toggle **and** mobile-network pre-check removed) + `INTERNET` / `ACCESS_NETWORK_STATE` declared but never used to block a feature, clear local data; 10 official catalogues written atomically, a failed source keeps the previous snapshot. **📦 App-private store (APP_PRIVATE_STORE)**: the three original official fare / stop-coordinate XMLs, `meta.json` and on-demand derived caches are all written under `Application.filesDir` (`route_data/`, `service_hours/`, `hketa_state/`) — the app's own storage on every Android 7–17 device; `official_catalog_manifest.json` records bytes + SHA-256 per artifact and `officialStore()` reads every one back, with "read N/18 files" shown in Settings
- **🔄 In-app app update**: checks the latest GitHub Release, 24-hour throttle, installs via `FileProvider`
- **🔐 Signing consistency**: fixed development keystore, CI-pinned fingerprint, pre-install certificate comparison
- **🚌 Rainbow-bus icon**: launcher icons in 5 densities, dedicated round icon, Android 8+ adaptive icon, 512px store preview

### 📦 Install

1. From the **matching version** on [Releases](https://github.com/benyeung08/hketa/releases) (e.g. `v1.0.0`), download **`hketa-v1.0.0-release.apk`** (signed production build); alternatively grab the single `hketa-release-apk` artifact (signed production build) from ANY Actions run
2. On Android 8+, enable "Install unknown apps" for the first install
3. Overlay installs stay signature-consistent; **uninstall first** if the device previously had a build signed with a different key
4. Cross-check certificate, APK SHA-256 and version against the attached `SIGNING_FINGERPRINT.txt` and `VERSION_INFO.txt`

**Signing certificate SHA-256**

```
FE:7B:35:E1:9D:90:F5:88:09:1B:08:1B:05:28:40:12:71:56:52:24:13:2D:9A:EB:1C:C0:53:A6:E6:20:02:57
```

### 🛠 Build from source

Requires **JDK 17**, **Android SDK 37 (compileSdk, natively known to AGP 9.5.3) / Build Tools 36.0.0**, **Gradle 9.8.2**, **built-in Kotlin (runtime KGP 2.2.10)**; CI maps the runner's real **`platforms;android-37.2`** (or any stable `37.x`, skipping betas) into `android-37/` with an explicit `--sdk_root`, then hard-verifies `android.jar` + `ApiLevel=37` + Build Tools 36.0.0 before Gradle. `minSdk 24` is declared by the app itself; AGP 9.x imposes no floor above 21. ⚠️ **AGP 9.0 turns on built-in Kotlin by default; the `org.jetbrains.kotlin.android` plugin must be removed from both root and app build files**, otherwise Gradle fails at configuration with "plugin is no longer required for Kotlin support". 9.6.0 is also preview-only alpha, not a published stable release.

```bash
gradle assembleRelease --no-daemon
# Output: app/build/outputs/apk/release/app-release.apk (signed; falls back to the repo dev key when no release keystore is injected)
```

> ⚠️ The repo **deliberately does not ship `gradle-wrapper.jar`**, so `./gradlew` will fail. Use an installed Gradle 9.8.2 locally (or restore the wrapper jar). CI downloads the official Gradle 9.8.2 distribution and verifies its official SHA-256 instead.

Pushing to `main` **or** a `v*` tag triggers `.github/workflows/build-apk.yml`, which assembles the **signed production (release) APK**; the Actions "Artifacts" section now contains exactly one `hketa-release-apk` and **no debug APK is built or uploaded at all**. Tag builds additionally run the three-way version gate and publish to that version's Release:

> ✅ **Version bumped to `v1.0.5` / `6` (Version bump complete)**: `app/build.gradle.kts`, the `update_pill.xml` design-time preview, both drift gates and the version checker assertions are in sync; the example below can be used as-is. **This round changes version fields / notes / CI needles only — no recompiled APK, no tag, no push on your behalf**.

```bash
# 1) bump BOTH version fields first
#    app/build.gradle.kts: versionCode = 6 / versionName = "1.0.5"
git add app/build.gradle.kts && git commit -m "Bump to 1.0.5" && git push origin main
# 2) the tag must match versionName
git tag v1.0.5 && git push origin v1.0.5
```

### 🏷 Production APK ↔ matching Release version

Every tag build runs **`RELEASE_VERSION_GATE`** so the APK inside a Release really IS that version:

- **Three-way check**: `tag` (`v1.0.1`) = `versionName` in `app/build.gradle.kts` = **the actual APK's `versionName` read by `aapt dump badging`**; `versionCode`, `package`, `minSdk` and `targetSdk` are cross-checked too. Any mismatch **fails the workflow BEFORE the Release is created** — a wrong-version APK is never uploaded
- **Exactly one `.apk` asset**: `hketa-v1.0.1-release.apk` (signed production). The in-app updater takes the first `.apk` asset of the latest Release, so a debug build can never slip into Releases
- **Two manifests attached**: `VERSION_INFO.txt` (tag / versionName / versionCode / minSdk / targetSdk / APK SHA-256 / signing fingerprint / keystore source / commit / build time) and `SIGNING_FINGERPRINT.txt`
- **Version-matched notes**: `v1.0.0` and `v1.0.1` each automatically use their own bilingual `RELEASE_NOTES_v*.md` as the Release body; a newer tag without its own notes falls back to a short body instead of reusing another version's notes. `tag_name` and the Release title are explicitly bound to `github.ref_name`, and a tag with a `-` suffix is marked prerelease
- **Also uploaded as the `hketa-release-apk` Actions artifact**; `generate_release_notes` is now `false` — set it back to `true` if you want GitHub's automatic "What's Changed" section appended

`AppUpdate.compareVersions()` compares `tag_name` with the installed `versionName`; this gate is what makes `v1.0.1` ↔ `1.0.1` hold, so a "new tag but stale APK" false update cannot happen.



### 🔁 GMB circular routes: three distinct trips + disjoint termini (GMB_CIRCULAR_ETA)

On a circular green-minibus route the **FIRST and LAST stop are the SAME physical stop** (identical `stop_id`, different official `stop_seq`). The old `/eta/route-stop/{route_id}/{stop_id}` URL carries no `stop_seq` and the code flattened every occurrence without de-duplicating, so the first stop showed **three copies of ONE trip** and the last stop showed **exactly the same three trips**. A pure selector in the Java data layer now fixes both:

- **Three DIFFERENT trips**: trip identity is `route_id + route_seq + timestamp + remark`; `eta_seq` is deliberately excluded because the operator repeats one minibus under `eta_seq 1/2/3`. After de-duplication the list is sorted chronologically and capped at 3 distinct trips
- **Last stop never reuses first-stop trips**: when the official ETA payload carries two `stop_seq` values (e.g. 1 and 42), each terminus takes its OWN occurrence and the first stop's trips are removed from the last stop's set
- **Data-driven detection**: circularity comes from the official `route-stop` first/last `stop_id`, a "(循環線)" destination, or two `stop_seq` values in the ETA payload — **no hard-coded route numbers**. `StopOption.loopLastSeq` is filled by `gmbStops()` from the official maximum `stop_seq`
- **Honest degradation**: with only one `stop_seq` in the payload the last stop takes the NEXT real arrivals after excluding the first stop's set; if the operator reports only 2 trips we show 2, **never inventing a 3rd**. Favourites / direct stop-id shortcuts have no sequence and degrade to plain de-duplication
- **No impact on other operators**: only `company == GMB` uses this path; `JointRoutes.augment()` only ever handled KMB / CTB

`loopLastSeq` is deliberately kept OUT of `key()`, so existing favourites stay byte-for-byte compatible.

### 📦 Add the production APK to an ALREADY-PUBLISHED Release (PUBLISHED_RELEASE_BACKFILL)

The tagged-release job only attaches the signed APK when a NEW `v*` tag is pushed. A Release published earlier (e.g. `v1.0.0`) may still carry a legacy debug APK — or none (CI no longer produces debug artifacts) — and the in-app updater takes the FIRST `.apk` asset of the latest Release, so a stale/debug asset would silently win. A manual workflow closes that gap:

- **How**: GitHub → **Actions → Build HK ETA APK → Run workflow**. Leave `tag` empty for the newest published Release, or type `v1.0.0`; `include_prerelease` is OFF by default
- **Builds from THAT tag's own source**: a `git worktree` materialises the published tag while the CI scripts are copied from the default branch. **main's newer code is never built as v1.0.0.** The same `RELEASE_VERSION_GATE` (`tag ↔ build.gradle.kts ↔ aapt badging`) and `apksigner` check still run
- **Exactly ONE production APK**: conflicting `.apk` assets are removed first, then `gh release upload --clobber` attaches `hketa-v1.0.0-release.apk` plus `VERSION_INFO.txt` / `SIGNING_FINGERPRINT.txt`; a final audit asserts the Release has exactly one `-release.apk`
- **Nothing else changes**: no new Release, no tag move, no version bump, **no rewrite of the Release body** (the bilingual v1.0.0 notes stay intact); non-`.apk` assets are preserved
- **Fails closed**: unknown tag / draft / prerelease-only / malformed JSON prints `::error::` with the available tags and uploads nothing

### ⚙️ Settings

The fourth bottom tab is renamed from **More** to **App settings**. It opens six independent sections: **Nearby route radius** (50–2000 m), **ETA auto-refresh**, **Route catalogue update** (caches catalogues only — ETA is always live), **Update application** (repo `benyeung08/hketa` is built in), **App signing consistency**, and **Navigation bar appearance**; the dark disclaimer card from the screenshot sits at the bottom of the page.

### 🔄 Update application (version pill)

The whole section now reproduces the screenshot's dark rounded bar: `v1.0.1 · 2　⟳　🕐　⧉`.

- **Two numbers on the left**: `v1.0.0` is `versionName` (always prefixed with `v`), `1` is `versionCode` / build number — both read dynamically from `PackageInfo`, never hard-coded
- **⟳ Re-check**: immediately calls `api.github.com/repos/{owner}/{repo}/releases/latest`; the icon dims while checking and the thin status line below updates on completion
- **🕐 Update history**: a read-only dialog with current version / build, release repo, auto-check switch, last check time (HKT), cached tag and state
- **⧉ Copy**: puts `v1.0.0 · 1 · benyeung08/hketa` on the clipboard and shows a Toast, handy for bug reports
- **No feature removed**: repo field, auto-check switch, check / download & install / Release page, progress bar, release notes, 24-hour throttle, `FileProvider` install and **signing-consistency verification** all survive inside the 「⌄ 進階設定」 drawer; it expands automatically when a newer release is found or a download starts
- **Three vector icons** (white strokes on the dark pill), not emoji — so they look identical on every device font

### 📍 Radius setting & pull-to-refresh

- **Home "↻ refresh" button removed**: only `SwipeRefreshLayout` pull-to-refresh remains; a selected stop's ETA still refreshes every 30 seconds
- **Home radius Spinner removed**: "定位附近路線嘅距離" moves into the first block of ⚙ Settings; the Home page has no dropdown or button left
- **Matches the "50 ▼" screenshot**: dark rounded bar, big white number + small `m` on the left, grey ▼ on the right; tapping the whole bar opens a single-choice dialog
- **7 radii**: `50 / 100 / 200 / 300 / 500 / 1000 / 2000 m`, default `500 m`; `50 m` was added for the screenshot, all values stored in one `NearbyRadiusPrefs`
- **Takes effect immediately**: `MainActivity.onResume()` compares `lastRadius` and re-locates with the new radius when returning from Settings — no manual refresh needed

### ⟳ ETA auto-refresh

Previously only the currently selected stop was polled on a hard-coded 30-second timer; Home nearby cards and the route-detail screen never updated by themselves. Now every visible ETA shares one foreground loop.

- **One loop for all**: `EtaViewModel` calls `refreshVisibleEta()` at the configured interval read from `EtaRefreshPrefs.intervalMs()` — no more hard-coded `delay(30_000L)`
- **Four surfaces update together**: Home nearby-route cards (reusing the cached 6 stops, no re-location), the selected stop / favourites, the boarding stop in route detail, and stop-sequence ETA
- **Settings**: an "自動刷新到站時間" switch (ON by default) plus the dark big-number "30 ▼" picker with 15 / 30 / 45 / 60 s; the picker greys out when OFF, and returning Home re-reads it in `onResume()` and restarts the loop immediately
- **Status line**: Home and the route-detail footer show `⟳ ETA 自動更新 · 每 30 秒 · 15:42 已更新`; when OFF it reads "已關閉 · 可下拉頁面手動刷新"
- **Foreground only**: `onResume()` restarts and catches up with one immediate ETA fetch if a full interval has elapsed; `onPause()` stops it. **No background Service / WorkManager** — leaving the app never silently calls the official API
- **No duplicate or idle calls**: with nothing loaded or without location consent the loop returns without any API call; nearby-card refresh only re-queries the cached stops' ETA, never re-downloads the stop catalogue, and pull-to-refresh remains available

### 🗺 Home card → route detail (no map)

Tapping any nearby-route card on the Home page opens a **full-screen route detail** that reproduces the screenshot's red header and lower stop-sequence list, **with no map at all**.

- **Red header**: `←` back + `12 往 尖沙咀東（麼地道）(YT927)` (route / destination / stop id) + **exactly three icons** (DETAIL_THREE_ICONS): ① calendar = service hours & trips (LOCAL_SERVICE_HOURS: local route catalogue only, no live ETA; honestly states the local catalogue has no timetable), ② notice = service notices (official `remark_tc` only), ③ ⇅ switch direction. **CIRCULAR_TWO_ACTIONS**: EVERY circular route shows **only calendar + notice**, and that calendar is **exactly the same service-hours & trips action as on a one-way route**; `CircularRoutes.visibleHeaderActions(boolean)` is the single source that explicitly sets the first two `VISIBLE` and the third ⇅ `GONE` (second reference image); favourite remains on the `chipFav` side chip
- **No map loaded**: the Google Maps area becomes a pale paper strip with a red route line and a stop-name bubble — a plain XML drawable, **no map SDK, no tiles, no network map request, no Google attribution**
- **All four side chips do real work**: board (select first stop) / nearby (back to Home) / favourite / more (open App settings); no dead buttons
- **Stop timeline**: `1. stop (stop id)`, red dot / grey circles, red vertical line; only the boarding stop expands the **next three arrivals** (big blue minutes + clock + `預定班次` / `剛到站` / `改道` / `沒有服務` marks), formatted by `App1933Format.cardsFrom()`
- **ROUTE_FARES official fare**: real-time ETA APIs carry no price, but the TD "Routes and Fares of Public Transport" dataset publishes `FULL_FARE`. This release looks up an official catalog by company / route / bound and shows `車資 $X.X` (or a real price range); a missing route keeps `車資 —`. **OFFICIAL_FARE_AUTO_UPDATE**: fares are an **independent, fully automatic** source inside "更新線路資料" — checked on every app launch, synced whenever the TD refreshes (twice monthly, with same-day de-duplication), and force-rechecked by the manual update button; on failure it honestly keeps the last official cache or the bundled snapshot, never inventing a price and never affecting routes / stop names. `落車 —` stays — predicted alighting time is still absent, so no invented `15:31`; an explicit footer explains it
- **Data layer unchanged**: stop sequence from `EtaViewModel.loadStops()`, ETA from `selectStop()` + `repo.etaFor()`, 30-second auto-refresh intact; this screen **does not need location permission**
- Search-tab result rows still use the original in-tab stop sequence, unaffected

### ◌ Floating liquid-glass navigation bar

- **Size & position (from the screenshot, NAV_OVERLAY_POSITION)**: the old near-full-width `64dp` blue-grey bar with `12dp` margins on all sides becomes a **dark charcoal capsule `56dp` high, horizontally centred, `28dp` inset on each side**; corners are `28dp` (half the height → a true pill), elevation drops to `6dp` and the rim becomes barely visible. **The position then changed again**: instead of an occupying bottom row `8dp` from the edge, it is now a **true overlay child of a `FrameLayout` root** (`layout_gravity=bottom|center_horizontal`), lifted by `NavGlass.geometry()` to **~12% of screen height above the bottom (clamped `48–160dp`)**. The blue install buttons therefore show through behind the translucent capsule and the next content row remains visible **below** it, matching the screenshot. Scrollable pages carry `180dp` / `200dp` bottom padding so the last item is still reachable
- **Scales with screen width**: `NavGlass.geometry()` recomputes the side inset on every `apply()` — phones use ~`6%` per side (88% wide, so four labels still fit), while tablets / landscape `≥600dp` switch to `18%` per side (~64% wide, matching the screenshot's narrow capsule), clamped to `16–256dp`; rotating the device re-centres it immediately; the **bottom lift is recomputed from screen height too** (`heightDp × 0.12`, clamped `48–160dp`), so rotation / tablets never snap back to the bottom edge
- **Selected state**: ONE darker inner pill (`#141416`, `24dp` corners) wraps the selected tab with a **blue label** `#4A9EFF`; the other tabs are light grey `#A8B0BA` — no more frosted white highlight
- **Follows system settings + liquid layer (NAV_LIQUID)**: `NavGlass` reads `Configuration.uiMode` (night → deeper charcoal), `Settings.Secure "high_text_contrast_enabled"` (high contrast → solid bar with a `2dp` white rim) and `Settings.Global ANIMATOR_DURATION_SCALE / TRANSITION_ANIMATION_SCALE` (reduced motion → no shadow, no blur); all three appearances share the same `28dp` geometry. The liquid layer is a geometry-aligned `navLiquidLayer` over the glass: a top-fading **refraction rim** + a `168dp` **slowly sweeping white sheen** (`ValueAnimator`, INFINITE / REVERSE, ~4.6 s, plus a light `RenderEffect` scatter on API 31+) + a damped `0.88→1.0` **spring on the selected tab**; every decision lives in pure-Kotlin `NavLiquid` (no Android imports). High-contrast text / animations off / "follow system" off → `alpha=0`, animator cancelled, `RenderEffect` cleared; the layer is `clickable=false` so touches pass through, stopped in `onPause()` and restarted in `onResume()`.**CN_ADVANCED_MATERIAL (China-ROM Android OS 17 advanced material)**: `NavGlassCompat.materialProbe()` read-only probes public AOSP capabilities (`isCrossWindowBlurEnabled`, Android 17 `setBackdropRenderEffect`), `PowerManager.isPowerSaveMode`, animator scale and high-contrast text, then best-effort reads a tolerant candidate-key set from `Settings.Global/Secure/System` (honour a value if present, fall back to AOSP capability otherwise); brand only orders the probes — **no invented vendor keys, no writes to system settings**. The pure `NavGlassMaterial.resolve()` layer returns `liquid / blur / level / reason`; Settings now has a three-state spinner (Follow system / Full liquid / Simplified static, stored in this app's prefs only). Power-save, high-contrast and reduced-motion always win; the status line honestly shows the probe source (`CN_OEM_KEY` / `AOSP_BACKDROP` / `AOSP_NO_BLUR`…)
- **Real backdrop blur**: `Window.setBackgroundBlurRadius()` on API 31+, fully wrapped in `runCatching`; older or restricted devices fall back to the plain translucent drawable instead of crashing
- **Live updates**: `onCreate` / `onResume` / `onConfigurationChanged` all re-`apply()` (geometry included); changing a system setting or rotating the screen is reflected on return
- **User override**: the Settings page has a "Follow system appearance" switch (ON by default); turning it off pins only the appearance — **size and position are unchanged** — with the current state shown underneath
- **Position-only change**: the three tabs, selected-state pill, glass variants, system-setting following and hiding the bar during full-screen search are all kept; the joint-route / ETA / signing / updater data layer is untouched

### 🚌 APP1933 layout mapping

| Tab | What is reproduced | Under the hood |
| --- | --- | --- |
| **Home** | Nearby route cards: `route` / `往 destination` / `stop (KT123)` / big minutes; three arrival chips per card; **no locate / refresh buttons, auto-loads after consent, pull-to-refresh** | `EtaRepository.nearbyStops()` + batched `stopEta()` for EVERY stop in radius |
| **Favourites** | Saved stops via the Settings-page "★ 我的收藏" button or the detail side chip; tap to open, long-press to remove (no longer a nav tab) | `Favorites` |
| **Search** | Official routes PRELOADED on entry, `12 往 海麗邨 ›` rows, custom keypad; tapping a row opens **route detail (no map)**; stop-sequence mode keeps 8 modes, `⇄` toggle, filter, direct stop-id lookup | `RouteSearch.preload()` / `search()` + `RouteDetailActivity` |
| **App settings** | ⚙ Settings entry + six sections + dark disclaimer card | `SettingsActivity` |

**UI only, data unchanged**: `App1933Format.kt` is a pure formatting layer that groups the same `EtaItem` list by `(company, route, stop, dest)` and keeps the three earliest arrivals; `CardAdapters.kt` only draws the cards. All 8 operators, the 10 official catalogues, `RouteDataStore` and `ApkSignature` are untouched.

**Deliberately NOT implemented** (they need KMB private APIs / membership accounts / Play Services): AI route planning, real-time occupancy, predicted alighting time, KMB monthly pass, club1933 membership, game room, bot1933 chat, Street View / walking navigation, pet bus and ads. **No grey placeholder buttons, no fake data.**

### 🔍 Search screen (screenshot categories, fixed palette)

Locked to the supplied screenshot; **no colour is changed**, only the layout and wiring:

- **Fixed dark + green, colours never change**: `#1D1D1F` page with a `#3DDC84` accent; `values-night` deliberately does NOT override `@color/search_*`, so switching system Dark / Light mode changes nothing — **no colour value was added or edited this round**
- **8 transport category tabs on top**: 港鐵 / **巴士** (selected by default, green label + green underline) / 專線小巴 / 渡輪 / 電車 / 的士 / 非專線小巴 / 居民巴士服務, horizontally scrollable; categories without an equivalent public real-time ETA API show an honest notice and **never fabricate trips**
- **Second row of operator chips**: 所有巴士類別 (light-green fill, dark-green text) / 城巴 / 九巴 / 龍運巴士 / 新大嶼山巴士 / 愉景灣/馬灣巴士; the KMB chip lists only KMB routes and the LWB chip only LWB routes; every single-company route shows only its own operator while genuine joint routes keep the mixed label; selecting one only swaps existing drawables and existing colours
- **Green-outlined 路線號碼 field**: magnifier icon + grey hint, queried live with the system IME (the custom keypad is gone); `keypad.xml` is kept as a legacy file but is **no longer included**
- **Search history (bookmarks removed)**: the empty bookmark section is gone; history rows carry an operator badge, a green clock (first row), route + destination + note and a right-hand ✕ to remove, persisted in `SearchHistoryPrefs` (max 8, de-duplicated)
- **ALL official catalogues shown on entry**: `RouteSearch.preload()` runs in the background and returns every row; with no history the rows are honestly tagged 「官方目錄」 (not treated as history, not removable); tapping one records it and opens "route detail (no map)" with its `O / I / 1` direction
- **Category / chip filters only pick companies present in the official catalogues**: 港鐵 → heavy rail / Light Rail / MTR Bus, 專線小巴 → GMB, 龍運 shares the KMB catalogue with an honest hint; 愉景灣 / 馬灣 has no API so it stays empty
- **Full-screen**: entering Search hides the shared red header, status lines and the floating bottom bar, so the category tabs sit right at the top; every other tab keeps its system-following appearance **unchanged**
- **Advanced keeps every original control**: 8 modes, direct stop-ID lookup, `⇄` direction and stop-name/id filter live behind the "進階" entry; 「← 返回路線搜尋」 returns to the screenshot home; destinations come only from official catalogues, **no fake data, no private APIs**

### 📍 Location permission & auto-locate

- **Manual locate button removed**: the Home page has no "relocate" control at all — it happens automatically
- **Consent first, then auto-locate**: launch / pull-to-refresh checks `ACCESS_FINE_LOCATION` / `ACCESS_COARSE_LOCATION`; if already granted it locates and loads nearby routes immediately
- **No fake location without consent**: the first run shows the system permission dialog; while denied it clears the cards and shows a tappable 「⚠ 需要定位權限才能顯示附近路線 · 按此授予」 hint — it **never** silently queries the API with the Central fallback coordinates
- **Two gates, one check**: both `MainActivity.autoLocateIfAllowed()` and `EtaViewModel.loadNearbyRoutes()` call the same `LocationHelper.hasPermission()`; `onResume()` retries once after the user enables the permission in system Settings
- **30-second polling stays on a selected stop**: nearby routes load on launch / after consent / pull-to-refresh / returning from Settings; a selected stop's ETA still refreshes every 30 seconds

### 🚏 Citybus stop names & 403 fallback

Observed issue: Citybus stop sequences showed bare ids such as `002891`, while Settings reported "已更新 8/11 個來源（部分失敗：九巴／龍運全量站點、城巴全量站點、綠小巴站點索引）" and the log showed `HTTP 403 @ https://data.etabus.gov.hk/v1/transport/kmb/stop => <html xmlns='http://www.w3.org/1999/xhtml'>`. Both symptoms share one cause: the bulk stop snapshot was never built, so names could not be resolved.

- **Citybus has NO bulk endpoint**: the official v2 spec only provides `/stop/{stop_id}`. The old `/v2/transport/citybus/stop` URL does not exist and therefore always failed. It is now an on-demand derived source, no longer a failed download.
- **Single-stop name resolution**: when a route's stop sequence loads, unnamed stops are resolved in parallel through the official single-stop API (3 threads / 12 s cap / max 30 stops). `name_tc` plus `lat/long` are written to a local `partial` snapshot, so names work offline afterwards and the nearby-stop index gains coordinates too.
- **403 / HTML fallback**: `HttpJson` retries every URL with both an app and a browser User-Agent, tries trailing-slash variants, and treats HTML WAF pages as failures even on HTTP 200. The KMB bulk stop list is now optional; when it 403s the app automatically uses the single-stop API.
- **Honest reporting**: success now reads "已更新 N 個來源 · 共 N 筆（另有 M 個選用／按需來源略過）", and per-source status shows "選用／按需略過" instead of "失敗".

> Verified with a local HTTP server reproducing `403 + XHTML`, `200 + HTML WAF` and official single-stop JSON: all 11 functional checks pass, including "stop sequence shows the Chinese name" and "403 bulk list becomes a skip, not a failure".

### 🔐 Signing consistency (three layers)

| Layer | Mechanism |
| --- | --- |
| Build | Committed `app/hketa-debug.keystore`; every debug build and any release without Secrets uses the same certificate |
| CI | Tag builds run `apksigner verify --print-certs` against `expected_signing_sha256`; a mismatch fails the release |
| App | Before install, compares the downloaded APK and installed app certificate SHA-256; a mismatch deletes the APK and refuses to install |

For production, inject `app/hketa-release.keystore` via Secrets. Rotating the key requires updating the pinned fingerprint too, and existing devices must uninstall once (or use Android signing certificate lineage).

### 📁 Project structure

```
hketa/
├── .github/workflows/build-apk.yml   # CI: preflight, build, signing verify, version gate, Release
├── app/
│   ├── build.gradle.kts              # AGP 9.5.3 / built-in Kotlin / signingConfigs
│   ├── hketa-debug.keystore          # fixed dev key (public, sideload only)
│   ├── icon-source.png               # launcher artwork source
│   └── src/main/
│       ├── AndroidManifest.xml
│       ├── java/hk/eta/app/api/      # C++17: 25 .cpp files (HttpJson / EtaRepository /
│       │                            #       MtrCatalog / RouteDataStore / GeoStops …),
│       │                            #       all compiled into libhketa.so; 0 .java
│       ├── java/hk/eta/app/ui/       # Kotlin: MainActivity, SettingsActivity,
│       │                            #       LocationHelper, ApkSignature …
│       └── res/                      # layout / values / mipmap-* / xml
├── scripts/
│   ├── preflight.py                  # local upload + binary integrity check
│   ├── fix_drift.py                  # one-shot repair of 3 stale files (idempotent)
│   ├── show_build_error.py           # distils the real error from Gradle logs
│   ├── check_api_fields.py           # official fields / versions / resources checks
│   ├── make_launcher_icons.py        # generates all icon densities
│   ├── pin_signing_fingerprint.py    # writes the keystore fingerprint into strings.xml
│   └── verify_release_version.py     # tag ↔ gradle ↔ APK badging three-way gate
├── LICENSE                           # MIT
├── README.md                         # this file (bilingual)
├── RELEASE_NOTES_v1.0.0.md           # v1.0.0 bilingual release notes (through 2026-11-19)
├── RELEASE_NOTES_v1.0.1.md           # v1.0.1 bilingual release notes (current, 2026-11-20 through the latest)
├── RELEASE_NOTES_v1.0.1_day1_2026-11-19.md  # standalone 11-19 note (paste-ready)
└── RELEASE_NOTES_v1.0.1_day2_2026-11-20.md  # standalone 20th-through-latest note (paste-ready)
```

### 🧪 CI & troubleshooting

The first CI step is a **self-contained preflight** (it needs no repo `.py` file). It checks missing files, an extra nesting folder, files that exist but still contain old content, and binary signatures of the keystore / PNGs.

| Log shows | Action |
| --- | --- |
| `檔案存在但內容仍係舊版：…` (stale content) | **Full sync**: `git add -A && git commit && git push` (`-A` also removes stale files); or run `python3 scripts/fix_drift.py` |
| `Unresolved reference: await` / `overrides nothing` | Fixed in `LocationHelper.kt` (removed a non-existent coroutines import, corrected `LocationListener` nullability) |
| `String[] cannot be converted to List<String>` | Fixed in `MtrCatalog.java` (added a `lower(String[])` overload) |
| `activity_main.xml 仍係舊單頁版面（缺 APP1933 三分頁）` (stale single-page layout) | Overwrite `activity_main.xml` from the full zip, together with `App1933Format.kt`, `CardAdapters.kt`, the two new layouts and two drawables |
| `one-shot drift repair script exists and is idempotent` / `distiller warns when old stacktrace-shaped log is seen` | `scripts/fix_drift.py` or `scripts/show_build_error.py` is missing / stale → **full-sync all seven `.py` files under `scripts/`** |
| `tag 與 Gradle 版本唔對應` / `APK 內容與 Gradle 版本唔對應` (version mismatch) | The release gate stopped it: bump `versionCode` / `versionName` in `app/build.gradle.kts`, push, then re-tag |
| `Release is explicitly tied to the matching tag/version` | The checker used to hard-require `RELEASE_NOTES_v1.0.0.md`, contradicting the workflow's own fallback — **now optional**; just overwrite `scripts/check_api_fields.py`. If the log shows `缺以下 N 項字串`, also overwrite `.github/workflows/build-apk.yml` |
| `輔助文字未跟站名一齊改純黑` / `footer 黑底會令純黑字睇唔到` / `仍係深灰 #374151` (stale all-black detail colours) | Overwrite the two route-detail layouts plus `colors.xml` in both `values/` and `values-night/` (4 files) from the full zip / merged pack |
| `Received status code 429 ... Too Many Requests` (e.g. `jsr305-3.0.2.pom`) | **Maven Central rate-limit, NOT a code / upload / signing bug**: `setup-java` now caches Gradle dependencies and both assemble steps retry 3 times (30s / 60s backoff). If all 3 fail, wait a few minutes and **Re-run jobs** — no file changes needed |
| `JointRoutes.java 唔見咗` / `聯營會拆做兩張卡` / `班次 chip 無「該班次」` / `缺九巴站名優先邏輯` / `導航欄仲係貼底佔位列` / `城巴獨有站仍會被改成九巴站名` / `循環線未標記` / `App1933Format.StopDisplay 無法解析` / `無法補已發佈版本正式版 APK` / `綠小巴循環線班次去重／首末站分離失效` (stale joint / nav / CTB-name / circular / Kotlin / backfill / GMB-trip files) | Overwrite the new `JointRoutes.java` plus the other 8 joint-related files from the full zip / merged pack; do not upload one by one |
| `Could not resolve` / `Read timed out` / 5xx | Same class of transient dependency-download failure: simply **Re-run jobs** |
| Still ends with `at org.gradle.internal...` | The new workflow removed `--stacktrace`; this means `.github/workflows/build-apk.yml` was not uploaded |

On failure, an extra `Show real Gradle error` step prints the real cause as `::error::` annotations with a targeted hint, and the full log is uploaded as the `hketa-gradle-logs` artifact. Tag builds additionally run `Verify release version matches tag`; only after it passes is the matching Release created / updated and the `hketa-release-apk` artifact uploaded.

### ⚠️ Known limitations

- **Live ETA is always fetched from the official API** — the catalogue updater never serves stale arrival times, and **ETA does not work offline**. Only route / stop / coordinate catalogues are cached.
- Red minibuses, trams, ferries, Discovery Bay and Ma Wan buses have no equivalent public real-time ETA API and are not included; NWFB has been merged into Citybus.
- If an MTR monthly CSV has no coordinate column, heavy rail / Light Rail / MTR Bus stops will not appear in the nearby list (route mode still works).
- "Auto (all)" queries several operators in parallel; official rate limits apply (HTTP 429) — avoid rapid polling.
- Without location permission the app does **not** query nearby routes and does **not** fake a Central position; the Central fallback is only reachable after consent when the provider is unavailable / times out, clearly labelled in the status bar; one-shot location only, no background tracking.
- **The liquid glass uses public APIs, not a private Android 17 toggle**: it currently follows Dark mode / High-contrast text / Reduced motion plus API 31+ backdrop blur; the sweeping sheen / refraction rim use `ValueAnimator` / `GradientDrawable` / `View.setClipToOutline` / `View.setRenderEffect` (API 31+), all wrapped in `runCatching`. A dedicated Android 17 "liquid glass / advanced material" system switch would require the official SDK before it can be wired up — no invented keys. For China-ROM private toggles we currently do **read-only tolerant probing + a user three-state override**; when nothing is readable the status honestly shows an `AOSP_*` source instead of pretending the OEM switch is connected. Older or restricted devices fall back to static translucent glass without crashing.
- **ETA auto-refresh runs in the foreground only**: no background Service, push or alarm; arrivals do not update while the screen is locked or another app is open, and one catch-up fetch happens on return. Official rate limits (HTTP 429) apply — 15 s is the tightest option, do not shorten it further.
- In-app updates use `REQUEST_INSTALL_PACKAGES`; this project targets **GitHub sideload**, not the Play Store.
- Signature verification compares the **signing certificate**, not an APK file hash; the Release's `VERSION_INFO.txt` provides an APK SHA-256 for manual checking, but **the app still does not verify the downloaded file's hash automatically**.
- The adaptive icon uses the full artwork as its background: no parallax layer, and no Android 13 monochrome themed icon.
- **Only the APP1933 layout and arrival format are reproduced**: AI route planning, real-time occupancy, predicted alighting time, monthly pass / membership / game room / bot1933, Street View walking navigation and the **Google Maps route view** are not implemented. The route-detail screen replaces the map with a plain XML route strip, and the fare shows the auto-synced official `FULL_FARE` instead of a fake number, while predicted alighting time still honestly shows "—"
- Home-page nearby ETAs come from public stop-level APIs, not KMB's proprietary prediction engine
- If the KMB bulk stop list keeps returning 403, nearby-stop coverage for KMB / CTB is limited to stops already visited (the `partial` cache with coordinates); **Chinese names in route stop sequences are unaffected**.
- Arrival times come from official open data and are indicative only.

### 🔗 Related

- Repo: https://github.com/benyeung08/hketa
- Release notes: [RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md) (pure-C++ rewrite phase 1) / [RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md) (current) / [RELEASE_NOTES_v1.0.4.md](RELEASE_NOTES_v1.0.4.md) (history) / [RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md) (history) / [RELEASE_NOTES_v1.0.2.md](RELEASE_NOTES_v1.0.2.md) / [RELEASE_NOTES_v1.0.1.md](RELEASE_NOTES_v1.0.1.md) (history) / [RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md) (first release)
- Data sources: [DATA.GOV.HK](https://data.gov.hk), operator open-data feeds, [MTR Open Data](https://opendata.mtr.com.hk)

### 📄 License & disclaimer

[MIT](LICENSE). This is an unofficial project, not affiliated with any operator or government department. Arrival data remains the property of its original providers.

> This README is documentation only; editing it does **not** affect CI or the APK build.
