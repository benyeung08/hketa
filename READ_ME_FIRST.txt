HK ETA — App1933「貼畫面最左邊緣 x=0」最終版
================================================================
【你今次加咗「最左邊」三個字，改咗乜】
  上一輪已經還原「左側細 chip ＋ 無框兩層大字」，但 row root 仍有
  `android:paddingStart="10dp"`，令成條左欄離螢幕左邊 10dp —— 對照圖
  「落車 19:31」係貼到最左邊緣。今次：
    • root `paddingStart` 10dp → **0dp**（chip 由 x=0 開始）
    • 右欄 `layout_marginStart` 10dp → **20dp**
      → 站名／車資嘅絕對 x **完全不變**（左欄少咗 10dp 內縮、
        右欄補返 10dp），唔會撞埋一齊
    • 細 chip 同兩行大字都加 explicit `layout_gravity="start"` /
      `gravity="start"`，唔會被父容器置中
  圓點＋紅線仍喺左欄右半 20dp；右邊先至係站名、車資。

【你兩個決定（維持不變）】
  1. 灰色細 chip 寫 **「預計到站」**，唔寫「落車」、唔恢復落車功能
  2. **兩層保留**：「×× 分鐘」＋「××:××」兩行 20sp 藍色大字

【「除咗呢個落車功能」點落實】
  `tvAlight`／`tvAlightTime` 嘅 id、`@string/detail_alight`、
  `@string/detail_na`、adapter `View.GONE` bind **全部零改動**；
  唔計算／唔捏造落車時間。footer 仍然講明車資／預計落車時間係「—」，
  唔捏造 $5.6／15:31。

【6 個同名檔、0 改 Kotlin/Java 功能碼、0 新色值／drawable／id】
  1) item_detail_stop.xml：paddingStart 歸零、右欄 margin 補返、
     chip／兩層加 start gravity、APP1933_FAR_LEFT 註釋
  2) values/strings.xml：footer 補「畫面最左邊緣 x=0」
  3) check_api_fields.py（仍 **462 條**，改寫現有 1 條）：
     加 FAR_LEFT token、paddingStart=0dp、marginStart=20dp、
     ≥3 個 layout_gravity=start、≥2 個 gravity=start、footer needle
  4) preflight.py ＋ 5) workflow inline preflight：
     各加 1 條 `APP1933_FAR_LEFT` drift needle（144 必要檔數不變）
  6) RELEASE_NOTES_v1.0.4.md ② 組中英各 2 條如實更正
     （仍 5 章／5 日期／13 組／84:84 bullets）

【⚠️ 千祈唔好用上一輪個最小包】
  `hketa-app1933-small-chip.zip`／`hketa-app1933-left-pill.zip`
  兩個都係**舊版**（仍有 10dp 內縮）。本輪請用
  **`hketa-app1933-far-left.zip`** 或 **`hketa-github.zip` 完整包**。
  完整包已刷新，6 個改動檔全部同工作區 byte-for-byte 一致。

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
  - drift：還原 `paddingStart=10dp`／`marginStart=10dp` 舊版 →
    preflight + static 都 rc=1 精確攔截；覆蓋 6 檔 → 全綠
  - 5 份 Release 說明中英全對稱（v1.0.4：5/5 章、5/5 日期、
    13/13 組、84/84 bullets）、README 132:132
  - ECJ 84 class ＋ 10 harness 全綠；完整包解壓後三閘再跑一次全綠

【⚠️ 如實限制】
  呢邊冇 `kotlinc`／Android SDK／真機：**未真跑
  `compileReleaseKotlin`、未實機睇過貼邊後 112dp 左欄喺細螢幕排版、
  未交付 APK、未代 push**。0dp padding 喺有系統手勢區／圓角屏
  可能顯得貼得太盡，上機後要留返少少改一個 `paddingStart` 即可。
  你貼嘅 `#1008`（`65369b3`、11-17、17s）係舊 run、要 Sign in
  先睇到 logs；三條 annotation（Node 20／setup-java v4／
  ubuntu-latest）全部係 warning，唔係失敗原因，同本輪無關。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Pin APP1933 predicted-arrival chip to far left" \
    && git push origin main
  # 或只覆蓋 6 檔：
  unzip -o hketa-app1933-far-left.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
