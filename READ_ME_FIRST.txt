HK ETA — AGP 升級到正式支援 Android 7–17（API 24 → 37）
===========================================================
【你嘅最終口徑】
  「agp版本升到支持android 7-17的agp版本」
  = minSdk 24（Android 7.0）保持不變，
    compileSdk / targetSdk 37（Android 17 / API 37）要被 AGP 原生認得。
  ⚠️ 中斷前做到一半嘅版本係 Android **8**–17（minSdk 26），
     呢個包已全部改返 **7–17（minSdk 24）**，連註釋／checker／
     Release 說明／兩份 preflight needle 都統一。

【揀咗邊個 AGP】
  **AGP 9.6.0**（官方 Android Developers compatibility table：
  「Android Gradle 插件 9.6 支援嘅最高 API 級別為 API 級別 37」）。
  同頁列明最低／默認：**Gradle 9.8.2**、**SDK Build Tools 37.0.0**、
  **JDK 17**；KGP 內置默認 **2.4.20**，支援範圍 2.2.10+。
  另一邊 AGP 9.1/9.2/9.3/9.4/9.5 都寫最高 API 37，但 Gradle 要求
  分別係 9.3.1 / 9.4.1 / 9.5.0 / 9.6.0 / 9.6.0 —— 揀 9.6.0 係
  「最高 API 37 + 最新穩定 toolchain」嘅一組，唔係勉強最低標。
  minSdk 下限：AGP 9.x 冇強制下限高過 21（AGP 9.0.1 config-phase
  實測），24 由 app 自己 declare，Android 7.0 仍可安裝。

【最終版本矩陣】
  compileSdk = 37        targetSdk = 37        minSdk = 24
  AGP 9.6.0              KGP 2.4.20            Gradle 9.8.2
  JDK 17                 Build Tools 37.0.0    SDK platform android-37
  versionName 1.0.4 / versionCode 5 / 簽章鏈 / 官方端點 全部不變

【點解唔再需要上一輪嘅 compileSdk 34 權宜版】
  AGP 8.5.2 內置最高已知 API = 34，compileSdk 37 會被當未知 preview
  （apiLevel -1），`:app:checkReleaseAarMetadata` 30 個 AAR 全部誤判。
  AGP 9.6.0 原生認得 37 → 30 個依賴（最高 minCompileSdk 34）正常通過，
  **唔關檢查、唔降依賴、唔降 compileSdk、唔降 minSdk**。
  舊 `android.suppressUnsupportedCompileSdk` 設定連名都移除。

【CI 改動（main build + backfill 兩處）】
  - `platforms;android-37` 由 optional 變回 **硬性必需**；
    沿用上一輪實測：runner 預裝 `android-37.2` + 三個 beta，
    `find37()` 動態對應任何穩定 37.x、跳過 beta，cp -a 成真正
    `android-37/`，正規化 package.xml path + ApiLevel=37
  - `build-tools;37.0.0` 安裝；apksigner / aapt 路徑同步
  - Gradle 8.7 → **9.8.2**，硬編官方 release-checksums 頁嘅
    Binary-only (-bin) ZIP SHA-256：
    21bd5da2de49b642904077f38c0efdc7778e92b3ed0889392dca61b97e389607
    （留意：9.6.0 嘅 SHA 係另一個值，唔好撈亂）
  - wrapper 亦加 `distributionSha256Sum` 同一個值
  - verify step 硬性驗 android.jar / ApiLevel=37 / package.xml /
    apksigner+aapt，兩重 fail-fast

【改咗 11 個檔（全部同名覆蓋，0 新增檔）】
  build.gradle.kts / app/build.gradle.kts / gradle.properties /
  gradle-wrapper.properties / build-apk.yml /
  check_api_fields.py / preflight.py / README.md /
  RELEASE_NOTES_v1.0.4.md / LocationHelper.kt / LocationTracker.kt
  後兩個只係註釋 minSdk 26 → 24，功能碼一行冇郁。
  v1.0.0～v1.0.3 歷史說明保留當時 AGP 8.5.2 / SDK 34 數字（正確）。

【本機即時對應】
  sdkmanager --sdk_root="$ANDROID_HOME" "platforms;android-37" \
             "build-tools;37.0.0" "platform-tools"
  ./gradlew wrapper --gradle-version 9.8.2
  ./gradlew assembleRelease
  # runner 只有 37.2 嘅話：cp -a platforms/android-37.2 platforms/android-37
  # 並改 source.properties -> AndroidVersion.ApiLevel=37

【驗證（本機真實執行）】
  - 三閘：preflight 144 檔 / static **462 條 0 FAIL** / inline preflight
    + `yaml.safe_load` 全綠
  - CI shell **6 情境**真跑 install+verify：官方 ID / 只有 .0 /
    要下載 37.2 /【實測】已預裝 37.2+beta 零下載 / 只淨 beta /
    乜都冇 → 全部如實 PASS 或 fail-fast
  - Gradle 9.8.2 checksum step 兩情境（match / mismatch）真跑 ✅
  - 5 份 Release 說明中英全對稱（v1.0.4：5 章 / 5 日期 / 13 組 /
    84 條）；README 中英 132:132
  - drift A：還原 AGP 8.5.2 / compileSdk 34 → 兩份 preflight rc=1
    點名 AGP 9.6.0 / Gradle 9.8.2 / compileSdk 37 / Build Tools 37.0.0
  - drift B：最終版但 minSdk 26 / ANDROID_8_TO_17 → rc=1
    點名「唔支援 Android 7」＋「未標明 Android 7–17」
  - ECJ 84 class + 10 harness 全綠

【⚠️ 如實限制】
  呢邊冇 Android SDK / Gradle / kotlinc / 真機：**未真跑
  `assembleRelease`、未交付 APK、未打 tag、未代 push**。
  升到 AGP 9.x + KGP 2.4.20 有幾個未經真 build 驗證嘅位：
    1. `kotlinOptions { jvmTarget = "17" }` 屬舊 DSL，KGP 2.4 可能
       只出 deprecation warning，亦可能要改 `compilerOptions`
    2. AGP 9.6 有內置 Kotlin，同時宣告 `org.jetbrains.kotlin.android`
       2.4.20 官方講會自動對齊，但並存未實測
    3. 各 androidx 依賴合併後嘅 minSdk 是否仍 ≤24 未驗
    4. Gradle 9.8.2 對 repo 內其他 plugin / 自訂 script 相容未驗
  任何一項爆 `e: file:` / `What went wrong`，貼 CI log 嗰幾行即可。
  你貼嘅 `#1008`（`65369b3`、11-17、17s、2 warnings + 1 notice）
  係舊 run、要 Sign in 先睇到 logs；三條 annotation 全部係 warning，
  唔係失敗原因，同本輪無關。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "AGP 9.6.0: full Android 7-17 support" \
    && git push origin main
  # 或只覆蓋 11 檔：
  unzip -o hketa-agp96-android7-17.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
