HK ETA — 修復 `:app:compileReleaseKotlin` 6 個 `Unresolved reference`
=====================================================================
【你個 build-release.log 講乜】
  Welcome to Gradle 9.8.2!            ← Gradle + AGP 9.5.3 + 內置 Kotlin 全部載入 ✅
  > Task :app:checkReleaseAarMetadata  ← 30 個 AAR 已過 ✅
  > Task :app:compileReleaseKotlin
  e: .../NavGlass.kt:320:33 Unresolved reference 'MaterialProbe'
  e: .../NavGlass.kt:328:15 Unresolved reference 'powerSave'
  e: .../NavGlass.kt:328:43 Unresolved reference 'backdropEffect'
  e: .../NavGlass.kt:329:15 Unresolved reference 'oemValue'
  e: .../NavGlass.kt:329:42 Unresolved reference 'oemKey'
  e: .../NavGlass.kt:329:62 Unresolved reference 'source'
  BUILD FAILED in 1m 21s / 21 actionable tasks: 21 executed

  好消息：呢個 run 已經行到真正 Kotlin 編譯，前面五段 CI 問題
  （SDK 平台 / 37.2 對應 / AAR metadata / 9.6.0 preview / KGP plugin）
  全部清乾淨。**剩低呢一個，係真 source code typo。**

【根因：一個 owner 寫錯，連帶 6 個 error】
  `NavGlassCompat.kt` 同一個檔案有兩個 object：
    :39   object NavGlassCompat { ... :235 data class MaterialProbe(...) ... }
    :329  object NavGlassMaterial { ... resolve(...) ... }
  `MaterialProbe` 係 **NavGlassCompat** 嘅 nested data class，
  唔係 NavGlassMaterial 嘅成員。

  上一輪「大屏效能 P0 精確簽名去重」加 `glassKey()` 時，我將參數寫成
      probe: NavGlassMaterial.MaterialProbe     ← 錯
  應該係
      probe: NavGlassCompat.MaterialProbe       ← 啱

  Kotlin 解析唔到 `NavGlassMaterial.MaterialProbe` 呢個 type，
  於是 `probe` 變成 error type，之後 `probe.powerSave` /
  `probe.backdropEffect` / `probe.oemValue` / `probe.oemKey` /
  `probe.source` 五個 member access 全部連帶 unresolved —— 所以
  **6 個 error 其實只係一行**。`NavGlass.kt:349` 個 call site
  `NavGlassCompat.materialProbe(activity)` 回傳嘅就係正確型別，
  改返 owner 即刻匹配。

【如實認低】
  上一輪 static 只斷言 `private fun glassKey(` 存在、
  `lastGlassKeys` 去重邏輯喺度，**冇查參數型別嘅作用域**；
  我又冇 `kotlinc` 可用，所以一路報「462 條 0 FAIL」但真 CI 爆。
  呢個係我嘅盲點，今輪補咗四重對照。

【改咗 5 個同名檔、0 新增檔、0 改其他功能碼】
  1) app/src/main/java/hk/eta/app/ui/NavGlass.kt
     :320 `NavGlassMaterial.MaterialProbe` → `NavGlassCompat.MaterialProbe`
     ＋ 5 行註釋講清楚兩個 object 嘅邊界。其餘 `glassKey` body、
     `lastGlassKeys` 去重、`NavGlassMaterial.resolve(...)` 全部唔郁。
  2) scripts/check_api_fields.py（仍 **462 條**，改寫現有兩條）
     - LARGE_SCREEN_PERF 斷言加：正確 owner、call site、5 個 `probe.*`
       field，並反向禁止 `NavGlassMaterial.MaterialProbe`
     - CN_ADVANCED_MATERIAL 斷言加：`data class MaterialProbe(` 必須
       落喺 `object NavGlassCompat {` 之後、`object NavGlassMaterial {`
       之前；5 個 field 宣告全部存在
     - 加精確 hint，還原錯 owner 時 FAIL 行直接點名
       `CN_ADVANCED_MATERIAL_SCOPE`
  3) scripts/preflight.py ＋ 4) workflow inline preflight
     各加 1 條 `probe: NavGlassCompat.MaterialProbe` drift needle
     （144 必要檔數不變）
  5) RELEASE_NOTES_v1.0.4.md 中英 4 條改寫
     「五段 CI → **六段**」，如實補上 compileReleaseKotlin 呢一段；
     bullets 仍 84:84、5 章 / 5 日期 / 13 組全對稱。

  ⚠️ README、build.gradle.kts、gradle.properties、wrapper、
     簽章鏈、`1.0.4/5`、res、色盤、其他 Kotlin/Java 一個都冇郁。

【本機對照（唔係 kotlinc）】
  - 靜態作用域對照：`MaterialProbe` 定義 owner = NavGlassCompat，
    `glassKey` 參數 owner = NavGlassCompat，call site 回傳同型，
    用到嘅 5 個 field 全部喺 data class 宣告入面 ✅
  - 還原上一輪錯 owner → 重現 **6 個** unresolved（MaterialProbe
    ＋ 5 個 field），同你個 log 逐個對應 ✅
  - 還原態：preflight + static 都 rc=1 並點名
    `CN_ADVANCED_MATERIAL_SCOPE`；覆蓋修正版 → 全綠 ✅
  - 三閘：preflight 144 檔 / static **462 條 0 FAIL** / inline
    preflight ＋ `yaml.safe_load`；全部 Kotlin 括號平衡
  - CI install+verify 真實 shell 6 情境、Gradle 9.8.2 checksum
    match/mismatch 兩情境全過
  - 5 份 Release 說明中英全對稱；ECJ 84 class + 10 harness 全綠

【⚠️ 如實限制】
  呢邊依然冇 `kotlinc` / Android SDK / Gradle / 真機：
  **未真跑 `compileReleaseKotlin`、未交付 APK、未打 tag、未代 push**。
  以上係「符號 + 作用域對照」同真 CI shell 邏輯嘅實測，唔係
  Kotlin compiler 實跑。今次改動只係一個型別名，風險極低，但最終
  仍要 GitHub runner 行一次 `assembleRelease` 先算數。
  若仲有第二個 `e: file:`，貼嗰行即可。
  `#1008`（`65369b3`、11-17、17s）係舊 run、要 Sign in 先睇到 logs；
  三條 annotation 全部係 warning，唔係失敗原因。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Fix MaterialProbe owner in glassKey" \
    && git push origin main
  # 或只覆蓋 5 檔：
  unzip -o hketa-materialprobe-scope-fix.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
