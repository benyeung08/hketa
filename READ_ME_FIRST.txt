HK ETA — 點樣優化代碼提高效能（P0 已落地＋完整路線圖）
================================================================
【先講結論】
  上一輪審計搵到嘅熱點，最大嘅唔係「摺疊判定」，而係
  **自動刷新自己疊自己**、**ETA patch 全列 rebind**、**render 重複做工**。
  今輪把最安全、零行為改變嘅 P0 五件全部落地；其餘分 P1/P2 列晒改法，
  冇盲改、冇開 R8、冇硬截站數。

────────────────────────────────
【P0｜已落地，8 個同名檔】
────────────────────────────────
① PERF_ETA_REFRESH_SERIAL（EtaViewModel.kt）
   舊：refreshVisibleEta() fire-and-forget，30s tick 喺上一輪未完再開一輪。
   新：@Volatile etaRefreshJob + launchEtaRefresh()（新 job cancel 舊 job）；
       refreshVisibleEta 見 running.isActive 就跳過今格 tick；
       onBackground/onCleared 一齊 cancel。
   順手修 P2：4 處 catch(Exception) 加
       `if (e is CancellationException) throw e`
       —— 取消唔再 patch「載入失敗」覆蓋新一輪結果。
   實測量化（用本輪實打官方延遲中位 1.73s）：
       2000m ≈524 個站別名 / 每批 12 / +120ms → 單輪 ≈81.4s
       interval 30s → 修復前同時 3 輪（1572 次 HTTP 在途）；修復後 1 輪（524 次）
       interval 15s → 6 輪；45s/60s → 2 輪

② PERF_PREDICT_PAYLOAD（RouteDetailActivity.kt）
   舊：selectionToken 包 predicted.hashCode() → 每次 ETA patch 全列
       areContentsTheSame=false → 全量 rebind。
   新：token 只代表結構（選站／班次／循環）；predictions 變化另用
       notifyItemRangeChanged(0, n, PAYLOAD_PREDICTION)，
       3-arg onBindViewHolder 只行抽出嘅 bindPrediction()。
   25 列詳情頁：375 個 View 寫入 → 75 個，**少 80%**；
   站名／車資／phase／三班次／紅點完全唔重畫。

③ PERF_RENDER_MEMO（RouteDetailActivity.kt）
   render() 原本叫兩次 renderFooter()、每次都全量 cardsFrom()。
   新：刪走重複嗰次；tripsCacheKey = etas.hashCode|stopName|selectedId|route|circular，
       命中就 reuse trips。10 次 render（8 次 etas 冇變）：
       cardsFrom 10→2、renderFooter 20→10。

④ PERF_DEDUPE_STOPS（EtaViewModel.fetchCards）
   `stops.withIndex().distinctBy { company|stopId }` —— 同一個官方站
   只查一次，用 IndexedValue **保留原本距離 index**，rank／分車站排序
   完全唔變。如實講：官方 KMB /stop 2000m 實量 324 個 id 本身 0 重複，
   呢項收益只喺合併目錄／多公司別名出現重複時先兑现（模擬 15% → 慳 79 次）。

⑤ PERF_CTB_COLD_START（AuditFixes.java + HttpJson.java）
   CTB_FAST_TIMEOUT_MS 8_000 → 18_000。
   實打：App UA + 8s 三個目錄變體全部 8.02s TimeoutError（48s 後冇城巴目錄）；
   放寬 18–20s 就 200 / 112,506 B（冷 15.83/15.63/17.48s，暖 1.90–4.99s）。

刻意唔郁：官方端點、站序排序、ETA 數字、NO_PREV_STOP_PREDICTION、
上下兩行版式、定位背景執行緒、版本 `1.0.4/5`、AGP 9.5.3、簽章鏈。
static 仍 **462 條 / 0 FAIL**，preflight 仍 **144 檔**（只加 1 條 needle）。

────────────────────────────────
【P1｜下一階段，有具體改法但未做】
────────────────────────────────
1. 循環線撳尾站錯位（上一輪 P1-1，亦會製造重複查詢）
   `boardAt(stop)` 只存 stopId；`indexOfFirst` 首尾同 id 永遠回 0。
   改：onClick 傳 `position` → Activity 記 `tappedPos`，
   `loadStopPredictions(visible, selectedId, route, tappedPos)`；
   predictions key 由 `stopId` 改 `position|stopId`；predictKey 加 tappedPos。
   用真 Java class 重現過：tappedPos=4 → found=0、targets=[1,2,3,4]。

2. GMB 附近站永遠 0：`GET /stop` 實打 404（CloudFront "Cannot GET /stop"），
   官方 spec 只有 `/stop/{stop_id}`。改：由 DATASETS 移除 bulk 條目，
   GeoStops.gmbStops() 改由 route-stop 目錄派生站索引（或如實唔顯示
   GMB 附近站）。直接搜小巴路線正常，唔受影響。

3. MTR CSV 403：`opendata.mtr.com.hk` 連 root 都 403 policy_default_denied
   （app UA／瀏覽器 UA／Referer／query 都一樣），但 getSchedule.php 200。
   改：把 3 份 CSV snapshot 放入 assets/ 做 fallback，先確認 403 係咪
   全球性定本沙盒出口限定；唔好靜默吞錯。

4. 其餘 `catch(Exception)` 統一補 CancellationException rethrow
   （本輪只修咗 ETA 鏈 4 處，SearchHistory / SettingsActivity 仍有）。

5. R8：release 現 `isMinifyEnabled = false`，proguardFiles 擺咗唔用。
   要開就補窄範圍 keep rules（NavGlassCompat 全反射、FileProvider、
   AppUpdate），再**真跑 assembleRelease + 裝機**驗玻璃／更新安裝。
   未經真 Gradle 驗證唔盲開 —— 呢個係底線，唔係保守。

6. buildNlbStops 66 條路線逐條 HTTP（已有 6 threads / 90s cap）：
   加「本機快照 mtime < 24h 就 skip」；或复用已合併檔唔重建。

7. ALL_ROUTES 請求預算：**唔好硬截站數**（用戶要「所有車站所有路線」）。
   改 adaptive：>200 站時批次 delay 120→250ms、並發 12→8；
   加 short-TTL 結果快取去重（但唔好緩存即時 ETA 當新數據）。

────────────────────────────────
【P2｜長期，唔急】
────────────────────────────────
- Baseline Profiles + Macrobenchmark（先有量度先產得到 profile）
- Perfetto / `dumpsys gfxinfo` 量 Janky frames
- `adb shell am memory-limiter manual <pid> 256` 模擬 Android 17 記憶體上限、
  `ApplicationExitInfo` 查 MemoryLimiter:AnonSwap
- Jetpack WindowManager 拎 hinge 係功能升級，**唔會令判定變快**
- 全量轉 Compose 對呢個 repo 唔抵

【千祈唔好做】
- 唔好還原 120dp/12dp 版面、唔好還原一行橫排（drift 兩閘會攔）
- 唔好為「局部更新」把 DiffUtil 用到 >400 列（已有 MAX_DIFF_SIZE fallback）
- 唔好捏造／緩存假 ETA 扮即時
- 唔好喺 100dp 左欄加新 chip／標籤

────────────────────────────────
【驗證（本機真實執行）】
────────────────────────────────
- 三閘：preflight **144 檔**／static **462 條 0 FAIL**／inline preflight rc0
- 全部 res XML 58 well-formed、`yaml.safe_load`、30 個 Kotlin 檔括號平衡
- R.id 定義 **200**／Kotlin 引用 **174**／**缺 0**
- 5 份 Release 說明中英對稱（v1.0.4：5/5 章、5/5 日期、13/13 組、
  **85/85** bullets）、README 132:132
- drift：還原上一輪 3 個源碼 → preflight + static 都 rc=1 精確攔截；
  覆蓋 8 檔 → 全綠
- ECJ **84 class** ＋ **10 harness 全綠**
  （AuditFixesHarness 嘅 A1 斷言同步 8_000 → 18_000）
- 完整包解壓後三閘再跑一次全綠

【⚠️ 如實限制】
  呢邊冇 `kotlinc`／Android SDK／Gradle／真機：
  **未真跑 `assembleRelease`、未量 Janky frames／fps、未實機驗過
  payload 時序、未交付 APK、未代 push**。
  上面 ①–④ 嘅數字係「少做咗幾多工作」嘅結構性推論 + 用實打
  官方延遲做嘅模擬，唔係實機 fps；⑤ 嘅 8s/18s 係真 HTTP 實測。
  462 條 checker 係 needle 斷言唔係行為測試 —— 上一輪 3 個 P1
  全部喺「462 全綠」下存在，呢點要記住。
  你貼嘅 `#1008`（65369b3、11-17、17s、要 Sign in 先睇 logs）係舊 run，
  三條 annotation 全係 warning，唔係失敗原因，同本輪無關。

【做法】
  # 最穩（避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Perf: serial ETA refresh + payload + memo + dedupe + CTB 18s" \
    && git push origin main
  # 或只覆蓋 8 檔：
  unzip -o hketa-perf-p0.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
