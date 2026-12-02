HK ETA — 預計到站「顯示改上下」最終版
================================================================
【你今次要求】
  「預計到站功能顯示改上下」
  → 上一輪係**一行橫排**「6 分鐘 11:27」；今次改成**上下兩行**。

【而家第 2 站起每站（貼最左邊緣 x=0）】
  上行：「**6 分鐘**」＝ 藍色 **25sp** 分鐘數 ＋ 黑色 **14sp**「分鐘」
         （兩個 TextView 水平並排，新子列 `predictMinRow`）
  下行：「**11:27**」＝ 黑色 **14sp**
  右邊 20dp：灰圓圈＋紅線；站名／車資絕對 x 完全不變

【刻意保留（唔還原、唔重做）】
  ✅ 同對照圖「6 分鐘 11:27」/ 三班次 trip row 完全一致嘅字級同顏色
  ✅ 冇灰色 chip、冇「預計到站」標籤、冇外框、唔還原「落車」chip
  ✅ NO_PREV_STOP_PREDICTION：上一站／已過站連「—」都唔顯示
  ✅ `tvAlight`／`tvAlightTime` id、字串、View.GONE bind 零改動
  ✅ `predictRow` 仍係一個 View，adapter 整組 VISIBLE/GONE 邏輯**一行都冇改**
  ✅ 左欄 120dp ＋ 右欄 12dp（總和 132dp）—— 兩行比一行更唔需要
     額外闊度，但刻意**唔還原 112/20**，免再製造新舊檔混住

【改咗 7 個同名檔】
  1) item_detail_stop.xml：`predictRow` `horizontal → vertical`、
     新增水平子列 `@+id/predictMinRow` 包 min+unit、
     `tvPredictClock` 落第二行（`marginTop=2dp`）、
     token `APP1933_STACKED_ROWS`
  2) values/strings.xml：footer「一行顯示」→「上下兩行」
  3) RouteDetailActivity.kt：**只改兩處註釋**，邏輯／bind 零改動
  4) check_api_fields.py（仍 **462 條**，改寫現有 1 條）：
     要求 STACKED token、`predictRow` 開標籤 vertical、
     內有 horizontal 子列、`tvPredictClock` 排喺子列之後、
     `predictMinRow` id、25sp≥4 / 14sp≥8 / 無 20sp、
     120dp+12dp、NO_PREV、footer「上下兩行」
  5) preflight.py ＋ 6) workflow inline：
     needle 換 `APP1933_STACKED_ROWS`（描述「仍係一行橫排版」），
     `NO_PREV_STOP_PREDICTION` needle 保留，144 必要檔數不變
  7) RELEASE_NOTES_v1.0.4.md ② 組中英各 2 條
     （仍 5 章／5 日期／13 組／84:84 bullets）

【⚠️ 唔好用之前五個最小包】
  left-pill / small-chip / far-left / numbers-only /
  trip-row-size 全部係舊版。
  請用 **`hketa-app1933-stacked-rows.zip`**
  或 **`hketa-github.zip` 完整包**（已刷新，7 檔 byte 一致）。

【驗證（本機真實執行）】
  - 全部 res XML well-formed、`yaml.safe_load`、inline preflight、
    全部 Kotlin 括號平衡
  - 三閘：preflight **144 檔**／static **462 條 0 FAIL**
  - R.id 對照：定義 **200**（新增 predictMinRow）、引用 **174**、**缺 0**
  - 6 組 adapter 可見性決策（上一站仍連「—」都冇）
  - drift：還原上一輪「一行橫排」版 → preflight + static
    都 rc=1 精確攔截；覆蓋 7 檔 → 全綠
  - 5 份 Release 說明中英全對稱（v1.0.4：5/5 章、5/5 日期、
    13/13 組、84/84 bullets）、README 132:132
  - ECJ 84 class ＋ 10 harness 全綠；完整包解壓後三閘再跑一次全綠

【⚠️ 如實限制】
  呢邊冇 `kotlinc`／Android SDK／真機：**未真跑
  `compileReleaseKotlin`、未實機睇過上下兩行喺細螢幕嘅行高、
  未交付 APK、未代 push**。
  上行 25sp＋14sp、下行 14sp，每行約 30sp/16sp 高，加埋約 50sp；
  若覺得同右邊站名對齊太鬆，上機後把 `tvPredictClock` 嘅
  `layout_marginTop` 由 2dp 改 0dp 即可。
  `1.0.4/5`、AGP 9.5.3 內置 Kotlin、簽章鏈、官方端點全部冇郁。
  你貼嘅 `#1008`（`65369b3`、11-17、17s、要 Sign in 先睇 logs）
  係舊 run；三條 annotation 全部係 warning，唔係失敗原因，同本輪無關。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Predictions: stacked top/bottom rows" \
    && git push origin main
  # 或只覆蓋 7 檔：
  unzip -o hketa-app1933-stacked-rows.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
