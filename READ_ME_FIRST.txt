HK ETA — HKETA_NATIVE BATCH 4 完整包（2026-12-06）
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
