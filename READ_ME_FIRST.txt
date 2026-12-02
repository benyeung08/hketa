HK ETA — 還原 App1933 左側「細 chip ＋ 無框兩層大字」版式
================================================================
【你兩個決定（已照做）】
  1. 圖中灰色小 chip 寫「落車」→ 我哋寫 **「預計到站」**，
     唔恢復落車計算、唔捏造落車時間
  2. 圖中每站只有一個大時鐘 → **兩層保留**：「×× 分鐘」＋「××:××」

【上一輪做錯咗乜（如實認低）】
  上一輪我做成「一個大藥丸包住三行（標題＋分鐘＋時鐘）」，
  但你張圖其實係：
    一粒**淺灰細 chip**（只包「落車」兩字，圓角）
    ＋ 下面**一個無框大時鐘 19:31**
    ＋ 右邊灰圓圈同紅線
  所以你再貼同一張圖。今次拆返開，唔再係大藥丸。

【而家嘅版式（第 2 站起每站）】
  左欄 horizontal：
    左半（0dp weight=1）
      ┌ 細 chip：`tvPredictLabel` = `wrap_content`，
      │         `background=@drawable/bg_trip_chip`，
      │         只包「預計到站」四字，14sp bold
      ├ 無框 20sp 藍色大字「×× 分鐘」
      └ 無框 20sp 藍色大字「××:××」
    右半 20dp：唯一 `detailDot` 灰圓圈 ＋ 紅色垂直線
  `predictContainer` 本身**冇任何 background／padding**，
  重用既有 `bg_trip_chip`／`input_bg`：0 新色值／0 新 drawable／0 新 id。

【「除咗呢個落車功能」點落實】
  `tvAlight`／`tvAlightTime` 嘅 id、`@string/detail_alight`、
  `@string/detail_na`、adapter `View.GONE` bind **全部零改動**；
  細 chip 標題係「預計到站」，**唔寫「落車」**，唔計算落車時間。
  `detail_footer_honest` 講明車資／預計落車時間仍然係「—」，
  唔捏造 $5.6／15:31。

【改咗 6 個同名檔、0 改 Kotlin/Java 功能碼】
  1) item_detail_stop.xml：大藥丸 → 細 chip ＋ 無框兩層
  2) values/strings.xml：footer 改「細 chip／無框兩層」
  3) check_api_fields.py（仍 **462 條**，改寫現有 1 條）：
     加 `APP1933_SMALL_CHIP`、細 chip `wrap_content` +
     `bg_trip_chip`、容器無 background、兩行 20sp bold 對照
  4) preflight.py ＋ 5) workflow inline：各加 1 條
     `APP1933_SMALL_CHIP` drift needle（144 必要檔數不變）
  6) RELEASE_NOTES_v1.0.4.md ② 組中英各 2 條如實更正

【刻意保留】
  上車站仍展開官方三班次、逐站查官方即時 ETA、`predictKey` 去重、
  每批 12＋120ms、最多 18 站、冇回報顯示「暫無預計到站」、
  循環線首尾站分開、聯營逐班營運商、附近卡開搜尋詳情頁、
  `1.0.4/5`、AGP 9.5.3 內置 Kotlin、簽章鏈全部冇郁。

【驗證（本機真實執行）】
  - 全部 res XML well-formed、`yaml.safe_load`、inline preflight、
    全部 Kotlin 括號平衡
  - 三閘：preflight **144 檔**／static **462 條 0 FAIL**
  - R.id 對照：定義 198、Kotlin 引用 173、**缺 0**
  - drift：還原上一輪「大藥丸」版 → preflight + static 都 rc=1
    精確攔截；覆蓋 6 檔 → 全綠
  - 5 份 Release 說明中英全對稱（v1.0.4：5/5 章、5/5 日期、
    13/13 組、84/84 bullets）、README 132:132
  - ECJ 84 class ＋ 10 harness 全綠

【⚠️ 如實限制】
  呢邊冇 `kotlinc`／Android SDK／真機：**未真跑
  `compileReleaseKotlin`、未實機睇過 112dp 左欄喺細螢幕排版、
  未交付 APK、未代 push**。細 chip + 兩行 20sp 大字喺極窄機
  可能較高，上機後要收窄改一個 `layout_width`／`textSize` 即可。
  你貼嘅 `#1008`（`65369b3`、11-17、17s）係舊 run、要 Sign in
  先睇到 logs；三條 annotation（Node 20／setup-java v4／
  ubuntu-latest）全部係 warning，唔係失敗原因，同本輪無關。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Restore APP1933 small-chip left rail" \
    && git push origin main
  # 或只覆蓋 6 檔：
  unzip -o hketa-app1933-small-chip.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
