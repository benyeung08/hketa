HK ETA — 修復 `Plugin [id: 'com.android.application', version: '9.6.0'] was not found`
===========================================================================================
【你個 log 講乜】
  Welcome to Gradle 9.8.2!  ← Gradle 升級成功 ✅
  FAILURE: Build failed with an exception.
  * Where: Build file '.../build.gradle.kts' line: 1
  * What went wrong:
    Plugin [id: 'com.android.application', version: '9.6.0', apply: false]
    was not found in any of the following sources:
      - Gradle Core Plugins
      - Included Builds
      - Plugin Repositories (could not resolve plugin artifact
        'com.android.application:com.android.application.gradle.plugin:9.6.0')
    Searched in the following repositories:
      Google / MavenRepo / Gradle Central Plugin Repository
  BUILD FAILED in 12s

【根因：唔係 repo 設定錯，係 9.6.0 根本未出穩定版】
  log 已經列出 Google、MavenRepo、Gradle Central Plugin Repository
  三個來源都搜過 → `settings.gradle.kts` 嘅
  `pluginManagement { google(); mavenCentral(); gradlePluginPortal() }`
  係啱嘅，**唔使加 repo、唔使改 settings**。
  真正原因：**AGP 9.6.0 只喺官方 `agp-preview` 頁以 alpha 形式出現**
  （9.6.0-alpha03 / -alpha04 / -alpha06，跟 Android Studio Stingray
  Canary 出），Google Maven 從未發佈
  `com.android.application.gradle.plugin:9.6.0` 呢個穩定 plugin marker，
  所以 Gradle 9.8.2 喺 configuration 階段 12 秒就 fail。
  上一輪我引用咗 9.6.0 compatibility table（寫「最高 API 37、
  Gradle 9.8.2、Build Tools 37.0.0」）但**冇分清楚佢係 preview**，
  呢個係我嘅錯，已如實更正。

【最終改用：穩定線最新 patch AGP 9.5.3】
  官方「關於 Android Gradle 插件」頁範例用 `version "9.5.0"`；
  Android Studio Rabbit 2 Patch 3 官方 release notes 列明
  「Released together with: Android Gradle Plugin 9.5.3」。
  9.5 嘅官方 compatibility table 一樣寫：
    - 最高支援 **API 37**（compileSdk / targetSdk 37 原生認得）
    - 最低 Gradle **9.6.0**（我哋用緊 9.8.2，OK；
      AGP 9.5.0-alpha09 亦修咗 Gradle 9.8 嘅 setVisible deprecation）
    - JDK 17、SDK Build Tools **36.0.0**（唔係 37.0.0，
      37.0.0 係 9.6 preview 嘅默認值）
  所以 **Android 7–17（minSdk 24 → targetSdk 37）全部照舊**，
  只係把 plugin 版本由「唔存在嘅 9.6.0」改成「已發佈嘅 9.5.3」。

【最終版本矩陣】
  AGP 9.5.3 | KGP 2.4.20 | Gradle 9.8.2 | JDK 17
  compileSdk 37 | targetSdk 37 | minSdk 24
  SDK Build Tools 36.0.0 | platform android-37（由 37.2 對應）
  versionName 1.0.4 / versionCode 5 / 簽章鏈 / 官方端點 全部不變

【改咗 8 個同名檔，0 新增檔】
  build.gradle.kts                 9.6.0 → 9.5.3 ＋ preview 說明
  app/build.gradle.kts             註釋同步（compileSdk/targetSdk/minSdk 唔郁）
  gradle.properties                 AGP_9_5_API_37 token
  .github/workflows/build-apk.yml   兩處 install/verify：Build Tools
                                   37.0.0 → 36.0.0、apksigner/aapt 路徑、
                                   inline drift needle 全部同步
  scripts/check_api_fields.py      462 條 static：AGP 9.5.3 反向斷言
                                   （唔准再宣告 9.6.0）＋
                                   pluginManagement google() 防呆
  scripts/preflight.py             needle 9.5.3 / 36.0.0
  README.md                        中英版本行、工具鏈行、目錄樹
  RELEASE_NOTES_v1.0.4.md          中英 12 條如實更正（三段 → 四段 CI）
  ⚠️ gradle-wrapper.properties 冇改（Gradle 仍 9.8.2，SHA 仍
     21bd5da2…）；功能碼／res／色盤／簽章鏈一行都冇郁；
     v1.0.0～v1.0.3 歷史說明保留當時 AGP 8.5.2 / SDK 34 數字。

【萬一 9.5.3 marker 喺你個 runner 仍搵唔到】
  官方 about-agp 範例用 **9.5.0**，把 `build.gradle.kts` 同
  `scripts/check_api_fields.py` / `scripts/preflight.py` 嘅
  `9.5.3` 全改成 `9.5.0` 即可（9.5.0 係 2026-10 正式穩定版）。
  唔好改返 9.6.0，亦唔好加 `maven { url = "https://androidx.dev/..." }`
  去硬食 alpha —— 正式 Release 唔應該用 preview toolchain。

【本機即時對應】
  # build.gradle.kts:  version "9.5.3"
  sdkmanager --sdk_root="$ANDROID_HOME" "platforms;android-37" \
             "build-tools;36.0.0" "platform-tools"
  ./gradlew assembleRelease

【驗證（本機真實執行）】
  - 三閘：preflight 144 檔 / static **462 條 0 FAIL** / inline preflight
    ＋ `yaml.safe_load` 全綠
  - CI install+verify 真實 shell **6 情境**：官方 ID / 只有 .0 /
    要下載 37.2 /【實測】已預裝 37.2+beta 零下載 / 只淨 beta /
    乜都冇 → 全部如實 PASS 或 fail-fast（Build Tools 已改 36.0.0）
  - Gradle 9.8.2 checksum step match / mismatch 兩情境真跑 ✅
  - 5 份 Release 說明中英全對稱（v1.0.4：5 章 / 5 日期 / 13 組 /
    84 條）；README 中英 132:132
  - drift：還原上一輪 9.6.0 / Build Tools 37.0.0 → 兩份 preflight
    同 static 都 rc=1 點名 9.5.3 / 36.0.0；覆蓋本包 8 檔 → 全綠
  - ECJ 84 class + 10 harness 全綠（功能碼 0 改）

【⚠️ 如實限制】
  呢邊冇 Android SDK / Gradle / kotlinc / 真機，**未真跑
  `assembleRelease`、未交付 APK、未打 tag、未代 push**。
  另外三項未經真 build 驗證：
    1. KGP 2.4.20 嘅舊 `kotlinOptions { jvmTarget = "17" }` DSL
    2. AGP 9.5 內置 Kotlin 同 `org.jetbrains.kotlin.android` 並存
    3. 各 androidx 依賴合併後嘅 minSdk 是否仍 ≤24
  任何一項爆 `e: file:` / `What went wrong`，貼 CI log 嗰幾行即可。
  `#1008`（`65369b3`、11-17、17s）係舊 run、要 Sign in 先睇到 logs；
  三條 annotation 全部係 warning，唔係失敗原因。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "AGP 9.5.3: fix 9.6.0 plugin-not-found" \
    && git push origin main
  # 或只覆蓋 8 檔：
  unzip -o hketa-agp953-plugin-fix.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
