HK ETA — 預計到站「同圖字級」＋「上一站唔顯示」最終版
================================================================
【你今次兩個要求】
  1. 「預計到站功能**顯示大小與這圖一樣**」（圖：6 分鐘 11:27）
  2. 「**並不會顯示上一站預計到站功能**」

【① 同圖字級（實量對照圖 509×177）】
  圖中文字列 y=58..119（高 62px）；藍色「6」x=37..78，
  「分鐘」x=185..270，「11:27」x=317..416 —— 藍色大數字約
  60px、單位同時鐘約 40px，比例 ≈ 0.67。
  本 app 同一個 item 入面嘅三班次 trip row 一路都係
  **25sp 藍 `@color/detail_minutes` ＋ 14sp 黑 `@color/detail_aux_text`**
  （比例 0.56，@2.6x 渲染約 66px / 37px，同圖幾乎吻合）。
  → 直接**复用同一套字級／顏色，唔另造新 sp**：
     一行橫排「**6**（25sp 藍 bold） **分鐘**（14sp 黑）
      **11:27**（14sp 黑）」
  上一輪兩行 20sp 全藍 → 改為一行、單位同時鐘轉黑。
  仍**冇 chip、冇「預計到站」標籤、冇外框、唔還原「落車」chip**。

  版面補位：左欄 `112dp → 120dp`、右欄 `marginStart 20dp → 12dp`，
  總和仍 **132dp** → 站名／車資絕對 x **零變動**，同時多 8dp
  俾一行字（左半內容區 100dp）。`APP1933_FAR_LEFT`
  / `paddingStart=0dp` / start gravity 全部保留。

【② 上一站唔顯示 —— 呢個係真 bug，唔係新規則】
  舊 `onBindViewHolder()` 只有 `position == selectedPos` 先
  `predictRoot GONE`；`position < selectedPos`（上車站之前嘅
  上一站／已過站）仍會入 else → `predictRoot VISIBLE`，但
  `predictions` 只查 selectedIndex 之後，冇 key → 顯示
  **「暫無預計到站（官方未回報）」**。即上一站明明唔應該有
  預計到站，卻出現咗個「—」區塊。
  而家 `NO_PREV_STOP_PREDICTION`：
     position < selectedPos → 成個 `predictContainer` GONE，
     **連 placeholder 都唔顯示**。
  決策表（本機實跑）：
     pos 0,1 / selected 2 → GONE（上一站）
     pos 2              → GONE ＋ 展開三班次
     pos 3 有 ETA        → 一行「6 分鐘 11:27」
     pos 4 冇 ETA        → 如實「—」

【「除咗落車功能」照舊】
  `tvAlight`／`tvAlightTime` 嘅 id、`@string/detail_alight`、
  `@string/detail_na`、`View.GONE` bind **全部零改動**，
  唔計算／唔捏造落車時間；footer 仍講明車資／預計落車時間
  係「—」，唔捏造 $5.6／15:31。

【改咗 7 個同名檔】
  1) item_detail_stop.xml：一行 predictRow、25sp/14sp、
     新 `@+id/tvPredictUnit`（靜態 `@string/detail_predict_unit`）、
     120dp / 12dp、APP1933_TRIP_ROW_SIZE 註釋
  2) values/strings.xml：footer 補「同圖字級」「上一站」
  3) RouteDetailActivity.kt：VH 加 predictRow、
     NO_PREV_STOP_PREDICTION guard、分鐘數拆出單位（3 處）
  4) check_api_fields.py（仍 **462 條**，改寫現有 1 條）：
     25sp≥4 / 14sp≥8 / 無 20sp / horizontal / aux_text /
     120dp+12dp / NO_PREV / position < selectedPos / R.id.predictRow
  5) preflight.py ＋ 6) workflow inline：
     needle 換 `APP1933_TRIP_ROW_SIZE` ＋ 新增
     `NO_PREV_STOP_PREDICTION`（144 必要檔數不變）
  7) RELEASE_NOTES_v1.0.4.md ② 組中英各 2 條
     （仍 5 章／5 日期／13 組／84:84 bullets）

【⚠️ 唔好用之前四個最小包】
  left-pill / small-chip / far-left / numbers-only 全部係舊版。
  請用 **`hketa-app1933-trip-row-size.zip`**
  或 **`hketa-github.zip` 完整包**（已刷新，7 檔 byte 一致）。

【刻意保留】
  上車站展開官方三班次、逐站查官方即時 ETA、`predictKey` 去重、
  每批 12＋120ms、最多 18 站、循環線首尾站分開、聯營逐班營運商、
  附近卡開搜尋詳情頁、`1.0.4/5`、AGP 9.5.3 內置 Kotlin、
  簽章鏈全部冇郁。

【驗證（本機真實執行）】
  - 全部 res XML well-formed、`yaml.safe_load`、inline preflight、
    全部 Kotlin 括號平衡
  - 三閘：preflight **144 檔**／static **462 條 0 FAIL**
  - R.id 對照：定義 **199**、Kotlin 引用 **174**、**缺 0**
  - 6 組 adapter 可見性決策（上一站連「—」都冇）
  - drift：還原上一輪「兩行 20sp＋112/20dp＋無 NO_PREV」→
    preflight + static 都 rc=1 精確攔截；覆蓋 7 檔 → 全綠
  - 5 份 Release 說明中英全對稱（v1.0.4：5/5 章、5/5 日期、
    13/13 組、84/84 bullets）、README 132:132
  - ECJ 84 class ＋ 10 harness 全綠；完整包解壓後三閘再跑一次全綠

【⚠️ 如實限制】
  呢邊冇 `kotlinc`／Android SDK／真機：**未真跑
  `compileReleaseKotlin`、未實機睇過一行字喺 100dp 左半嘅實際排版、
  未交付 APK、未代 push**。
  100dp 裝「6 分鐘 11:27」啱啱好；若分鐘數變 **3 位數**
  （例如 120 分鐘）或官方回「剛到站」長 label，有可能擠，
  上機後可把左欄 120→132dp、右欄 12→0dp（總和仍 132dp）
  再睇實況。0dp padding 喺圓角屏／手勢區亦可能貼得太盡。
  你貼嘅 `#1008`（`65369b3`、11-17、17s、要 Sign in 先睇 logs）
  係舊 run；三條 annotation（Node 20／setup-java v4／
  ubuntu-latest）全部係 warning，唔係失敗原因，同本輪無關。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Predictions: reference-size row + no previous-stop" \
    && git push origin main
  # 或只覆蓋 7 檔：
  unzip -o hketa-app1933-trip-row-size.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
