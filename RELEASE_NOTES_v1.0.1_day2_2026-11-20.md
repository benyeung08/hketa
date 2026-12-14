# HK ETA v1.0.1 · 2026-11-20 至最新

> 2026-11-20 至最新中英雙語 Release 說明，可直接貼入 GitHub Release 描述框。
> 日期分界按迭代順序整理，**實際 commit／push 時間以 GitHub 為準**；若日期唔啱，改標題就得。
> 完整現行版見 `RELEASE_NOTES_v1.0.1.md`（同樣係 2026-11-20 至最新）；`v1.0.1` tag build 自動使用該檔作為 Release 內文。

---

## 中文（繁體）

**HK ETA** 是一個開源、免 API key 的香港實時巴士／鐵路到站查詢 App。資料直接取自運輸署及各營運商的公開開放數據；Java 負責 HTTPS／JSON／CSV 與時間換算，Kotlin 負責介面、協程並行與自動輪詢。

`v1.0.1` 嘅**資料層、班次邏輯與發布鏈**改動集中喺呢一日：聯營路線與站名規則、綠小巴循環線三個不同班次、正式版 Release 版本對應，以及一連串 CI／編譯修正。

### 🆕 2026-11-20 至最新改動

- **🏷 聯營路線**：同一路線同時喺九巴／城巴官方目錄出現就顯示 `城巴/九巴`，每一班標明「該班次：九巴／城巴」；主頁同站名 bucket 合併成一張卡，詳情頁站序統一用**九巴／龍運站名同站號**
- **🚏 站名規則**：只有城巴路線／城巴獨有站用城巴官方站名；城巴循環線用城巴方式（`26 勵德邨 - 荷李活道(循環線)`）、九巴循環線用九巴方式（`213X 往 …(循環線)`），並對照本機官方站名表做「站名核對」，唔捏造、唔自動改官方名
- **🔁 綠小巴循環線班次修正**：循環線首尾係同一實體站但 `stop_seq` 唔同；第一站顯示**三個唔同班次**（唔再係三個同一班次），最後一站顯示**自己嘅三個唔同班次**、同第一站零重疊；`eta_seq` 重複回報會被摺疊，判定靠官方 `stop_seq`／「(循環線)」／首尾同站，**冇硬編路線號**，官方得 2 班就顯示 2 班
- **📦 正式版 Release 對應**：每個 tag build 校驗 `tag ↔ build.gradle.kts ↔ 實際 APK badging`（連 `versionCode`／package／SDK），只附一個 `hketa-v1.0.1-release.apk`；新增手動 workflow 可為**已發佈嘅 Release**補上對應版本正式版 APK，唔新建 Release、唔郁 tag、唔改內文
- **🧪 CI／編譯修正**：Maven Central 429 自動快取＋重試（真編譯錯誤唔重試）、`setup-android@v3`／Node 20／Ubuntu 26 遷移、`checkout@v5`／`setup-java@v5`、`LocationHelper.await`／`LocationListener` nullability、`MtrCatalog.lower(String[])`、`App1933Format.StopDisplay` 頂層符號、`nav_glass_hint formatted="false"`、release notes checker 過嚴
- **📝 雙語 Release 說明分工（本輪最新）**：`v1.0.0` 說明收錄至 2026-11-19，本日檔與 `RELEASE_NOTES_v1.0.1.md` 收錄 **2026-11-20 至最新**；改說明唔郁 APK／tag、唔使重跑 CI
- **🖼 搜尋頁定稿・顏色唔變**：截圖分類式 8 tab／6 chips／書籤／紀錄，`MainActivity.kt` 改接 `SearchHistoryAdapter`；全部 `search_*` 色值冇改、`values-night` 唔覆寫，純 UI
- **🐛 Kotlin 編譯修正**：補回被誤刪嘅 `permissionHint` 欄位＋綁定（`assembleRelease` 嘅 `Unresolved reference`），並加符號檢查與 drift 早期攔截
- **📦 CI Artifacts 只出正式版**：移除 debug APK 組裝／上傳，`assembleRelease` 所有 push 都跑，唯一 Artifact `hketa-release-apk`；加反向斷言＋drift 攔截
- **📍 自動定位加入更新定位位置**：前景 `LocationManager` 監聽，移動 ≥ 半徑 1/4（最少 50 m）且 ≥30 秒先重整附近路線；先權限、唔加重新定位掣、`onPause`／`onDestroy` 移除、狀態列顯示位置自動更新
- **🚌 自動定位顯示同站更多路線**：24 候選 → 按站名保留最近 6 個實體站嘅全部公司別名（最多 12 查詢），路線唔 truncate、按距離／路線號排，狀態列報告站數＋路線數
- **🚌 同路線號碼不同營運商分開顯示**：`SameRouteOperators.partition()` 只有剛好 KMB+CTB 非循環先合併聯營卡，其餘按公司拆卡、各自三班次同公司 meta，同號排埋一齊
- **🔎 取消搜尋「進階」＋導航欄移到主搜尋頁**：移除進階掣／返回掣／模式切換，站序區塊永久隱藏；`hideChrome()` 只收起頂部 header，底部液態玻璃導航欄喺主搜尋頁常駐；設定頁同名進階抽屜掣保留
- **💾 恢復本地資料喺搜尋功能上**：新增 `SearchLocalData.kt` 指紋／來源標記＋搜尋頁本機資料狀態列（可點去設定更新）；`onResume()` 指紋變咗即刻重新預載；預載提示如實標「本機資料／即時 API」；唔加返進階掣、唔新增色值、ETA 仍即時查

### ✨ 完整功能

- **8 種查詢模式**：自動（全部）、九巴／龍運、城巴、嶼巴、綠色小巴、港鐵重鐵、輕鐵、港鐵接駁巴士
- **實時到站**：中文站名、預計分鐘／時間／備註、`-` 剛到站／`—` 沒有服務／預定班次／改道標記；每 30 秒自動更新、下拉刷新
- **路線站序＋方向切換**：沿途車站連編號、⇄ 切去／回程、即時篩選站名／站號
- **📍 附近車站定位**：依設定半徑按距離排序，點站即睇該站全部路線 ETA
- **⭐ 收藏常用站**：連 `bound` 方向一併還原
- **⚙ 線路資料更新**：手動／每日／每 3 日／每星期、僅 Wi-Fi、清除本機資料；10 份官方目錄原子寫入
- **🔄 更新應用程式／🔐 簽名一致性**：讀取 GitHub 最新 Release、24 小時節流、`FileProvider` 安裝；固定金鑰＋CI 指紋鎖定＋安裝前驗簽
- **🚌 彩虹巴士圖示**：5 種密度 launcher icon、圓形遮罩、Android 8+ adaptive icon、512px 商店預覽圖

### 📦 安裝

1. 下載本 Release 的 **`hketa-v1.0.1-release.apk`**（正式版、已簽名；或 Actions run 的唯一 Artifact `hketa-release-apk`）
2. Android 8 或以上，首次安裝需開啟「安裝未知應用程式」
3. 由 `v1.0.0` 覆蓋安裝會保持簽名一致；若裝置曾裝過**其他金鑰**簽的舊版，請先卸載
4. 可對照隨附的 `SIGNING_FINGERPRINT.txt` 同 `VERSION_INFO.txt` 核對憑證、APK SHA-256 與版本（`FE:7B:35:E1:9D:90:F…20:02:57`）

**簽章憑證 SHA-256**
`FE:7B:35:E1:9D:90:F5:88:09:1B:08:1B:05:28:40:12:71:56:52:24:13:2D:9A:EB:1C:C0:53:A6:E6:20:02:57`

**需求**：Android 7.0+（minSdk 24）｜target / compile SDK 34｜不依賴 Google Play Services

### 🔧 技術

Java 17 資料層 + Kotlin 1.9.24 UI／協程｜AGP 8.5.2｜Gradle 8.7｜JDK 17｜官方開放數據，免 API key｜`versionCode = 2`／`versionName = 1.0.1`

### ⚠️ 已知限制

- **實時 ETA 永遠即時向官方 API 查詢**，不會因「線路資料更新」而變舊，亦**不能離線查 ETA**
- ETA 自動刷新只喺**前景**；官方有 429 速率限制，最密 15 秒
- 紅色小巴、電車、渡輪、愉景灣及馬灣巴士沒有同類公開實時 ETA API，未納入；新巴已併入城巴
- 公開 ETA API **冇車資、冇預計落車時間、冇地圖路線圖**，詳情頁如實顯示 `車資 —`／`落車 —`
- 驗簽比對的是**簽章憑證**，不是 APK 檔案雜湊；App 下載後仍未自動校驗檔案雜湊
- 只還原 APP1933 版面與到站格式；AI 智能問路、載客量、九巴月票等專有功能不做，亦沒有灰色佔位按鈕

---

## English

**HK ETA** is an open-source, API-key-free real-time Hong Kong bus / rail arrival app. Data comes directly from public open data published by the Transport Department, the bus operators and the MTR; Java handles HTTPS / JSON / CSV parsing and time conversion, while Kotlin handles the UI, coroutine parallelism and auto-refresh polling.

The **data-layer, trip-logic and release-pipeline** work of `v1.0.1` landed on this day: joint routes and stop-name rules, the three-distinct-trip fix for GMB circular lines, production-Release version matching, and a run of CI / compile fixes.

### 🆕 Changes from 2026-11-20 through the latest

- **🏷 Joint routes**: a route appearing in BOTH the KMB and Citybus official catalogues is shown as `城巴/九巴`, with every trip labelled "該班次：九巴 / 城巴"; Home buckets of the same physical stop merge into one card, and the detail stop sequence uniformly uses **KMB / LWB stop names and ids**
- **🚏 Stop-name rules**: only Citybus routes / Citybus-only stops use Citybus official names; a Citybus circular line is shown the Citybus way (`26 勵德邨 - 荷李活道(循環線)`) and a KMB circular line the KMB way (`213X 往 …(循環線)`), with a "stop-name audit" against the local official name table — nothing invented, official names never auto-rewritten
- **🔁 GMB circular trip fix**: the first and last stops are the SAME physical stop but carry different `stop_seq`; the first stop now shows **three DISTINCT trips** (instead of three copies of one), and the last stop shows **its OWN three distinct trips** with zero overlap with the first; repeated `eta_seq` reports are collapsed, detection uses official `stop_seq` / "(循環線)" / identical terminal ids, **no hard-coded route numbers**, and if the operator reports only 2 trips we show 2
- **📦 Production Release version matching**: every tag build verifies `tag ↔ build.gradle.kts ↔ actual APK badging` (plus `versionCode` / package / SDK) and attaches exactly one `hketa-v1.0.1-release.apk`; a new manual workflow can backfill the matching signed production APK onto an **already-published Release** without creating a Release, moving a tag or rewriting the body
- **🧪 CI / compile fixes**: Maven Central 429 caching + retry (real compile errors are never retried), `setup-android@v3` / Node 20 / Ubuntu 26 migration, `checkout@v5` / `setup-java@v5`, `LocationHelper.await` / `LocationListener` nullability, `MtrCatalog.lower(String[])`, the `App1933Format.StopDisplay` top-level symbol, `nav_glass_hint formatted="false"`, and an over-strict release-notes checker
- **📝 Bilingual release-note split (latest in this round)**: the `v1.0.0` notes now stop at 2026-11-19, while this day file and `RELEASE_NOTES_v1.0.1.md` cover from 2026-11-20 through the latest; editing notes never touches the APK / tag and needs no CI re-run
- **🖼 Search page locked, colours unchanged**: screenshot-style 8 tabs / 6 chips / bookmarks / history, with `MainActivity.kt` rewired to `SearchHistoryAdapter`; every `search_*` value untouched, `values-night` never overrides them, UI-only
- **🐛 Kotlin compile fix**: restored the accidentally removed `permissionHint` field + binding (the `assembleRelease` `Unresolved reference`), with new symbol checks and an early drift rule
- **📦 CI Artifacts expose only the production APK**: debug assemble / upload removed, `assembleRelease` runs on every push, `hketa-release-apk` is the single Artifact, with negative checks + drift rules
- **📍 Auto-locate now updates the device position**: a foreground `LocationManager` listener reloads nearby routes only after moving ≥ 1/4 of the radius (min 50 m) and ≥ 30 s; permission-gated, no relocate button, removed in `onPause` / `onDestroy`, with a status-line indicator
- **🚌 Auto-locate shows more routes per stop**: 24 candidates → all company aliases of the nearest 6 physical stops (max 12 queries), no route truncation, sorted by distance / route, with a stop+route count in the status line
- **🚌 Same route number, different operators shown separately**: `SameRouteOperators.partition()` keeps the joint card only for an exact non-circular KMB+CTB pair; every other combination is split per operator with its own three trips and operator meta, sorted adjacent
- **🔎 Search "Advanced" removed + nav bar moved to the main search page**: advanced button / back button / mode switch removed, sequence block permanently hidden; `hideChrome()` only collapses the top header so the liquid-glass nav stays visible on search home; the Settings advanced drawer button is kept
- **💾 Local data restored on the search screen**: `SearchLocalData.kt` signature / source tag + an on-page local-data status row linking to Settings; `onResume()` re-preloads when the signature changed; the preload hint is honestly tagged local / live API; no Advanced button restored, no new colour, ETA still live-only

### ✨ Full feature set

- **8 lookup modes**: Auto (all), KMB / LWB, Citybus, NLB, Green Minibus, MTR Heavy Rail, Light Rail, MTR Bus
- **Real-time ETA**: Chinese stop names, minutes / clock time / remarks, `-` just arrived / `—` no service / scheduled-trip / diversion markers; 30-second auto-refresh and pull-to-refresh
- **Stop sequence + direction switch**: stops with ids, ⇄ inbound / outbound toggle, live stop-name / stop-id filter
- **📍 Nearby stops**: sorted by distance using the configured radius; tap a stop to see ETA for all routes serving it
- **⭐ Favourites**: frequently used stops, including the `bound` direction
- **⚙ Route catalogue update**: manual / daily / every 3 days / weekly, Wi-Fi-only, clear local data; 10 official catalogues written atomically
- **🔄 In-app update / 🔐 signing consistency**: checks the latest GitHub Release, 24-hour throttle, `FileProvider` install; fixed keystore + CI-pinned fingerprint + pre-install certificate check
- **🚌 Rainbow-bus icon**: launcher icons in 5 densities, dedicated round icon, Android 8+ adaptive icon, 512px store preview

### 📦 Install

1. Download **`hketa-v1.0.1-release.apk`** (signed production build) from this Release, or the single `hketa-release-apk` Artifact of an Actions run
2. Android 8 or above; first-time install requires enabling "Install unknown apps"
3. Overwriting `v1.0.0` keeps signing consistent; if the device once had a build signed with a **different key**, uninstall it first
4. Cross-check the certificate, APK SHA-256 and version against `SIGNING_FINGERPRINT.txt` / `VERSION_INFO.txt` (`FE:7B:35:E1:9D:90:F…20:02:57`)

**Signing certificate SHA-256**
`FE:7B:35:E1:9D:90:F5:88:09:1B:08:1B:05:28:40:12:71:56:52:24:13:2D:9A:EB:1C:C0:53:A6:E6:20:02:57`

**Requirements**: Android 7.0+ (minSdk 24) | target / compile SDK 34 | no Google Play Services dependency

### 🔧 Tech

Java 17 data layer + Kotlin 1.9.24 UI / coroutines | AGP 8.5.2 | Gradle 8.7 | JDK 17 | official open data, no API key | `versionCode = 2` / `versionName = 1.0.1`

### ⚠️ Known limitations

- **Live ETA is always fetched from the official API** — the catalogue updater never serves stale arrival times, and **ETA does not work offline**
- ETA auto-refresh runs **in the foreground only**; official rate limits apply (HTTP 429), 15 seconds is the densest interval
- Red minibuses, trams, ferries, Discovery Bay and Ma Wan buses have no equivalent public real-time ETA API and are not included; NWFB has been merged into Citybus
- The public ETA APIs carry **no fare, no predicted alighting time and no map route**, so the detail page honestly shows `車資 —` / `落車 —`
- Signature verification compares the **signing certificate**, not an APK file hash; the app still does not auto-verify the downloaded file hash
- Only the APP1933 layout and arrival format are reproduced; AI route planning, occupancy, KMB monthly pass and similar proprietary features are not implemented — and there are no fake greyed-out buttons

---

### 維護者備註 / Maintainer notes

- 本檔係「2026-11-20 至最新」備用說明，**唔會被 workflow 自動選用**（tag build 用 `RELEASE_NOTES_v1.0.1.md`）；純文字，唔影響 CI、唔使 push code。
- This is a "2026-11-20 through the latest" standalone note and is **NOT auto-selected by the workflow** (tag builds use `RELEASE_NOTES_v1.0.1.md`); it is plain text and does not affect CI.
