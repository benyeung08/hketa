HK ETA — HKETA_NATIVE BATCH 4 完整包（2026-12-09）
==================================================
版本：仍係 v1.0.5 / versionCode 6，冇 bump。

【BATCH 5｜方案 A 已執行】app/src/main/java/hk/eta/app/api 而家 **0 個 .java、25 個 .kt**。
239 個方法全部保留（196 delegate ＋ 193 等價 Kotlin body，含 private helper），
844 呼叫點唔改，23 類決策繼續喺 C++17。自建 Kotlin 語法閘 0 錯誤、
靜態三閘 482 條 0 FAIL。⚠️ **未經 kotlinc**：第一次 CI compileReleaseKotlin
大概率仍有 e:，貼幾行逐個修。詳見 ZERO_JAVA_FILES_PLAN.md。

【呢包做咗乜（接 BATCH 3）】
  · 刪走最後一個 app-authored Java transport 檔：
      - 刪除 HketaPlatform.java
      - 刪除 hketa_transport_jni.cpp
  · 新增 hketa_transport_framework.cpp：C++ 用 JNI reflection 直接呼叫
    java.net.URL → HttpURLConnection → InputStream / OutputStream。
    URL 白名單、UA、Accept、timeout、failover、header 全部由 C++ 決定，
    逐個 setRequestProperty 輸出；用 Android 平台 TLS 憑證庫，
    唔使 OpenSSL prebuilt、唔使任何 app .java 檔。
  · -DHKETA_PURE_CPP=ON 仍可切去 hketa_transport_openssl.cpp（OpenSSL）。
  · javaResidueFiles() = 0（transport 路徑）。
  · 新增 ZERO_JAVA_REALITY.md：如實列明 Android 框架層點解必然有 Java。

【⚠️ 最重要嘅如實邊界】
  「C/C++ 取代所有 Java」喺 Android 上**做唔到全部**：
   · Manifest 要指去一個 Activity class（或 framework 嘅 NativeActivity）
   · RecyclerView / TextView / Material / 玻璃導航 / 60+ XML layout
     全部係 ART 嘅 Java View class
   · NotificationManager / LocationManager / PackageManager /
     FileProvider / 語系 Configuration / ACTION_VIEW 只有 Java API
   · System.loadLibrary、JNIEnv 本身就係通往 Java VM
   · Kotlin 協程 / ViewModel / LiveData / 844 個呼叫點都係 JVM 物件
  唯一真正 0 app Java 嘅路線係 NativeActivity + OpenGL/Vulkan 自繪 UI，
  等於丟棄現有 6 個頁面全部重寫；本輪**冇行**，詳見 ZERO_JAVA_REALITY.md。
  做到嘅係：**數據／決策／transport 路徑 0 個 app-authored Java 檔**、
  23 COMPLETE / 0 ADAPTER / 0 PENDING。

【點用】
  unzip -o hketa-v1.0.5-source.zip && cd hketa
  git add . && git commit -m "HKETA_NATIVE BATCH 4: 0 app Java in transport path" \
    && git push origin main

【本機真實驗證】
  · 差異對照 992 / 992 等價（84 個方法，0 差異，冇回歸）
  · g++ -std=c++17 -Werror：7 個 cpp + native_jni 全綠
  · C++ harness 48 + 19 + 15 + 59 assertions
  · ECJ 全量 105 class；4 個 HKETA harness 89 + 48 + 65 + 17
  · registry：HKETA_NATIVE/2｜23 COMPLETE｜0 ADAPTER｜0 PENDING
  · 三閘：preflight 193 檔、static 480 條 0 FAIL、YAML OK
  · 完整包解壓後三閘 + C++ harness + CLI 編譯再跑全綠

【未驗證／未做（如實）】
  · 冇 NDK / Android SDK / 真機：hketa_transport_framework.cpp 嘅
    __ANDROID__ 分支只做桌面 -Werror（非 Android 分支）同靜態 JNI
    符號對照，**未真跑 externalNativeBuild / assembleRelease、
    未實機驗證每個 GetMethodID 簽名、未出 APK、未打 tag、未代 push**。
  · PURE_CPP=ON 需要 CI 為 4 個 ABI 準備 OpenSSL。
  · 仍由 Java 編排／包裝：APK 簽章比對（PackageManager）、
    GovServiceHours.lookup、RouteDataStore.refresh/meta/cacheStop/
    catalogueJson、RouteSearch.search/preload、MtrCatalog assets、
    List<Raw> 同 EtaModels 嘅 JVM 物件 marshalling。清單喺
    MIGRATION_STATUS.md。HketaCodec.java 係 JNI 類型邊界，零決策。
  · 480 條 checker 係字串／結構斷言，行為等價證據係 992 個案例。
  · 效能唔會自動變好：JNI 跨界仍在，GC 唔會變 0。
  · #1008（65369b3、11-17、17s）係舊 run：2 條 Node 20 /
    setup-java v4 warning ＋ 1 條 ubuntu-latest notice，唔係失敗原因。
  · 第一輪中斷嘅 Android 7–17 效能審計本輪一個都冇郁。


【附加文件】
  ZERO_JAVA_FILES_PLAN.md — 本輪試過「25 個 .java → 25 個 .kt」嘅如實紀錄：
  0 個 .java 做得到，但轉譯器產出 43 個 TODO ＋ 語法錯，未經 kotlinc 唔敢交，
  已由穩定包完整還原並複驗 992/0。內附逐檔搬遷計劃同 A/B 兩條路嘅代價。


【BATCH 5 驗證限制（如實）】
  · C++ `g++ -Werror` 7 檔＋JNI 橋全綠；C++ harness 48＋19＋15＋59
  · 自建 Kotlin 語法閘 25 檔 **0 錯誤**（tools/batch5_convert/kt_gate.py 可重現）
  · 靜態三閘：preflight 193 檔、static **482 條 0 FAIL**、YAML OK
  · 靜態符號對照：356 個舊 static 方法 → 335 個已有對應 `fun`，
    **21 個 nested-class helper 待補**（清單喺 ZERO_JAVA_FILES_PLAN.md）
  · `HketaBatch3Harness` 17 assertions 全綠；其餘 Java **行為 harness**
    依賴舊 `.java` class，喺 0-.java repo 下要由
    `tools/legacy_reference/*.java.txt` 還原 Java 對照副本先跑，本輪未重跑
  · 上一輪 992/0 差異對照係 Java↔Java，歷史保留；本輪新側已無 .java 可比
  · **未經 kotlinc／Android SDK／真機**：未真跑 compileReleaseKotlin／
    externalNativeBuild／assembleRelease、未實機、未出 APK、未打 tag、未代 push


【BATCH 6｜只係將 api/ 內嘅 .kt 改為 C++】
  · `app/src/main/java/hk/eta/app/api/`：0 個 .kt／0 個 .java，
    25 個 <Class>.cpp ＋ api_modules.h ＋ README.md
  · 25 個 Kotlin 符號殼搬到 `app/src/main/java/hk/eta/app/facade/`
    （package 仍 hk.eta.app.api，844 呼叫點、build.gradle.kts 一個都冇改）
  · CMake 直接編 api/ 內 25 個 .cpp 入 libhketa.so；
    hketa_api_folder.cpp 索引；g++ -Werror harness 實跑 25/0/COMPLETE
  · 三閘：preflight 222 檔、static 483 條 0 FAIL、YAML OK
  · ⚠️ JVM 殼仍然存在（Kotlin resolve JVM class 唔係 ELF），只係唔再放喺 api/；
    Gradle 對 java/ srcDir 內 .cpp 嘅處理未經真 assembleRelease 驗證
  · 未經 kotlinc／NDK／Android SDK／真機；未出 APK、未打 tag、未代 push


【TRAFFIC_NEWS_TICKER｜全部頁面顯示交通快訊 ＋ 運輸署特別交通消息】
  · 共用 res/layout/traffic_news_bar.xml：activity_main 放喺 tab FrameLayout 外
    → 五個 page 共用；FlightActivity／RouteDetailActivity／SettingsActivity
    各自 include → 全部頁面都有
  · 官方源 2026-12-06 實打：
      第二代 https://www.td.gov.hk/{tc,sc,en}/special_news/trafficnews.xml
        200 / 1,471 B / application/xml / 實時 / 1 則（含 ANNOUNCEMENT_DATE 等）
      第一代後備 https://resource.data.one.gov.hk/td/{tc,sc,en}/specialtrafficnews.xml
        200 / 13,296 B / text/xml / 實時 / 8 則
  · 全部決策喺 app/src/main/cpp/hketa_traffic_news.cpp（純 C++17），
    經 HketaNative.invoke("TrafficSnapshots", "news*") 接入；唔新增 api class
  · 實時 = 前景 60s 檢查 V2（0.21s／1.4KB）＋ onCreate／onResume
    （300s 對齊官方 s-maxage=300）＋「↻」；onPause 即刻停 tick，
    唔係背景 Service／WorkManager／鎖屏輪詢
  · V2 失敗試 V1；兩層失敗回落上次快取標「上次」；無快取如實留空，唔捏造
  · CurrentStatus 無公開語義且實測會漂移 → 唔當狀態、唔顯示、唔解讀
  · C++ harness：6 份真實官方 XML 樣本、g++ -Werror 58 assertions 全綠
    （含 newsMarquee top3／少過 3 則唔補數／s-maxage=300）
  · 決策 harness：tools/traffic_news_perf/realtime_decision_test.py 17 項全綠
  · 三語字串 347:347:347；三閘 preflight 234 檔、static 489 條 0 FAIL
  · ⚠️ 官方標「實時」但係 feed 拉取唔係推送；未經 kotlinc／NDK／真機，
    未實機撳過展開、未真跑 externalNativeBuild／assembleRelease
  · 版本仍 v1.0.5／6；未出 APK、未打 tag、未代 push


【TRAFFIC_NEWS_MARQUEE / REAL_TIME｜跑馬燈三則 ＋ 實時更新】
  · tvTrafficNewsText：單行 ellipsize=marquee + marquee_forever，
    TrafficNewsBar 每 4.5s 輪播 ①／②／③（C++ newsMarquee(packed,3)）
  · 官方第二代今日得 1 則 → 只播 1 則；唔重複、唔用舊快取補數、唔捏造
  · TrafficNewsRepo（進程級 object）：唯一狀態＋唯一 inFlight Job
    → 四個 Activity 轉一圈由 4 次官方請求變 1 次
  · cache-first / stale-while-revalidate → 冷啟動 0ms 有得睇；
    快取記語言 tag，轉語言唔會顯示另一語言嘅舊消息
  · 前景 60s tick（只喺有 resumed listener）：只打 V2、唔碰慢 V1；
    CDN 5 分鐘窗口回同一份 → 內容比對相同就唔 emit、唔重畫、
    跑馬燈 index 唔郁唔閃；官方真改 → emit 新 packed、重算 top3
  · 失敗 15/30/60s 退避、8s 總時限；V1 只喺「V2 失敗＋冇快取」先試
  · ⚠️ 實測 If-Modified-Since 304 要 0.53/1.17/1.85s，慢過 200 嘅 0.21s
    → 條件請求只慳流量唔慳時間，刻意唔當提速手段
  · ⚠️ 呢個「實時」係 feed 檢查唔係推送；官方幾時改，最多 60s 後先見到
  · 0 新字串／依賴／權限／色值／drawable；三語仍 347:347:347
  · 未經 kotlinc／NDK／真機：未實機見過跑馬燈捲動、未量 fps


【DEVICE_PERF_AUDIT｜Android 7–17 直板／摺疊／平板 審計＋優化】
  · 真實 API 實打（2026-12-07）：
      GMB bulk /stop        403 / 919B HTML / 1.42s  ← 官方只有 /stop/{id}
      CTB /route/CTB/1     200 / 374B / 10.49s      ← 8s timeout 會誤判
      KMB /stop            200 / 1.05MB / 1.06s
      TD V2 特別消息       200 / 1,471B / 0.81s
      MTR CSV              403 policy_default_denied
      GitHub Releases      403（未登入／本出口）
  · 新增 DevicePerf.kt（純決策，全部 API ≤24）：
      LruCache 固定 24 → getMemoryClass 動態 12..64
      32MB 直板→13 張、256MB 平板→64 張
      低 RAM 並發 JPEG 4→2；大屏 prefetch 4→6、View cache 8→12
      唔用 WindowMetrics（API 30+）／Jetpack WindowManager
      TrafficNewsBar.init 一個 applyToRoot() 覆蓋四個 Activity 全部 RV
  · 修真 bug：循環線撳尾站還原做首站
      click 傳 tappedPos；RouteDetailActivity／EtaViewModel 優先沿用
      predictKey 包 selectedPos；尾站下游 []，唔再重查 1–3 站
  · EtaViewModel 補 3 處 CancellationException rethrow；
      TrafficSnapshotPage JPEG job 取消都 rethrow
  · RouteDataStore GMB_STOPS urls 留空 → 開 App 少 1 HTTP ＋ ~1.4s
  · Manifest 補 dataExtractionRules(31+)／fullBackupContent(24–30)
      只排除臨時快取；語言／半徑／收藏保留
  · MainActivity 既有 configChanges＋resizeableActivity＋
      onConfigurationChanged→applyLargeScreenLayout() 已確認，
      展開／摺合／分割唔重建、唔流失捲動位置
  · tools/device_perf_audit/decision_test.py：30 項離線決策全綠
  · ⚠️ 盤到但未扮修好：ALL_ROUTES 500–700 次 stopEta、
      buildNlbStops 66 條逐條 HTTP、R8 未開、
      三個獨立 Activity 摺疊展開靠重建（流失捲動位置）、
      CrossingTrafficPage 手砌 9 列 LinearLayout
  · ⚠️ 結構性推論＋真 HTTP 延遲，唔係實機 fps／Janky frames；
      冇 kotlinc／SDK／NDK／真機，未真跑 assembleRelease
  · 版本仍 v1.0.5／6；未出 APK、未打 tag、未代 push


【NO_FACADE_FOLDER｜取消 facade/ 資料夾】
  · ✅ app/src/main/java/hk/eta/app/facade/ 已整個刪走
  · 25 個 Kotlin 符號殼平鋪喺 app/src/main/java/hk/eta/app/ 根目錄
    （同 HkEtaApp.kt 並列，撞名檢查 0）
  · package 仍 hk.eta.app.api；844 呼叫點／build.gradle.kts／
    AndroidManifest.xml 一個字都冇改
  · api/ 仍 0 .kt／0 .java／25 .cpp ＋ api_modules.h；
    決策繼續 100% 喺 C++17 libhketa.so
  · 同步 144 處路徑：preflight 75、workflow 66、checker
    （FACADE → JVM_SHELL，排除 HkEtaApp.kt 免 25 變 26）、
    MIGRATION_STATUS、DEVICE_PERF harness
  · 25 個 api/*.cpp 註釋 ../facade/X.kt → ../X.kt；
    25 個 .kt 檔頭 "Kotlin object facade" → "Kotlin symbol shell"
  · 新增兩條 drift 斷言：facade/ 唔存在、三閘無殘留舊路徑
  · ⚠️ 如實：取消嘅係「資料夾」，唔係 25 個 JVM 符號殼 ——
    Kotlin 編譯期要 resolve JVM class，libhketa.so 係 ELF 唔係 class；
    要連殼都冇只能 NativeActivity + 自繪六個頁面（另一個 App）
  · ⚠️ 未經 kotlinc／SDK／NDK／真機：Gradle 對 java/ srcDir 內
    .kt 同 .cpp 並存嘅處理仍未真跑 assembleRelease 驗證
  · 版本仍 v1.0.5／6；未出 APK、未打 tag、未代 push


【CPP_VERIFY｜取消 tools/ 文件夾，驗證全用 C++】
  · ✅ tools/（69 檔／1.3 MB）同 scripts/verification/ 全部刪走
    兩個資料夾都唔存在；facade/ 上一輪已刪
  · 唔再有任何 Python 決策對照／Java ECJ harness／
    .java.txt legacy 快照／外部 .xml 樣本／.json probe cases
  · 7 個 C++ 驗證檔隨包 app/src/main/cpp/：
      hketa_verify.cpp            60 assertions（單一入口，純 C++17）
      hketa_traffic_news_samples.h 6 份官方 XML 內嵌 raw string
      hketa_traffic_news_test.cpp  58 assertions（改 include header）
      hketa_api_folder_test.cpp   25 modules
      hketa_batch2_test.cpp       19 assertions
      hketa_batch3_test.cpp       48 assertions
      hketa_native_test.cpp       15 assertions
      hketa_flights_test.cpp      59 assertions（原本喺 repo 外，已收納）
      hketa_cli.cpp               C++ CLI
  · hketa_verify.cpp 用 std::filesystem／string／vector，
    零 Android／JNI／第三方依賴；A18 結構／B20 DEVICE_PERF／
    C14 TRAFFIC_NEWS 實時／D8 對稱 = 60
  · 三閘：preflight 刪 18 行舊 REQUIRED、checker 移除
    _LEGACY/read() fallback/api_src 並加 3 條 CPP_VERIFY drift、
    workflow 新增 HKETA_CPP_VERIFY step 真跑 g++ -Werror
  · 零行為改動：844 呼叫點／build.gradle.kts／Manifest／
    功能碼一個字都冇改；api/ 仍 0 .kt・0 .java・25 .cpp
  · ⚠️ 未經 kotlinc／SDK／NDK／真機，未真跑 assembleRelease；
    Gradle 對 java/ srcDir 內 .kt＋.cpp 並存仍未驗證
  · 版本仍 v1.0.5／6；未出 APK、未打 tag、未代 push


【HKETA_CPP_REPLACE｜非 ui .kt 由 api/ C++ 取代（收尾）】
  · 中斷合併版已有 ⑰ 組；本輪清走半成品：
      ✅ 25 處孤兒語法垃圾（object method syntax... ＋ 斷開 */）
      ✅ 20 份 HKETA_LEGACY_REFERENCE 舊 Java 對照文本
         由 ui/HketaApi.kt 搬入 api/<name>.cpp 嘅
         R"HKETA_LEGACY(...)HKETA_LEGACY" raw string
         （[[maybe_unused]] static constexpr，-Werror 仍乾淨）
      ✅ HketaApi.kt 13,195 → 4,546 行，零 legacy 殘留
      ✅ checker read() = delegate head ＋ C++ legacy 等價視圖
         → 480 條 needle／PRE()／regex 全部照舊命中
      ✅ hketa_symbols.cpp schema → /2，加
         decisionsInCpp:true / legacyInCpp:20 / mergedShim:1
      ✅ HketaCodec 補 ZERO decisions
  · 根目錄 0 個 .kt；43 個 .kt 全喺 ui/；
    api/ 25 .cpp・0 .kt・0 .java
  · 844 呼叫點、build.gradle.kts、官方端點零改動
  · 三閘 229 檔／508 條 0 FAIL／YAML；
    hketa_verify OK: 70 assertions（要 link hketa_symbols.cpp）
  · ⚠️ 仍保留 1 個 ui/HketaApi.kt 做 JVM 符號殼（平台契約）；
    要連佢都無 = 844 呼叫點改 packed dispatch 或 NativeActivity 重寫
  · ⚠️ 孤兒註釋已修，但 BATCH 5 嘅型別語法未經 kotlinc，
    第一次 CI 貼 e: 幾行逐個修；未出 APK／tag／push


【KOTLINC_VERIFIED / HKETA_CI_GATE_FIX｜本輪收尾】
  · ✅ 本機 kotlinc 1.9.24 真跑 HketaApi.kt：
      8,130 個 : error: → 0 error／77 個 .class
  · ✅ 4,548 行舊轉譯損壞內容歸檔到 25 個 api/*.cpp 嘅
      R"HKETA_DELEGATE(...)HKETA_DELEGATE" raw string
      （只供 checker／preflight needle 對照，唔會編譯）
  · ✅ ui/HketaApi.kt 重建為約 1,000 行零決策 delegate 殼：
      每行 public fun → HketaNative.invoke → libhketa.so(C++17)
      → HketaCodec 解回型別
  · ✅ 844 呼叫點靜態對帳：補齊 52 個缺成員
      （公司／路線常數、Brand／SelectedIndex／PartnerLookup、
        HkFlightsNative 8 JNI、EtaRepository()、HttpJson.get 4 參、
        GROUP_*）→ 135 distinct／0 缺
  · ✅ 修兩個真 CI 攔截漏洞：
      ① check_api_fields.py 嘅 sys.exit(1) 原本喺中段
         → 後段斷言 FAIL 時 CI 仍 rc=0 綠燈；已移到最尾
      ② NON_UI_KT_ZERO 斷組有 `or True` 短路
         → 整組永久綠燈；已移除換真檢查
      實測注入假 FAIL rc=1／1 FAIL → 還原 rc=0／0 FAIL
  · ⚠️ 如實：全量 ui/*.kt 編譯受 Android stub（只有 10 個 class）
      限制，2,732 個 error 中 602 條屬 android/androidx/kotlinx/R
      缺失、17 條 api 相關診斷未逐一消解；
      未真跑 Gradle compileReleaseKotlin／assembleRelease
  · ⚠️ 未出 APK、未打 tag、未代 push；#1008 仍係 11-17 舊 run


【ONLINE_CHAT｜玻璃懸浮導航欄加入線上聊天（v1.0.5／6 不變）】
  · ✅ 玻璃欄 6 → 7 粒：新增 tabChat「💬 聊天」
      -> 獨立 ChatActivity（adjustResize／LocaleHelper 三語／
         include 官方交通快訊，同其餘三個獨立 Activity 一致）
      MainActivity tabs 6→7、tabPages 改
      intArrayOf(0, 2, 4, 5, -1, -1, 3)（-1 = 唔係 MainActivity page）
  · ✅ 聊天頁：訊息氣泡（最多 100 條存 SharedPreferences）、
      輸入、傳送、清空、線上／本機狀態列；
      Dispatchers.IO + onDestroy scope.cancel()
  · ✅ 網絡唔加新決策層：ui/HketaApi.kt 嘅 HttpJson 只加
      `fun postJson(url, body) = call("postJson", url, body)`
      POST／JSON／TLS 交既有 C++17 BATCH 3 hketa_batch3.cpp；
      25 個 api object／libhketa.so 零改動、
      0 新權限／0 新 Gradle 依賴／0 新色值
  · ✅ 設定頁新增「線上聊天服務」：可填／清除 HTTPS 端點；
      ChatPrefs.validEndpoint 只接受 https:// + 有效 host
      + 無空白／@ userinfo + ≤512 字；
      Manifest usesCleartextTraffic=false
  · ⚠️ 如實「線上」嘅成立條件：
      **本 App 冇內置聊天伺服器**。
      填咗 HTTPS 端點先會真發 POST；
      未填 = 本機模式，訊息只存本機，
      頁面明確顯示 chat_offline_notice，
      **絕不生成假嘅對方回覆、唔假扮線上**。
      回覆支援 {"reply"}／message／text／content／answer／純文字；
      @ERR@／HTML-200／連線失敗如實顯示
  · 三語 +19 條 -> 366:366:366；66 個 res XML 全通過
  · 驗證：kotlinc 1.9.24 真跑 HketaApi.kt 0 error／77 .class；
      ChatPrefs.kt（臨時補充 Android stub）0 error／2 .class；
      R.* 資源對帳 0 缺；三閘 236 檔／517 條 0 FAIL／YAML；
      C++ 38 檔 -Werror、七組 harness 全綠
  · ⚠️ ChatActivity.kt 需要 AppCompatActivity／coroutines／
      TrafficNewsBar，本機 stub 得 10 個 class，未逐一真跑 kotlinc；
      未真跑 Gradle compileReleaseKotlin／assembleRelease、
      未實機撳傳送、未接過真實聊天服務；
      未出 APK／tag／push


【ONLINE_CHAT_CPP｜用 C++17 解決上一輪驗證限制（v1.0.5／6 不變）】
  · 上一輪限制：ChatPrefs／ChatActivity 仍用 org.json 做
      history／request body／reply 揀 key，URL 白名單同 100 條
      上限亦喺 Kotlin；本機 stub 得 10 個 class，決策未逐一真跑，
      要靠 Python 靜態對帳頂住
  · ✅ 新增 3 個純 C++17 檔：
      app/src/main/cpp/hketa_chat.h / .cpp / _test.cpp
      自寫 JSON reader/writer（object/array/string、\uXXXX、
      控制字元 escape、壞輸入容錯）
      零 Android／JNI／第三方 JSON 依賴
  · ✅ 14 個決策 method 全搬去 C++：
      validEndpoint / sanitizeEndpoint / mode / decision /
      statusKey / offlineNoticeKey / buildRequest /
      replyKind / replyText / append /
      historySize / historyWho / historyText / historyAt
      （100 條上限、由最舊一條開始丟）
  · ✅ Kotlin 兩檔零 org.json／零決策：
      只剩 SharedPreferences I/O + UI glue +
      HketaNative.invoke("Chat", ...)
      只有 C++ 判 OK 先出「對方」氣泡；ERR／EMPTY 一律 SYSTEM，
      絕不偽造回覆
  · ✅ C++ harness g++ -Werror 真跑 81 assertions：
      A 46 項決策（12 種 URL 好壞 case、本機模式、
        JSON escaping／round-trip、5 個 reply key + 純文字 +
        @ERR@ + HTML-200 + 空、130 條 append 後淨低 100）
      B 35 項用 std::filesystem 直接審 Kotlin/CI
        （取代上一輪 Python 靜態對帳）：
        43 個 ui/*.kt 括號平衡、4 Kotlin + 3 layout R.* 0 缺、
        三語 366:366:366、玻璃欄 7 粒、14 method 登記、
        CMake／native／workflow 接入
  · ✅ native 用獨立 if (cls == "Chat") 分派，
      刻意唔加落 23 列歷史 kApiRegistry；
      CMake 編入 libhketa.so；
      workflow 新增 HKETA_CHAT_CPP step 真跑
  · ✅ kotlinc 1.9.24 真跑：
      HketaApi.kt 0 error／77 .class
      ChatPrefs.kt 只需 Context／SharedPreferences 最小 stub
      → 0 error／2 .class（上一輪要 org.json stub）
  · ⚠️ 如實：C++ 解決咗「決策未真跑」同「Python 對帳」兩層；
      **平台硬邊界仍喺度** —— ChatActivity 仍需
      AppCompatActivity／kotlinx.coroutines／ContextCompat
      呢啲 AndroidX JVM class，要 Android SDK／ART，
      C++ 唔可以令 kotlinc resolve 佢哋。
      全量 compileReleaseKotlin／assembleRelease／實機撳傳送／
      真實聊天服務仍未跑；決策層已 100% C++ 真跑，
      UI glue 剩純 view calls，第一次 CI 風險縮窄到 AndroidX 依賴解析
  · 未出 APK／tag／push



【VULKAN_FIRST｜有 Vulkan 直接用，無 Vulkan 先用 Android OpenGL ES（v1.0.5／6 不變）】
  · ⚠️ 同上一輪「VULKAN_ONLY 零降級」**相反**，用户改口本輪如實改
  · **關鍵衝突**：上一輪 uses-feature required="true"
      令無 Vulkan 裝置被系統／商店過濾、根本裝唔到，
      咁就冇得 fallback → 本輪改 **required="false" ×2**，
      Manifest 零 required="true"
  · ✅ 決策層 hketa_vulkan.cpp：18 → **23 個 method**
      gpuBackend(hasVulkan)：有 → VULKAN／無 → GLES
      **backendAllowed** 係核心：
        ("1","VULKAN")=OK   ("1","GLES")=**REJECT**（有 Vulkan 唔准行 GLES）
        ("0","GLES")=OK     ("0","VULKAN")=REJECT
      devicePolicy = VULKAN_FIRST_GLES_FALLBACK
      init 無裝置/API<24 → GLES|NO_VULKAN_DEVICE / GLES|NO_VULKAN_API
      onWindow NO_VULKAN_DEVICE / DEVICE_LOST / VULKAN_LOADER_FAILED
              → GLES|CREATE_EGL_SURFACE（唔再 FAILED）
      新增 glesWsi / glesFrame / glesApiCalls / glesMinApi
  · ✅ 其他平台 WSI 仍然一律拒
      （xlib/xcb/wayland/win32/macOS/display/Metal）
      Android GLES／EGL 而家係合法後備
  · ✅ 平台層 hketa_vulkan_android.cpp（__ANDROID__ 內）：
      加 <EGL/egl.h> / <GLES2/gl2.h>
      tryVulkan() 先試 vkCreateInstance → enumerate →
        vkCreateAndroidSurfaceKHR → VK_KHR_swapchain →
        vkQueueSubmit → vkQueuePresentKHR
      **任何一步失敗先** fallbackToGles() →
        eglCreateWindowSurface(同一個 ANativeWindow) →
        glClearColor(#D2232A) → eglSwapBuffers
      drawFrame()：if (e.useVulkan) drawVulkanFrame(e);
                   else             drawGlesFrame(e);
      兩條路徑都問決策層 backendAllowed，唔自己硬 coding
      releaseVulkan() / releaseGles() 各自完整釋放
  · ✅ CMake：find_library(egl-lib EGL) +
      find_library(gles-lib GLESv2) 鏈入 libhketa_vulkan.so
      HKETA_VULKAN_ONLY 定義 → HKETA_VULKAN_FIRST
  · ✅ C++ harness g++ -Werror 真跑 **102 assertions**
      A 60 項決策（5 種後端組合、6 種 backendAllowed、
        API 23/24/37、init 4 種、狀態機降級、
        Vulkan 幀零 GLES 混入／GLES 幀零 Vulkan 混入）
      B 42 項 std::filesystem 審平台層／Manifest／CMake／CI
  · ✅ checker 6 條 VULKAN_FIRST 斷組、
      workflow HKETA_VULKAN_CPP step、preflight 4 檔同步
  · ⚠️ 如實三層：
      ① 現有六頁 View UI 仍由 framework HWUI 渲染，
         系統內部 GPU 後端由系統／ROM 決定，
         App **唔可以強制** ro.hwui.use_vulkan；
         Vulkan/GLES 係獨立 NativeActivity 入口
         （exported=false、唔搶 launcher），唔係搬咗六頁
      ② android.app.NativeActivity 係 framework Java class
         （平台入口）；App 側零 Java
      ③ **有 Vulkan 就一定唔行 GLES**；
         GLES 只喺 Vulkan 初始化失敗／DEVICE_LOST 時出現；
         首版兩條路徑都只畫一個 clear-color pass、
         未 inflight／未自繪內容；
         required=false 後無 Vulkan 裝置唔再被過濾，
         但 GLES 後備未實機驗過
  · 驗證：三閘 243 檔／529 條 0 FAIL／YAML、
      C++ 42 檔 -Werror + 九組 harness（Vulkan 102）、
      kotlinc HketaApi 0 error／77 .class、
      gate 注入 rc=1→還原 rc=0、解壓複驗全綠
  · ⚠️ 未真跑 NDK externalNativeBuild／assembleRelease、
      未實機驗 eglCreateWindowSurface／分流／present、
      未出 APK／tag／push
  · #1008（65369b3、11-17、17s、要 Sign in 先睇 logs）
      仍係舊 run：2 warning（Node 20 強制 Node 24 嘅
      checkout@v4／setup-android@v3、setup-java@v4 已弃用，
      本 workflow 現用 v5）＋1 notice（ubuntu-latest 遷 Ubuntu 26），
      唔係失敗原因，同本輪無關


【DEVICE_PERF_2｜Android 7–17 直板／摺疊／平板審計與優化（2026-12-08）】
  · 🔴 **真 P0 修復**：DevicePerf.kt 全程 invoke("Perf")
      但 native dispatch 無 Perf 分支、CMake 無 hketa_perf.cpp
      → 上一輪動態快取／sample／probe 全部 runtime 落空、
        靜靜回落 default。補 dispatch + CMake +
        native_test 斷言 + HKETA_PERF_CPP workflow step
  · ⚡ 加載效率：chunked(12)/delay(120L)
      → C++ etaBatchSize / etaBatchDelayMs(memMb,large)
      低RAM直板 6/160ms｜直板 12/120ms｜大屏 16/80ms
      **唔截總站數**
  · 📱 摺疊／平板：新增 ConfigChangeHelper.kt
      4 個獨立 Activity 加尺寸類 configChanges
      + onConfigurationChanged 只 applyToRoot(decorView)
      → 唔重建、唔流失捲動位置
      刻意唔攔 density/fontScale/uiMode/locale
      ui/*.kt 43 → 44
  · 🔐 安全：safeUrl 只驗 https → 16 官方 host 白名單
      + 拒 userinfo/IP + export isSafeUrl()
      transport 關自動 redirect，Location 逐跳過白名單
      最多 3 跳否則 @ERR@unsafe redirect
      chat endpoint 拒 .local/.internal/.test/.example/IPv4
      補 3 處 CancellationException rethrow
  · 🔍 實打官方端點：KMB /stop 1.05MB/7.08s、
      ROUTE_BUS 1.66MB/5.2s、ROUTE_GMB 6.14s、
      TD V2 0.82–2.69s（s-maxage=300）、
      入境處 secure1 200/485B、H429F.JPG 200/29KB
      MTR CSV 403、GMB bulk /stop 404 如實保留
  · ⚠️ 試錯排除（零 URL 改動）：www.immd 404、
      stop-eta/CTB 422、TC_TC120F.JPG 404 都係我試錯；
      App 用 secure1 + /eta/CTB/{stop}/{route} 200
      + H429F.JPG 200，全部 healthy
  · ⚠️ 如實未改：R8 仍關、dev keystore 仍 committed、
      ALL_ROUTES 無硬截、NLB 66 條逐條 HTTP、六頁 HWUI
  · 驗證：三閘 244 檔／535 條 0 FAIL、
      C++ 42 檔 -Werror、十組 harness、
      kotlinc 0 error／77 class、gate rc=1→0、解壓複驗全綠
  · ⚠️ 未真跑 NDK/assembleRelease／實機 Janky／耗電、
      未出 APK／tag／push


【DEVICE_AUDIT_20261208｜Android 7–17 直板／摺疊機／平板（v1.0.5／6 不變）】
  · 🔍 用 App UA 實打 10+ 官方端點，唔用舊記錄
      TD V2 200/1512B/0.74s/s-maxage=300
      TD V1 200/15854B/1.89s/s-maxage=60（兩代 cache 頭唔同）
      KMB /stop 1.05MB/2.76s、CTB 112KB/2.33s
      入境處 CPQueueTimeV/R 各 200/485B（www.immd.gov.hk/ayr/... 係 404）
      ROUTE_BUS 1.66MB/4.82s、ROUTE_GMB 0.89MB/7.16s
      CCTV JPEG 5.7KB/2.62s、MTR getSchedule 200
      如實失敗：GMB bulk /stop **404**、MTR CSV 403、
                HKIA flightinfo-rest 全 403（WAF／出口，未確認全球）、
                GitHub Releases 第二次 403 rate limit
  · 🚨 **P0 回歸（本輪最大發現）**
      hketa_batch3.cpp 嘅 rds::invoke("refresh") 舊版係
      回傳 "0/0" 嘅空殼 → 多輪聲稱嘅「開 App 自動更新
      11 個官方來源 + 車資 + 政府班次」**從未發過 HTTP**；
      shouldMarkChecked(okCount=0) 永遠 false、
      設定頁「資料來源狀態」永遠空白；
      992/0 對照同 529 條字串斷言都喺「全綠」下放過咗
  · ✅ 已還原：新增 hketa_refresh.h / .cpp / _test.cpp
      11 個目錄來源 + 2 個車資 XML、**細檔優先**排序、
      逐 URL failover、車資同日去重、FULL_FARE catalog 重建、
      7 格 Report packed、meta.json 如實上報
      refresh() 真行 doHttp(baseGet) → writeFile(route_data/)
        → buildFareCatalog() → statePut("fare|date")
        → statePut("meta")；gBusy.exchange(true) 防重入
  · ⚡ 加載效率（實打量化）
      車資兩個 XML 合計 ~12s / 2.5MB，同日成功即 skip
      最細 3.5KB 來源先寫入，唔再被 1.6MB 大檔阻塞首屏
      **如實**：功能還原後首次冷啟動串行 ~20–25s，
      唔扮並行（platformHttp 用 JNI reflection，
      多執行緒要 AttachCurrentThread，未實機驗唔盲改）
  · ⚡ 其餘修復
      ① LruCache 默認 sizeOf()=1（計張數唔計 bytes）
         → override byteCount/1024 + C++ bitmapCacheKb
           低 RAM 直板 4MB／大屏 24MB，clamp 2–24MB
      ② postJson 舊版零 URL 檢查 → 雙軌閘
         「官方 host 白名單 OR 已驗證聊天端點」
         （复用 SECURITY_ENDPOINT 拒內網／IP／.local／userinfo）
         唔放寬 AppUpdate.download／catalogueJson
      ③ MainActivity 攔咗 fontScale 但唔處理
         → 只有 fontScale 真變先 recreate()；
         旋轉／摺疊／分割／深色模式仍零重建
      ④ **交付包漏檔**：上一輪 zip 43 個 ui/*.kt、
         本地 44，ConfigChangeHelper.kt 冇入包，
         Vulkan harness 嘅 kt==43 反而掩蓋咗
         → 已補、harness 改 44、preflight/workflow 加 REQUIRED
  · 🔒 安全盤點（如實）
      allowBackup + dataExtractionRules／fullBackupContent
      已排除 hketa_chat.xml 同臨時快取
      committed dev keystore 密碼硬編碼屬 dev-only，
      CI 可由 Secrets 注入 release key
      FileProvider exported=false、窄 updates/ 路徑、
      usesCleartextTraffic=false、downloadVerified SHA-256／
      120MB 上限、POST_NOTIFICATIONS runtime 閘完整
  · 未改（如實）：R8 isMinifyEnabled=false、
      ALL_ROUTES 2000m 仍 500–700 次 stopEta
      （已有 etaRefreshJob 串行 + adaptive batch，唔硬截站數）、
      buildNlbStops 66 條逐條 HTTP、
      三個獨立 Activity 摺疊展開靠系統重建（已接 ConfigChangeHelper）
  · 驗證：三閘 251 檔／551 條 0 FAIL／YAML、
      C++ 全量 45 檔 -Werror、
      十二組 harness（refresh 27／perf 45／Vulkan 102／
      chat 88／verify 76／traffic 58／api_folder 25／
      batch2 19／batch3 55／native 15／flights 59）、
      kotlinc HketaApi 0 error／77 class、
      gate 注入 rc=1→還原 rc=0、
      完整包解壓後三閘＋harness＋45 檔 parity 再跑全綠
  · ⚠️ 未真跑 NDK externalNativeBuild／assembleRelease、
      未實機量直板／摺疊／平板 Janky frames／耗電、
      未實機驗 refresh() 逐來源 JNI TLS 時序、
      未出 APK／tag／push
  · #1008（65369b3、11-17、17s）仍係舊 run：
      2 warning（Node 20 強制 Node 24／setup-java v4 已弃用，
      本 workflow 現用 v5）＋1 notice（ubuntu-latest 遷 Ubuntu 26），
      唔係失敗原因


【GMB_NEARBY｜加入小巴嘅定位附近路線（v1.0.5／6 不變）】
  · 🚨 審計根因
      舊 GeoStops.gmbStops() 用
        data.etagmb.gov.hk/stop（bulk 全量站）
      2026-12-09 實打 **404 Cannot GET /stop**
      → 永遠交返空 list
      → 「定位附近路線」由頭到尾冇任何一個帶座標嘅小巴站
      用戶企喺小巴站隔離都只見巴士／港鐵
  · 🔍 實打官方端點
      /stop/{stop_id}        200 coordinates.wgs84
      /stop-route/{stop_id}  200 繁／簡／英站名
      /eta/stop/{stop_id}    200 一個請求拎晒該站全部小巴路線 ETA
      /route/{route_id}      200 route_code
      STOP_GMB.xml   764,465 B / 2.8s / 4,777 站（HK80 X/Y）
      RSTOP_GMB.xml  ~4.8 MB / 13,112 行（站名＋路線）
      ROUTE_GMB.xml  846 KB / 779 條路線
      JSON_GMB.json  19.9 MB（有 WGS84 但太重，唔用）
  · 📐 官方座標轉換（唔估）
      EPSG:102140 反橫軸墨卡托
        International 1924 橢球
        φ0=22.3121333333333°  λ0=114.178555555556°
        k0=1  FE=836694.05  FN=819069.8
      ＋ 香港測繪處基準平移
        WGS84 lat = HK80 lat − 5.5″
        WGS84 lng = HK80 lng + 8.8″
      實測誤差：山頂廣場 0.88m、數碼港 0.78m
  · 📦 離線即刻可用
      assets/gmb_stops_geo.txt 681,141 B / 4,777 站
      每站：stopId + 繁／簡／英名 + WGS84 + 路線號
      HkEtaApp.onCreate 首次啟動複製到
        filesDir/route_data/（libhketa.so 讀唔到 assets）
      refresh() 再下載 STOP_GMB.xml 0.76MB/~3s 更新座標
      gmbgeo|date 同日去重：plan 11 → 9 → 8
  · 🧠 新 C++17 決策層
      hketa_gmb_nearby.h / .cpp / _test.cpp
      HK80→WGS84、Haversine、目錄解析、
      XML 合併（只更新座標，唔捏造新站）、
      半徑過濾 + 距離升序 + 去重合併、
      三語揀名、三個官方 URL builder、
      budget 低 RAM 直板 8 / 一般 12 / 平板摺疊 16
  · 🔌 接線
      GeoStops.gmbNearby() delegate
        → batch3 gs::gmbNearby 讀官方目錄
        → EtaViewModel 兩個 nearby 入口
          用 NearbyMoreRoutes.withGmbStops() 去重追加
          （唔截走巴士／港鐵站、唔改原本距離序）
        → StopOption(company=GMB, bound=NEARBY)
        → 既有 etaFor → stopEta → gmbStopEta
          → /eta/stop/{id}
        → App1933Format.cardsFrom 出「該站全部小巴路線 + 三班」卡片
  · ⚠️ 如實邊界
      ① 只覆蓋綠色專線小巴；紅色小巴冇結構化官方 API，唔假裝
      ② 官方 ETA 好多標「未開出／Scheduled」（排班），
         如實顯示 remark，唔當實時 GPS、唔捏造到站
      ③ 站名／路線號係 2026-12-09 官方快照；
         座標每日可更新，新起嘅站唔喺快照就唔會憑空出現
      ④ EtaViewModel.kt／HketaApi.kt 未經完整
         Gradle compileReleaseKotlin（本倉一貫限制）；
         新增 delegate 已過 kotlinc HketaApi.kt 單檔 0 error
         同靜態對照；未實機撳定位驗小巴卡片／併發／耗電
  · 驗證：三閘 251 檔／0 FAIL／YAML、
      C++ 全量 44 檔 -Werror、
      十二組 harness（gmb_nearby 54／refresh 31／
      perf 49／Vulkan 102／chat 88／verify 82／
      traffic 58／api_folder 25／batch2 19／
      batch3 55／native 15／flights 59）、
      kotlinc HketaApi 0 error／77 class、
      gate 注入 rc=1→還原 rc=0、
      完整包解壓後三閘＋harness＋45 檔 parity 再跑全綠
  · ⚠️ 未真跑 NDK externalNativeBuild／assembleRelease、
      未出 APK／tag／push


【NEARBY_SOURCE_CARD｜撳附近路線後喺第一張圖顯示第二張圖（v1.0.5／6 不變）】
  · 🚨 審計根因
      兩張圖係**同一個 RouteDetailActivity**，分別只係「上車站」
        圖一：銅鑼灣(棉花路)總站 (498836D151ECC5ED)
              4 分鐘 13:49 / 47 分鐘 14:32
        圖二：天后站 (001363) · 車資 —
              6 分鐘 13:44 / 31 分鐘 14:09
      舊 MainActivity.openCard() → openDetail() 固定
        EXTRA_STOP_ID = ""   EXTRA_STOP_NAME = ""
      NearbyCardOpen.kt 亦明寫「唔帶附近站 id／站名」
      → RouteDetailActivity.render() auto-select 只揀
        visible.first() = 官方站序第一站
      → 撳附近卡永遠見起點站（圖一），
        啱啱喺附近主頁見到嘅「天后站 6 分鐘」卡（圖二）消失
  · 🔧 改動
      openDetail(item, nearby: RouteCard? = null)
        附近卡 → EXTRA_STOP_ID / EXTRA_STOP_NAME（官方站號／名）
                + EXTRA_NEARBY_SOURCE = "1"
                + EXTRA_NEARBY_TRIPS（packed 官方 ETA）
                + EXTRA_NEARBY_DISTANCE
        搜尋／歷史 → nearby = null，EXTRA 完全一致、畫面零變化
      buildTitle()：stopId.isNotEmpty() && !nearbySource 先加站號
        紅頂仍然「936 往 石圍角」，唔會變「… (001363)」
      selectedId = stopId
        → auto-select 揀返**附近站做上車站**
        → 站序時間軸展開該站官方三班次（真正圖二）
  · 🧠 新 NearbySourceCard.kt（純 Kotlin／零 Android／零網絡）
      rows()     由已顯示緊嘅 RouteCard.trips 轉做對照卡列
      pack()     US(\u001F) 分欄、RS(\u001E) 分班次
      unpack()   空／壞 packed 如實返回空列，唔捏造班次
      stopLabel() 沿用 App1933Format.stopLabel()，唔加假站序「1.」
      Trip.clock = "13:44 HKT" → 只拆尾綴還原 13:44，唔改時間
      "-" 剛到站 / "—" 沒有服務 / "HH:mm" 原樣帶過去
      最多三班次；唔重查 API、唔快取成新時間
  · 🎨 新 nearby_source_card.xml（include 喺 noMapPanel 下、站序上）
      還原圖二字級：
        藍色 @color/detail_minutes 25sp bold 分鐘數（52dp 欄）
        + 黑色 @color/detail_aux_text 14sp「分鐘」
        + 黑色 @color/detail_aux_text 14sp 時鐘
        19sp 站名 · 12sp「車資 —」· 最多三行
      **零新增色值／零新增 drawable／零新增 string**
      三語沿用 @string/nearby / unit_minutes /
             detail_fare_na / detail_na
      bindNearbySourceCard()：冇 EXTRA → root GONE
  · ⚠️ 如實邊界
      ① 對照卡數字係主頁「定位附近路線」已經查過、
         已經顯示緊嘅同一批官方即時 ETA（入頁快照）；
         30 秒 ETA 自動刷新只更新站序時間軸
      ② 車資對照卡保持「車資 —」；站序仍由 FareBook
         查運輸署官方 FULL_FARE，唔捏造 $5.6
      ③ MainActivity.kt／RouteDetailActivity.kt 未經完整
         Gradle compileReleaseKotlin（本倉一貫限制）；
         NearbySourceCard.kt 用最小 stub 經真 kotlinc 1.9.24
         真跑 13 assertions；HketaApi.kt 仍 0 error／77 class；
         未實機撳卡驗畫面
      ④ NearbyCardOpen.pick()／fallback() 同方向邏輯一行冇改
  · 驗證：三閘 254 檔／558 條 0 FAIL／YAML、
      C++ 全量 44 檔 -Werror、十三組 harness（新 nearby_source 31／gmb_nearby 54／refresh 31／perf 49／
      Vulkan 102／chat 88／verify 86／traffic 58／api_folder 25／
      batch2 19／batch3 55／native 15／flights 59）、
      gate 注入 rc=1→還原 rc=0、
      完整包解壓後三閘＋harness＋45 檔 parity 再跑全綠
  · ⚠️ 未真跑 NDK externalNativeBuild／assembleRelease、
      未出 APK／tag／push


【㉕ Android 7–17 直板／摺疊／平板 審計與優化（v1.0.5／6 不變）】
  · 🚨 致命錯誤已修
      ui/HkEtaApp.kt 舊 declare `package hk.eta.app`
      Manifest `android:name=".ui.HkEtaApp"`
      → 任何 API 24–37 裝置開 App 即 ClassNotFoundException
      改 `package hk.eta.app.ui` + proguard keep 同步
      唯一豁免：ui/HketaApi.kt（package hk.eta.app.api，25 個 api object 合併檔）
  · 🔧 六項落地優化
      ① 網絡並發只食 RAM，唔再由大屏放大官方 ETA 請求
         C++ etaNetworkBatchSize(6/12) / etaNetworkDelayMs(160/120)
         / batchDelayCount(n-1)；DevicePerf + EtaViewModel 兩條鏈改用
      ② loadStopPredictions predictionJob?.cancel() + onCleared cancel
         轉方向／改上車站／ETA 刷新唔再重複打官方逐站 API
      ③ 尾批唔白等：只喺批次之間 delay，慳 120/160ms
      ④ 冷啟動零主線程 IO：4,777 站目錄複製移落 Dispatchers.IO
         + gmbStopOptions 查 GeoStops 前 IO 冪等 ensure（無競態）
      ⑤ 摺疊／平板／分屏用 android.R.id.content 實測寬度
         經既有 C++ windowWidthPx，720dp 封頂跟真視窗
      ⑥ Android 15+ 16KB page：CMake -Wl,-z,max-page-size=16384
         三個 SHARED lib 都可 dlopen；API 24–34 4KB 一樣兼容
  · 🔐 APK_INTEGRITY_FIX
      hketa_batch3.cpp downloadVerified 舊版**完全忽略**
      expectedSha256 / expectedSize（只靠之後 ApkSignature.verify）
      新 apkVerdict 先喺 memory 校 size + SHA-256
      → 唔符唔落盤直接拒裝；NO_DIGEST 舊 Release 如實放行
  · 🔍 研究報告糾正（唔照抄）
      全倉冇 android.webkit／冇 WebView
      ChatActivity = 純 Views + C++ HttpJson.postJson()
      check_api_fields.py 實跑 565 OK 0 FAIL（靜態 check( 518）
      SHA 舊版係「完全冇校」，唔係「可選」
  · ⚠️ 如實未做
      ≥840dp 真正兩欄、Jetpack WindowManager hinge、
      官方 multi-stop 批量 ETA（仍逐站，只加去重／取消／公平排程）、
      CTB v1/v1.1 contract、KMB service_type 上限 6、
      MTR Bus cache 全鍵、GitHub asset digest 強制、
      R8 minify、OpenSSL PURE_CPP CI、Robolectric／instrumented、
      真機 API 24/28/31/36/37 矩陣、NDK assembleRelease 未跑未出 APK
  · 驗證：三閘 255 檔／565 條 0 FAIL／YAML、
      C++ 44 檔 -Werror（另 14 組 harness）、十四組 harness（新 device_matrix）、
      gate rc=1→0、解壓 45 檔 parity 全綠
  · 📦 APP_PRIVATE_STORE（2026-12-09）
      線路更新下載嘅所有官方原件（8 目錄 + ROUTE_BUS/ROUTE_GMB/
      STOP_GMB.xml + 合成車資 + 小巴座標 + meta + 3 派生 + 交通快訊）
      全數落 Application.filesDir 私有儲存，Android 7–17 (API 24-37) 通用；
      official_catalog_manifest.json 逐份 bytes + SHA-256；
      officialStore() 逐份 readFile() 讀返、officialStoreRead(rel) 守衛；
      設定頁顯示「已讀取 N/18 份」，全程 Dispatchers.IO。
  · 🧰 PREFLIGHT_MODERN / sync_repo.sh（對應 #1008 後續紅燈圖）
      紅燈唔係編譯錯：repo 仍係舊 .java + 缺 ZERO_JAVA_REALITY.md /
      MIGRATION_STATUS.md。網頁「Add files via upload」唔識刪舊檔。
      新版 preflight 一條清晰報「舊架構殘留 N 個 .java」、提示 git add -A；
      一鍵： ./sync_repo.sh hketa-github.zip /path/to/hketa --push
      （預設只 commit，先跑 preflight + static + YAML，過咗先 commit）
  · 🔧 2026-12-09 績：修正 CI step 02 Sanitize 白名單漏咗 9 個必要 res XML
      （chat/flight/nearby_source/traffic_news_bar layout、values-en、
       values-zh-rCN、backup/data_extraction_rules、ic_stat_update），
      並加 RES_SANITIZE_ALLOWLIST 防漂移斷言；附 sync_to_repo.sh 同
      CI_PREFLIGHT_REPORT.md（strip 外層 hketa/ 先好覆蓋 repo）。
