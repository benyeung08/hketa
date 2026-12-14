package hk.eta.app.ui

import hk.eta.app.api.EtaModels.StopOption

/**
 * MORE_ROUTES_PER_STOP — 「定位附近路線」嘅自動定位加入**顯示同站更多路線**。
 *
 * 之前 `loadNearbyRoutes()` 直接 `repo.nearbyStops(lat, lng, radius, 6)`：
 * GeoStops 對同一個實體站會各出一個 KMB／CTB `StopOption`（兩家站號
 * 命名空間唔同），6 個配額好快被兩三實體站食晒，近站嘅另一半公司 ETA
 * 直接被 cut 走，望落「同一站得幾條路線」。
 *
 * 呢個純 Kotlin 層（無 Android／無網絡／可離線測）做三件事：
 *  1. ALL_ROUTES: [CANDIDATE_LIMIT]／[ENTITY_LIMIT]／[MAX_QUERIES] 全部設為
 *     `Int.MAX_VALUE` —— 半徑內**所有**站點、**所有**實體站、**所有**公司
 *     別名都保留，唔再有任何 24／6／12 配額截斷；
 *  2. [ETA_BATCH_SIZE] 將全部 ETA 查詢**分批**執行（每批最多 12 個並行），
 *     [BATCH_DELAY_MS] 喺批次之間讓一讓，避免一次過幾百個請求撞官方 429；
 *  3. [sortCards] 按 (距離 rank, 路線號, 營運商, 目的地) 排，同一站嘅路線排埋一齊、同號唔同公司相鄰，
 *     `App1933Format.cardsFrom()` 本來就唔 truncate 路線，全部如實出卡。
 *
 * **唔郁** 8 營運商資料層、`GeoStops`、`EtaRepository`、定位權限閘、
 * `LocationTracker` 前景位置更新、ETA 自動刷新，亦**唔加任何色值／View／掣**。
 * 自動定位同之後嘅位置更新都共用 `loadNearbyRoutes()`，所以兩者一齊生效。
 */
object NearbyMoreRoutes {

    /** GMB_NEARBY: 小巴站上限（實際由 DevicePerf.gmbNearbyLimit 依 RAM 畀）。 */
    const val GMB_NEARBY_LIMIT = 12

    /** ALL_ROUTES: 半徑內全部候選站，唔再只攞 24 個。 */
    const val CANDIDATE_LIMIT = Int.MAX_VALUE

    /** ALL_ROUTES: 全部實體站，唔再只留最近 6 個。 */
    const val ENTITY_LIMIT = Int.MAX_VALUE

    /** ALL_ROUTES: 全部站點別名都要查 ETA，唔再 cut 喺 12 個。 */
    const val MAX_QUERIES = Int.MAX_VALUE

    /** 每批最多幾個並行 `stopEta` 查詢，慳住官方 API 速率限制。 */
    const val ETA_BATCH_SIZE = 12

    /** 批次之間讓一讓（毫秒），減低連續打官方 API 撞 429 嘅機會。 */
    const val BATCH_DELAY_MS = 120L

    /**
     * 同 `EtaViewModel.fetchCards()` 嘅合併 bucket 用同一條規則：
     * 有中文站名就用站名，冇就用 stopId。咁 KMB「砵典乍街」同 CTB
     * 「砵典乍街」會算同一實體站；循環線喺 cardsFrom 仍各自成卡，唔喺呢層拆。
     */
    fun entityKey(stop: StopOption): String {
        val name = stop.stopName.trim()
        return if (name.isEmpty()) stop.stopId else name
    }

    /**
     * GMB_NEARBY: 把官方小巴站追加到既有候選之後，按 (company, stopId)
     * 去重；唔改原本距離序、唔截走任何巴士／港鐵站、唔捏造新站。
     * 純函式、零 Android／零網絡。
     */
    fun withGmbStops(base: List<StopOption>, gmb: List<StopOption>): List<StopOption> {
        if (gmb.isEmpty()) return base
        val seen = HashSet<String>()
        val out = ArrayList<StopOption>(base.size + gmb.size)
        for (s in base) {
            seen.add((s.company ?: "") + "|" + (s.stopId ?: ""))
            out.add(s)
        }
        for (s in gmb) {
            if (seen.add((s.company ?: "") + "|" + (s.stopId ?: ""))) out.add(s)
        }
        return out
    }

    /**
     * candidates 必須係 GeoStops 已按距離排好序嘅結果。
     * ALL_ROUTES: [ENTITY_LIMIT]／[MAX_QUERIES] 係 `Int.MAX_VALUE`，所以
     * **所有**候選站、所有實體站、所有公司別名都照收，回傳順序 = 距離序，
     * `safeEta` 嘅 rank 唔變。保留原本兩個 break 令日後改返限量唔使改結構。
     */
    fun select(candidates: List<StopOption>): List<StopOption> {
        val out = ArrayList<StopOption>()
        val entities = LinkedHashSet<String>()
        for (s in candidates) {
            val key = entityKey(s)
            if (!entities.contains(key)) {
                if (entities.size >= ENTITY_LIMIT) break
                entities.add(key)
            }
            out.add(s)
            if (out.size >= MAX_QUERIES) break
        }
        return out
    }

    /**
     * ALL_ROUTES: 將全部站點別名切成每批 [ETA_BATCH_SIZE] 個，等
     * `fetchCards()` 逐批 `awaitAll()`，唔會一次過開幾百個 coroutine。
     * 純函式、保留距離順序，可離線測。
     */
    fun batches(
        stops: List<IndexedValue<StopOption>>,
        size: Int = ETA_BATCH_SIZE
    ): List<List<IndexedValue<StopOption>>> =
        stops.chunked(size.coerceAtLeast(1))

    /** 畀狀態列如實報告「幾個站」，而唔係「幾個 StopOption」。 */
    fun entityCount(stops: List<StopOption>): Int =
        stops.map { entityKey(it) }.toHashSet().size

    // --- NEARBY_BY_STATION：分車站顯示 + 最頂「所有最近的車站路線」 -----
    //
    // 點解用 rank 做分組鍵，而唔係站名／stopId：
    //  - fetchCards() 對同一實體站（KMB + CTB 兩個 StopOption）併成一個
    //    bucket，bucket 入面所有 RouteCard 都係同一個 rank（第一個 alias 嘅
    //    距離序 index）；唔同 bucket 嘅 rank 一定唔同。
    //  - KMB / CTB 嘅 stopId 屬兩個命名空間；CTB 卡片又可能用城巴站名
    //    （CTB_STOP_NAME）。用 name 或 id 分組會將同一實體站拆開。
    // rank 係現有資料，唔使改 RouteCard、唔使改 Java 層、唔使加欄位。

    /** 站標題嘅公司偏好，同 fetchCards() 嘅 JOINT_KMB_NAME 一致。 */
    private const val KMB_CODE = "KMB"

    // --- NEARBY_SOONEST_FIRST：站內最快到達路線排最頂 -----------------------
    //
    // 「最快」只認 App1933Format.tripOf() 實際顯示嘅第一班 label，唔另查
    // 網絡、唔用原始 ETA 毫秒欄位（RouteCard 冇呢個欄位）、唔捏造時間表：
    //   "-"        -> 0（剛到站／即將到站／diff<=0，最快）
    //   "0".."60"  -> 該分鐘數
    //   "HH:mm"    -> diff>60 嘅官方時鐘；冇日期，統一排喺分鐘數之後，
    //                 彼此按當日 HH*60+mm 排（跨午夜 +1 會如實排前，見註）
    //   "—"        -> 沒有服務
    //   其他／冇班次 -> 排最後
    // 一個 Int 就夠 compareBy，純函式、離線可測。
    private const val CLOCK_BASE = 1000   // > 60，保證時鐘排喺分鐘數之後
    private const val NO_ARRIVAL = Int.MAX_VALUE

    /**
     * NEARBY_OUT_OF_SERVICE_LAST：非服務時間判定，只認官方即時 ETA 自己
     * 回報嘅訊號（App1933Format.tripOf() 轉出嚟嘅 label / tag），唔用
     * 日曆推算、唔另查網絡、唔捏造服務時段：
     *   - 完全冇班次 -> 非服務時間
     *   - label "—" 或 tag 含「沒有服務／無服務／暫停服務／時段沒有服務」
     * 其餘（"-" 剛到站 / 分鐘數 / HH:mm 時鐘）都係「有顯示到達」。
     */
    fun isOutOfService(card: RouteCard): Boolean {
        val first = card.trips.firstOrNull() ?: return true
        val label = first.label.trim()
        if (label.isEmpty() || label == "—") return true
        val tag = first.tag
        return tag.contains("沒有服務") || tag.contains("無服務") ||
            tag.contains("暫停服務") || tag.contains("時段沒有服務")
    }

    /**
     * NEARBY_SERVICE_TIER：0 = 有官方到達班次（一齊排喺該站較頂部分）；
     * 1 = 非服務時間（全部排喺該車站最底）。tier 係第一排序鍵，所以
     * 非服務時間路線唔會夾喺有班次路線中間。
     */
    fun serviceTier(card: RouteCard): Int = if (isOutOfService(card)) 1 else 0

    /**
     * NEARBY_SAME_ARRIVAL_GROUP：同一個 arrivalMinutes = 同一組「同時
     * 顯示到達」。compareBy 以呢個值做鍵，同值必然連續相鄰、一齊靠前，
     * 唔會被其他分鐘數嘅路線插入；組內先至用路線號／營運商穩定排。
     */
    fun arrivalGroup(card: RouteCard): Int = arrivalMinutes(card)

    /** Pure, offline-testable：卡片「最快一班」嘅可比較分鐘鍵。 */
    fun arrivalMinutes(card: RouteCard): Int {
        val label = card.trips.firstOrNull()?.label?.trim().orEmpty()
        if (label.isEmpty() || label == "—") return NO_ARRIVAL
        if (label == "-") return 0
        val minutes = label.toIntOrNull()
        if (minutes != null) return minutes.coerceAtLeast(0)
        // "20:46" — 官方 diff>60 先會出時鐘；零填充 HH:mm 字典序 = 時間序。
        val parts = label.split(":")
        if (parts.size == 2) {
            val h = parts[0].toIntOrNull()
            val m = parts[1].toIntOrNull()
            if (h != null && m != null && h in 0..23 && m in 0..59) {
                return CLOCK_BASE + h * 60 + m
            }
        }
        return NO_ARRIVAL
    }

    /**
     * 站內排序（三個要求一次過）：
     *  ① 有到達班次一齊排較頂、非服務時間全部落最底（serviceTier）
     *  ② 該車站最快到達路線排最頂（arrivalGroup 升序）
     *  ③ 同時顯示到達（同分鐘／同 "-"／同時鐘）嘅路線成組相鄰、一齊靠前
     *  ④ 組內 (路線號, 營運商, 目的地) 穩定排序，唔 truncate、唔 cut
     */
    fun sortBySoonestArrival(cards: List<RouteCard>): List<RouteCard> =
        cards.sortedWith(
            compareBy<RouteCard> { serviceTier(it) }
                .thenBy { arrivalGroup(it) }
                .thenBy { it.route }
                .thenBy { it.company }
                .thenBy { it.dest }
        )

    /** 一個實體站嘅一組卡片（保持距離序入面嘅原始順序）。 */
    data class NearbyStationGroup(
        val rank: Int,
        val name: String,
        val distanceNote: String,
        val routes: List<String>,
        val cards: List<RouteCard>
    ) {
        val cardCount: Int get() = cards.size
    }

    /** 最頂總覽：全部有班次嘅近站 + 每站全部路線號，唔 truncate。 */
    data class NearbySummary(
        val stationCount: Int,
        val routeCount: Int,
        val lines: List<String>
    )

    /** 主頁 RecyclerView 嘅三種列，純資料、無 Android / 無網絡。 */
    sealed class NearbyRow {
        data class Summary(val data: NearbySummary) : NearbyRow()
        data class Station(val group: NearbyStationGroup) : NearbyRow()
        data class Route(val card: RouteCard) : NearbyRow()
    }

    /**
     * NEARBY_BY_STATION: 由「flat 卡片」變成
     *   [最頂] 所有最近的車站路線總覽（>= 2 個站先出，單站模式唔重複）
     *   [之後] 每個車站一個標題 + 該站所有路線卡片
     *
     * 分站順序 = sortCards() 嘅距離序，所以**最近嘅車站排最頂**；站內
     * 改用 sortBySoonestArrival()（最快／同時到達較頂、非服務時間最底）。
     * 全部卡片都保留，唔 take、唔 cut。
     * 純函式，可離線測。
     */
    fun buildRows(cards: List<RouteCard>): List<NearbyRow> {
        val sorted = sortCards(cards)
        val buckets = LinkedHashMap<Int, MutableList<RouteCard>>()
        for (c in sorted) {
            buckets.getOrPut(c.rank) { ArrayList() }.add(c)
        }
        val groups = ArrayList<NearbyStationGroup>(buckets.size)
        for ((rank, list) in buckets) {
            // 站標題沿用 fetchCards() 嘅 KMB 偏好：一個合併 bucket 入面
            // KMB / CTB 卡片嘅站名可以唔同（CTB_STOP_NAME），sortCards 又
            // 按 company 排，CTB 可能排先。用 KMB 名做組標題先至同
            // 既有「JOINT 保留 KMB 命名」一致；卡片本身仍顯示自己嘅名。
            val preferred = list.firstOrNull { it.company == KMB_CODE } ?: list[0]
            val name = preferred.stopName.trim().ifEmpty { preferred.stopId }
            // NEARBY_SOONEST_FIRST + NEARBY_OUT_OF_SERVICE_LAST：站內卡片
            // 按「有班次較頂 → 最快到達最頂 → 同時到達成組 → 非服務時間最底」
            // 排，第一張就係該車站最快到達路線；總覽每行亦用同一順序。
            // 距離 note 仍由 KMB 偏好卡拎，唔受站內排序影響。
            val ordered = sortBySoonestArrival(list)
            val routes = LinkedHashSet<String>()
            for (c in ordered) routes.add(c.route)
            groups.add(
                NearbyStationGroup(
                    rank, name, preferred.distanceNote,
                    routes.toList(), ordered
                )
            )
        }
        val rows = ArrayList<NearbyRow>(sorted.size + groups.size + 1)
        if (groups.size >= 2) {
            val lines = ArrayList<String>(groups.size)
            for (g in groups) {
                lines.add(g.name + "：" + g.routes.joinToString("、"))
            }
            rows.add(NearbyRow.Summary(NearbySummary(groups.size, sorted.size, lines)))
        }
        for (g in groups) {
            rows.add(NearbyRow.Station(g))
            for (c in g.cards) {
                rows.add(NearbyRow.Route(c))
            }
        }
        return rows
    }

    /** DiffUtil 用嘅穩定身份：ETA 刷新只改 content，唔會成組搬位。 */
    fun rowId(row: NearbyRow): String = when (row) {
        is NearbyRow.Summary -> "S"
        is NearbyRow.Station -> "H|" + row.group.rank
        is NearbyRow.Route -> "R|" + listOf<Any>(
            row.card.rank, row.card.route, row.card.company,
            row.card.dest, row.card.stopId
        ).joinToString("|")
    }

    /** 同站路線集中、按路線號排；全部官方路線都保留，唔 take(N)。 */
    fun sortCards(cards: List<RouteCard>): List<RouteCard> =
        cards.sortedWith(
            compareBy<RouteCard> { it.rank }
                .thenBy { it.route }
                .thenBy { it.company }
                .thenBy { it.dest }
        )
}
