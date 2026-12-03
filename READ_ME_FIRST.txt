HK ETA — 附近卡撳入去，詳情頁同卡片「一樣方向」（NEARBY_CARD_SAME_DIRECTION）
================================================================
【你今次報嘅問題】
  圖一（定位附近路線卡）：936 往 銅鑼灣(棉花路) · 碧海藍天 · 九巴 · 229 m
                         右上 6 分鐘 / 13:49 HKT，三班次 6 / 26 / 56 分鐘
  圖二（撳入去之後）  ：紅頂「936 往 石圍角」，第 1 站「銅鑼灣(棉花路)總站」，
                         之後摩頓台／怡和街／天樂里／廣生行大廈……
  → 方向反咗 180°：卡片係「去銅鑼灣」，詳情頁變成「由銅鑼灣開出去」。

【根因：唔係 API／SDK／版式，係一行決策邏輯】
  `NearbyCardOpen.pick()` 舊版註釋寫到明：
    ① 優先揀**目的地同卡片唔同**嘅方向
       （當年「12 往 尖沙咀東(麼地道)」→「12 往 海麗邨」嘅例子）
  用真實目錄兩行模擬：
    目錄 A「銅鑼灣(棉花路)」bound=O ／ 目錄 B「石圍角」bound=I
    卡片 dest「往 銅鑼灣(棉花路)」
    舊 pick  → B / bound=I → 紅頂「往 石圍角」、站序由銅鑼灣總站開出  ← 你見到嘅錯
    新 pick  → A / bound=O → 紅頂「往 銅鑼灣(棉花路)」、站序由該方向官方第一站開始 ✅
  `RouteDetailActivity` 本身冇錯：佢老老實實用 `EXTRA_BOUND` 去
  `loadStops(onlyBound)`，`syncDirectionTitle` 亦唔會覆寫（titleBound ==
  activeBound）；錯嘅係傳入去嗰個 bound。

【改法（7 個同名檔、0 新增檔／權限／色值／View）】
  1) NearbyCardOpen.kt（唯一功能改動）
     - `normalizeDest`：去「往 」／「往」前綴（連冇空格都處理）
     - 新增 `looseDest`／`destMatches`：容忍官方 dest_tc 同即時 ETA dest_tc
       嘅「總站／巴士總站」用字差異，同互相包含（例如卡片
       「銅鑼灣(棉花路)」vs 目錄「銅鑼灣(棉花路)總站」），短字 <3 唔做
       包含避免誤配。**只喺已預載官方目錄列之間揀，唔捏造方向**。
     - `pick()` 由 `val opposite`（dest != wanted）改為
       `val sameDirection`：精確同方向 → 用字差異同方向 →
       單方向／循環線只有一列／兩列都完全對唔上先用第一列。
     - `fallback()` 保持帶卡片 dest（紅頂同向）、`bound=""` 如實載全部方向，
       唔捏造第二方向；註釋補清楚。
  2) MainActivity.kt：`openCard()` 註釋補同方向說明（邏輯零改）。
  3) check_api_fields.py：改寫 1 條現有斷言（仍 **462 條**），
     要求 `NEARBY_CARD_SAME_DIRECTION` / `sameDirection` /
     `destMatches` / `looseDest` / `== wanted`，並禁止
     `val opposite` 同 `!= wanted` 再出現。
  4) preflight.py ＋ 5) build-apk.yml inline：各加 1 條
     `NEARBY_CARD_SAME_DIRECTION` needle（**144 必要檔數不變**）。
  6) README.md：中英兩條「附近卡撳入去」改成 936 同方向例子
     （132:132 bullets 不變）。
  7) RELEASE_NOTES_v1.0.4.md：⑬ 章節舊「相反方向」表述如實更正、
     限制章節／驗證章節同步，中英各 +1 條完整更正說明（**87:87**）。
     `RELEASE_NOTES_v1.0.3.md` 屬歷史快照，按既有約定一個字都冇郁。

【刻意冇郁】
  - `EXTRA_STOP_ID`／`EXTRA_STOP_NAME` 仍傳空 → 標題唔帶站號、
    auto-select 仍揀官方站序第一站（沿用你之前接受嘅「同第二張參考圖一致」）
  - 附近卡同搜尋列共用 `openDetail()`、零 IO、唔寫入搜尋紀錄
  - ⇅ 切方向、官方三班次、沿途預計到站、上下兩行版式、
    `1.0.4/5`、AGP 9.5.3、上一輪 PERF 五件、開 App 初次背景定位
    全部保留

【驗證（本機真實執行）】
  - **22 組決策情境 22/22 PASS**：你圖一真實案例、冇「往」／冇空格前綴、
    官方「總站」／卡片「巴士總站」、反方向卡片、單向、循環、聯營 KMB/CTB、
    目錄冇結果、公司唔夾、大小寫、完全對唔上降級、互相包含、
    短字防誤配、空 dest、目錄自帶「往 」、12 路舊例子、fallback。
  - 圖一→圖二對照實跑：舊 `('石圍角','I')` → 新 `('銅鑼灣(棉花路)','O')`
  - 三閘：preflight **144 檔**／static **462 條 0 FAIL**／inline rc0
  - 全部 res XML 58 well-formed、`yaml.safe_load`、30 個 Kotlin 檔括號平衡、
    R.id 定義 200／引用 174／缺 0
  - drift：還原上一輪 `NearbyCardOpen.kt` + `MainActivity.kt`
    → preflight + static 都 rc=1 精確攔截；覆蓋 7 檔 → 全綠
  - 5 份 Release 說明中英對稱（v1.0.4：5/5 章、5/5 日期、
    13/13 組、**87/87** bullets）、README 132:132
  - ECJ **84 class** ＋ **10 harness 全綠**
  - 完整包解壓後三閘再跑一次全綠

【⚠️ 如實限制】
  呢邊冇 `kotlinc`／Android SDK／真機：
  **未真跑 `compileReleaseKotlin`／`assembleRelease`、未實機撳過附近卡、
  未交付 APK、未代 push**。
  - 目錄 dest 帶「總站」時，紅頂會用官方字串
    「936 往 銅鑼灣(棉花路)總站」，同卡片用字差少少但**方向一致**，
    唔係捏造。
  - `fallback`（目錄未載入／完全搵唔到）紅頂沿用卡片 dest（同向），
    但 `bound=""` 會如實載全部方向站序；呢個係既有降級，唔係本輪新問題。
  - 上車站仍係該方向官方站序第一站，唔係卡片嗰個「碧海藍天」；
    若你想以碧海藍天做上車站（高亮＋三班次），要另外傳 stopId，
    同「唔帶附近站」嘅既有設計相反，講聲我先改。
  - 462 條 checker 係 needle 斷言唔係行為測試 —— 之前 3 個 P1
    全部喺「全綠」下存在，呢點要記住。
  - 你貼嘅 `#1008`（65369b3、11-17、17s、要 Sign in 先睇 logs）係舊 run，
    三條 annotation 全係 warning，唔係失敗原因，同本輪無關。

【做法】
  # 最穩（避免新舊檔混住）：
  unzip -o hketa-github.zip && cd hketa
  git add . && git commit -m "Nearby card opens the SAME direction as the card" \
    && git push origin main
  # 或只覆蓋 7 檔：
  unzip -o hketa-nearby-same-direction.zip -d <repo 根目錄>
  cd <repo 根目錄> && git add -A && git commit -m "..." && git push
