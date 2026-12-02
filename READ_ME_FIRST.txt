HK ETA — 開 App 初次自動定位亦改後台（AUTO_LOCATE_INITIAL_BACKGROUND）
================================================================
【你今次要求】
  「開啟應用程式後定位附近路線的自動定位亦改為後台運作，
    除咗前台顯示新定位位置的車站外，其餘改到後台運作。」
  「亦」= 上一輪只改咗「持續位置更新」，呢輪連**開 App 初次**都改。

【上一輪留低嘅真缺口（已修）】
  三個入口仍然喺 **main** 直接開第二條定位鏈：
    MainActivity.kt:115  權限 granted callback → vm.loadNearbyRoutes(...)
    MainActivity.kt:349  onResume 改半徑        → vm.loadNearbyRoutes(radius)
    MainActivity.kt:704  autoLocateIfAllowed()  → vm.loadNearbyRoutes(...)
  而 loadNearbyRoutes() → loadNearby(null) → LocationHelper.current(app)
  喺 IO 協程再拎一次 fix。即開 App 同時有：
    一次性定位（IO） + Tracker 持續更新（HandlerThread） 兩條鏈。

【而家點分工】
  背景 HandlerThread("hketa-location")【唯一一條定位線程】
    ├ start() 註冊 requestLocationUpdates（持續更新）
    └ post { deliverInitial(...) }  ← 開 App／授權／改半徑嘅初次 fix
         ├ 新鮮 lastKnown（<2min） → 「裝置定位」
         ├ requestSingleUpdate 回報  → 「裝置定位」
         └ 9s 逾時 → 「上次定位（較舊）」／「定位逾時 · 預設位置（中環）」
      三種結果同 LocationHelper.current() **逐字對齊**，零行為改變。
      全部經 deliverFix() 共用距離(>=半徑1/4, 最少50m)+時間(30s)去重
      → onMoved(fix) → vm.loadNearbyRoutesFromFix(fix, radius)
  背景 ViewModel(IO)
    查半徑內全部站 → 查所有路線 ETA → 併卡 → 排序 → patch(LiveData)
  前台（main）【只做顯示】
    ├ permissionHint.visibility / nearbyLoaded / statusText（旗標）
    ├ LiveData observer → render「新定位位置的車站」
    └ LocationTracker.onForeground{} 只 post 返上面兩個旗標
  極端後備（零可用 provider）
    LocationTracker.onBackground { vm.loadNearbyRoutes(radius) }
    —— 連後備入口都保持喺背景，唔還原 main 直接呼叫。

【改咗 7 個同名檔、0 新增檔／權限／色值／View】
  1) LocationTracker.kt
     加 AUTO_LOCATE_INITIAL_BACKGROUND、MAX_LAST_FIX_AGE_MS、
     FRESH_FIX_TIMEOUT_MS、onBackground()、deliverInitial()、
     emitInitialFallback()、deliverFix()；deliver() 改成薄封裝。
     start() 尾喺同一 Looper post 初次 fix。
  2) MainActivity.kt
     三個 main 入口刪 vm.loadNearbyRoutes(...)，統一 startLocationUpdates()；
     startLocationUpdates() 加「零 provider → onBackground 後備」。
  3) EtaViewModel.kt：只改兩段註釋（簽名／邏輯零改動）
     loadNearbyRoutes() 保留做極端後備；正常路徑改由 FromFix 驅動。
  4) check_api_fields.py：改寫 2 條現有斷言（仍 **462 條**）
     要求初次背景 token、deliverInitial / deliverFix / onBackground、
     requestSingleUpdate / getLastKnownLocation、三個舊入口唔再 main 載入。
  5) preflight.py ＋ 6) build-apk.yml inline：
     LocationTracker needle 換 AUTO_LOCATE_INITIAL_BACKGROUND
     （**144 必要檔數不變**，只改一條 needle 同提示）。
  7) RELEASE_NOTES_v1.0.4.md 中英各 +1 條（**86:86**）。

【刻意冇郁】
  - onResume 註冊 / onPause + onDestroy 移除 listener 嘅前景生命週期
  - 唔加 Service / WorkManager / Google Play Services /
    ACCESS_BACKGROUND_LOCATION / 新權限／新按鈕
  - 官方端點、ALL_ROUTES 全部站點、ETA 分批 12+120ms、
    定位去重、詳情頁排序、`1.0.4/5`、AGP 9.5.3、簽章鏈
  - 上一輪 PERF 五件（etaRefreshJob / payload / memo / dedupe / CTB 18s）
    全部保留

【驗證（本機真實執行）】
  - 三閘：preflight **144 檔**／static **462 條 0 FAIL**／inline preflight rc0
  - 全部 res XML 58 well-formed、`yaml.safe_load`、30 個 Kotlin 檔括號平衡
  - R.id 定義 **200**／Kotlin 引用 **174**／**缺 0**
  - 8 組初次 fix 決策：新鮮 lastKnown／一次性回報／逾時+舊／
    逾時+冇／零 provider×2／持續更新先 emit 唔覆蓋／**未授權被權限閘擋低**
  - 3 組 deliverFix 去重（初次 prev=null 放行、GPS jitter 擋低、
    真郁 >1km +39s 放行）
  - drift：還原上一輪 3 個源碼 → preflight + static 都 rc=1 精確攔截；
    覆蓋 7 檔 → 全綠
  - 5 份 Release 說明中英對稱（v1.0.4：5/5 章、5/5 日期、
    13/13 組、**86/86** bullets）、README 132:132
  - ECJ **84 class** ＋ **10 harness 全綠**
  - 完整包解壓後三閘再跑一次全綠

【⚠️ 如實限制】
  呢邊冇 `kotlinc`／Android SDK／真機：
  **未真跑 `compileReleaseKotlin`／`assembleRelease`、未實機驗過
  Handler.post 時序同 `lateinit var oneShot` 捕獲、未量耗電、
  未交付 APK、未代 push**。
  一個已知小行為：`stop()` 之後已 post 嘅初次 runnable 仍會喺背景行完，
  但 `onMoved` 已清成 null → **唔會 emit、唔會改 UI**；9s timeout
  runnable 會照 `removeUpdates(oneShot)` 清走 listener，唔留洩漏。
  「後台」係**執行緒**層面，唔係 App 退到背景仍定位；鎖屏／切去
  第個 App 仍會停止，呢個係既有設計，唔屬本輪範圍。
  462 條 checker 係 needle 斷言唔係行為測試 —— 之前 3 個 P1
  全部喺「全綠」下存在，呢點要記住。
  你貼嘅 `#1008`（65369b3、11-17、17s、要 Sign in 先睇 logs）係舊 run，
  三條 annotation 全係 warning，唔係失敗原因，同本輪無關。

【做法】
  # 最穩（避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Auto-locate: initial fix also runs on background HandlerThread" \
    && git push origin main
  # 或只覆蓋 7 檔：
  unzip -o hketa-background-initial-locate.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
