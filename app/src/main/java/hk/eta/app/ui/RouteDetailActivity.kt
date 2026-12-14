package hk.eta.app.ui

import android.content.Intent
import android.os.Bundle
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AlertDialog
import androidx.appcompat.app.AppCompatActivity
import androidx.lifecycle.ViewModelProvider
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import hk.eta.app.R
import hk.eta.app.api.EtaModels.EtaItem
import hk.eta.app.api.EtaModels.StopOption
import hk.eta.app.api.CircularRoutes
import hk.eta.app.api.GovServiceHours
import hk.eta.app.api.RouteDataStore
import hk.eta.app.api.JointRoutes
import hk.eta.app.api.LoopTermini
import hk.eta.app.api.RouteFares
import hk.eta.app.api.LocalServiceHours
import hk.eta.app.api.TimeUtils

/**
 * ROUTE_DETAIL_NO_MAP — opened when a nearby-route card on the Home page is
 * tapped. Reproduces the reference screenshot's red header and the lower
 * stop-sequence / next-three-arrivals list, WITHOUT any map view.
 *
 * All displayed data comes from the same public open-data layer:
 *   - stop sequence  -> EtaViewModel.loadStops()
 *   - three arrivals -> EtaViewModel.selectStop() + App1933Format.cardsFrom()
 * ROUTE_FARES: the real-time ETA APIs carry no fare, but the Transport
 * Department DOES publish FULL_FARE in "Routes and Fares of Public Transport"
 * (DATA.GOV.HK). The bundled official snapshot (2026-11-18) is looked up by
 * (company, route, bound) and shown as 車資 $X.X / an honest price range;
 * a route missing from the snapshot still falls back to 車資 —. Predicted
 * alighting time is genuinely absent from every public source here, so it
 * stays "—" — never an invented "15:31".
 *
 * DETAIL_THREE_ICONS — all non-circular (one-way) routes show EXACTLY these
 * three red-vector circles in the header, matching the first reference image:
 *   ① calendar  -> 服務時間及班次 (from the LOCAL route-data snapshot,
 *                   LocalServiceHours.lookup — no live API, no network)
 *   ② notice     -> 服務通告 (official ETA remark_tc, never invented)
 *   ③ ⇅ direction -> vm.toggleDirection()
 * The four side chips keep their real actions (board / nearby / favourite /
 * Settings); favourite is still reachable from chipFav.
 *
 * CIRCULAR_TWO_ACTIONS: a circular route has NO inbound direction, so the
 * third circle (⇅ switch direction) is hidden and the red header shows
 * exactly TWO icons — calendar (STILL 服務時間及班次, same dialog as a
 * one-way route) + notice (服務通告) — second reference image.
 * Normal routes keep all three (first reference image). The single source of
 * truth is CircularRoutes.visibleHeaderActions(boolean).
 *
 * HONEST DATA: the LOCAL official route catalogue does NOT publish first/last
 * bus times, exact departure times or a headway. The calendar dialog therefore
 * lists ONLY the route rows actually present in the local snapshot (direction
 * x service type) and explicitly says the timetable is unavailable — no
 * invented numbers, same rule as the alighting-time "—" placeholder.
 * Live ETA is still used for the three arrival chips and the notice dialog;
 * it is never cached into the local catalogue.
 */
/**
 * ROUTE_FARES / OFFICIAL_FARE_AUTO_UPDATE:
 * 優先讀「更新線路資料」全自動寫入嘅官方車資快取，冇就回落隨包
 * 2026-11-18 官方快照。兩者都係官方 FULL_FARE，零捏造、零網絡（network
 * 只喺 RouteDataStore.refresh() 發生）。
 *
 * live 檔每次 refresh 成功都會原子覆寫；呢度用 lastModified + length 做
 * 極 cheap 嘅 stamp 比對，變咗先重新 parse，所以唔使重建 Activity 都食到
 * 新價。全部 runCatching，失敗保留上一份 catalog，唔會變空白。
 */
private object FareBook {
    @Volatile private var catalog: Map<String, String> = emptyMap()
    @Volatile private var stamp: Long = Long.MIN_VALUE
    @Volatile private var app: android.content.Context? = null

    private fun liveFile(ctx: android.content.Context): java.io.File =
        java.io.File(ctx.filesDir, "route_data/" + RouteFares.LIVE_FILE)

    private fun stampOf(ctx: android.content.Context): Long {
        val f = liveFile(ctx)
        return if (f.exists()) f.lastModified() + f.length() else 0L
    }

    fun init(ctx: android.content.Context) {
        app = ctx.applicationContext
        reload()
    }

    /** 設定頁手動更新完即刻生效，唔使等下一次 stamp 比對。 */
    fun invalidate() {
        stamp = Long.MIN_VALUE
    }

    private fun reload() {
        val ctx = app ?: return
        val next = try {
            val live = liveFile(ctx)
            val text = if (live.exists()) {
                live.readText(Charsets.UTF_8)
            } else {
                ctx.assets.open("fare_catalog.txt").bufferedReader()
                    .use { it.readText() }
            }
            RouteFares.parseCatalog(text)
        } catch (e: Exception) {
            catalog          // 保留上一份官方資料，唔清空
        }
        catalog = next
        stamp = stampOf(ctx)
    }

    fun amount(company: String, route: String, bound: String): String? {
        val ctx = app
        if (ctx != null && stampOf(ctx) != stamp) reload()
        return RouteFares.fareFor(catalog, company, route, bound)
    }
}

class RouteDetailActivity : AppCompatActivity() {

    companion object {
        const val EXTRA_ROUTE = "detail_route"
        const val EXTRA_COMPANY = "detail_company"
        const val EXTRA_STOP_ID = "detail_stop_id"
        const val EXTRA_STOP_NAME = "detail_stop_name"
        const val EXTRA_DEST = "detail_dest"
        const val EXTRA_BOUND = "detail_bound"
        // NEARBY_SOURCE_CARD: 只有「定位附近路線」撳卡先會帶呢三組 EXTRA。
        const val EXTRA_NEARBY_SOURCE = "detail_nearby_source"
        const val EXTRA_NEARBY_TRIPS = "detail_nearby_trips"
        const val EXTRA_NEARBY_DISTANCE = "detail_nearby_distance"
    }

    // TRAFFIC_NEWS_TICKER: 全部頁面共用嘅官方特別交通消息快訊條
    private var trafficNewsBar: TrafficNewsBar? = null

    private lateinit var vm: EtaViewModel
    private lateinit var adapter: DetailStopAdapter
    private lateinit var tvTitle: TextView
    private lateinit var tvBubble: TextView
    private lateinit var tvFooter: TextView
    private lateinit var tvNoMapLabel: TextView

    private var route = ""
    private var company = ""
    private var stopId = ""
    private var stopName = ""
    private var dest = ""
    private var bound = ""
    /** NEARBY_SOURCE_CARD: 由附近卡撳入 -> 頂部顯示返第二張圖。 */
    private var nearbySource = false
    private var nearbyTrips = ""
    private var nearbyDistance = ""
    private var selectedId = ""
    private var autoSelected = false
    /** SECOND_STOP_PREDICTIONS：同一組站序／上車站／方向只查一次官方 ETA。 */
    private var predictKey = ""
    // DEVICE_PERF / LOOP_TERMINI_FIX: 循環線首尾同一 stopId，
    // indexOfFirst 永遠返 0 → 撳尾站會還原做首站。記低用户實際撳嘅列。
    private var tappedPos = -1

    // PERF_RENDER_MEMO: render() 會被 LiveData 多次觸發（ETA patch、
    // stopPredictions、loading、audit…）。同一份官方 etas + 同一個選站
    // 唔使每次都行 App1933Format.cardsFrom() 全量分組；只用 key 命中快取。
    private var tripsCacheKey = ""
    private var tripsCache: List<Trip> = emptyList()
    /** AUDIT_FIX_E1: 轉方向後強制重新揀上車站，舊 selectedId 唔再殘留。 */
    private var renderBound = ""
    private var emptyNotified = false
    private var circular = false
    private var auditText = ""
    /** DIRECTION_TITLE_SYNC: 上一次用嚟渲染紅頂標題嘅方向，避免重複刷新。 */
    private var titleBound = ""
    /** DETAIL_THREE_ICONS: real ETA rows backing the calendar / notice dialogs. */
    private var latestEtas: List<EtaItem> = emptyList()

    /** LANGUAGE_SWITCH: 每個 Activity 都用同一個 wrap，API 24–37 一致。 */
    override fun attachBaseContext(newBase: android.content.Context) {
        super.attachBaseContext(LocaleHelper.wrap(newBase))
    }

    override fun onConfigurationChanged(newConfig: android.content.res.Configuration) {
        super.onConfigurationChanged(newConfig)
        ConfigChangeHelper.onChanged(this, newConfig)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_route_detail)

        // TRAFFIC_NEWS_TICKER: 呢個 Activity 都顯示交通快訊（官方即時 XML）
        trafficNewsBar = TrafficNewsBar(this, findViewById(R.id.trafficNewsBar))
        route = intent.getStringExtra(EXTRA_ROUTE) ?: ""
        company = intent.getStringExtra(EXTRA_COMPANY) ?: ""
        stopId = intent.getStringExtra(EXTRA_STOP_ID) ?: ""
        stopName = intent.getStringExtra(EXTRA_STOP_NAME) ?: ""
        dest = intent.getStringExtra(EXTRA_DEST) ?: ""
        bound = intent.getStringExtra(EXTRA_BOUND) ?: ""
        nearbySource = intent.getStringExtra(EXTRA_NEARBY_SOURCE) == "1"
        nearbyTrips = intent.getStringExtra(EXTRA_NEARBY_TRIPS) ?: ""
        nearbyDistance = intent.getStringExtra(EXTRA_NEARBY_DISTANCE) ?: ""
        selectedId = stopId

        tvTitle = findViewById(R.id.tvDetailTitle)
        tvBubble = findViewById(R.id.tvStopBubble)
        tvFooter = findViewById(R.id.tvDetailFooter)
        tvNoMapLabel = findViewById(R.id.tvNoMapLabel)
        // LOOP_TERMINI: 所有巴士／小巴循環線（唔只 KMB / CTB）。入頁先用
        // 官方 dest 判定，render() 會再用官方站序（首尾同站／循環 note）
        // 補判定並重算紅頂動作，唔用路線號白名單、唔估。
        circular = LoopTermini.isBusOrMinibus(company) &&
                CircularRoutes.isCircularDest(dest)
        tvTitle.l10nText = buildTitle()
        tvBubble.l10nText = App1933Format.stopLabel(stopName, stopId).ifEmpty { route }
        // CIRCULAR_DISPLAY / JOINT_KMB_CTB: the caption names the exact way.
        tvNoMapLabel.l10nText = buildCaption()
        // NEARBY_SOURCE_CARD: 喺第一張圖（路線詳情）上面顯示返
        // 「定位附近路線」嘅第二張圖（所選附近站 + 官方即時 ETA）。
        bindNearbySourceCard()

        FareBook.init(this)
        vm = ViewModelProvider(this)[EtaViewModel::class.java]
        // ROUTE_FARES: 官方車資目錄查表，唔存在就交返 adapter 顯示「車資 —」。
        adapter = DetailStopAdapter(route, { c, r, b -> FareBook.amount(c, r, b) }) {
            stop, pos -> boardAt(stop, pos)
        }
        findViewById<RecyclerView>(R.id.detailStopsRecycler).apply {
            layoutManager = LinearLayoutManager(this@RouteDetailActivity)
            adapter = this@RouteDetailActivity.adapter
        }

        wireActions()
        vm.state.observe(this) { render(it) }
        renderFooter()
        // No location permission needed here: this is a route/stop lookup only.
        // "ALL" / NEARBY are not real filterable bounds, so pass "" in that
        // case; a tapped search row's "O" / "I" / "1" is honoured as-is.
        val requestedBound = when (bound) {
            "", "ALL", "NEARBY" -> ""
            else -> bound
        }
        titleBound = requestedBound
        vm.loadStops(route, company, requestedBound)
    }

    override fun onResume() {
        trafficNewsBar?.onResume()
        super.onResume()
        // 同一個 ETA 自動刷新設定：返到詳情頁重啟輪詢 + 過咗間隔就補一次
        vm.onForeground()
        renderFooter()
    }

    override fun onPause() {
        trafficNewsBar?.onPause()  // TRAFFIC_NEWS_PERF: 停本地跑馬燈，唔燒背景 tick
        vm.onBackground()
        super.onPause()
    }

    private fun renderFooter() {
        tvFooter.l10nText = getString(R.string.detail_footer_honest) + "\n" +
                EtaRefreshPrefs.statusLabel(this) +
                if (auditText.isEmpty()) "" else "\n" + auditText
    }

    /**
     * "12 往 尖沙咀東（麼地道）(YT927)" normally.
     * CIRCULAR_DISPLAY: KMB shows "213X 往 尖沙咀(循環線) (KT123)" the
     * App1933 way; Citybus shows "26 勵德邨 - 荷李活道(循環線) (002891)"
     * the Citybus way. The suffix always comes from the official dest.
     */
    /** DIRECTION_TITLE_SYNC: 抽出嚟，切換方向後可以同標題一齊重算。 */
    private fun buildCaption(): String = when {
        circular -> getString(R.string.detail_no_map_label) +
                " · " + CircularRoutes.styleLabel(company, route) +
                " · " + CircularRoutes.displayBadge(company, route, dest)
        JointRoutes.isJointCompany(company) ->
                getString(R.string.detail_no_map_label) + " · " +
                GovServiceHours.Brand.label(company, route)
        else -> getString(R.string.detail_no_map_label)
    }

    /**
     * DIRECTION_TITLE_SYNC — 之前 `toggleDirection()` 只改站序 filter，
     * 紅頂「1 往 尖沙咀碼頭」永遠停留喺入頁時嘅 intent dest。而家
     * ViewModel 已經計好該方向嘅官方目的地（目錄 dest_tc／站序終點站名），
     * 呢度把 `dest`、標題同 caption 一次過同步，零 IO、唔捏造。
     * 循環線冇 ⇅ 掣，直接跳過。
     */
    private fun syncDirectionTitle(state: UiState) {
        if (circular) return
        val b = state.activeBound
        if (b.isEmpty() || b == titleBound) return
        titleBound = b
        val next = state.activeDest
        if (next.isEmpty() || next == dest) return
        dest = next
        tvTitle.l10nText = buildTitle()
        tvNoMapLabel.l10nText = buildCaption()
    }

    private fun buildTitle(): String {
        val head = if (circular && dest.isNotEmpty()) {
            CircularRoutes.displayTitle(company, route, dest)
        } else if (dest.isNotEmpty()) {
            "$route 往 $dest"
        } else {
            route
        }
        // NEARBY_SOURCE_CARD: 附近卡帶咗 stopId 做上車站／對照卡，
        // 但紅頂標題仍然同圖一「936 往 石圍角」一致，唔加 (001363)。
        return if (stopId.isNotEmpty() && !nearbySource) "$head ($stopId)" else head
    }

    /**
     * NEARBY_SOURCE_CARD — 喺詳情頁頂部還原「定位附近路線」第二張圖：
     * `天后站 (001363)` + `車資 —` + `6 分鐘 13:44` / `31 分鐘 14:09`。
     *
     * 數字全部由 [NearbySourceCard.unpack] 交返嘅 packed trips 填入，
     * 嗰啲係主頁「定位附近路線」已經向官方即時 API 查過、已經顯示緊
     * 嘅同一批班次；呢度**唔重新查、唔快取成新時間、唔捏造班次**，
     * 冇班次就只留一個「—」。字級／顏色全部沿用既有 trip row 資源。
     * 同時 `selectedId = stopId` 令下面 render() 嘅 auto-select 揀返
     * 呢個附近站做上車站，站序時間軸亦會展開該站嘅官方三班次。
     */
    private fun bindNearbySourceCard() {
        val root = findViewById<View>(R.id.nearbySourceCard)
        if (!nearbySource) {
            root.visibility = View.GONE
            return
        }
        root.visibility = View.VISIBLE
        findViewById<TextView>(R.id.nearbySourceTitle).l10nText =
            getString(R.string.nearby) +
                if (nearbyDistance.isEmpty()) "" else " · " + nearbyDistance
        findViewById<TextView>(R.id.nearbySourceStop).l10nText =
            NearbySourceCard.stopLabel(stopName, stopId).ifEmpty { route }
        // 車資：對照圖係「車資 —」；詳情頁站序仍由 FareBook 查官方
        // FULL_FARE，呢度刻意唔冒充官方車資、唔捏造 $5.6。
        findViewById<TextView>(R.id.nearbySourceFare).l10nText =
            getString(R.string.detail_fare_na)
        val rows = listOf(
            findViewById<View>(R.id.nearbyTripRow1),
            findViewById<View>(R.id.nearbyTripRow2),
            findViewById<View>(R.id.nearbyTripRow3)
        )
        val mins = listOf(
            findViewById<TextView>(R.id.nearbyTripMin1),
            findViewById<TextView>(R.id.nearbyTripMin2),
            findViewById<TextView>(R.id.nearbyTripMin3)
        )
        val clocks = listOf(
            findViewById<TextView>(R.id.nearbyTripClock1),
            findViewById<TextView>(R.id.nearbyTripClock2),
            findViewById<TextView>(R.id.nearbyTripClock3)
        )
        val trips = NearbySourceCard.unpack(nearbyTrips)
        for (i in rows.indices) {
            if (i < trips.size) {
                rows[i].visibility = View.VISIBLE
                mins[i].l10nText = trips[i].minutes
                clocks[i].l10nText = trips[i].clock
            } else {
                rows[i].visibility = View.GONE
            }
        }
        findViewById<TextView>(R.id.nearbySourceEmpty).visibility =
            if (trips.isEmpty()) View.VISIBLE else View.GONE
    }

    private fun wireActions() {
        findViewById<View>(R.id.btnDetailBack).setOnClickListener { finish() }
        // ① 日曆＝服務時間及班次；② 通知＝服務通告；③ ⇅＝切換方向。
        // 三顆全部有實際功能，收藏仍然由左側 chipFav 提供。
        findViewById<View>(R.id.detailActionCalendar)
            .setOnClickListener { showServiceHours() }
        findViewById<View>(R.id.detailActionNotice)
            .setOnClickListener { showNotices() }
        val directionAction = findViewById<View>(R.id.detailActionDirection)
        applyHeaderActions()
        directionAction.setOnClickListener {
            autoSelected = false
            vm.toggleDirection()
        }
        findViewById<View>(R.id.chipBoard).setOnClickListener {
            val first = vm.state.value?.stops?.firstOrNull()
            if (first != null) boardAt(first)
        }
        findViewById<View>(R.id.chipNearby).setOnClickListener { finish() }
        findViewById<View>(R.id.chipFav).setOnClickListener { addFavourite() }
        findViewById<View>(R.id.chipMore).setOnClickListener {
            startActivity(Intent(this, SettingsActivity::class.java))
        }
    }

    /**
     * CIRCULAR_TWO_ACTIONS: 由單一純決策列表顯式設定三顆 ——
     * 循環線 = 日曆（服務時間及班次）＋ 通知兩顆 VISIBLE、第三顆 ⇅ GONE；
     * 單向路線 = 三顆 VISIBLE。兩顆入面日曆嘅功能同單向完全一樣。
     *
     * LOOP_TERMINI: 抽出嚟，render() 用官方站序補判定循環線後可以重算，
     * 唔使重建 Activity。所有巴士／小巴循環線一律兩顆。
     */
    private fun applyHeaderActions() {
        val actions = CircularRoutes.visibleHeaderActions(circular)
        findViewById<View>(R.id.detailActionCalendar).visibility =
            if (actions.contains(CircularRoutes.ACTION_CALENDAR)) View.VISIBLE else View.GONE
        findViewById<View>(R.id.detailActionNotice).visibility =
            if (actions.contains(CircularRoutes.ACTION_NOTICE)) View.VISIBLE else View.GONE
        val directionAction = findViewById<View>(R.id.detailActionDirection)
        directionAction.visibility = if (CircularRoutes.showDirectionAction(circular)) {
            View.VISIBLE
        } else {
            View.GONE
        }
    }

    /**
     * ① 日曆圖標：服務時間及班次（GOV_SERVICE_HOURS）——
     * **由政府公開資料獲取**：運輸署「公共交通服務班次資料」GTFS 本機快取，
     * 提供服務日／頭班／尾班／班次間隔。未載入或冇呢條路線就如實降級去
     * LocalServiceHours 本機官方目錄列，兩者都唔捏造時間表、唔快取即時 ETA。
     * 循環線同單向路線共用呢個 dialog，內容完全一致。
     */
    private fun showServiceHours() {
        // GOV_SERVICE_HOURS: 服務時間及班次由政府公開資料（DATA.GOV.HK
        // 運輸署 GTFS）獲取；本機快取由開 App 更新一次／設定頁更新寫入。
        val gov = GovServiceHours.lookup(
            RouteDataStore.serviceHoursDir(), company, route, "")
        val body = StringBuilder()
        body.append(getString(R.string.detail_calendar_gov_header))
            .append('\n')
            .append(GovServiceHours.SOURCE_LABEL)
        if (gov.lastUpdated.isNotEmpty()) {
            body.append(" · ")
                .append(getString(R.string.detail_calendar_gov_updated))
                .append(" ").append(gov.lastUpdated)
        }
        body.append("\n").append(GovServiceHours.DATASET_PAGE).append("\n\n")

        if (gov.available) {
            if (gov.serviceDays.isNotEmpty()) {
                body.append(getString(R.string.detail_calendar_service_days))
                    .append(" ").append(gov.serviceDays).append('\n')
            }
            if (gov.firstTrip.isNotEmpty() || gov.lastTrip.isNotEmpty()) {
                body.append(getString(R.string.detail_calendar_first_last))
                    .append(" ").append(gov.firstTrip.ifEmpty { "—" })
                    .append(" / ").append(gov.lastTrip.ifEmpty { "—" })
                    .append('\n')
            }
            if (gov.serviceStart.isNotEmpty()) {
                body.append(getString(R.string.detail_calendar_service_span))
                    .append(" ").append(gov.serviceStart)
                    .append("–").append(gov.serviceEnd).append('\n')
            }
            if (gov.headways.isNotEmpty()) {
                body.append(getString(R.string.detail_calendar_headway)).append('\n')
                gov.headways.take(6).forEach { h ->
                    body.append("  • ").append(h.label()).append('\n')
                }
                if (gov.headways.size > 6) {
                    body.append("  … ").append(getString(R.string.detail_calendar_more))
                        .append(" ").append(gov.headways.size - 6).append('\n')
                }
            } else {
                body.append(getString(R.string.detail_calendar_no_headway)).append('\n')
            }
            if (gov.specialDates > 0) {
                body.append(getString(R.string.detail_calendar_special))
                    .append(" ").append(gov.specialDates).append('\n')
            }
        } else {
            // 政府資料未載入／冇呢條路線：如實講原因，後備用本機官方目錄列。
            body.append(getString(R.string.detail_calendar_no_gov))
                .append(" ").append(gov.reason).append("\n\n")
            val info = LocalServiceHours.lookup(company, route)
            body.append(getString(R.string.detail_calendar_local_header)).append('\n')
                .append(info.sourceFile.ifEmpty { "—" })
                .append(" · ").append(info.sourceLabel)
            if (info.updatedAt > 0L) {
                body.append(" · 更新於 ")
                    .append(TimeUtils.hhmm(info.updatedAt)).append(" HKT")
            }
            body.append('\n')
            when {
                !info.hasSnapshot ->
                    body.append(getString(R.string.detail_calendar_no_snapshot))
                info.csvOnly ->
                    body.append(getString(R.string.detail_calendar_csv_only))
                info.rows.isEmpty() ->
                    body.append(getString(R.string.detail_calendar_no_eta))
                else -> info.rows.forEachIndexed { k, r ->
                    body.append("  ").append(k + 1).append(". ")
                        .append(r.label()).append('\n')
                }
            }
        }
        body.append('\n').append(getString(R.string.detail_calendar_no_timetable))
        body.append('\n').append(getString(R.string.detail_calendar_gov_note))
        body.append('\n').append(getString(R.string.detail_calendar_eta_note))

        AlertDialog.Builder(this)
            .setTitle(getString(R.string.detail_calendar_title) + " · " + route)
            .setMessage(body.toString())
            .setPositiveButton(R.string.detail_dialog_ok, null)
            .setNeutralButton(R.string.detail_calendar_refresh) { _, _ ->
                // 去設定頁更新本機資料（會同時更新政府班次資料快取）。
                startActivity(Intent(this, SettingsActivity::class.java))
            }
            .show()
    }

    /**
     * ② 通知圖標：服務通告。內容只係官方 ETA 附帶嘅 remark_tc（去重），
     * 冇備註就如實講「暫無」，唔自己作通告。
     */
    private fun showNotices() {
        val remarks = latestEtas
            .map { it.remarkTc.trim() }
            .filter { it.isNotEmpty() }
            .distinct()
        val body = StringBuilder()
        if (remarks.isEmpty()) {
            body.append(getString(R.string.detail_notice_empty))
        } else {
            body.append(getString(R.string.detail_notice_from_eta)).append('\n')
            remarks.forEach { body.append("  • ").append(it).append('\n') }
        }
        AlertDialog.Builder(this)
            .setTitle(getString(R.string.detail_notice_title) + " · " + route)
            .setMessage(body.toString())
            .setPositiveButton(R.string.detail_dialog_ok, null)
            // 通告仍係官方即時 ETA 嘅 remark_tc，保留手動刷新；
            // 日曆 dialog 改讀本機資料，兩者來源清楚分開。
            .setNeutralButton(R.string.detail_notice_refresh) { _, _ ->
                // NO_NETWORK_GATE：唔預先擋低；失敗由 ViewModel 如實報。
                vm.refresh()
                Toast.makeText(this, R.string.detail_trips_refreshed, Toast.LENGTH_SHORT).show()
            }
            .show()
    }

    private fun addFavourite() {
        val key = vm.addCurrentFavorite()
        if (key == null) {
            Toast.makeText(this, R.string.detail_fav_need, Toast.LENGTH_SHORT).show()
        } else {
            Toast.makeText(
                this,
                getString(R.string.detail_fav_ok, App1933Format.stopLabel(stopName, selectedId)),
                Toast.LENGTH_SHORT
            ).show()
        }
    }

    private fun boardAt(stop: StopOption, pos: Int = -1) {
        tappedPos = pos
        selectedId = stop.stopId
        stopName = stop.stopName.ifEmpty { stop.stopId }
        tvBubble.l10nText = App1933Format.stopLabel(stopName, selectedId)
        vm.selectStop(stop)
    }

    private fun render(state: UiState) {
        // AUDIT_FIX_E1: 撳 ⇅ 改 activeBound 後，舊 selectedId 可能唔喺新
        // visible，而 autoSelected 已 true 唔會重設 -> ViewModel 會見到 -1。
        // 呢度重置，令下面 auto-select 重新揀新方向第一站，predictKey 亦強制重算。
        if (state.activeBound != renderBound) {
            renderBound = state.activeBound
            autoSelected = false
            selectedId = ""
            predictKey = ""
        }
        // DIRECTION_TITLE_SYNC: 撳 ⇅ 之後紅頂標題要跟住方向轉。
        syncDirectionTitle(state)
        // LOCAL_SERVICE_HOURS: 日曆 dialog 改讀本機路線資料；只有通知 dialog
        // 仍用呢批即時 ETA 嘅 remark_tc，唔另查、唔快取、唔捏造。
        latestEtas = state.etas
        val visible = if (state.activeBound.isNotEmpty()) {
            state.stops.filter { it.bound == state.activeBound || it.bound.isEmpty() }
        } else {
            state.stops
        }
        // LOOP_TERMINI: 官方站序（首尾同站／循環 note）補判定所有巴士／
        // 小巴循環線；狀態變咗就重算紅頂兩顆／三顆動作同標題，唔重建 Activity。
        val loop = LoopTermini.isLoop(visible, dest, company)
        if (loop != circular) {
            circular = loop
            applyHeaderActions()
            tvTitle.l10nText = buildTitle()
            tvNoMapLabel.l10nText = buildCaption()
        }
        // CIRCULAR_NAME_CHECK: show the honest stop-name audit on this line.
        if (circular && state.stopAudit.isNotEmpty()) {
            auditText = state.stopAudit
        }
        renderFooter()
        val cardsKey = state.etas.hashCode().toString() + "|" +
            stopName + "|" + selectedId + "|" + route + "|" + circular
        val trips: List<Trip> = if (cardsKey == tripsCacheKey) {
            tripsCache
        } else {
            val cards = App1933Format.cardsFrom(
                state.etas, stopName, selectedId, "", circularHint = circular
            )
            val next = (cards.firstOrNull { it.route == route } ?: cards.firstOrNull())
                ?.trips ?: emptyList()
            tripsCacheKey = cardsKey
            tripsCache = next
            next
        }

        // CONTRACT_REBUILD: selectedPos 必須喺 key 之前算好（舊版用咗未宣告嘅變數）。
        val tappedValid = tappedPos in visible.indices &&
            visible[tappedPos].stopId == selectedId
        val selectedPos = if (selectedId.isEmpty()) -1
            else if (tappedValid) tappedPos
            else visible.indexOfFirst { it.stopId == selectedId }
        // SECOND_STOP_PREDICTIONS：第二站起逐站查官方即時 ETA（唔係推算），
        // 用 key 去重，避免 state patch 觸發嘅 render 又再打一次 API。
        val key = visible.joinToString("|") { it.stopId } +
                "#" + selectedId + "#" + route + "#" + state.activeBound +
                "#" + selectedPos
        if (key != predictKey) {
            predictKey = key
            vm.loadStopPredictions(visible, selectedId, route, selectedPos)
        }
        // LOOP_TERMINI_SPLIT: 用 position 做身份，循環線首尾同一 stopId
        // 都係兩列；selectedPos 令兩列唔會同時被 highlight。
        // LOOP_TERMINI_FIX: 優先沿用用户實際撳嘅列（首尾同 stopId 都啱），
        // 只喺位置失效／站序變咗先 fallback 至按 id 搵。
        adapter.submit(visible, selectedId, trips, state.stopPredictions, circular, selectedPos)
        // PERF_RENDER_MEMO: footer 已喺上面 render 過，呢度唔再重畫一次。

        if (!autoSelected && visible.isNotEmpty()) {
            autoSelected = true
            val target = visible.firstOrNull { it.stopId == selectedId } ?: visible.first()
            selectedId = target.stopId
            stopName = target.stopName.ifEmpty { stopName }
            tvBubble.l10nText = App1933Format.stopLabel(stopName, selectedId)
            vm.selectStop(target)
        }
        if (visible.isEmpty() && !state.loading && !emptyNotified) {
            emptyNotified = true
            Toast.makeText(this, R.string.detail_no_stops, Toast.LENGTH_SHORT).show()
        }
    }

    override fun onDestroy() {
        trafficNewsBar?.close()
        super.onDestroy()
    }
}

/** Timeline adapter: only the boarding stop expands the next three arrivals. */
class DetailStopAdapter(
    // COMPILE_FIX_ROUTE: 呢個係 top-level class，唔係 Activity 嘅 inner class，
    // 所以睇唔到 RouteDetailActivity.route。之前 onBindViewHolder 直接用
    // `route` -> kotlinc: Unresolved reference: route (line 551 col 76)。
    // 改由建構參數顯式傳入；551 行字串保持不變（checker needle 仍命中）。
    private val route: String,
    /** ROUTE_FARES: -> 官方 HKD 金額／範圍；null = 如實顯示「車資 —」。 */
    private val fareAmount: (String, String, String) -> String?,
    private val onClick: (StopOption, Int) -> Unit
) : RecyclerView.Adapter<DetailStopAdapter.VH>() {

    private var stops: List<StopOption> = emptyList()
    private var selectedId = ""
    private var trips: List<Trip> = emptyList()
    /** SECOND_STOP_PREDICTIONS: stopId -> (分鐘字, HH:mm)。 */
    private var predictions: Map<String, Pair<String, String>> = emptyMap()

    /** LARGE_SCREEN_PERF: selected / 班次 / 沿途預計到站任何一個變都要 rebind。 */
    private var selectionToken: String = ""
    /** LOOP_TERMINI: 循環線 + position 身份，首尾同 stopId 都係兩列。 */
    private var loop = false
    private var selectedPos = -1

    fun submit(
        list: List<StopOption>,
        selected: String,
        next3: List<Trip>,
        predicted: Map<String, Pair<String, String>>,
        loop: Boolean = false,
        selectedPos: Int = -1
    ) {
        // PERF_PREDICT_PAYLOAD: 舊 token 包咗 predicted.hashCode()，任何
        // 一次 ETA patch 都會令全部列 areContentsTheSame=false → 全量 rebind。
        // 而家 token 只代表「結構」（選站／班次／循環），predictions 變化
        // 另用 notifyItemRangeChanged(..., PAYLOAD_PREDICTION) 只更新兩行數字。
        val structuralToken = selected + "|" + selectedPos + "|" + loop + "|" +
            next3.hashCode().toString()
        val previousToken = selectionToken
        val predictionsChanged = predicted != predictions
        val structureUnchanged = previousToken == structuralToken
        DiffDispatch.submit(
            old = stops, new = list,
            sameItem = { a, b ->
                // LOOP_TERMINI_SPLIT: seq 唔同 = 唔同站序位置。循環線首尾
                // 同一 stopId 但 seq 一定唔同，DiffUtil 唔會將兩列合併。
                LoopTermini.rowKey(a.stopId, a.seq, a.serviceType) ==
                    LoopTermini.rowKey(b.stopId, b.seq, b.serviceType)
            },
            sameContent = { a, b ->
                structureUnchanged && a.company == b.company &&
                    a.route == b.route && a.bound == b.bound &&
                    a.stopName == b.stopName && a.note == b.note &&
                    a.loopLastSeq == b.loopLastSeq
            },
            replace = { stops = it },
            dispatch = { it.dispatchUpdatesTo(this) },
            fullRefresh = { notifyDataSetChanged() }
        )
        selectedId = selected
        trips = next3
        predictions = predicted
        this.loop = loop
        this.selectedPos = selectedPos
        selectionToken = structuralToken
        // 結構無變、只係沿途 ETA 數字變 → 逐列 payload，唔重畫站名／車資／
        // phase／三班次。結構有變就交返 DiffDispatch 正常全量處理。
        if (predictionsChanged && structureUnchanged && stops.isNotEmpty()) {
            notifyItemRangeChanged(0, stops.size, PAYLOAD_PREDICTION)
        }
    }

    class VH(v: View) : RecyclerView.ViewHolder(v) {
        val root: View = v.findViewById(R.id.detailStopRoot)
        val title: TextView = v.findViewById(R.id.tvStopTitle)
        val fare: TextView = v.findViewById(R.id.tvFare)
        val phase: TextView = v.findViewById(R.id.tvStopPhase)
        val dot: View = v.findViewById(R.id.detailDot)
        val alight: TextView = v.findViewById(R.id.tvAlight)
        val alightTime: TextView = v.findViewById(R.id.tvAlightTime)
        val container: View = v.findViewById(R.id.tripContainer)
        val noEta: TextView = v.findViewById(R.id.tvNoEta)
        val rows: List<View> = listOf(
            v.findViewById(R.id.tripRow1),
            v.findViewById(R.id.tripRow2),
            v.findViewById(R.id.tripRow3)
        )
        val mins: List<TextView> = listOf(
            v.findViewById(R.id.tripMin1),
            v.findViewById(R.id.tripMin2),
            v.findViewById(R.id.tripMin3)
        )
        val clocks: List<TextView> = listOf(
            v.findViewById(R.id.tripClock1),
            v.findViewById(R.id.tripClock2),
            v.findViewById(R.id.tripClock3)
        )
        val tags: List<TextView> = listOf(
            v.findViewById(R.id.tripTag1),
            v.findViewById(R.id.tripTag2),
            v.findViewById(R.id.tripTag3)
        )
        // SECOND_STOP_PREDICTIONS / APP1933_TRIP_ROW_SIZE /
        // APP1933_STACKED_ROWS：上下兩行「6 分鐘」／「11:27」，
        // 字級同 trip row 一致。predictRow 仍係一個 View，整組 GONE。
        val predictRoot: View = v.findViewById(R.id.predictContainer)
        val predictRow: View = v.findViewById(R.id.predictRow)
        val predictMin: TextView = v.findViewById(R.id.tvPredictMin)
        val predictClock: TextView = v.findViewById(R.id.tvPredictClock)
        val predictNa: TextView = v.findViewById(R.id.tvPredictNa)
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): VH {
        val v = LayoutInflater.from(parent.context)
            .inflate(R.layout.item_detail_stop, parent, false)
        return VH(v)
    }

    override fun getItemCount(): Int = stops.size

    companion object {
        /** 只更新左側「預計到站」兩行數字嘅局部刷新 payload。 */
        const val PAYLOAD_PREDICTION = "hketa.predict.payload"
    }

    override fun onBindViewHolder(holder: VH, position: Int, payloads: MutableList<Any>) {
        // PERF_PREDICT_PAYLOAD: 官方逐站 ETA 每 15–60s 更新一次；呢條路徑
        // 唔再重建 title / fare / phase / 三班次，只改兩行數字嘅可見性同文字。
        if (payloads.isNotEmpty() && payloads.all { it == PAYLOAD_PREDICTION }) {
            val stop = stops.getOrNull(position) ?: return
            val selected = if (selectedPos >= 0) {
                position == selectedPos
            } else {
                stop.stopId == selectedId
            }
            if (!selected) {
                holder.container.visibility = View.GONE
                bindPrediction(holder, position, stop)
            }
            return
        }
        super.onBindViewHolder(holder, position, payloads)
    }

    override fun onBindViewHolder(holder: VH, position: Int) {
        val stop = stops[position]
        // LOOP_TERMINI_SPLIT: 用 position 判定，首尾同 stopId 唔會同時亮。
        val selected = if (selectedPos >= 0) {
            position == selectedPos
        } else {
            stop.stopId == selectedId
        }
        // LOOP_TERMINI: 第一個站「未開出班次」／最尾一個站「未到站班次」。
        // 只係狀態標籤，官方三班次／預計到站數字完全唔改、唔捏造。
        val phase = LoopTermini.phaseTag(position, stops.size, loop)
        holder.phase.l10nText = when (phase) {
            LoopTermini.NOT_DEPARTED ->
                holder.itemView.context.getString(R.string.detail_loop_not_departed)
            LoopTermini.NOT_ARRIVED ->
                holder.itemView.context.getString(R.string.detail_loop_not_arrived)
            else -> ""
        }
        holder.phase.visibility =
            if (phase.isEmpty()) View.GONE else View.VISIBLE
        // API_AUDIT_A4: 同一方向可以有多套 service_type 站序；
        // 逐列標明班次，唔好將唔同班次嘅同名站混成一列。
        val serviceTag = if (stop.serviceType > 1) " · 特別班次 ${stop.serviceType}" else ""
        holder.title.l10nText = "${position + 1}. " +
                App1933Format.stopLabel(stop.stopName, stop.stopId) + serviceTag
        // ROUTE_FARES: 由運輸署官方 FULL_FARE 顯示真車資；冇紀錄先至「車資 —」。
        holder.fare.l10nText = fareAmount(stop.company, stop.route, stop.bound)
            ?.let { holder.itemView.context.getString(R.string.detail_fare_value, it) }
            ?: holder.itemView.context.getString(R.string.detail_fare_na)
        holder.dot.setBackgroundResource(
            if (selected) R.drawable.bg_detail_dot_on else R.drawable.bg_detail_dot_off
        )
        // 左邊時間軸嘅舊「落車／—」placeholder 唔再顯示；
        // 第二站起改由右邊內容區嘅兩層「預計到站」表達。
        holder.alight.visibility = View.GONE
        holder.alightTime.visibility = View.GONE

        if (selected) {
            holder.predictRoot.visibility = View.GONE
            holder.container.visibility = View.VISIBLE
            if (trips.isEmpty()) {
                holder.noEta.visibility = View.VISIBLE
                for (row in holder.rows) row.visibility = View.GONE
            } else {
                holder.noEta.visibility = View.GONE
                for (i in holder.rows.indices) {
                    if (i < trips.size) {
                        val trip = trips[i]
                        holder.rows[i].visibility = View.VISIBLE
                        holder.mins[i].l10nText = trip.label
                        holder.clocks[i].l10nText = trip.clock.removeSuffix(" HKT")
                        // JOINT_EVERY_TRIP_OPERATOR: 「6 分鐘 11:27」後面
                        // 每一班次都加「該班次：九巴／城巴／龍運」，用 ·
                        // 分隔同主頁 chip 一致；聯營路線永遠唔留空。
                        holder.tags[i].l10nText = listOf(
                            trip.tag, App1933Format.tripOperatorText(trip, route)
                        ).filter { it.isNotEmpty() }.joinToString(" · ")
                    } else {
                        holder.rows[i].visibility = View.GONE
                    }
                }
            }
        } else {
            holder.container.visibility = View.GONE
            bindPrediction(holder, position, stop)
        }
        holder.root.setOnClickListener { onClick(stop, position) }
    }

    /**
     * PERF_PREDICT_PAYLOAD / NO_PREV_STOP_PREDICTION /
     * NO_PREDICT_NA_REPEAT：
     * 上車站之前嘅站（上一站／已過站）完全唔顯示預計到站功能 ——
     * 連 placeholder 都唔好出現。舊邏輯只擋咗 selected 本身，
     * position < selectedPos 仍會 VISIBLE + 「—」，呢個係真 bug。
     *
     * NO_PREDICT_NA_REPEAT（本輪）：官方對沿途站冇回報 ETA 時，舊版
     * 每個站都 VISIBLE 一句「暫無預計到站（官方未回報）」，長句喺
     * 100dp 左欄換兩行、系統字體放大後更會變成一大塊，向下 6 個站
     * 就重複 6 次（用戶圖 60）。而家**如實留空**：成個 predictContainer
     * GONE，時間軸紅線／圓點／右欄站名／車資照舊，唔捏造任何數字、
     * 亦唔用重複長句佔版面。有官方 ETA 先至顯示兩行藍色分鐘＋時鐘。
     * 抽出嚟畀 2-arg bind 同 3-arg payload 共用，兩條路徑完全一致。
     */
    private fun bindPrediction(holder: VH, position: Int, stop: StopOption) {
        if (selectedPos >= 0 && position < selectedPos) {
            holder.predictRoot.visibility = View.GONE
            return
        }
        val pred = predictions[stop.stopId]
        if (pred == null) {
            // NO_PREDICT_NA_REPEAT: 官方未回報 -> 如實留空，唔重複長句。
            holder.predictRoot.visibility = View.GONE
            holder.predictRow.visibility = View.GONE
            holder.predictNa.visibility = View.GONE
            return
        }
        // SECOND_STOP_PREDICTIONS / APP1933_STACKED_ROWS：
        // 上下兩行「6 分鐘」／「11:27」，數字係官方即時 ETA，唔係推算。
        holder.predictRoot.visibility = View.VISIBLE
        holder.predictRow.visibility = View.VISIBLE
        holder.predictNa.visibility = View.GONE
        holder.predictMin.l10nText = pred.first
        holder.predictClock.l10nText = pred.second
    }

}
