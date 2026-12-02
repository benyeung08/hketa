HK ETA — 修復 `org.jetbrains.kotlin.android plugin is no longer required since AGP 9.0`
========================================================================================
【你個 log 講乜】
  Welcome to Gradle 9.8.2!  ← Gradle + AGP 9.5.3 都已經成功載入 ✅
  FAILURE: Build failed with an exception.
  * Where: Build file '.../app/build.gradle.kts' line: 1
  * What went wrong:
    An exception occurred applying plugin request [id: 'org.jetbrains.kotlin.android']
    > Failed to apply plugin 'org.jetbrains.kotlin.android'.
    > ⛔ Failed to apply plugin 'org.jetbrains.kotlin.android'
      The 'org.jetbrains.kotlin.android' plugin is no longer required for
      Kotlin support since AGP 9.0.
      Solution: Remove the 'org.jetbrains.kotlin.android' plugin from this
      project's build file: app/build.gradle.kts.
      See https://kotl.in/gradle/agp-built-in-kotlin
  BUILD FAILED in 36s

【根因：AGP 9 內置 Kotlin，唔係版本／repo／權限問題】
  官方「遷移到內置 Kotlin」頁：AGP **9.0 起默認啟用 built-in Kotlin**，
  AGP 自己帶 runtime KGP（9.0–9.5 係 **2.2.10**，9.6 preview 先轉
  2.4.20），並自動註冊 `kotlin` extension。再 apply
  `org.jetbrains.kotlin.android` 會同佢爭同一個 extension，
  Gradle configuration 階段直接 fail。官方 Solution 寫得好清楚：
  **由 module 同 top-level build file 移除呢個 plugin**。
  上一輪我已經列「AGP 9.5 內置 Kotlin 同 kotlin-android 並存未經真
  build 驗證」做風險，呢次真 CI 證實咗，而家如實修正。

【今輪做咗乜（8 個同名檔、0 新增檔、0 改功能碼）】
  1) build.gradle.kts（root）
     移除 `id("org.jetbrains.kotlin.android") version "2.4.20" apply false`
     → 唔再宣告任何 KGP plugin／版本，由 AGP 9.5.3 自帶 KGP 2.2.10
  2) app/build.gradle.kts
     移除 `id("org.jetbrains.kotlin.android")`
     移除 `kotlinOptions { jvmTarget = "17" }` ← 呢個 DSL 係由
     kotlin-android plugin 提供，內置 Kotlin 下會 `Unresolved reference`
     保留 `compileOptions { source/targetCompatibility = VERSION_17 }`
     → 官方講內置 Kotlin 嘅 JVM target 默認就係 targetCompatibility，
       所以唔使補任何 Kotlin compiler DSL、唔使加 import、唔使新 extension
  3) gradle.properties：註釋同步；**刻意唔加**
     `android.builtInKotlin=false`（臨時 opt-out，AGP 10 會移除）
  4) .github/workflows/build-apk.yml：inline preflight 加 2 條 needle
  5) scripts/check_api_fields.py：462 條 static 中嘅 KGP 斷言改做
     「內置 Kotlin」反向斷言（唔准再有 plugin id／舊 jvmTarget DSL，
     要留住 VERSION_17 同 AGP_9_5_BUILTIN_KOTLIN token）
  6) scripts/preflight.py：加 2 條 needle
  7) README.md：中英 6 行（Kotlin 2.4.20 → 2.2.10 內置、工具鏈、
     目錄樹、遷移警告）
  8) RELEASE_NOTES_v1.0.4.md：中英 8 條如實更正（四段 CI → **五段**）

【最終版本矩陣（其餘全部不變）】
  AGP **9.5.3** | **內置 Kotlin / runtime KGP 2.2.10** | Gradle **9.8.2**
  JDK 17 | compileSdk 37 | targetSdk 37 | minSdk 24
  SDK Build Tools **36.0.0** | platform android-37（由 37.2 對應）
  versionName 1.0.4 / versionCode 5 / 簽章鏈 / 官方端點 / 功能碼
  / res / 色盤 / gradle-wrapper.properties（SHA 21bd5da2…）全部不變

【如實更正上一輪】
  上一輪寫「KGP 2.4.20」係跟咗 **AGP 9.6 preview** 嘅默認值；
  對已發佈穩定版 **9.5.3** 嚟講，內置 runtime KGP 係 **2.2.10**。
  2.4.20 唔係錯版本，但唔屬於呢個 toolchain，已全部改返。

【萬一之後再爆 `Unresolved reference: kotlin` / compilerOptions】
  官方遷移頁第 3 步係把 `android.kotlinOptions{}` 搬到 top-level
  `kotlin { compilerOptions { jvmTarget.set(JvmTarget.JVM_17) } }`。
  本 App 唔使行呢步：冇任何自訂 compiler options，
  `compileOptions.VERSION_17` 已經覆蓋 JVM target。
  若第三方 plugin 硬食 `kotlin {}` extension 先至考慮加，
  屆時貼 log 嗰幾行即可。

【本機即時對應】
  # build.gradle.kts（root）：只留 com.android.application 9.5.3
  # app/build.gradle.kts：只留 com.android.application，刪 kotlinOptions
  sdkmanager --sdk_root="$ANDROID_HOME" "platforms;android-37" \
             "build-tools;36.0.0" "platform-tools"
  ./gradlew assembleRelease

【驗證（本機真實執行）】
  - 三閘：preflight 144 檔 / static **462 條 0 FAIL** / inline preflight
    ＋ `yaml.safe_load` 全綠
  - 靜態對照重現 log 條件：root/app 都冇 KGP plugin id、app 冇舊
    jvmTarget DSL、有 VERSION_17、有內置 Kotlin token ✅
  - CI install+verify 真實 shell **6 情境**：官方 ID / 只有 .0 /
    要下載 37.2 / 已預裝 37.2+beta 零下載 / 只淨 beta / 乜都冇
    → 全部如實 PASS 或 fail-fast
  - Gradle 9.8.2 checksum step match / mismatch 兩情境真跑 ✅
  - 5 份 Release 說明中英全對稱（v1.0.4：5 章 / 5 日期 / 13 組 /
    84 條）；README 中英 132:132
  - drift：還原上一輪（仍有 KGP plugin）→ 兩份 preflight、inline、
    static 都 rc=1 點名內置 Kotlin；覆蓋本包 8 檔 → 全綠
  - ECJ 84 class + 10 harness 全綠（功能碼 0 改）

【⚠️ 如實限制】
  呢邊冇 Android SDK / Gradle / kotlinc / 真機，**未真跑
  `assembleRelease`、未交付 APK、未打 tag、未代 push**。
  兩項未經真 build 驗證：
    1. 內置 KGP 2.2.10 對 Gradle 9.8.2 嘅相容（官方 fully-supported
       表最高只到 Gradle 8.14，可能只出 deprecation warning）
    2. 各 androidx 依賴合併後嘅 minSdk 是否仍 ≤24
  如果 CI 再報 `e: file:` / `What went wrong`，貼嗰幾行即可。
  `#1008`（`65369b3`、11-17、17s）係舊 run、要 Sign in 先睇到 logs；
  三條 annotation 全部係 warning，唔係失敗原因。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "AGP 9.5.3 built-in Kotlin: drop kotlin-android plugin" \
    && git push origin main
  # 或只覆蓋 8 檔：
  unzip -o hketa-builtin-kotlin-fix.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
