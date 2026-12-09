# HK ETA v1.0.1 · 昨天（2026-11-19）

> 昨天中英雙語 Release 說明，可直接貼入 GitHub Release 描述框。
> 日期分界按迭代順序整理，**實際 commit／push 時間以 GitHub 為準**；若日期唔啱，改標題就得。
> 完整合併版（兩日一齊）見 `RELEASE_NOTES_v1.0.1.md`；`v1.0.1` tag build 自動使用該合併版作為 Release 內文。

---

## 中文（繁體）

**HK ETA** 是一個開源、免 API key 的香港實時巴士／鐵路到站查詢 App。資料直接取自運輸署及各營運商的公開開放數據；Java 負責 HTTPS／JSON／CSV 與時間換算，Kotlin 負責介面、協程並行與自動輪詢。

`v1.0.1` 嘅**介面還原與設定層**改動集中喺呢一日：由 APP1933 搜尋鍵盤、無地圖路線詳情，到定位授權、下拉刷新、懸浮導航欄、ETA 自動刷新同詳情頁文字配色。

### 🆕 昨天改動（2026-11-19）

- **🔍 搜尋頁還原 APP1933**：紅色「搜尋」標題、置中「輸入路線號碼」、自訂 3×4 數字／字母鍵盤（唔彈系統 IME）、即時列出「路線號＋往 目的地＋營運商細字」；開頁**預先載入官方目錄**（最多 24 條），點結果直接開詳情頁
- **🗺 主頁卡片 → 無地圖路線詳情**：紅色頂欄 `← 路線 往 目的地 (站號)`＋三個圓形動作、左側四個 chip、站序時間軸、上車站展開**未來三班次**；純 XML drawable，**冇地圖 SDK、冇圖磚、冇 Google 署名**
- **📍 先授權後自動定位**：移除「重新定位」掣；開 App／下拉刷新先攞定位權限，未授權只顯示可點嘅授權提示，**唔再靜默用中環座標**扮附近
- **⟳ 只留下拉刷新**：移除 `↻ 刷新` 掣同半徑 Spinner；距離搬入設定頁做成深色 `50 ▼` 大數字選擇器（50／100／200／300／500／1000／2000 m），由設定返嚟自動用新半徑重載
- **◌ 懸浮液態玻璃導航欄**：「更多」改名「應用程式設置」；56dp 高、28dp 全圓角、水平置中深灰黑藥丸，並由貼底佔位列改成**真正浮喺內容上面嘅 overlay**（離底約 12%）；跟隨深色模式／高對比／減少動態，API 31+ 背景模糊
- **⚙ 設定頁重整**：深色版本膠囊 `v1.0.1 · 2　⟳ 🕐 ⧉`（重新檢查／更新記錄／複製），下載安裝與驗簽收喺「進階設定」抽屜；加入「關於本 App」深藍描邊卡同「跟隨系統外觀」開關
- **⏱ ETA 自動刷新**：主頁附近卡、已選車站／收藏、詳情頁上車站共用同一前景輪詢；設定頁開關＋15／30／45／60 秒選擇器，`onResume` 補刷、`onPause` 停止，重用已快取嘅 6 個站唔重新定位
- **🖤 詳情頁文字修正**：站名同所有同色輔助文字統一純黑 `#000000`，頁底固定淺底，深色模式唔再出現白字落白底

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

The **layout-restoration and settings** work of `v1.0.1` landed on this day: the APP1933 search keypad, map-free route detail, location consent, pull-to-refresh, the floating navigation bar, ETA auto-refresh and the route-detail text colours.

### 🆕 Yesterday changes (2026-11-19)

- **🔍 Search restored to APP1933**: red 搜尋 header, centred route-number field, custom 3×4 number / letter keypad (no system IME), live "route + 往 destination + operator attribution" rows; the page **preloads official catalogues** (up to 24 rows) on open, and tapping a result opens route detail directly
- **🗺 Home card → map-free route detail**: red header `← route 往 destination (stop id)` + three round actions, four left-hand chips, a stop timeline and the **next three arrivals** expanded at the boarding stop; pure XML drawables — **no map SDK, no tiles, no Google attribution**
- **📍 Permission first, then auto-locate**: the "relocate" button is gone; launch / pull-to-refresh requests location permission first, and while denied the app shows only a tappable consent hint — **it no longer silently pretends to be nearby using a Central, HK coordinate**
- **⟳ Pull-to-refresh only**: the `↻ refresh` button and radius Spinner are removed; radius moves into Settings as a dark `50 ▼` big-number picker (50 / 100 / 200 / 300 / 500 / 1000 / 2000 m), and returning from Settings reloads with the new radius automatically
- **◌ Floating liquid-glass navigation bar**: "More" is renamed "App settings"; a 56dp-high, 28dp fully-rounded, horizontally centred dark charcoal pill, changed from a bottom-anchored placeholder row into a **real overlay floating above content** (~12% from the bottom); follows Dark mode / High contrast / Reduced motion, with background blur on API 31+
- **⚙ Settings reorganised**: dark version pill `v1.0.1 · 2　⟳ 🕐 ⧉` (re-check / history / copy), with download, install and signature verification inside an "Advanced settings" drawer; a dark-blue outlined "About this app" card and a "Follow system appearance" switch are added
- **⏱ ETA auto-refresh**: Home nearby cards, the selected stop / favourites, and the route-detail boarding stop share one foreground timer; Settings has an ON/OFF switch + 15 / 30 / 45 / 60-second picker, `onResume` catches up, `onPause` stops, and the 6 cached stops are reused without re-locating
- **🖤 Route-detail text fix**: stop names and every same-colour auxiliary label are uniformly pure black `#000000` with a fixed light footer, so Dark mode can no longer produce white-on-white text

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

- 本檔係單日備用說明，**唔會被 workflow 自動選用**（tag build 用 `RELEASE_NOTES_v1.0.1.md`）；純文字，唔影響 CI、唔使 push code。
- This is a standalone single-day note and is **NOT auto-selected by the workflow** (tag builds use `RELEASE_NOTES_v1.0.1.md`); it is plain text and does not affect CI.
