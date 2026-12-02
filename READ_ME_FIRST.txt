HK ETA — 修復「Verify Android 37 platform is usable by AGP」1s / exit code 1
==========================================================================
【你張圖講咗乜】
  Step「Verify Android 37 platform is usable by AGP」紅色 ❌、1s
  --list_installed 列出：
    platforms;android-37.2                 -> platforms/android-37.2
    platforms;android-37.2-beta1 / -beta2 / -beta3
  Exit code 1。

【好消息：上一輪加嘅 fail-fast step 做啱咗】
  佢 1 秒就擋低（唔使再等 Gradle 1m1s），而且印出咗真正原因畀我哋睇：
  呢個 runner 嘅 SDK repo 對 API 37 用 **37.x minor 包名**
  （穩定版 `android-37.2` + 三個 beta），**根本冇**
  `platforms;android-37` 亦冇 `platforms;android-37.0`。
  上一輪個 install step 硬試呢兩個 ID → 冇落地 → verify 如實爆炸。
  換句話：唔係驗證太嚴，係安裝邏輯仍未覆蓋 37.2。

【本輪最終改法（main build + backfill 兩處）】
  - `find37()`：優先探測已預裝嘅 `android-37.2 / 37.1 / 37.0`，
    再掃任何 `android-37*`，**跳過 `*beta*`**，避開 `android-37` 自己
  - 圖中情況直接 `cp -a android-37.2 → android-37/`，**零下載**
  - 冇預裝先 `--sdk_root` 逐個試 `platforms;android-37` → `37.2` → `37.1` → `37.0`
  - `materialise()` 同 step 末尾都正規化：
      package.xml  path  -> platforms;android-37
      source.properties -> AndroidVersion.ApiLevel=37
    （37.2 嘅 `=37.2` 會被改成 `=37`，AGP 8.5.2 先認）
  - 繼續用**真正目錄**而非 symlink；`build-tools;34.0.0` 不變
  - install step 自己都 fail-fast（搵唔到即 `::error::` + 列已裝平台），
    verify step 做第二重保險，唔會再單獨見到佢 1s 紅燈

【改咗 5 個檔（同名覆蓋，0 新增檔）】
  .github/workflows/build-apk.yml   兩處 install + inline drift needle
  scripts/check_api_fields.py       SDK 斷言改為「任何穩定 37.x」(462 條 / 0 FAIL)
  scripts/preflight.py              +1 條 37.2 drift needle
  README.md                         中英工具鏈要求改為實測 37.2
  RELEASE_NOTES_v1.0.4.md           ⑦ 與已知限制如實記錄兩次 CI 實測
  ⚠️ app/build.gradle.kts、gradle.properties、任何 Java/Kotlin/res 冇郁；
     版本仍 `1.0.4` / `5`，RELEASE_VERSION_GATE 不變。
  ⚠️ 請用**呢個包**，唔好再用上一輪 `hketa-android37-sdk-fix.zip`
     （嗰個只識 `.0`，喺呢個 runner 仍會被 verify 擋低）。

【本機即時對應（如果你自己有 SDK）】
  export ANDROID_HOME=/path/to/Android/sdk
  P="$ANDROID_HOME/platforms"
  # runner 已經有 37.2 嘅話，唔使下載：
  rm -rf "$P/android-37"
  cp -a "$P/android-37.2" "$P/android-37"
  sed -i 's/platforms;android-37[.0-9]*/platforms;android-37/g' "$P/android-37/package.xml"
  sed -i 's/^AndroidVersion\.ApiLevel=37[.0-9]*/AndroidVersion.ApiLevel=37/' \
        "$P/android-37/source.properties"
  ls -l "$P/android-37/android.jar" && ./gradlew assembleRelease
  # 若果完全冇 37.x 先裝：
  sdkmanager --sdk_root="$ANDROID_HOME" "platforms;android-37.2" \
             "build-tools;34.0.0" "platform-tools"

【驗證（本機真實執行）】
  用 stub sdkmanager 真跑新 CI shell **6 情境**：
    A 官方 `platforms;android-37`            -> PASS
    B 只有 `android-37.0`                    -> PASS
    F 要下載 `android-37.2`                  -> PASS
    E 【圖中現實】已預裝 37.2 + beta1~3      -> PASS（零下載、跳過 beta）
    E2 只淨 beta                             -> FAIL（如實跳過、fail-fast）
    C 乜都冇                                 -> FAIL（install step 即刻 ::error::）
  每個 PASS 都檢查 `android-37/` 係真目錄、`ApiLevel=37`、
  `package.xml` 無 beta 殘留。
  preflight 144 檔 / static 462 條 0 FAIL / inline preflight / YAML /
  5 份說明中英全對稱（v1.0.4 仍 5 章 5 日期 13 組 84 條）/
  drift：還原上一輪 workflow -> 兩份 preflight rc=1 點名 android-37.2；
         覆蓋本輪 5 檔 -> 三閘全綠 /
  ECJ 84 class + 10 harness 全綠（功能碼 0 改，覆核）
  ⚠️ 呢邊依然冇 Android SDK / Gradle / 真機：未真跑 assembleRelease、
     未交付 APK、未打 tag、未代 push。以上係 CI shell 邏輯嘅真實模擬，
     實際仍要 GitHub runner 行一次先算數。

【做法】
  unzip -o hketa-android37-37x-fix.zip -d <repo 根目錄>
  cd <repo 根目錄>
  git add .github/workflows/build-apk.yml scripts/check_api_fields.py \
          scripts/preflight.py README.md RELEASE_NOTES_v1.0.4.md
  git commit -m "Fix CI: map preinstalled android-37.2 to AGP android-37" && git push origin main
  # 或全量：unzip -o hketa-github.zip && cd hketa && git add . && ...
