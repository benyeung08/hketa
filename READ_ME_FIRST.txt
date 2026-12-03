HK ETA — 今日（2026-12-03）v1.0.4 應用版本與 Release 中英雙語說明
================================================================
【一句結論】
  `RELEASE_NOTES_v1.0.4.md` 已更新到**今日 2026-12-03**：新增第 6 段
  `#### 📅 2026-12-03（今日）` 日期分組、補上「今日應用版本狀態」、
  把今日三輪改动由錯放嘅 11-28 分組移返今日分組。
  **應用版本冇再 bump，仍係 `v1.0.4`／`5`**；今日只動說明／README／
  CI needle，冇改功能碼、冇重新編譯 APK、冇打 tag、冇代 push。

────────────────────────────────
【📌 今日應用版本狀態（可直接引用）】
────────────────────────────────
  versionName            1.0.4
  versionCode            5
  applicationId          hk.eta.app
  支援範圍               Android 7.0–17（minSdk 24 → targetSdk 37 / API 37）
  compileSdk             37（API 37）
  AGP                    9.5.3（穩定線；9.6.0 只係 preview alpha）
  Gradle                 9.8.2（wrapper 釘官方 SHA-256）
  Kotlin                 KGP 2.2.10（AGP 9.5.3 內置，唔再 apply 舊 plugin）
  JDK / Build Tools      JDK 17 / 36.0.0
  簽章指紋               FE:7B:35:E1…20:02:57
  Release 閘門           RELEASE_VERSION_GATE 仍指向 `v1.0.4`
  正式 APK               `hketa-v1.0.4-release.apk`（要 CI 重新組裝）

  ⚠️ **改說明唔等於改 APK**：正式 Release 要由呢份 source 由 CI
  重新 `assembleRelease` 並過版本閘門，唔會用舊 1.0.3 APK 冒充。

────────────────────────────────
【📋 Release 說明點用】
────────────────────────────────
  1) 直接貼：打開 `RELEASE_BODY_v1.0.4_2026-12-03.md`（同 repo 內
     `RELEASE_NOTES_v1.0.4.md` **byte 一致**），全選複製 → GitHub
     Release 描述框貼上即可。中英雙語同一份檔，唔使分兩次。
  2) CI 自動：workflow 仍係
     `cp "RELEASE_NOTES_${TAG}.md" RELEASE_BODY.md`，
     打 `v1.0.4` tag 就會自動用呢份做 Release body。
  3) 唔使新增檔、唔使重新上載成個 repo：只覆蓋 5 個同名檔就得。

────────────────────────────────
【🆕 今日分組收錄咩（中英各 4 條）】
────────────────────────────────
  ① **⚡ 效能 P0（PERF_ETA_REFRESH_SERIAL）**：`etaRefreshJob` 串行化
     ETA 更新鏈（30s tick 由同時 3 輪 → 1 輪）、`PAYLOAD_PREDICTION`
     只更新兩行數字（−80% View 寫入）、`tripsCacheKey` 記憶化＋刪重複
     `renderFooter()`、`distinctBy` 去重保原 rank、CTB timeout 8s→18s。
  ② **📍 開 App 初次自動定位亦改後台（AUTO_LOCATE_INITIAL_BACKGROUND）**：
     三個 main 入口刪第二條 IO 定位鏈，統一由 Tracker 嘅背景
     HandlerThread 發初次 fix；前台只經 LiveData 顯示車站。
  ③ **🧭 附近卡同方向（NEARBY_CARD_SAME_DIRECTION）**：修正
     「936 往 銅鑼灣(棉花路)」撳入去變成「936 往 石圍角」嘅 180° 反向；
     22 組決策情境全過。
  ④ **📌 今日應用版本狀態（TODAY_VERSION_STATUS）**：上面個表，
     並如實寫明「只更新說明、APK 待 CI」。

  同時修正一個結構錯位：上一輪呢三條 bullets 被 `insert_after` 插咗喺
  **11-28** 日期分組下面，今日先移返 12-03 分組。

────────────────────────────────
【📐 中英對稱（今日版）】
────────────────────────────────
  5 章 / 5 章｜**6 段 `#### 📅` 日期分組 / 6 段**｜13 組標題 / 13 組
  **88 bullets / 88 bullets**｜範圍句：
    收錄範圍：2026-11-27（v1.0.3 之後）至今日（2026-12-03）
    Scope: 2026-11-27 (after v1.0.3) through today (2026-12-03)
  標題：`2026-11-27 → 今日 2026-12-03` / `→ today 2026-12-03`
  12-02 分組由「（最新）」改為普通日期；v1.0.3 交接（12-02）屬歷史，
  **舊檔一個字都冇郁**。

────────────────────────────────
【改咗 5 個同名檔、0 新增 repo 檔】
────────────────────────────────
  1) RELEASE_NOTES_v1.0.4.md — 範圍句／標題／12-02 標記／新增今日分組／
     移動 3 條 bullets／加版本狀態／「5 段」→「6 段」／補 PERF token
  2) README.md — 現行說明日期改今日、中英各 +1 條「今日版本狀態」
     （132:132 → **133:133**）
  3) scripts/check_api_fields.py — 改寫現有斷言（仍 **462 條**）：
     日期分組 5→6、加 `2026-12-03`／`TODAY_VERSION_STATUS`／
     四個今日 token、範圍句同步、preflight/workflow needle 同步
  4) scripts/preflight.py ＋ 5) .github/workflows/build-apk.yml —
     v1.0.4 drift needle 同提示文字由「12-02」轉「今日 12-03」
     （**144 必要檔數不變**）

  獨立交付（唔入 repo、唔影響 preflight）：
  `RELEASE_BODY_v1.0.4_2026-12-03.md` = 說明全文，方便直接貼。

────────────────────────────────
【驗證（本機真實執行）】
────────────────────────────────
  - 三閘：preflight **144 檔**／static **462 條 0 FAIL**／inline preflight rc0
  - `yaml.safe_load`、全部 res XML 58 well-formed、30 個 Kotlin 檔括號平衡、
    R.id 定義 200／引用 174／缺 0
  - 5 份 Release 說明中英對稱：33:33 / 41:41 / 45:45 / 101:101 /
    **88:88**；README **133:133**
  - 版本一致性：gradle `1.0.4`/`5`、`update_pill.xml` `v1.0.4`、
    `RELEASE_VERSION_GATE`、`cp RELEASE_NOTES_${TAG}.md` 流程全對
  - drift：還原上一版說明＋README（保留新 checker）→ preflight + static
    都 rc=1 精確攔截；覆蓋 5 檔 → 全綠
  - ECJ **84 class** ＋ **10 harness 全綠**
  - 完整包解壓後三閘再跑一次全綠
  - 獨立 Release Body 同 repo 內說明 **byte 一致**

────────────────────────────────
【⚠️ 如實限制】
────────────────────────────────
  呢邊冇 `kotlinc`／Android SDK／Gradle／真機：
  **未真跑 `compileReleaseKotlin`／`assembleRelease`、未交付 APK、
  未打 `v1.0.4` tag、未代 push**。本輪純屬說明／版本狀態／CI needle
  同步，唔涉及任何功能行為改變，但「本機全綠」唔等同 CI 成功。
  462 條 checker 係 needle 斷言唔係行為測試 —— 之前 3 個 P1 全部喺
  「全綠」下存在，呢點要記住。
  你貼過嘅 `#1008`（65369b3、11-17、17s、要 Sign in 先睇 logs）係舊 run，
  三條 annotation 全係 warning，唔係失敗原因，同本輪無關。

────────────────────────────────
【做法】
────────────────────────────────
  # 只覆蓋 5 檔（唔使重新上載成個 repo）：
  unzip -o hketa-v104-notes-today.zip -d <repo 根目錄>
  cd <repo 根目錄>
  git add RELEASE_NOTES_v1.0.4.md README.md scripts/check_api_fields.py \
      scripts/preflight.py .github/workflows/build-apk.yml
  git commit -m "Release notes: bring v1.0.4 up to 2026-12-03" && git push origin main

  # 最穩（避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Release notes: 2026-12-03" && git push origin main

  # 出 Release：
  git tag v1.0.4 && git push origin v1.0.4
  # 描述框貼 RELEASE_BODY_v1.0.4_2026-12-03.md 全文（CI 亦會自動用）
