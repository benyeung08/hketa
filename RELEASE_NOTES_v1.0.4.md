# HK ETA v1.0.4 · 香港實時到站 / Hong Kong real-time ETA

> **收錄範圍：2026-11-27（v1.0.3 之後）至今日（2026-12-03）**｜**Scope: 2026-11-27 (after v1.0.3) through today (2026-12-03)**。

> **版本分界／Version boundary**：`RELEASE_NOTES_v1.0.0.md` 截至 2026-11-19；`RELEASE_NOTES_v1.0.1.md` 由 2026-11-20 起；`RELEASE_NOTES_v1.0.2.md` 收錄 2026-11-24；`RELEASE_NOTES_v1.0.3.md` 收錄 2026-11-25 至 2026-11-27；**`RELEASE_NOTES_v1.0.4.md`（本檔）收錄 2026-11-27 之後至 2026-12-02 嘅全部後續改動**。
> `RELEASE_NOTES_v1.0.0.md` covers through 2026-11-19; `RELEASE_NOTES_v1.0.1.md` starts 2026-11-20; `RELEASE_NOTES_v1.0.2.md` covers 2026-11-24; `RELEASE_NOTES_v1.0.3.md` covers 2026-11-25 through 2026-11-27; **`RELEASE_NOTES_v1.0.4.md` (this file) collects every follow-up change after 2026-11-27 through 2026-12-02**.

> **交接／Hand-off**：`RELEASE_NOTES_v1.0.3.md` 後期曾同步追加至 12-02 嘅條目，屬「當時至最新」嘅歷史表述；**版本分界以本檔為準**，之後嘅**十三組**改動全部喺本檔重新編號 ①–⑬ 收錄，舊檔內容一個字都冇郁。
> `RELEASE_NOTES_v1.0.3.md` was later synced with entries up to 12-02 as a then-latest snapshot; **this file defines the boundary** and re-numbers all **thirteen** follow-up groups as ①–⑬, leaving the old file untouched.

> 本檔係**純文字中英雙語 Release 說明**，可直接貼入 GitHub Release 描述框；`RELEASE_NOTES_${TAG}.md` 會由 `v1.0.4` tag build 自動選用做該版本 Release 內文。**版本已 bump 到 `1.0.4`／`5`；改說明唔等於改 APK**／**Version bumped to `1.0.4` / `5`; Editing notes never touches the APK**。

---

## 中文（繁體）

> 📌 **交接（2026-12-03）／Hand-off**：本檔保留 `v1.0.4`（`1.0.4`／`5`）當時「2026-11-27 之後至今日 12-03」嘅表述，屬**歷史快照**；現行版本已係 **`v1.0.5`／`6`**，今日嘅現行描述見 [RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md)。舊 bullets 一個都冇郁。

### 🆕 本版更新重點（2026-11-27 → 今日 2026-12-03）

#### 📅 2026-11-27（v1.0.3 之後）：取消兩個網絡限制

**① 取消「僅 Wi-Fi」同「必須啟用手機網絡」預檢（NO_WIFI_LIMIT ＋ NO_NETWORK_GATE）**

- **🚫 黃色掣冇咗**：設定頁「僅在 Wi-Fi 下自動更新」開關、`swWifi`／`wifi_only` 字串、`KEY_WIFI_ONLY`、`RouteDataPrefs.onWifi()`、`TRANSPORT_WIFI` 判斷全部清走；`RouteDataStore.refresh()` 任何網絡都照更新。

- **🧩 六個入口唔再預檢**：刪除純 Java `NetworkGate.java` 同 `NetworkRequirement.kt`；開 App 更新、手動更新、檢查更新、下載 APK、實時 ETA／下拉、通告刷新一律直接發請求，失敗由既有 `try/catch`／`Report` 如實回報。

- **🔓 權限只係宣告**：`AndroidManifest.xml` 明確保留 `INTERNET` ＋ `ACCESS_NETWORK_STATE`，但唔再用 `ConnectivityManager`／`NetworkCapabilities` 查 Wi-Fi 狀態去擋功能；冇網時照發請求再如實失敗，唔假裝成功、唔捏造班次。

- **🧹 提示同歷史**：`network_required`／`network_offline_status`／`network_gate_hint`／`network_gate_title` 四條字串、設定頁提示 View、`offline` 通知全部移除；v1.0.0／1／2 舊說明保留當時「僅 Wi-Fi」歷史描述唔郁。


#### 📅 2026-11-28：沿途預計到站、真實 API 審計與修復

**② 第二站起顯示沿途各站預計到站時間（SECOND_STOP_PREDICTIONS）**

- **🕑 同圖字級、改上下兩行（貼最左邊緣 x=0）**：上車站照舊展開官方三班次；由**第二站起**每站喺**畫面最左邊緣 x=0** 用**同對照圖「6 分鐘 11:27」完全一樣嘅字級**顯示，但按用戶要求**改上下兩行** —— **上行**「6 分鐘」（藍色 **25sp** 分鐘數 ＋ 黑色 **14sp**「分鐘」水平並排）、**下行**黑色 **14sp**「××:××」，同下面三班次 trip row 嘅 25sp／14sp／`@color/detail_minutes`·`@color/detail_aux_text` 完全一致；**冇灰色 chip、冇「預計到站」標籤、冇外框、唔還原「落車」chip**。右邊 20dp 仍係灰圓圈＋紅線。**如實更正演進**：大藥丸 → 細 chip＋兩行 20sp → 貼最左 → 只顯示兩層 → 同圖字級一行 → 用戶再要求「顯示改上下」，故此輪只改 `predictRow` 方向（`horizontal → vertical`）＋加一個水平子列 `predictMinRow`，**字級／顏色／id／bind 一個都冇郁**；左欄 `120dp`、右欄 `12dp` 保留（總和仍 **132dp**，站名／車資絕對 x 不變，兩行比一行更唔需要額外闊度，但刻意唔還原 112/20 免再製造新舊檔混住）。

- **📡 數字係官方即時 ETA**：新增純 Java `PredictedArrivals.java`（零 Android／可離線測），`EtaViewModel.loadStopPredictions()` 每批 12 個 `async` ＋ 120ms 讓路逐站查 `repo.etaFor()`，只認同路線最早一班，**唔係按站距推算**。

- **🧠 唔撞 429**：`predictKey`（站序＋上車站＋路線＋方向）去重，唔跟 30 秒 ETA loop 重查；長路線最多查 18 個後續站，官方冇回報就如實顯示「暫無預計到站（官方未回報）」。

- **🧾 Footer 分清＋上一站唔顯示（除咗落車功能）**：**NO_PREV_STOP_PREDICTION** —— 上車站**之前嘅上一站／已過站**成個預計到站區塊 `GONE`，連「暫無預計到站（官方未回報）」placeholder 都唔顯示；舊邏輯只擋咗 `selected` 本身，`position < selectedPos` 仍會出現「—」，呢個係真 bug，本輪維持修復。左側**只係上下兩行數字**，唔寫「落車」、唔寫「預計到站」、唔恢復落車功能 —— `tvAlight`／`tvAlightTime` 嘅 id、字串同 `View.GONE` bind 全部原封不動，唔捏造落車時間；`detail_footer_honest` 講明沿途站預計到站有官方 ETA，而「車資／預計落車時間」仍然係「—」，唔捏造 $5.6／15:31。


**③ 檢查代碼、性能與真實 API（API_AUDIT ＋ AUDIT_FIX）**

- **🔬 實打 30+ 官方端點**：static 全綠唔代表相容 —— 搵到 6 個確認錯誤：城巴 `/route/CTB` 間歇 timeout、嶼巴目錄用 `" > "` 而程式拆 `" - "`、城巴目錄 408/408 冇 `bound`／`dir`、KMB `service_type` 硬編 `/1`、`batchStopEta` 先試 422 嘅 `/stopeta/`、GMB／鐵路預載捏造「往 XX 總站」。

- **🛠 六個修復**：`splitEnds()` 相容官方 `" > "`；`destFor(CTB)` 如實返回空字串靠站序降級；`kmbServiceTypes()` 列舉特別班次；有效 `/stop-eta/` 排先、422 唔再換 UA 重試；GMB／鐵路改「（未查方向）」／官方線名。

- **⚡ 效能實測**：`destFor` 8.61 → **0.0019 ms/call**（~4500×）、`preload` 429.8 → **168.4 ms**、`search("1")` 重複查詢 2947 → **13 ms**；錯誤回應加上限 8KB；APK 加 size ＋可選 `sha256` 校驗、PR 寫入雙重 gate、Gradle 8.7 硬編 SHA-256。

- **🔁 P1/P2 全部落地**：E1 轉方向後 `indexOfFirst=-1` 唔再「第一站起」、E2 MTRB 18 次 POST → 10s TTL 快取、E4 predictions 關閉注定空嘅 partner、A1 `getFirstFast()` 8s、A2 GTFS 單檔 retry、E3 `CancellationException` rethrow、E5 LRT `ALL`、E6 即時時鐘；`minify`／backup rules 保持唔郁。

- **✅ 核實正常唔改壞**：KMB 第 2 站 ETA、CTB `/eta/CTB/001044/1`、NLB、GMB、GTFS 5 檔、MTR `&sta=&lang=tc` 全部 200；上一輪「MTR `station_id` → NT-301」已更正為模擬參數錯，**唔係程式 bug**。


#### 📅 2026-11-29：CI 上傳／編譯修復與背景定位

**④ CI 上傳與靜態檢查修復（CI_UPLOAD_FIX）**

- **📦 0s preflight 缺檔**：圖中「缺少 2 個檔案＋未 bump」實錘係網頁逐檔 upload 漏咗兩個玻璃 drawable，唔係 code 錯；補 2 個檔（共 1,290 B）就轉綠，唔使重新上載成個 repo。

- **🧩 5 條 → 1 條 static FAIL**：對症包覆蓋 `RouteDataPrefs.kt`／`RouteDataStore.java`／`SettingsActivity.kt`／`AndroidManifest.xml`／`strings.xml` 等 13 檔後 5→1；剩低嗰條係孤兒 res XML／舊 `.kt` 引用已刪字串，v2 包補齊 58 個 res XML ＋ 28 個 ui Kotlin。

- **🧹 workflow 自動清理**：`build-apk.yml` 加 `Sanitize stray uploaded res XML` step，CI 內自動刪走唔喺最終版清單嘅舊／backup XML；YAML `EXPECTED` 列表縮排由 4 → **10 spaces** 修正，`yaml.safe_load` 實測通過。

- **🚫 唔改走 checker**：所有修復都係補檔／覆蓋／同步源碼；刪反向斷言只會把 0s fail 推後去 AAPT／`compileReleaseKotlin` 爆，唔係真修。


**⑤ Kotlin 編譯錯誤修正（COMPILE_FIX_ROUTE）**

- **🔴 真 compile error**：CI 行到 `compileReleaseKotlin` 先爆 `RouteDetailActivity.kt:551:76 Unresolved reference: route` —— `DetailStopAdapter` 係 top-level class，唔係 Activity 嘅 inner class，睇唔到 `RouteDetailActivity.route`。

- **🧠 顯式傳入**：`DetailStopAdapter` 建構參數補 `private val route: String`，`RouteDetailActivity:123` 改 `DetailStopAdapter(route) { ... }`；551 行字串完全唔郁，3 條 checker needle 仍命中。

- **🧹 順手清 warning**：`AndroidManifest.xml` 刪走重複嘅 `ACCESS_NETWORK_STATE` 宣告（原本 `INTERNET` ＋ `ACCESS_NETWORK_STATE` 兩個仍齊）；log 個 `duplicated` 係 warning 唔係失敗原因。

- **🔎 堵住盲點**：checker 加一般變數作用域對照，唔再只查 `R.*`／`app.` 而報「0 未定義」假綠；checker／workflow／Release 說明／版本一個都冇郁。


**⑥ 自動定位改到背景執行緒（BACKGROUND_AUTO_LOCATE）**

- **🧵 背景鏈**：`LocationTracker` 起一條 `HandlerThread("hketa-location")`，`requestLocationUpdates`／`deliver`／`onMoved`、距離／時間去重、查半徑內全部站、查所有路線 ETA、併卡排序全部落背景。

- **🖥 前台只剩顯示**：主線程淨低「顯示新定位位置的車站與車站所有路線」兩個旗標、權限提示同 LiveData → render；`Looper.getMainLooper()` 只餘 `onForeground()` 把顯示動作 post 返 UI，跨執行緒狀態加 `@Volatile`。

- **⚙️ ViewModel 安全**：新增 `loadNearbyRoutesFromFix(fix, radius)` 直接用 tracker 個新 fix、唔再重定位；共用 `loadNearby()` 跑 `Dispatchers.IO`，`patch()` 改線程安全（主線程 `setValue`、背景 `post` 返 main）。

- **📌 口徑如實**：呢個「後台」係**執行緒**層面 —— `onResume` 註冊／`onPause` 移除 listener 不變，無加 `ACCESS_BACKGROUND_LOCATION`、無 Service；權限閘、30 秒＋距離去重、每批 12 個讓路全部保留。


#### 📅 2026-11-30 ～ 12-01：Android 17 與摺疊機／平板

**⑦ 升級 Android 17 / API 37（ANDROID17_SDK）**

- **🔢 AGP 8.5.2 → 9.5.3、Android 7–17 全支援**：官方 compatibility table 寫明 AGP 9.5 最高支援 **API 37**、最低 Gradle 9.6.0，所以 `compileSdk`／`targetSdk` **一齊用 37**，撤走上一輪「compileSdk 34 權宜版」；`minSdk 24`（Android 7.0）**保持不變**。⚠️ **9.6.0 只喺 agp-preview 頁出 alpha，Google Maven 冇穩定 plugin marker**，真 CI 報 `Plugin ...:9.6.0 was not found`，故改用穩定線最新 patch **9.5.3**。靜態掃描全 repo **0 個 API 35+ 呼叫**；版本 `1.0.3`／`4` 已 bump 到 **`1.0.4`／`5`**。

- **🧰 完整 toolchain 升級**：AGP **9.5.3**／Gradle **9.8.2**（wrapper 加官方 SHA-256）／**內置 Kotlin（runtime KGP 2.2.10）**／JDK **17**／SDK Build Tools **36.0.0**；舊嘅 unsupported-compile-SDK 抑制設定整行移除。**如實更正**：AGP 9.0 起內置 Kotlin 默認啟用，`org.jetbrains.kotlin.android` plugin 同舊 `kotlinOptions` jvmTarget DSL 必須移除，改靠 `compileOptions` 嘅 `VERSION_17`；之前寫「compileSdk 37 只係 warning 唔係 error」亦係錯 —— 真 CI 證明 AGP 8.5.2 內置最高已知 API = 34，會令 `:app:checkReleaseAarMetadata` 硬失敗。

- **🤖 CI 六段實測收斂**：① `Failed to find Platform SDK with path: platforms;android-37`（`lintVitalReportRelease`）→ ② `Verify Android 37 platform` 1s 擋低並印出 runner 實裝 **`android-37.2`** ＋ 三個 beta → ③ 平台對應成功後 Gradle 報 **`checkReleaseAarMetadata` 30 issues** → ④ 升 9.6.0 後 12s 報 **`Plugin ...:9.6.0 was not found`** → ⑤ 改用 9.5.3 後 36s 報 **`org.jetbrains.kotlin.android plugin is no longer required since AGP 9.0`** → ⑥ 移除 KGP plugin 後首次真正行到 `:app:compileReleaseKotlin`（21 tasks、1m21s），報 **`NavGlass.kt:320 Unresolved reference 'MaterialProbe'`** 連帶 5 個 `probe.*` field。最終：動態對應任何穩定 `37.x` 成真正 `android-37/`、裝 Build Tools 36.0.0、Gradle 前雙重 fail-fast、改用 AGP 內置 Kotlin，並把 `glassKey` 參數 owner 由 `NavGlassMaterial.MaterialProbe` 改返 **`NavGlassCompat.MaterialProbe`**。`static` 462 條加作用域防呆，唔准再寫錯 owner。

- **📐 行為變更如實**：targetSdk 37 起 sw≥600dp 忽略方向／可調整尺寸限制、部分 `CONFIG_*` 唔再重建 Activity；平板／折疊機排版未實機驗證，v1.0.0／1／2 說明仍保留當時 SDK 34 歷史數字。


**⑧ 支援 Android 17 所有摺疊機／平板（ANDROID17_LARGE_SCREEN）**

- **📏 純決策層**：`LargeScreenSupport` 用 `smallestScreenWidthDp` 分 COMPACT／MEDIUM／EXPANDED（600／840dp）、同玻璃共用 6%／18% 比例、內容最大寬 **720dp**、`bottomInsetDp()`、`foldPosture()`。

- **🐛 修好真問題**：大屏玻璃離底最多 160dp ＋欄高 56dp ＝ **216dp**，舊捲動頁 `paddingBottom` 得 180／200dp → 最後一筆會被遮住；而家即時計到 211–256dp。

- **🔄 唔靠重建**：`onCreate`／`onResume`／`onConfigurationChanged` 三個入口，對 **5 個捲動頁**用傳入嘅新 `Configuration` 即時重算；`WeakHashMap` 記低原始 padding／width，展開→摺返可還原，全部 `runCatching`。

- **📌 唔扮感測器**：三個 Activity 明確 `resizeableActivity="true"`、冇鎖方向／比例；**冇加 Jetpack WindowManager**，`foldPosture()` 只按視窗尺寸＋方向誠實分類，唔編造 hinge 角度／廠商專屬姿態。


**⑨ 摺疊機／平板效能優化（LARGE_SCREEN_PERF）**

- **🔑 精確簽名去重**：`NavGlass.apply()` 先計 `glassKey`（視窗尺寸／密度／深色／偏好／動畫比例／模糊能力／材質探測），相同即 return；連續展開／摺合唔再重複改 View、cancel/recreate 動畫、做反射。

- **🚫 唔用固定閾值**：官方明確講細變化都可能跨資源斷點，所以刻意唔用「闊度差 <50dp 就丟棄」；599→600dp、省電切換、density 變都會重新 apply；`stopLiquid()` 清簽名，`onResume` 唔會被擋低。

- **⚡ 局部更新**：7 處 `notifyDataSetChanged()` → 共用 `DiffDispatch` ＋ `DiffUtil`，逐 adapter 提供 stable id／content key；5 個 RecyclerView 加 `setHasFixedSize(true)`；**>400 列**（「所有路線」2559 列）退回全量，避免主線程 O(n²)。

- **📦 R8 準備好但未開**：`proguard-rules.pro` 補窄範圍 keep，但 `isMinifyEnabled` 仍 `false` —— 官方 R8 收益係其他 App 嘅實測，未經真 Gradle／裝機驗證唔盲開；定位背景執行緒、ETA 分批、`predictKey`、ViewModel 狀態全部冇郁。


#### 📅 2026-12-02：附近路線版面與循環線

**⑩ 附近路線分車站顯示＋最頂總覽（NEARBY_BY_STATION）**

- **📊 最頂總覽卡**：「N 個站 · M 條路線 · 由近至遠」＋每站一行「站名：1、1P、2、…」，列出半徑內**全部有班次嘅站**、每站**全部**路線號，唔 truncate。

- **🚉 逐站分組**：站標題（站名 · 路線數 · 距離）＋該站所有路線卡片；分站順序＝距離序，**最近嘅車站排最頂**；三班次、營運商、循環線 badge、分鐘、距離全部不變。

- **🔑 唔會拆開同一實體站**：分組用卡片既有 `rank`（`fetchCards` 合併 KMB／CTB 同一實體站嘅 bucket key），唔係站名／stopId —— 兩家公司站號屬兩個命名空間，用 name/id 會把同一站拆開。

- **🧩 零新增資源**：`NearbyMoreRoutes.buildRows()`／`rowId()` 純決策層；`RouteCardAdapter` 改 3 種 view type，對外 `submit(List<RouteCard>)` 簽名不變；重用既有 `item_route_card.xml` ＋ `@color/brand/text/muted`；單站模式唔出總覽。


**⑪ 站內排序：最快最頂／非服務最底／同時到達成組（NEARBY_STATION_SORTING）**

- **⚡ 最快到達最頂**：站標題後第一張卡就係該車站最快一班（`-` 剛到站 → `0–60` 分鐘 → `HH:mm` 時鐘）；總覽每行路線號亦由快到慢。

- **⬇️ 非服務時間全部最底**：官方 ETA 回報「沒有服務／無服務／暫停服務／時段沒有服務」、`label "—"`、或完全冇班次 → 全部排喺**該車站最底**，即使路線號最細都唔會插入中間。

- **👥 同時到達成組**：同分鐘／同 `-`／同時鐘＝同一 `arrivalGroup`，必然連續相鄰、一齊排較頂，唔會被其他分鐘數插入；組內 (路線號, 營運商, 目的地) 穩定排序。

- **🧠 如實唔推算**：排序鍵 `serviceTier → arrivalGroup → 路線號 → 營運商 → 目的地`，只認官方即時 ETA 顯示嘅 label／tag，**唔用日曆／GTFS 推算服務時段、唔另查 API、唔捏造班次**；站際距離序同全部路線數不變。

- **🧹 順手修半成品**：上一輪「最快最頂」註釋出現 `etaMillis` 撞反向斷言，交付包其實 445 OK ＋ 1 FAIL；本輪改註釋＋更新舊 needle → **static 448 條 / 0 FAIL**，20 組決策情境全過。


**⑫ 所有巴士／小巴循環線首尾站分開（LOOP_TERMINI）**

- **🔁 首尾兩列獨立**：官方站序首尾同一個總站 id 都當**兩列**；DiffUtil 身份改用 `rowKey(seq|serviceType|stopId)`、highlight 用 `position`，唔再共用選中／預計到站。

- **🏷 狀態標籤**：第一個站標「**未開出班次**」、最尾一個站標「**未到站班次**」，其餘站不變；新增 `tvStopPhase` 用既有 `@color/detail_aux_text`，0 新色值。

- **🚌 覆蓋全部巴士／小巴**：`LoopTermini.isBusOrMinibus()` 認 KMB／CTB／NLB／GMB／MTRB／聯營，MTR／LRT 鐵路唔當；循環判定用官方 dest／首尾同站／循環 note，**唔用路線號白名單**。

- **📌 標籤只係狀態**：官方三班次同沿途預計到站數字完全唔改、唔捏造；官方得 1 個站就如實唔標；詳情頁用官方站序補判定並重算紅頂兩顆／三顆動作，唔重建 Activity。


**⑬ 附近卡撳入去＝搜尋詳情頁（NEARBY_CARD_OPENS_SEARCH_DETAIL）**

- **🔗 圖一 → 圖二（本輪更正 NEARBY_CARD_SAME_DIRECTION）**：「936 往 銅鑼灣(棉花路) · 碧海藍天」附近卡，而家開「**936 往 銅鑼灣(棉花路)**」詳情；由**已預載官方目錄列**揀**同卡片一樣方向**（官方 `bound` ＋ `dest`）。舊版刻意揀相反方向，令紅頂變成「往 石圍角」、站序由銅鑼灣總站開出，已如實修正。

- **🚫 唔帶附近站**：`EXTRA_STOP_ID`／`EXTRA_STOP_NAME` 傳空字串 → 標題唔再加 `(366341F6311738C5)`、auto-select 改揀官方站序第一站，同第二張參考圖一致。

- **♻️ 單一入口**：附近卡同搜尋列共用同一個 `openDetail()`（零 IO、零新網絡請求、唔寫入搜尋紀錄）；單方向／循環線只有一列就用該列，目錄搵唔到如實 `fallback(bound="")`，唔捏造第二方向。

- **🧪 純決策層**：`NearbyCardOpen.pick()` 零 Android／零 IO，22 組決策情境（**同方向**、官方「總站」用字差異、單向、循環、聯營、fallback、首尾分開）全過；`LoopTerminiHarness` 另 38 項斷言實跑。



#### 📅 2026-12-03（今日）：效能 P0、初次背景定位、附近卡同方向

- **⚡ 效能 P0 實測落地（PERF）**：`PERF_ETA_REFRESH_SERIAL`／`etaRefreshJob` 令前景 ETA 更新鏈**同一時間只一條**（舊版 30s tick 會喺 2000m 半徑嗰輪數百個官方請求未完前再開一輪，重疊 HTTP／撞 429／舊結果覆蓋新結果），並正確 `throw CancellationException`；`predictions` 變化改用 `notifyItemRangeChanged(..., PAYLOAD_PREDICTION)` **只更新兩行數字**，唔再全列 rebind；`render()` 刪走重複 `renderFooter()` ＋ `tripsCacheKey` 記憶化 `cardsFrom()`；`fetchCards` 用 `distinctBy` 對同 `(company, stopId)` 只查一次並**保留原距離 rank**；CTB 目錄 timeout `8s → 18s`（實測冷 15.8–17.5s 先 200，8s 令新裝機冇城巴目錄）。零行為改變：官方端點、站序排序、ETA 數字、版本 `1.0.4/5` 全部不變。
- **📍 開 App 初次自動定位亦改後台（AUTO_LOCATE_INITIAL_BACKGROUND）**：上一輪只把「持續位置更新」落 `HandlerThread`，但 `autoLocateIfAllowed()`／`onResume` 改半徑／權限 granted callback 仍喺 **main** 直接 `vm.loadNearbyRoutes()` → `LocationHelper.current()` 開第二條 IO 定位鏈。而家 `LocationTracker.start()` 註冊完即喺**同一條背景 HandlerThread** `post { deliverInitial(...) }`：新鮮 `lastKnown`（2 分鐘）／一次性 `requestSingleUpdate`／9s 逾時 fallback 全部落背景，經 `deliverFix()` 共用去重 → `onMoved` → `loadNearbyRoutesFromFix()` → ViewModel(IO) 查站／查所有路線 ETA／組卡／排序。**前台只經 LiveData 顯示新定位位置的車站**，另剩 `permissionHint`／`nearbyLoaded` 兩個顯示旗標；極端「零可用 provider」後備亦改由 `LocationTracker.onBackground { vm.loadNearbyRoutes(...) }` 保持喺背景。三種 fix 來源字串同 `LocationHelper.current()` 逐字對齊（「裝置定位」／「上次定位（較舊）」／「定位逾時 · 預設位置（中環）」），**零行為改變**、唔加 Service／WorkManager／`ACCESS_BACKGROUND_LOCATION`、唔改 `onResume` 註冊／`onPause` 移除生命週期。
- **🧭 附近卡撳入去同卡片一樣方向（NEARBY_CARD_SAME_DIRECTION）**：你貼嘅圖一「936 往 銅鑼灣(棉花路) · 碧海藍天」撳入去，圖二紅頂變成「936 往 石圍角」、站序由「銅鑼灣(棉花路)總站」開出 —— 根因唔係 API／SDK，係 `NearbyCardOpen.pick()` 舊版**刻意揀目的地同卡片唔同**嘅官方目錄列（當年「12 往 尖沙咀東 → 12 往 海麗邨」例子）。而家改為：`normalizeDest` 去「往」前綴 → 精確同方向 → `destMatches()` 容忍官方「總站／巴士總站」用字差異同互相包含 → 只有單方向／循環或完全對唔上先用第一列；紅頂、站序、`EXTRA_BOUND`、⇅ 起點全部同卡片同向。**零行為改動之外**：仍唔帶附近站 id／站名、共用 `openDetail()`、零 IO、唔寫入搜尋紀錄、官方 ETA／版本 `1.0.4/5`／上一輪 PERF 同背景定位全部不變；`fallback` 仍帶卡片 dest（紅頂同向）、`bound=""` 如實載全部方向。
- **📌 今日應用版本狀態（TODAY_VERSION_STATUS，2026-12-03）**：`versionName = 1.0.4`／`versionCode = 5`、`applicationId = hk.eta.app`、**Android 7.0–17（minSdk 24 → compile / target SDK 37／API 37）**、AGP **9.5.3** ＋ Gradle **9.8.2** ＋ AGP 內置 KGP **2.2.10** ＋ JDK 17 ＋ Build Tools **36.0.0**、簽章指紋 `FE:7B:35:E1…20:02:57`；`RELEASE_VERSION_GATE` 仍指向 `v1.0.4`。**今日只把 Release 說明更新到 2026-12-03，冇改功能碼、冇再 bump 版本、冇重新編譯 APK、冇打 tag、冇代 push**；正式 `hketa-v1.0.4-release.apk` 要由 CI 由呢份 source 重新組裝並通過版本閘門，改說明唔等於改 APK。

### ✨ 功能總覽（沿用 v1.0.3，含本版增強）

- **8 種交通模式**：九巴、龍運（按路線分開顯示）、城巴、嶼巴、綠色專線小巴、港鐵重鐵、輕鐵、港鐵接駁巴士；渡輪／電車／的士等如實留空。
- **實時 ETA**：每站未來三班次、分鐘／時鐘／備註；前景重新整理間隔 15／30／45／60 秒可調（預設 30 秒）。
- **附近路線**：背景執行緒自動定位、分車站總覽＋站內排序（最快最頂／非服務最底／同時到達成組）、半徑內所有路線、分批 12 ＋ 120ms 防 429。
- **路線詳情**：第二站起兩層預計到站、循環線首尾站分開＋「未開出／未到站班次」標籤、單向三顆／循環線兩顆紅頂圖標。
- **搜尋**：全部官方目錄列、香港出行易式分類、點列開詳情；附近卡共用同一個 `openDetail()`，唔帶附近站號。
- **網絡**：任何網絡都放行、冇任何預檢；`INTERNET` ＋ `ACCESS_NETWORK_STATE` 只係宣告，失敗如實回報。
- **Android 7–17**：`minSdk 24` → `compileSdk`／`targetSdk 37`（AGP 9.5.3）、所有摺疊機／平板即時重算版面、精確簽名去重 ＋ `DiffUtil` 局部更新。
- **服務時間及班次**：日曆圖標由運輸署政府公開 GTFS 提供，並正式計入「更新線路資料」嘅來源狀態同報告。
- **懸浮液態玻璃導航欄**：56dp 藥丸、28dp 圓角、3 分頁，折射亮邊＋流動高光＋回彈；中國版 Android 17 進階材質容錯降級。
- **簽章與更新**：`RELEASE_VERSION_GATE` 三重校驗、只附一個正式版 APK、App 內更新驗簽指紋。

### 📦 安裝與版本

- **✅ 版本已 bump（Version bump complete）**：`app/build.gradle.kts` 現為 **`versionName = 1.0.4`／`versionCode = 5`**（`1.0.4` / `5`），`update_pill.xml` 設計預覽同步 `v1.0.4 · 5`，兩個 drift gate 同 `RELEASE_VERSION_GATE` 都指向 `v1.0.4`；`RELEASE_NOTES_${TAG}.md` 按 tag 自動對應。
- **版本與說明同步，但 APK 未組裝**：冇改功能碼、冇重新編譯 APK、冇打 tag、冇代為 push；正式版 APK 要由 CI 由呢份 source 重新組裝並通過 `RELEASE_VERSION_GATE`，**改說明唔等於改 APK**、唔會用舊 `1.0.3`／`4` 嘅 APK 冒充新版本。
- 下載對應 Release 的 **`hketa-v1.0.4-release.apk`**（正式版、已簽名；由 CI 組裝）；Actions run 的唯一 Artifact 為 **`hketa-release-apk`**。
- `RELEASE_NOTES_${TAG}.md` 會由 **`v1.0.4` tag build** 自動選用做該版本 Release 內文；`VERSION_INFO.txt` 記錄實際 badging。
- `applicationId = hk.eta.app`；**Android 7.0–17（minSdk 24 → targetSdk 37）**，**compile / target SDK 37（API 37）**；簽章指紋 `FE:7B:35:E1…20:02:57`。
- 由舊版升級可直接覆蓋安裝（憑證一致）；若曾裝過唔同憑證嘅包，要先解除安裝。
- Java 17 資料層 + Kotlin 2.2.10（AGP 內置）UI／協程｜AGP 9.5.3｜Gradle 9.8.2｜JDK 17｜Android SDK 37 compile platform｜Build Tools 36.0.0｜官方開放數據，免 API key。

### ✅ 驗證與資料來源

- `preflight` **144 個必要檔案**齊全；`static checks` **462 條 / 0 FAIL**、inline preflight、`yaml.safe_load`、XML well-formed、全部 Kotlin 括號平衡全綠。
- ECJ 17 實編譯 **84 class**；**10 個 Java harness**（新增 `LoopTerminiHarness` **38 assertions**）＋ 38 項 published-release backfill 全過。
- 22 組決策情境（**同方向配對**、圖一→圖二、單向／循環／聯營、fallback、首尾分開、站內排序）＋ 19 條符號對照全過。
- 中英雙語對稱、**十三組**改動中英各 13 個組標題、6 段 `#### 📅` 日期分組；舊 repo 覆蓋 bytes 差異 0、完整包解壓三閘再跑一次全綠。
- 路線／站名／座標來自香港政府官方開放數據（DATA.GOV.HK、data.etabus.gov.hk、rt.data.gov.hk、data.etagmb.gov.hk、運輸署 GTFS）；實時到站時間向官方 API 即時查詢。

### ⚠️ 已知限制

- **⚠️ 版本欄位已 bump，但 APK 未組裝**：gradle 現為 `1.0.4`／`5`，可以直接打 `v1.0.4` tag；但呢邊冇編譯工具，Release 入面嘅 APK 要由 CI 重新組裝並通過 `RELEASE_VERSION_GATE`，唔會用舊 `1.0.3`／`4` 嘅 APK 冒充新版本。
- **呢邊冇真機／編譯工具**：冇 `kotlinc`／Android SDK／Gradle／repo 權限；Kotlin 只做靜態符號同括號對照，Java 有 ECJ 實編譯，**未真跑 `compileReleaseKotlin`、未實機撳過附近卡、冇交付 APK、冇代為 push**。
- **本機全綠唔等同 CI 成功**：真 CI 六段 —— `Failed to find Platform SDK with path: platforms;android-37`（1m1s）→ `Verify Android 37 platform` 1s `exit code 1`（`--list_installed` 顯示 `android-37.2`／`37.2-beta1~3`）→ **`checkReleaseAarMetadata` 30 issues**：連要求「version 1 or later」嘅 material 都報，且建議「at least 34, for example 34」，鐵證 AGP 8.5.2 把 `android-37` 當未知 preview、apiLevel 計做 -1 → **`Plugin ...:9.6.0 was not found`**（9.6 只有 preview alpha）→ **`org.jetbrains.kotlin.android` plugin no longer required since AGP 9.0**（36s）→ **`:app:compileReleaseKotlin` 6 個 `Unresolved reference`**（1m21s）：`NavGlass.kt:320` 寫咗 `NavGlassMaterial.MaterialProbe`，但 `MaterialProbe` 實際係 `NavGlassCompat` object（同檔另一個 `NavGlassMaterial` object 之前）嘅 nested data class，參數類型解析失敗連帶 `powerSave`／`backdropEffect`／`oemValue`／`oemKey`／`source` 全部報錯。最終用已發佈穩定版 **AGP 9.5.3** ＋ **內置 Kotlin** ＋ **正確 owner**，唔降 compileSdk、唔關檢查、唔降依賴，`minSdk 24` 亦冇郁。**如實講**：上一輪 P0 精確簽名去重嘅 static 只查 `glassKey` 存在、冇查參數型別嘅作用域，所以漏咗；今輪補咗 owner／call-site／5 個 field／nested 範圍四重對照。dependency 合併後 minSdk 同內置 KGP 對 Gradle 9.8.2 相容未經真 `assembleRelease` 驗證。`#1008`（`65369b3`、11-17、17s）係舊 run、要 Sign in 先睇到 logs；三條 annotation 全部係 warning，唔係失敗原因。
- **政府班次資料係 GTFS、唔係即時**：每兩星期更新、唔反映臨時改道；即時到站仍由官方 ETA 提供，兩者來源清楚分開。
- **「未開出／未到站班次」係狀態標籤**：唔係新 ETA 數字；官方冇回報就如實留空，唔捏造。
- **附近卡方向已按本輪更正為同方向**：單方向／循環線只有一列就用該列；官方 dest 差「總站」後綴仍會配對同方向；目錄未載入就如實降級（紅頂沿用卡片 dest，站序載全部方向），唔捏造第二方向。
- **「後台定位」係執行緒層面**：鎖屏／切去第個 App 仍然停止；`ACCESS_BACKGROUND_LOCATION`／Service／Jetpack WindowManager／R8 全部未加，平板／折疊機排版未實機驗證。
- **歷史檔保留當時表述**：`RELEASE_NOTES_v1.0.3.md` 後期曾同步追加至 12-02 嘅條目，屬「當時至最新」嘅歷史快照；**版本分界以本檔為準**，舊檔一個字都冇郁。
---

## English

> 📌 **Hand-off (2026-12-03)**: this file keeps `v1.0.4` (`1.0.4` / `5`) then-current "after 2026-11-27 through today 12-03" wording as a **historical snapshot**; the current release is **`v1.0.5` / `6`** and today's description lives in [RELEASE_NOTES_v1.0.5.md](RELEASE_NOTES_v1.0.5.md). Not one original bullet was edited.

### 🆕 Highlights (2026-11-27 → today 2026-12-03)

#### 📅 2026-11-27 (after v1.0.3): both network restrictions removed

**① Wi-Fi-only and mandatory-mobile-network pre-checks removed (NO_WIFI_LIMIT + NO_NETWORK_GATE)**

- **🚫 Yellow toggle gone**: the Settings "update on Wi-Fi only" switch, `swWifi` / `wifi_only` strings, `KEY_WIFI_ONLY`, `RouteDataPrefs.onWifi()` and every `TRANSPORT_WIFI` check are removed; `RouteDataStore.refresh()` now runs on any network.

- **🧩 Six entry points stop pre-checking**: pure-Java `NetworkGate.java` and `NetworkRequirement.kt` are deleted; launch refresh, manual refresh, update check, APK download, live ETA / pull-to-refresh and notice refresh all issue the request directly and report failures honestly via the existing `try/catch` / `Report`.

- **🔓 Permissions are declarations only**: `AndroidManifest.xml` explicitly keeps `INTERNET` + `ACCESS_NETWORK_STATE`, but `ConnectivityManager` / `NetworkCapabilities` are no longer used to gate features on Wi-Fi state; with no connection the request simply fails honestly — no fake success, no invented arrivals.

- **🧹 Hints and history**: the four `network_required` / `network_offline_status` / `network_gate_hint` / `network_gate_title` strings, the Settings hint View and the `offline` notification are gone; the v1.0.0 / 1 / 2 notes keep their historical Wi-Fi wording untouched.


#### 📅 2026-11-28: predicted arrivals, real-API audit and fixes

**② Predicted arrival times for every stop from the second stop onwards (SECOND_STOP_PREDICTIONS)**

- **🕑 Reference-size STACKED rows, pinned to the FAR LEFT (x = 0)**: the boarding stop still expands the official three arrivals; from the **second stop onwards** each stop shows the arrival at the **very left screen edge** with **exactly the sizes of the reference "6 分鐘 11:27"**, but now **TOP / BOTTOM** as requested — **top line** "6 分鐘" (big blue **25sp** minutes + black **14sp** "分鐘" side by side), **bottom line** black **14sp** "××:××", identical to the three expanded trip rows below (25sp / 14sp, `@color/detail_minutes` · `@color/detail_aux_text`). **No pale chip, no "predicted arrival" label, no box, and the "落車" chip is NOT restored.** The 20dp grey dot + red timeline stays on the right. **Honest evolution**: big pill → small chip + two 20sp lines → far left → numbers only → reference-size one line → the user then asked for "上下" (stacked), so this round ONLY flips `predictRow` (`horizontal → vertical`) and adds one horizontal child `predictMinRow`; **sizes / colours / ids / bind logic are untouched**. Left rail `120dp` + right `12dp` stays (total **132dp**, stop names / fares keep exactly the same absolute x; two lines need less width than one, but we deliberately do NOT revert to 112/20 to avoid another new/old file mix).

- **📡 Numbers are official live ETA**: new pure-Java `PredictedArrivals.java` (no Android, offline-testable) drives `EtaViewModel.loadStopPredictions()` — batches of 12 `async` calls with 120ms pauses query `repo.etaFor()` per stop and keep only that route's earliest trip; **no distance-based inference**.

- **🧠 No 429 storms**: `predictKey` (stop sequence + boarding stop + route + bound) de-duplicates and does not re-query on the 30 s ETA loop; long routes query at most 18 following stops, and an unanswered stop honestly shows "no predicted arrival (no official report)".

- **🧾 Honest footer + NO previous-stop prediction (EXCEPT the alight feature)**: **NO_PREV_STOP_PREDICTION** — rows **BEFORE the boarding stop** (previous / already-passed stops) hide the whole prediction block, including the "暫無預計到站" placeholder; the old logic only guarded `selected` itself, so `position < selectedPos` still rendered "—", a real bug kept fixed this round. The far-left area is **just the two stacked number lines** — never "落車", no "predicted arrival" label, and the alight feature is NOT restored — `tvAlight` / `tvAlightTime` keep their exact ids, strings and `View.GONE` binding, with no invented alighting time. `detail_footer_honest` distinguishes predicted arrivals (backed by official ETA) from fare / predicted alighting time, which stay "—": no invented $5.6 / 15:31.


**③ Code, performance and real-API audit (API_AUDIT + AUDIT_FIX)**

- **🔬 30+ official endpoints hit**: green static checks were not proof of compatibility — six confirmed defects: Citybus `/route/CTB` intermittent timeouts, NLB catalogue uses `" > "` while the code split on `" - "`, 408/408 Citybus rows have no `bound` / `dir`, KMB `service_type` hard-coded to `/1`, `batchStopEta` trying the 422 `/stopeta/` first, and GMB / rail preload inventing "to XX terminus".

- **🛠 Six fixes**: `splitEnds()` accepts the official `" > "`; `destFor(CTB)` honestly returns an empty string and falls back to the stop sequence; `kmbServiceTypes()` enumerates special trips; the working `/stop-eta/` comes first and a 422 no longer retries with another UA; GMB / rail show "(direction not fetched)" or the official line name.

- **⚡ Measured performance**: `destFor` 8.61 → **0.0019 ms/call** (~4500×), `preload` 429.8 → **168.4 ms**, repeated `search("1")` lookups 2947 → **13 ms**; error bodies capped at 8KB; APK size + optional `sha256` check, dual-gated PR writes and a pinned Gradle 8.7 SHA-256 were added.

- **🔁 Every P1/P2 landed**: E1 stops direction switches starting at stop 0 from `indexOfFirst=-1`, E2 turns 18 MTRB POSTs into a 10 s TTL cache, E4 disables doomed partner lookups, A1 adds `getFirstFast()` 8 s, A2 retries a GTFS file once, E3 rethrows `CancellationException`, E5 accepts LRT `ALL`, E6 uses a live clock; `minify` / backup rules stay untouched.

- **✅ Verified-working paths left alone**: KMB 2nd-stop ETA, CTB `/eta/CTB/001044/1`, NLB, GMB, all 5 GTFS files and MTR `&sta=&lang=tc` return 200; the earlier "MTR `station_id` → NT-301" scare was corrected as a wrong simulation parameter, **not a code bug**.


#### 📅 2026-11-29: CI upload / compile fixes and background location

**④ CI upload and static-check repairs (CI_UPLOAD_FIX)**

- **📦 0 s preflight missing files**: the screenshot's "2 missing files + not bumped" was proven to be two glass drawables skipped by per-file web upload, not a code bug; restoring the 2 files (1,290 B) turns it green without re-uploading the whole repo.

- **🧩 5 → 1 static FAIL**: a targeted pack covering `RouteDataPrefs.kt`, `RouteDataStore.java`, `SettingsActivity.kt`, `AndroidManifest.xml`, `strings.xml` and 8 more cut 5 to 1; the last one was a stray res XML / an old `.kt` referencing a deleted string, fixed by a v2 pack with 58 res XMLs + 28 UI Kotlin files.

- **🧹 Workflow self-cleaning**: `build-apk.yml` gains a `Sanitize stray uploaded res XML` step that removes orphan / backup XMLs not on the final manifest; the YAML `EXPECTED` list indentation was fixed from 4 to **10 spaces** and verified with `yaml.safe_load`.

- **🚫 Checkers were never deleted**: every repair restores / overwrites / syncs real files; deleting a reverse assertion would only push a 0 s failure into AAPT or `compileReleaseKotlin`, not fix it.


**⑤ Kotlin compile error fixed (COMPILE_FIX_ROUTE)**

- **🔴 A real compile error**: CI reached `compileReleaseKotlin` and failed with `RouteDetailActivity.kt:551:76 Unresolved reference: route` — `DetailStopAdapter` is a top-level class, not an Activity inner class, so it cannot see `RouteDetailActivity.route`.

- **🧠 Passed explicitly**: `DetailStopAdapter` receives `private val route: String` and `RouteDetailActivity:123` constructs `DetailStopAdapter(route) { ... }`; line 551 is byte-for-byte unchanged so all 3 checker needles still hit.

- **🧹 Warning cleaned**: the duplicated `ACCESS_NETWORK_STATE` declaration in `AndroidManifest.xml` was removed (both `INTERNET` + `ACCESS_NETWORK_STATE` remain); the log's `duplicated` line was a warning, not the failure cause.

- **🔎 Blind spot closed**: the checker now cross-checks ordinary variable scope too, instead of reporting a false "0 undefined" from `R.*` / `app.` alone; checker, workflow, release notes and version were otherwise untouched.


**⑥ Auto-location moved to a background thread (BACKGROUND_AUTO_LOCATE)**

- **🧵 Background chain**: `LocationTracker` starts a `HandlerThread("hketa-location")`; registration, delivery, `onMoved`, distance / time de-duplication, nearby-stop lookup, all-route ETA queries and card merge / sort run off the main thread.

- **🖥 Foreground displays only**: the main thread keeps just the two display flags for "the station at the new fix and all its routes", the permission hint and LiveData → render; `Looper.getMainLooper()` appears only in `onForeground()` to post display work back, with `@Volatile` cross-thread state.

- **⚙️ Thread-safe ViewModel**: `loadNearbyRoutesFromFix(fix, radius)` reuses the tracker's fresh fix with no re-location; it shares `loadNearby()` on `Dispatchers.IO`, and `patch()` is now thread-safe (main-thread `setValue`, background `post` back to main).

- **📌 Honest scope**: "background" here means a **thread**, not background-app tracking — `onResume` registers / `onPause` removes the listener as before, with no `ACCESS_BACKGROUND_LOCATION` and no Service; the permission gate, 30 s + distance de-dup and batches of 12 are all preserved.


#### 📅 2026-11-30 to 12-01: Android 17 and foldables / tablets

**⑦ Upgraded to Android 17 / API 37 (ANDROID17_SDK)**

- **🔢 AGP 8.5.2 → 9.5.3, full Android 7–17 support**: the official compatibility table states AGP 9.5 supports up to **API 37** with Gradle 9.6.0 minimum, so `compileSdk` and `targetSdk` are **both 37** and the previous compileSdk-34 workaround is gone; `minSdk 24` (Android 7.0) **stays unchanged**. ⚠️ **9.6.0 only shipped alphas on the agp-preview page; Google Maven has no stable plugin marker**, and real CI reported `Plugin ...:9.6.0 was not found` — the stable line is 9.5.x (latest patch **9.5.3**). A static scan found **0 API 35+ calls**; `1.0.3` / `4` are now **`1.0.4` / `5`**.

- **🧰 Full toolchain upgrade**: AGP **9.5.3** / Gradle **9.8.2** (wrapper pins the official SHA-256) / **built-in Kotlin (runtime KGP 2.2.10)** / JDK **17** / SDK Build Tools **36.0.0**; the old unsupported-compile-SDK suppression property was removed entirely. **Honest correction**: AGP 9.0 enables built-in Kotlin by default, so the `org.jetbrains.kotlin.android` plugin and the legacy `kotlinOptions` jvmTarget DSL must be removed and the JVM target now follows `compileOptions` `VERSION_17`; the earlier claim that compileSdk 37 was "a warning, not an error" was also wrong — real CI proved AGP 8.5.2's highest known API is 34 and it fails `:app:checkReleaseAarMetadata`.

- **🤖 Six CI runs converged**: ① `Failed to find Platform SDK with path: platforms;android-37` (`lintVitalReportRelease`) → ② `Verify Android 37 platform` exited in 1s and printed the runner real **`android-37.2`** + three betas → ③ once the platform mapped, Gradle reported **`checkReleaseAarMetadata` 30 issues** → ④ bumping to 9.6.0 failed in 12s with **`Plugin ...:9.6.0 was not found`** → ⑤ on 9.5.3 Gradle failed in 36s with **`org.jetbrains.kotlin.android plugin is no longer required since AGP 9.0`** → ⑥ after dropping the KGP plugin the build first reached `:app:compileReleaseKotlin` (21 tasks, 1m21s) and failed with **`NavGlass.kt:320 Unresolved reference 'MaterialProbe'`** plus 5 cascading `probe.*` errors. Final: map any stable `37.x` into a real `android-37/` tree, install Build Tools 36.0.0 with `--sdk_root`, double fail-fast before Gradle, adopt AGP built-in Kotlin, and fix the `glassKey` parameter owner from `NavGlassMaterial.MaterialProbe` back to **`NavGlassCompat.MaterialProbe`**. The 462 static checks now guard the owner, call site, all five fields and the nested scope so this typo cannot recur.

- **📐 Behaviour changes stated honestly**: from targetSdk 37, sw≥600dp ignores orientation / resizability restrictions and some `CONFIG_*` no longer recreate the Activity; tablet / foldable layout is not device-verified, and the v1.0.0 / 1 / 2 notes keep their historical SDK 34 numbers.


**⑧ All Android 17 foldables / tablets supported (ANDROID17_LARGE_SCREEN)**

- **📏 Pure decision layer**: `LargeScreenSupport` classifies COMPACT / MEDIUM / EXPANDED by `smallestScreenWidthDp` (600 / 840dp), shares the glass 6% / 18% insets, caps content width at **720dp**, and exposes `bottomInsetDp()` / `foldPosture()`.

- **🐛 Real bug fixed**: on large screens the glass sits up to 160dp + 56dp bar = **216dp** from the bottom, while old scroll pages only padded 180 / 200dp, hiding the last row; the inset is now recomputed to 211–256dp.

- **🔄 No recreation needed**: `onCreate` / `onResume` / `onConfigurationChanged` recompute **5 scroll pages** from the incoming `Configuration`; a `WeakHashMap` stores original padding / width so expand → fold restores cleanly, all wrapped in `runCatching`.

- **📌 No fake sensors**: all three Activities declare `resizeableActivity="true"` with no orientation / ratio lock; **Jetpack WindowManager is NOT added** — `foldPosture()` honestly classifies by window size + orientation, inventing no hinge angle or vendor-specific posture.


**⑨ Foldable / tablet performance (LARGE_SCREEN_PERF)**

- **🔑 Exact-signature de-dup**: `NavGlass.apply()` computes a `glassKey` (size / density / night / preferences / animator scale / blur capability / material probe) and returns early on a match; repeated fold / unfold events no longer rewrite Views, cancel / recreate animators or re-run reflection.

- **🚫 No fixed threshold**: official guidance says small changes can cross resource breakpoints, so a "drop if width changed <50dp" rule is deliberately avoided; 599→600dp, power-save toggles and density changes all re-apply; `stopLiquid()` clears the key so `onResume` is never blocked.

- **⚡ Partial updates**: 7 `notifyDataSetChanged()` calls become a shared `DiffDispatch` + `DiffUtil` with per-adapter stable ids / content keys; 5 RecyclerViews gain `setHasFixedSize(true)`; **>400 rows** (the 2,559-row "all routes" list) falls back to a full refresh to avoid main-thread O(n²).

- **📦 R8 prepared, not enabled**: `proguard-rules.pro` gains narrow keep rules but `isMinifyEnabled` stays `false` — the published R8 gains belong to other apps, and it is not switched on without a real Gradle / device run; background location, ETA batching, `predictKey` and ViewModel state are untouched.


#### 📅 2026-12-02: nearby-route layout and circular lines

**⑩ Nearby routes grouped by station + top summary (NEARBY_BY_STATION)**

- **📊 Top summary card**: "N stations · M routes · nearest first" plus one line per station ("Station: 1, 1P, 2, …") listing **every stop with arrivals** and **every** route number, without truncation.

- **🚉 Per-station groups**: a header (name · route count · distance) followed by all that station's route cards; groups follow distance order so **the nearest station is on top**; three arrivals, operator, circular badge, minutes and distance are unchanged.

- **🔑 Same physical stop stays together**: grouping uses the existing `rank` (the `fetchCards` bucket key merging KMB / CTB aliases of one physical stop), not name / stopId — the two operators use different ID namespaces, so name / id would split one stop in two.

- **🧩 Zero new resources**: pure `NearbyMoreRoutes.buildRows()` / `rowId()`; `RouteCardAdapter` gains 3 view types while its public `submit(List<RouteCard>)` signature is unchanged; existing `item_route_card.xml` + `@color/brand/text/muted` are reused; single-station mode omits the summary.


**⑪ Station sorting: soonest first / out-of-service last / same-arrival grouping (NEARBY_STATION_SORTING)**

- **⚡ Soonest arrival on top**: the first card after a station header is that station's earliest trip (`-` arriving → `0–60` minutes → `HH:mm` clock); summary lines follow the same order.

- **⬇️ Out-of-service sinks to the bottom**: routes whose official ETA reports "no service / suspended / no service in this period", whose label is "—", or that have no arrivals all go to **the bottom of that station**, even if their route number sorts first.

- **👥 Same-arrival grouping**: same minute / same `-` / same clock share one `arrivalGroup`, so they stay adjacent near the top instead of being split by other minute values; within a group (route, operator, destination) sorts stably.

- **🧠 Honest, no inference**: the key is `serviceTier → arrivalGroup → route → operator → destination`, reading only the official live ETA label / tag — **no calendar / GTFS inference of service hours, no extra API call, no invented trips**; inter-station distance order and the full route count are unchanged.

- **🧹 Half-finished round repaired**: the previous round's "soonest first" comment contained `etaMillis` and tripped a reverse assertion, so the pack was really 445 OK + 1 FAIL; the comment and the old needle were fixed → **448 static checks / 0 FAIL**, with 20 decision scenarios passing.


**⑫ First / last stops separated for ALL bus & minibus loops (LOOP_TERMINI)**

- **🔁 Two independent rows**: the same official terminus id at both ends stays **two rows**; DiffUtil identity uses `rowKey(seq|serviceType|stopId)` and highlight uses `position`, so the ends no longer share selection / predicted arrivals.

- **🏷 Status labels**: the first stop reads "**not yet departed**" and the last "**not yet arrived**", all other stops unchanged; the new `tvStopPhase` reuses `@color/detail_aux_text` with zero new colours.

- **🚌 Every bus / minibus covered**: `LoopTermini.isBusOrMinibus()` accepts KMB / CTB / NLB / GMB / MTRB / joint, while MTR / LTR rail is excluded; loop detection uses official dest / first==last / circular note, **no route-number whitelist**.

- **📌 Status only**: official three arrivals and predicted times are untouched and never invented; a single official stop is honestly left unlabelled; the detail page re-detects loops from the official sequence and re-applies two / three header actions without recreating the Activity.


**⑬ Nearby card opens the SEARCH detail page (NEARBY_CARD_OPENS_SEARCH_DETAIL)**

- **🔗 Image 1 → image 2 (this round's correction, NEARBY_CARD_SAME_DIRECTION)**: the nearby card "936 to Causeway Bay (Cotton Path) · Aqua Marine" now opens "**936 往 銅鑼灣(棉花路)**"; the **same direction as the card** (official `bound` + `dest`) is picked from the already-preloaded catalogue rows. The old picker deliberately chose the opposite direction, turning the header into "往 石圍角" and starting the sequence at the Causeway Bay terminus — honestly corrected.

- **🚫 No nearby stop carried**: `EXTRA_STOP_ID` / `EXTRA_STOP_NAME` are sent empty, so the title no longer gains `(366341F6311738C5)` and auto-select uses the first official stop, matching the second reference image.

- **♻️ One entry point**: nearby cards and search rows share `openDetail()` (zero IO, no new network call, no search-history write); single-direction / circular lines use their one row, and a missing catalogue match falls back honestly with `bound=""` — no invented second direction.

- **🧪 Pure decision layer**: `NearbyCardOpen.pick()` has no Android / IO; 22 decision scenarios (**same direction**, official "總站" wording differences, single direction, circular, joint, fallback, split ends) all pass, plus 38 assertions in `LoopTerminiHarness`.



#### 📅 2026-12-03 (today): perf P0, initial background locate, same-direction nearby card

- **⚡ Perf P0 landed (PERF)**: `PERF_ETA_REFRESH_SERIAL` / `etaRefreshJob` keeps **exactly one** foreground ETA refresh chain alive (the old 30s tick started a new round while the 2000 m radius round with hundreds of official requests was still running — overlapping HTTP, 429s and stale results overwriting fresh ones), with proper `CancellationException` propagation; prediction changes now use `notifyItemRangeChanged(..., PAYLOAD_PREDICTION)` to **update only the two number lines** instead of rebinding every row; `render()` drops the duplicate `renderFooter()` and memoises `cardsFrom()` via `tripsCacheKey`; `fetchCards` uses `distinctBy` so each `(company, stopId)` is queried once while **preserving the original distance rank**; CTB catalogue timeout `8s → 18s` (measured cold 15.8–17.5s to 200, 8s left fresh installs with no Citybus catalogue). Zero behaviour change: official endpoints, stop ordering, ETA numbers and `1.0.4/5` are untouched.
- **📍 Initial auto-locate on app launch is now background too (AUTO_LOCATE_INITIAL_BACKGROUND)**: the previous round moved only the *continuous* position updates onto the `HandlerThread`, while `autoLocateIfAllowed()`, the `onResume` radius-change path and the permission-granted callback still opened a **second** IO location chain from the **main** thread via `vm.loadNearbyRoutes()` → `LocationHelper.current()`. Now `LocationTracker.start()` posts `deliverInitial(...)` to the **same background HandlerThread** right after registering: fresh `lastKnown` (2 min) / one-shot `requestSingleUpdate` / 9s timeout fallback all run off-main, share `deliverFix()` de-bouncing, then `onMoved` → `loadNearbyRoutesFromFix()` → ViewModel(IO) for stop lookup, all-route ETA, card building and sorting. **The foreground only renders the newly located stops via LiveData**, plus the two display flags `permissionHint` / `nearbyLoaded`; even the extreme "no usable provider" fallback stays off-main through `LocationTracker.onBackground { vm.loadNearbyRoutes(...) }`. All three fix source strings match `LocationHelper.current()` verbatim, so there is **zero behaviour change** — no Service / WorkManager / `ACCESS_BACKGROUND_LOCATION`, and the `onResume` register / `onPause` remove lifecycle is untouched.
- **🧭 Nearby card now opens the SAME direction as the card (NEARBY_CARD_SAME_DIRECTION)**: in your screenshots, image 1 ("936 往 銅鑼灣(棉花路) · 碧海藍天") opened image 2 with the header "936 往 石圍角" and a sequence starting at "銅鑼灣(棉花路)總站" — the root cause was neither the API nor the SDK: the old `NearbyCardOpen.pick()` **deliberately selected the catalogue row whose destination differed from the card** (the old "12 to Tsim Sha Tsui East → 12 to Lai Chi Kok Bay" example). Now: `normalizeDest` strips the "往" prefix → exact same-direction match → `destMatches()` tolerates official "總站 / 巴士總站" wording differences and mutual containment → only single-direction / circular lines or a total wording mismatch fall back to the first row; the red header, stop sequence, `EXTRA_BOUND` and ⇅ starting point all match the card. **No other behaviour changed**: still no nearby stop id / name, shared `openDetail()`, zero IO, no search-history write; official ETA, `1.0.4/5`, the previous PERF work and the background initial-locate work are all untouched; `fallback` still carries the card dest (same-direction header) with `bound=""` honestly loading all directions.
- **📌 Today's app version status (TODAY_VERSION_STATUS, 2026-12-03)**: `versionName = 1.0.4` / `versionCode = 5`, `applicationId = hk.eta.app`, **Android 7.0–17 (minSdk 24 → compile / target SDK 37 / API 37)**, AGP **9.5.3** + Gradle **9.8.2** + AGP built-in KGP **2.2.10** + JDK 17 + Build Tools **36.0.0**, signing fingerprint `FE:7B:35:E1…20:02:57`; `RELEASE_VERSION_GATE` still points at `v1.0.4`. **Today only the release notes were brought up to 2026-12-03 — no feature-code change, no further version bump, no recompiled APK, no tag, no push on your behalf**; the production `hketa-v1.0.4-release.apk` must still be assembled by CI from this source and pass the version gate. Editing notes never touches the APK.

### ✨ Feature overview (from v1.0.3, with this release's enhancements)

- **8 transport modes**: KMB, LWB (split per route), Citybus, NLB, green minibus, MTR heavy rail, Light Rail and MTR feeder bus; ferry / tram / taxi entries stay honestly empty.
- **Real-time ETA**: up to three upcoming trips per stop with minutes / clock / remarks; foreground refresh at 15 / 30 / 45 / 60 s (default 30 s).
- **Nearby routes**: background-thread auto-location, per-station summary + station sorting (soonest top / out-of-service bottom / same-arrival grouping), every route in radius, batches of 12 + 120ms against 429.
- **Route detail**: two-layer predicted arrivals from the second stop, separate loop termini with "not yet departed / not yet arrived" labels, three header icons for one-way lines and two for loops.
- **Search**: every official catalogue row, HKeMobility-style categories, tap-through to detail; nearby cards share the same `openDetail()` with no nearby stop id.
- **Network**: any network is allowed with zero pre-checks; `INTERNET` + `ACCESS_NETWORK_STATE` are declarations only and failures are reported honestly.
- **Android 7–17**: `minSdk 24` → `compileSdk` / `targetSdk 37` (AGP 9.5.3), instant layout recompute on all foldables / tablets, exact-signature de-dup + `DiffUtil` partial updates.
- **Service hours and headways**: the calendar icon reads the Transport Department's open GTFS, formally counted as a source in "update route data" status and reports.
- **Floating liquid-glass nav**: 56dp pill, 28dp radius, 3 tabs, refraction rim + flowing sheen + spring; China-ROM Android 17 advanced material degrades honestly.
- **Signing and updates**: `RELEASE_VERSION_GATE` three-way check, exactly one production APK, in-app update fingerprint verification.

### 📦 Install and version

- **✅ Version bump complete**: `app/build.gradle.kts` is now **`versionName = 1.0.4` / `versionCode = 5`** (`1.0.4` / `5`); the `update_pill.xml` design-time preview matches `v1.0.4 · 5`, and both drift gates plus `RELEASE_VERSION_GATE` point at `v1.0.4`; `RELEASE_NOTES_${TAG}.md` is matched per tag.
- **Version and notes synced, APK not yet assembled**: no feature-code change, no recompiled APK, no tag, no push on your behalf; the production APK must be rebuilt by CI from this source and pass `RELEASE_VERSION_GATE` — **Editing notes never touches the APK**, and an old `1.0.3` / `4` APK is never passed off as the new version.
- Download **`hketa-v1.0.4-release.apk`** from the matching Release (production, signed, assembled by CI); the sole Actions Artifact is **`hketa-release-apk`**.
- `RELEASE_NOTES_${TAG}.md` is selected automatically by the **`v1.0.4` tag build** as that Release's body; `VERSION_INFO.txt` records the actual badging.
- `applicationId = hk.eta.app`; **Android 7.0–17 (minSdk 24 → targetSdk 37)**, **compile / target SDK 37 (API 37)**; signing fingerprint `FE:7B:35:E1…20:02:57`.
- Upgrading from an older build installs over the top (same certificate); if a differently signed build was installed before, uninstall it first.
- Java 17 data layer + Kotlin 2.2.10 (AGP built-in) UI / coroutines | AGP 9.5.3 | Gradle 9.8.2 | JDK 17 | Android SDK 37 compile platform | Build Tools 36.0.0 | official open data, no API key.

### ✅ Verification and data sources

- `preflight`: all **144 required files** present; **462 static checks / 0 FAIL**, inline preflight, `yaml.safe_load`, well-formed XML and balanced Kotlin brackets all green.
- ECJ 17 compiles **84 classes**; **10 Java harnesses** (new `LoopTerminiHarness` with **38 assertions**) + 38 published-release backfill checks pass.
- 22 decision scenarios (**same-direction matching**, image 1 → image 2, single direction / circular / joint, fallback, split termini, station sorting) + 19 symbol checks pass.
- Fully bilingual: **thirteen groups** with 13 group headings per language and 6 `#### 📅` date groups; overlaying the pack on an old repo gives 0 byte differences, and the full pack re-runs all three gates green.
- Routes / stop names / coordinates come from Hong Kong government open data (DATA.GOV.HK, data.etabus.gov.hk, rt.data.gov.hk, data.etagmb.gov.hk, TD GTFS); live arrivals are always queried from the official APIs.

### ⚠️ Known limitations

- **⚠️ Version fields bumped, APK not yet assembled**: gradle is `1.0.4` / `5`, so `v1.0.4` can be tagged directly; but with no build tools here the Release APK must be rebuilt by CI and pass `RELEASE_VERSION_GATE` — no old `1.0.3` / `4` APK is passed off as the new version.
- **No device / compiler here**: no `kotlinc`, Android SDK, Gradle or repo access; Kotlin is checked statically (symbols + brackets) while Java is really compiled by ECJ — **`compileReleaseKotlin` was not run, the nearby card was not tapped on a device, no APK was delivered, nothing was pushed**.
- **Local green ≠ CI green**: six real CI stages — `Failed to find Platform SDK with path: platforms;android-37` (1m1s) → `Verify Android 37 platform` 1s `exit code 1` (`--list_installed` showed `android-37.2` / `37.2-beta1~3`) → **`checkReleaseAarMetadata` 30 issues**: even material, which requires only "version 1 or later", failed and AGP suggested "at least 34, for example 34" — proof AGP 8.5.2 treated `android-37` as an unknown preview with apiLevel -1 → **`Plugin ...:9.6.0 was not found`** (9.6 is preview-only alpha) → **`org.jetbrains.kotlin.android` plugin no longer required since AGP 9.0`** (36s) → **`:app:compileReleaseKotlin` 6 `Unresolved reference` errors** (1m21s): `NavGlass.kt:320` declared `NavGlassMaterial.MaterialProbe`, but `MaterialProbe` is a nested data class of the `NavGlassCompat` object (declared before the separate `NavGlassMaterial` object in the same file); the failed parameter type cascaded into `powerSave` / `backdropEffect` / `oemValue` / `oemKey` / `source`. Final: published stable **AGP 9.5.3** + **built-in Kotlin** + **correct owner**, no compileSdk downgrade, no disabled checks, no dependency downgrades, `minSdk 24` untouched. **Honest note**: last round's P0 exact-signature static check only asserted `glassKey` exists, not the parameter type's scope, so it slipped through; this round adds owner / call-site / five-field / nested-scope assertions. Merged dependency minSdk and the built-in KGP's compatibility with Gradle 9.8.2 are not verified by a real `assembleRelease`. `#1008` (`65369b3`, 11-17, 17s) is an old run whose logs need Sign in; all three annotations (Node 20 / setup-java v4 / ubuntu-latest) are warnings, not failure causes.
- **Government headway data is GTFS, not live**: updated fortnightly and blind to temporary diversions; live arrivals still come from official ETA, with the two sources clearly separated.
- **"Not yet departed / not yet arrived" are status labels**: not new ETA numbers; an unanswered stop stays honestly blank, nothing is invented.
- **Opposite-direction picking follows the image 1 → image 2 example**: single-direction / circular lines use their one row, and a missing catalogue degrades honestly without inventing a second direction.
- **"Background location" means a thread**: it still stops on lock / app switch; `ACCESS_BACKGROUND_LOCATION`, a Service, Jetpack WindowManager and R8 are all absent, and tablet / foldable layout is not device-verified.
- **Historical notes keep their wording**: `RELEASE_NOTES_v1.0.3.md` was later synced with entries up to 12-02 as a "then-latest" snapshot; **this file defines the version boundary** and the old file is untouched.
