HK ETA — App1933「最左邊只顯示 ××分鐘、××:××」最終版
================================================================
【你今次改咗口徑（如實跟足）】
  「還原 ... 改為這樣在**最左邊**顯示，**除咗呢個落車功能**
   **與只顯示 ××分鐘、××:××**」
  → 上一輪左側仲有一粒淺灰細 chip 寫「預計到站」；今次
    **連 chip／標籤都移除**，左側**只淨低兩行數字**。

【而家第 2 站起每站（貼畫面最左邊緣 x=0）】
  左半：無框 20sp 藍色大字「×× 分鐘」
        ＋ 無框 20sp 藍色大字「××:××」
        （冇灰色 chip、冇「預計到站」四字、冇外框、冇背景）
  右半 20dp：唯一灰圓圈 ＋ 紅色垂直線
  再右：站名、車資（絕對 x 完全不變）

【「除咗落車功能」點落實】
  對照圖粒「落車」灰 chip 屬落車功能 → **唔還原**；
  `tvAlight`／`tvAlightTime` 嘅 id、`@string/detail_alight`、
  `@string/detail_na`、adapter `View.GONE` bind **全部零改動**，
  唔計算／唔捏造落車時間。footer 仍講明車資／預計落車時間係「—」，
  唔捏造 $5.6／15:31。

【演進（四輪，全部如實記低）】
  ① 大藥丸包三行 → ② 細 chip＋兩層 → ③ 貼最左（paddingStart=0dp）
  → ④ **只顯示兩層數字、移除 chip**（本輪）
  `APP1933_FAR_LEFT` 保留：root `paddingStart=0dp`、
  右欄 `marginStart=20dp`、兩行 `start` gravity。

【技術要点】
  `tvPredictLabel` 由 XML **直接刪走**（adapter 從來冇
  `findViewById` 佢，所以 0 compile 風險、R.id 引用 173 個仍缺 0）；
  `predictContainer` 保留做兩行數字嘅容器，本身無 background。
  `bg_trip_chip` 唔再被呢行引用；0 新色值／drawable／id。

【改咗 6 個同名檔、0 改 Kotlin/Java 功能碼】
  1) item_detail_stop.xml：刪 chip、加 APP1933_NUMBERS_ONLY 註釋
  2) values/strings.xml：footer 改「只顯示兩層、無 chip／標籤」
  3) check_api_fields.py（仍 **462 條**，改寫現有 1 條）：
     要求 NUMBERS_ONLY token、`tvPredictLabel` 不存在、
     無 `bg_trip_chip` background、容器無背景、兩行 20sp bold、
     FAR_LEFT／padding／margin／gravity／footer「只顯示」對照
  4) preflight.py ＋ 5) workflow inline：
     needle 由 `APP1933_SMALL_CHIP` 換成 `APP1933_NUMBERS_ONLY`
     （144 必要檔數不變）
  6) RELEASE_NOTES_v1.0.4.md ② 組中英各 2 條如實更正
     （仍 5 章／5 日期／13 組／84:84 bullets）

【⚠️ 千祈唔好用之前嗰三個最小包】
  `hketa-app1933-left-pill.zip`／`hketa-app1933-small-chip.zip`／
  `hketa-app1933-far-left.zip` 都係**舊版**（仍有 chip 標籤）。
  本輪請用 **`hketa-app1933-numbers-only.zip`**
  或 **`hketa-github.zip` 完整包**（已刷新，6 檔 byte 一致）。

【刻意保留】
  上車站仍展開官方三班次、逐站查官方即時 ETA、`predictKey` 去重、
  每批 12＋120ms、最多 18 站、冇回報顯示「暫無預計到站」、
  循環線首尾站分開、聯營逐班營運商、附近卡開搜尋詳情頁、
  `1.0.4/5`、AGP 9.5.3 內置 Kotlin、簽章鏈全部冇郁。

【驗證（本機真實執行）】
  - 全部 res XML well-formed、`yaml.safe_load`、inline preflight、
    全部 Kotlin 括號平衡
  - 三閘：preflight **144 檔**／static **462 條 0 FAIL**
  - R.id 對照：定義 197、Kotlin 引用 173、**缺 0**
  - drift：還原上一輪「有預計到站 chip」版 → preflight + static
    都 rc=1 精確攔截；覆蓋 6 檔 → 全綠
  - 5 份 Release 說明中英全對稱（v1.0.4：5/5 章、5/5 日期、
    13/13 組、84/84 bullets）、README 132:132
  - ECJ 84 class ＋ 10 harness 全綠；完整包解壓後三閘再跑一次全綠

【⚠️ 如實限制】
  呢邊冇 `kotlinc`／Android SDK／真機：**未真跑
  `compileReleaseKotlin`、未實機睇過貼邊後兩行大字喺細螢幕排版、
  未交付 APK、未代 push**。0dp padding 喺圓角屏／手勢區可能貼得
  太盡，上機要留返少少改一個 `paddingStart` 即可。
  你貼嘅 `#1008`（`65369b3`、11-17、17s）係舊 run、要 Sign in
  先睇到 logs；三條 annotation（Node 20／setup-java v4／
  ubuntu-latest）全部係 warning，唔係失敗原因，同本輪無關。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "APP1933: far-left numbers only, no chip" \
    && git push origin main
  # 或只覆蓋 6 檔：
  unzip -o hketa-app1933-numbers-only.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
