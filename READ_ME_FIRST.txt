HK ETA — 還原 App1933 左側「預計到站」藥丸版式（落車功能除外）
=====================================================================
【你嘅指令點理解】
  「還原 app1933 的預計到功能改為這樣在左邊顯示，除咗這個落車功能」
  → 把原本放喺**右欄內容區**嘅「兩層預計到站」還原成對照截圖
    App1933 嘅**左側淺灰圓角藥丸版式**（「落車 18:54 / 18:56」個位）；
    **「落車」功能本身唔還原、唔改、唔捏造落車時間**。

【做咗乜（6 個同名檔、0 新增檔、0 改 Kotlin/Java 功能碼）】
  1) app/src/main/res/layout/item_detail_stop.xml
     - 每一行站嘅左欄改成 **horizontal**：左半（0dp weight=1）放
       `predictContainer` 淺灰圓角藥丸；右半 20dp 放唯一嘅
       `detailDot` ＋紅線 —— 同截圖「藥丸喺左、灰色圓圈喺右」水平並排
     - 藥丸重用既有 `bg_trip_chip`／`@color/input_bg`，
       0 新色值／0 新 drawable／0 新 id
     - 藥丸內：`預計到站` 小標題 ＋「×× 分鐘」＋「××:××」
       兩行 20sp 藍色大字（`detail_minutes`）
     - **`tvAlight`／`tvAlightTime` 完全冇郁**：id、`@string/detail_alight`、
       `@string/detail_na`、`View.GONE` bind 全部照舊；藥丸標題係
       「預計到站」，**唔寫「落車」**
  2) app/src/main/res/values/strings.xml
     `detail_footer_honest` 補「還原 App1933 版式喺左側淺灰圓角藥丸」
     同「呢個藥丸唔係落車功能」，仍然唔捏造 $5.6／15:31
  3) scripts/check_api_fields.py（仍 **462 條**，改寫現有 1 條）
     加 `RESTORE_APP1933_LAYOUT`／`EXCEPT THE ALIGHT FEATURE`／
     左欄順序（tvAlight < predictContainer < detailDot < tvStopTitle）／
     `bg_trip_chip`／兩個 GONE bind／footer 字串 四重對照
  4) scripts/preflight.py ＋ 5) workflow inline preflight
     各加 1 條 `RESTORE_APP1933_LAYOUT` drift needle（144 必要檔數不變）
  6) RELEASE_NOTES_v1.0.4.md ② 組中英各 2 條改寫
     （仍 5 章／5 日期／13 組／84:84 bullets 對稱）

【刻意保留】
  - 上車站（selected）仍展開官方三班次，唔出藥丸
  - 第二站起逐站查官方即時 ETA、`predictKey` 去重、每批 12＋120ms、
    最多 18 站、冇回報顯示「暫無預計到站（官方未回報）」
  - 數字仍然係官方 ETA，**唔係按站距推算**、唔係落車時間
  - 循環線首尾站分開、聯營逐班營運商、附近卡開搜尋詳情頁、
    版本 `1.0.4/5`、AGP 9.5.3 內置 Kotlin、簽章鏈全部冇郁

【如實講兩個判斷位】（想改講聲就得）
  - 藥丸標題我保留「預計到站」而唔係圖中「落車」—— 因為你講
    「除咗這個落車功能」。若你其實想連標題都寫「落車」，改 1 個字串即可。
  - 兩層「×× 分鐘／××:××」照舊保留（你之前明确要求）；圖中只有
    一個大時鐘，若要改成只剩「18:54」一行都可以。

【上一輪中斷嘅半成品已修好】
  中斷前留低嘅 XML 註釋含非法 `--`、同埋一個重複嘅圓點 id
  （`detailDotRail`）—— 已全部清走，`ET.parse` 過、`detailDot` 唯一。

【驗證（本機真實執行）】
  - 全部 res XML well-formed、`yaml.safe_load`、inline preflight、
    全部 Kotlin 括號平衡
  - 三閘：preflight **144 檔**／static **462 條 0 FAIL**
  - R.id 對照：定義 198 個、Kotlin 引用 173 個、**缺 0**
  - drift：還原舊版（無 App1933 token）→ preflight/static 都 rc=1
    點名；覆蓋 6 檔 → 全綠
  - 5 份 Release 說明中英全對稱（v1.0.4：5/5 章、5/5 日期、
    13/13 組、84/84 bullets）、README 132:132
  - ECJ 84 class ＋ 10 harness 全綠

【⚠️ 如實限制】
  呢邊冇 `kotlinc`／Android SDK／真機：**未真跑
  `compileReleaseKotlin`、未實機睇過 112dp 左欄喺細螢幕嘅排版、
  未交付 APK、未代 push**。112dp 左欄 + 20dp 時間軸 + 右欄站名
  喺極窄機可能較逼，上機後若要收窄改一個 `layout_width` 即可。
  你貼嘅 `#1008`（`65369b3`、11-17、17s）係舊 run、要 Sign in
  先睇到 logs；三條 annotation（Node 20／setup-java v4／
  ubuntu-latest）全部係 warning，唔係失敗原因，同本輪無關。

【做法】
  # 最穩（推薦，避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Restore APP1933 left-rail predicted-arrival pill" \
    && git push origin main
  # 或只覆蓋 6 檔：
  unzip -o hketa-app1933-left-pill.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
