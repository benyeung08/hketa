package hk.eta.app.ui

import android.Manifest
import android.content.Intent
import android.content.res.Configuration
import android.net.Uri
import android.os.Bundle
import android.provider.Settings
import android.text.Editable
import android.text.TextWatcher
import android.view.View
import android.widget.AdapterView
import android.widget.ArrayAdapter
import android.widget.EditText
import android.widget.Spinner
import android.widget.TextView
import android.widget.Toast
import androidx.activity.result.contract.ActivityResultContracts
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import androidx.lifecycle.ViewModelProvider
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import androidx.swiperefreshlayout.widget.SwipeRefreshLayout
import hk.eta.app.R
import hk.eta.app.api.L10n
import hk.eta.app.api.EtaRepository
import hk.eta.app.api.GovServiceHours
import hk.eta.app.api.RouteDataStore
import hk.eta.app.api.TimeUtils

/**
 * SEARCH_UI_2026-11-23 — 搜尋分頁對照截圖：8 個交通類別 tab、營運商 chips、
 * 綠框「路線號碼」、搜尋紀錄（SEARCH_NO_BOOKMARK：我的書籤已取消）。
 * 顏色全部由既有 @color/search_*
 * 同既有 drawable 決定，**呢輪冇新增／冇改任何色值**，亦唔跟隨系統深／淺色。
 * 底層 8 種查詢模式、官方目錄預載、點列開無地圖詳情頁、站序／方向／篩選
 * 全部保留；其餘版面（主頁／收藏頁／設置）維持原本跟隨系統外觀。
 */
class MainActivity : AppCompatActivity() {

    // NO_BLANK_SCREEN_20261215: native 未就緒時，完全行一條唔依賴任何
    // native / 自訂 View / res layout / 字串資源嘅極簡路徑，保證有頁面顯示。
    private var startupFallback = false

    // TRAFFIC_NEWS_TICKER: 全部頁面共用嘅官方特別交通消息快訊條
    private var trafficNewsBar: TrafficNewsBar? = null

    private lateinit var vm: EtaViewModel
    private lateinit var routeEdit: EditText
    private lateinit var stopEdit: EditText
    private lateinit var etFilter: EditText
    private lateinit var companySpinner: Spinner
    private lateinit var titleText: TextView
    private lateinit var statusText: TextView
    private lateinit var tvAutoRefreshStatus: TextView
    private lateinit var stopsHeader: TextView
    private lateinit var tvHomeEmpty: View
    private lateinit var tvFavEmpty: View
    private lateinit var swipe: SwipeRefreshLayout
    private lateinit var tabHome: TextView
    private lateinit var tabSearch: TextView
    private lateinit var tabMore: TextView
    private lateinit var tabCrossing: TextView
    private lateinit var tabSnapshot: TextView
    private lateinit var tabFlight: TextView
    private lateinit var tabChat: TextView   // ONLINE_CHAT: 玻璃欄第 7 粒
    private lateinit var pageHome: View
    private lateinit var pageFav: View
    private lateinit var pageSearch: View
    private lateinit var pageMore: View
    private lateinit var pageCrossing: View
    private lateinit var pageSnapshot: View
    private lateinit var crossingPage: CrossingTrafficPage
    private lateinit var snapshotPage: TrafficSnapshotPage
    private lateinit var aboutPage: AboutAppPage
    private lateinit var mainHeader: View
    private lateinit var bottomTabs: View
    private lateinit var routeInput: EditText
    private lateinit var searchResultsView: View
    private lateinit var searchHomeView: View
    private lateinit var stopSequenceView: View
    private lateinit var searchEmpty: TextView
    private lateinit var tvHistoryEmpty: TextView
    private lateinit var tvPreloadHint: View
    private lateinit var tvCategoryNotice: TextView
    private lateinit var tvLocalDataStatus: TextView
    private lateinit var searchChipScroll: View
    // SEARCH_NO_ADVANCED: 「進階：站序／方向／篩選 ›」掣已取消，
    // 對應欄位、綁定同點擊監聽一併移除。
    // SEARCH_UI_KOTLIN_FIX: 呢個欄位喺舊 APP1933 區塊，改版時一併被 cut 走，
    // 但 autoLocateIfAllowed / showPermissionHint / render 仍然用緊 →
    // Kotlin 「Unresolved reference: permissionHint」令 assembleDebug 失敗。
    // 必須連 findViewById 一齊保留，唔可以只加宣告。
    private lateinit var permissionHint: TextView
    private lateinit var catTabs: List<TextView>
    private lateinit var catUnderlines: List<View>
    private lateinit var chips: List<TextView>

    private lateinit var cardAdapter: RouteCardAdapter
    private lateinit var stopAdapter: StopAdapter
    private lateinit var favoriteAdapter: FavoriteAdapter
    private lateinit var searchAdapter: SearchHistoryAdapter
    private lateinit var historyAdapter: SearchHistoryAdapter

    private var currentTab = 0
    // SEARCH_LOCAL_DATA: 上一級本機資料指紋；由設定頁更新／清除返嚟要比對。
    private var lastLocalSignature = ""
    // SEARCH_NO_ADVANCED: 進階模式狀態旗標已取消；搜尋分頁永遠係截圖式主頁。
    // 0 港鐵 1 巴士（預設） 2 專線小巴 3 渡輪 4 電車 5 的士 6 非專線小巴 7 居民巴士服務
    private var searchCategory = 1
    // 0 所有巴士類別 1 城巴 2 九巴 3 龍運 4 嶼巴 5 愉景灣／馬灣
    private var busChip = 0
    // 自動定位只喺「已授權」後發生；未授權唔會靜默用中環假定位。
    private var locationPromptShown = false
    private var nearbyLoaded = false
    // 由設定頁改咗半徑返嚟：onResume 要重新載入附近路線
    private var lastRadius = -1
    // LOCATION_AUTO_UPDATE：前景位置更新狀態。用既有 tvAutoRefreshStatus 顯示，
    // 刻意唔加新 View、唔加「📍 重新定位」掣（上一輪已取消）。
    private var locationUpdatesRunning = false

    private val locationPermissions = registerForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()
    ) { grants ->
        val granted = grants.values.any { it }
        if (granted) {
            // 先獲得權限 → 先自動定位（唔使撳任何掣）
            permissionHint.visibility = View.GONE
            statusText.l10nText = getString(R.string.location_auto)
            nearbyLoaded = true
            // AUTO_LOCATE_INITIAL_BACKGROUND: 唔再喺 main 直接開第二條定位鏈；
            // startLocationUpdates() 會由 Tracker 背景線程補第一個 fix。
            startLocationUpdates()
        } else {
            // 拒絕：唔打 API、唔 fallback 中環，只顯示可點嘅授權提示
            nearbyLoaded = false
            stopLocationUpdates()
            vm.awaitLocationPermission()
            showPermissionHint()
            statusText.l10nText = getString(R.string.location_permission_denied)
        }
    }

    /** LANGUAGE_SWITCH: 每個 Activity 都用同一個 wrap，API 24–37 一致。
     *  NO_BLANK_SCREEN_20261215: attachBaseContext 喺 Activity **構造期**行，
     *  早過 super.onCreate，亦唔喺 Application 個 try 入面。若 native 未就緒，
     *  呢度嘅 LocaleHelper.wrap → L10n.setTag → HketaNative.invoke 會拋 Error，
     *  連第一幀都冇、Toast 都來不及 post。所以失敗時直接短路，零 native 呼叫。 */
    override fun attachBaseContext(newBase: android.content.Context) {
        // NO_CONSTRUCTION_NATIVE_20261215: super.attachBaseContext 只可以調一次
        // （第二次會 IllegalStateException），所以先算 base、最後一次過 attach。
        // 舊版喺 nativeReady=true 時直接 LocaleHelper.wrap 而無 try -> 任何
        // wrap 失敗都喺第一幀之前拋 Error，診斷頁永遠 show 唔到。而家全包。
        var base: android.content.Context = newBase
        if (!HkEtaApp.nativeReady) {
            startupFallback = true
        } else {
            try {
                base = LocaleHelper.wrap(newBase)
            } catch (t: Throwable) {
                startupFallback = true
                HkEtaApp.nativeFailure = "attachBaseContext: " +
                    t.javaClass.name + ": " + (t.message ?: "(null)")
                try { android.util.Log.e("HKETA_STARTUP", HkEtaApp.nativeFailure, t) }
                catch (_: Throwable) {}
            }
        }
        super.attachBaseContext(base)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        if (startupFallback) {
            showStartupFallbackPage(null)
            return
        }
        try {
        setContentView(R.layout.activity_main)
        // TRAFFIC_NEWS_TICKER: 呢個 Activity 都顯示交通快訊（官方即時 XML）
        trafficNewsBar = TrafficNewsBar(this, findViewById(R.id.trafficNewsBar))
        lastRadius = NearbyRadiusPrefs.radiusMeters(this)

        routeEdit = findViewById(R.id.routeEdit)
        stopEdit = findViewById(R.id.stopEdit)
        etFilter = findViewById(R.id.etFilter)
        companySpinner = findViewById(R.id.companySpinner)
        titleText = findViewById(R.id.titleText)
        statusText = findViewById(R.id.statusText)
        tvAutoRefreshStatus = findViewById(R.id.tvAutoRefreshStatus)
        stopsHeader = findViewById(R.id.stopsHeader)
        tvHomeEmpty = findViewById(R.id.tvHomeEmpty)
        tvFavEmpty = findViewById(R.id.tvFavEmpty)
        swipe = findViewById(R.id.swipe)
        tabHome = findViewById(R.id.tabHome)
        tabSearch = findViewById(R.id.tabSearch)
        tabMore = findViewById(R.id.tabMore)
        tabCrossing = findViewById(R.id.tabCrossing)
        tabSnapshot = findViewById(R.id.tabSnapshot)
        tabFlight = findViewById(R.id.tabFlight)
        tabChat = findViewById(R.id.tabChat)
        pageHome = findViewById(R.id.pageHome)
        pageFav = findViewById(R.id.pageFav)
        pageSearch = findViewById(R.id.pageSearch)
        pageMore = findViewById(R.id.pageMore)
        pageCrossing = findViewById(R.id.pageCrossing)
        pageSnapshot = findViewById(R.id.pageSnapshot)
        mainHeader = findViewById(R.id.mainHeader)
        bottomTabs = findViewById(R.id.bottomTabs)
        routeInput = findViewById(R.id.routeInput)
        searchResultsView = findViewById(R.id.searchResultsView)
        searchHomeView = findViewById(R.id.searchHomeView)
        stopSequenceView = findViewById(R.id.stopSequenceView)
        searchEmpty = findViewById(R.id.searchEmpty)
        tvHistoryEmpty = findViewById(R.id.tvHistoryEmpty)
        tvPreloadHint = findViewById(R.id.tvPreloadHint)
        tvCategoryNotice = findViewById(R.id.tvCategoryNotice)
        tvLocalDataStatus = findViewById(R.id.tvLocalDataStatus)
        searchChipScroll = findViewById(R.id.searchChipScroll)
        permissionHint = findViewById(R.id.permissionHint)
        catTabs = listOf(
            R.id.catMtr, R.id.catBus, R.id.catGmb, R.id.catFerry,
            R.id.catTram, R.id.catTaxi, R.id.catNplb, R.id.catResident
        ).map { findViewById<TextView>(it) }
        catUnderlines = listOf(
            R.id.catMtrUnderline, R.id.catBusUnderline, R.id.catGmbUnderline,
            R.id.catFerryUnderline, R.id.catTramUnderline, R.id.catTaxiUnderline,
            R.id.catNplbUnderline, R.id.catResidentUnderline
        ).map { findViewById<View>(it) }
        chips = listOf(
            R.id.chipAll, R.id.chipCtb, R.id.chipKmb,
            R.id.chipLwb, R.id.chipNlb, R.id.chipDb
        ).map { findViewById<TextView>(it) }

        crossingPage = CrossingTrafficPage(this, pageCrossing)
        snapshotPage = TrafficSnapshotPage(this, pageSnapshot)
        aboutPage = AboutAppPage(this, pageMore)

        companySpinner.adapter = ArrayAdapter(
            this,
            android.R.layout.simple_spinner_item,
            resources.getStringArray(R.array.company_labels)
        ).also { it.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item) }

        val modeHints = resources.getStringArray(R.array.mode_hints)
        companySpinner.onItemSelectedListener = object : AdapterView.OnItemSelectedListener {
            override fun onItemSelected(
                parent: AdapterView<*>?, view: View?, position: Int, id: Long
            ) {
                routeEdit.hint = modeHints[position]
                stopEdit.hint = getString(R.string.hint_stop)
            }

            override fun onNothingSelected(parent: AdapterView<*>?) = Unit
        }

        vm = ViewModelProvider(this)[EtaViewModel::class.java]

        cardAdapter = RouteCardAdapter { card -> openCard(card) }
        stopAdapter = StopAdapter { stop ->
            vm.selectStop(stop)
            selectTab(0)
        }
        favoriteAdapter = FavoriteAdapter(
            onClick = { key ->
                vm.loadFavorite(key)
                selectTab(0)
            },
            onRemove = { key ->
                vm.removeFavorite(key)
                favoriteAdapter.submit(vm.favorites())
                Toast.makeText(this, L10n.t("已移除收藏"), Toast.LENGTH_SHORT).show()
            }
        )
        // 即時結果／搜尋紀錄重用截圖式紀錄列；顏色由 item_route_result.xml
        // 固定，程式唔改色值。SEARCH_NO_BOOKMARK：書籤列已取消。
        searchAdapter = SearchHistoryAdapter(
            onClick = { item -> openHistoryItem(item) },
            onRemove = { _ -> Unit }
        )
        historyAdapter = SearchHistoryAdapter(
            onClick = { item -> openHistoryItem(item) },
            onRemove = { item ->
                SearchHistoryPrefs.remove(this, item)
                refreshHistory()
            }
        )
        findViewById<RecyclerView>(R.id.homeRecycler).apply {
            // LARGE_SCREEN_PERF: RV 自身尺寸由 parent / LargeScreenSupport 決定，
            // adapter 內容增減唔會改佢嘅大小 → 避免每次 submit 全量 requestLayout。
            setHasFixedSize(true)
            layoutManager = LinearLayoutManager(this@MainActivity)
            adapter = cardAdapter
        }
        findViewById<RecyclerView>(R.id.stopsRecycler).apply {
            // LARGE_SCREEN_PERF: RV 自身尺寸由 parent / LargeScreenSupport 決定，
            // adapter 內容增減唔會改佢嘅大小 → 避免每次 submit 全量 requestLayout。
            setHasFixedSize(true)
            layoutManager = LinearLayoutManager(this@MainActivity)
            adapter = stopAdapter
        }
        findViewById<RecyclerView>(R.id.favRecycler).apply {
            // LARGE_SCREEN_PERF: RV 自身尺寸由 parent / LargeScreenSupport 決定，
            // adapter 內容增減唔會改佢嘅大小 → 避免每次 submit 全量 requestLayout。
            setHasFixedSize(true)
            layoutManager = LinearLayoutManager(this@MainActivity)
            adapter = favoriteAdapter
        }
        findViewById<RecyclerView>(R.id.searchResultsRecycler).apply {
            // LARGE_SCREEN_PERF: RV 自身尺寸由 parent / LargeScreenSupport 決定，
            // adapter 內容增減唔會改佢嘅大小 → 避免每次 submit 全量 requestLayout。
            setHasFixedSize(true)
            layoutManager = LinearLayoutManager(this@MainActivity)
            adapter = searchAdapter
        }
        findViewById<RecyclerView>(R.id.historyRecycler).apply {
            // LARGE_SCREEN_PERF: RV 自身尺寸由 parent / LargeScreenSupport 決定，
            // adapter 內容增減唔會改佢嘅大小 → 避免每次 submit 全量 requestLayout。
            setHasFixedSize(true)
            layoutManager = LinearLayoutManager(this@MainActivity)
            adapter = historyAdapter
        }

        swipe.setColorSchemeResources(R.color.brand, R.color.accent)
        swipe.setOnRefreshListener { refreshCurrent() }

        vm.state.observe(this) { render(it) }

        findViewById<View>(R.id.btnLoadStops).setOnClickListener {
            vm.loadStops(routeEdit.text.toString(), selectedCompany())
        }
        findViewById<View>(R.id.btnQuery).setOnClickListener {
            vm.queryDirect(routeEdit.text.toString(), stopEdit.text.toString(), selectedCompany())
            selectTab(0)
        }
        findViewById<View>(R.id.btnDirection).setOnClickListener { vm.toggleDirection() }
        // 呢個唔係定位掣：只負責再問權限／去系統設定
        permissionHint.setOnClickListener { requestLocationConsent() }
        // 主頁冇「↻ 刷新」掣：只靠 SwipeRefreshLayout 下拉刷新
        findViewById<View>(R.id.btnSettings).setOnClickListener {
            startActivity(Intent(this, SettingsActivity::class.java))
        }
        // SEARCH_LOCAL_DATA: 狀態列本身就係「線路資料更新」嘅捷徑。
        tvLocalDataStatus.setOnClickListener {
            startActivity(Intent(this, SettingsActivity::class.java))
        }
        findViewById<View>(R.id.btnFavList).setOnClickListener { selectTab(1) }
        // SEARCH_NO_ADVANCED: 冇「進階」掣、冇「返回搜尋」掣，
        // 8 模式／站序區塊永久隱藏；分類 tab 同 chips 照舊綁定。
        bindSearchCategories()
        bindSearchChips()
        // 系統 IME 直接輸入路線號碼；每鍵即時向官方目錄查詢（唔再係自訂鍵盤）。
        routeInput.addTextChangedListener(object : TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) = Unit
            override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {
                vm.searchRoutes(s?.toString() ?: "")
            }
            override fun afterTextChanged(s: Editable?) = Unit
        })

        etFilter.addTextChangedListener(object : TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) = Unit
            override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {
                vm.filterStops(s?.toString() ?: "")
            }
            override fun afterTextChanged(s: Editable?) = Unit
        })

        tabHome.setOnClickListener { selectTab(0) }
        tabSearch.setOnClickListener { selectTab(2) }
        tabMore.setOnClickListener { selectTab(3) }
        tabCrossing.setOnClickListener { selectTab(4) }
        tabSnapshot.setOnClickListener { selectTab(5) }
        // NAV_FLIGHT_TAB: 入口由「關於應用程式」搬到玻璃欄；仍係獨立 Activity。
        tabFlight.setOnClickListener { openFlightPage() }
        // ONLINE_CHAT: 聊天粒對應獨立 Activity，用 -1 標記（同航班粒）。
        tabChat.setOnClickListener { openChatPage() }

        selectTab(0)
        // SEARCH_LOCAL_DATA: 先建立本機資料指紋同狀態列，再預載；
        // 咁 onResume 唔會因為「第一次」而多打一次目錄查詢。
        renderLocalDataStatus()
        // 搜尋主頁預先載入官方路線目錄（本機快照優先、即時 API 後備）：
        // 未切去搜尋分頁已經開始背景下載，撳入去即刻見到「12 往 海麗邨 ›」
        // 呢類列，唔係空白頁。
        vm.searchRoutes("")
        // LAUNCH_CATALOGUE_REFRESH: 開 App 嘅背景更新完成後，本機快照指紋會變，
        // 即刻重新預載 + 重刷本機資料狀態列，唔使等下一次 onResume 或用戶再撳。
        // LiveData observe(this) 會喺 DESTROY 自動移除，唔會洩漏 Activity。
        CatalogueRefreshNotifier.completed.observe(this) {
            if (renderLocalDataStatus()) {
                vm.searchRoutes(routeInput.text?.toString() ?: "")
                refreshHistory()
            }
        }
        // 懸浮液態玻璃：外觀跟隨系統深色／高對比／減少動態效果
        NavGlass.apply(this, bottomTabs)
        // ANDROID17_LARGE_SCREEN: 平板／摺疊展開／分割畫面即刻計好內容寬度
        // 同底部預留，唔靠 Activity 重建（ViewModel 已保留 state）。
        applyLargeScreenLayout(resources.configuration)
        // 唔使撳掣：已有權限就自動定位；未有就先彈系統權限對話框，
        // 授權結果返嚟先自動定位。未授權期間唔會靜默用中環假定位。
        autoLocateIfAllowed()
           /**
     * NO_CONSTRUCTION_NATIVE_20261215：最後一道保險頁。只用 framework TextView，
     * 唔 inflate 任何 layout、唔讀任何 @string、唔用任何自訂 View 或資料層 object。
     * 邊層壞都畫得出，並把真因 + 設備環境直接印喺頁上（可選取文字）。
     */
    private fun showStartupFallbackPage(t: Throwable?) {
        val tv = TextView(this)
        val extra = if (t == null) "" else "\n首次載入失敗：" +
            t.javaClass.name + ": " + (t.message ?: "(null)")
        tv.text = "HK ETA 啟動異常（已避免黑屏閃退）\n\n" +
            "主介面資料層未就緒，已切換診斷頁。\n\n原因：\n" +
            (HkEtaApp.nativeFailure ?: "(無記錄)") + extra +
            "\n\n詳細報告：\n" +
            "Android/data/hk.eta.app/files/hketa_startup_crash.txt\n" +
            "（可用檔案管理器直接開）\n\n" +
            "sdk=" + android.os.Build.VERSION.SDK_INT +
            "  abis=" + android.os.Build.SUPPORTED_ABIS.joinToString(",")
        tv.textSize = 15f
        tv.setPadding(40, 96, 40, 40)
        tv.setTextIsSelectable(true)
        setContentView(tv)
    }

 } catch (t: Throwable) {
            // 第一幀建立期間任何 Throwable（包括附帶 UI 入面嘅 native 呼叫）
            // 都改行診斷頁，唔再「無顯示任何頁面」。
            startupFallback = true
            showStartupFallbackPage(t)
            return
        }
    }

    override fun onResume() {
        if (startupFallback) { super.onResume(); return }
        trafficNewsBar?.onResume()
        super.onResume()
        // 由系統設定改深／高對比／動畫，或由設定頁改「跟隨系統」返嚟：即時重算
        NavGlass.apply(this, bottomTabs)
        val radius = NearbyRadiusPrefs.radiusMeters(this)
        val radiusChanged = radius != lastRadius
        lastRadius = radius
        // 由「設定頁改半徑」或「系統設定 → 開啟定位權限」返嚟：重新自動定位。
        if (LocationHelper.hasPermission(this) && (!nearbyLoaded || radiusChanged)) {
            permissionHint.visibility = View.GONE
            nearbyLoaded = true
            // AUTO_LOCATE_INITIAL_BACKGROUND: 改半徑／啱啱授權返嚟都係由
            // 下面 startLocationUpdates() → Tracker.reset() + 背景初次 fix
            // 重新載入，前台只留上面兩個顯示旗標。
        }
        // LOCATION_AUTO_UPDATE：返前景（包括由系統設定開啟權限／改半徑）重新
        // 註冊位置更新；未授權就確保冇任何 listener 留低。
        if (LocationHelper.hasPermission(this)) {
            startLocationUpdates()
        } else {
            stopLocationUpdates()
        }
        // 由「應用程式設置」改咗 ETA 自動刷新開關／間隔返嚟：即時重啟輪詢；
        // 若已經過咗一個完整間隔，順手補一次即時 ETA。
        vm.onForeground()
        renderAutoRefreshStatus()
        // ANDROID17_LARGE_SCREEN: 由設定頁／分割畫面返嚟都重新量一次視窗。
        applyLargeScreenLayout(resources.configuration)
        // SEARCH_LOCAL_DATA: 由「應用程式設置 → 線路資料更新／清除本機資料」
        // 返嚟，指紋變咗即刻用新快照重新預載，本地資料唔再「望落冇咗」。
        if (renderLocalDataStatus()) {
            vm.searchRoutes(routeInput.text?.toString() ?: "")
            refreshHistory()
        }
    }

    override fun onPause() {
        if (startupFallback) { super.onPause(); return }
        trafficNewsBar?.onPause()  // TRAFFIC_NEWS_PERF: 停本地跑馬燈，唔燒背景 tick
        // 唔做背景靜默定位／輪詢：離開 App 即刻移除 LocationListener，
        // 返嚟 onResume 先重新註冊（LOCATION_AUTO_UPDATE 前景生命週期 only）。
        // 「背景執行緒」只係 HandlerThread／IO 協程，唔係背景定位 Service。
        stopLocationUpdates()
        // NAV_LIQUID：前景 only，離場即刻停流動高光；onResume 會重新 apply()
        NavGlass.stopLiquid()
        vm.onBackground()
        super.onPause()
    }

    override fun onDestroy() {
        if (startupFallback) { super.onDestroy(); return }
        trafficNewsBar?.close()
        stopLocationUpdates()
        crossingPage.close()
        snapshotPage.close()
        aboutPage.close()
        super.onDestroy()
    }

    // FONT_SCALE_A11Y: MainActivity 攔咗 fontScale configChanges 慳住唔重建，
    // 但舊版冇處理字體縮放 —— 用戶改系統字體大小，已 inflate 嘅 View 唔會
    // 重新讀 sp，等於 accessibility 設定失效。只有 fontScale 真係變咗先
    // recreate()；旋轉／摺疊／分割／深色模式仍然零重建。
    private var lastFontScale: Float = resources.configuration.fontScale

    override fun onConfigurationChanged(newConfig: Configuration) {
        if (startupFallback) { super.onConfigurationChanged(newConfig); return }
        val scaleChanged = kotlin.math.abs(newConfig.fontScale - lastFontScale) > 0.001f
        lastFontScale = newConfig.fontScale
        if (scaleChanged) {
            recreate()
            return
        }
        super.onConfigurationChanged(newConfig)
        // 系統切換深色模式時，玻璃外觀即時跟住改（唔使等返前景）
        NavGlass.apply(this, bottomTabs)
        // ANDROID17_LARGE_SCREEN: 旋轉／展開／摺合／分割畫面／密度改變
        // 用新 Configuration 即時重算，唔重建 Activity、唔流失捲動位置。
        applyLargeScreenLayout(newConfig)
    }

    /** 五個捲動頁共用同一套大屏尺寸決策，避免逐個 Activity 各寫一次。 */
    private fun applyLargeScreenLayout(config: Configuration) {
        LargeScreenSupport.apply(
            this, config,
            findViewById(R.id.homeRecycler),
            findViewById(R.id.stopsRecycler),
            findViewById(R.id.favRecycler),
            findViewById(R.id.searchResultsRecycler),
            findViewById(R.id.historyRecycler)
        )
    }

    /**
     * NEARBY_CARD_OPENS_SEARCH_DETAIL — 附近路線卡片撳落去，開嘅係
     * **「搜尋」結果撳入去嗰個路線詳情頁**：帶官方 bound + 官方 dest，
     * 標題仍然唔加附近站號。NEARBY_SOURCE_CARD：而家會帶返附近站
     * id／名同該卡嘅官方 ETA，令詳情頁**同時**顯示返頭先撳嗰張
     * 附近站卡（第二張圖）並以該站做上車站；仍然唔寫入搜尋紀錄。
     * NEARBY_CARD_SAME_DIRECTION：目錄列要揀**同卡片一樣方向**嗰行
     * （「936 往 銅鑼灣(棉花路)」卡 -> 詳情頁都係往銅鑼灣、站序由該方向
     * 官方第一站開始），唔再揀相反方向變成「往 石圍角」。
     *
     * 目錄列由 vm.state.searchResults（開 App 已預載、零 IO）揀，唔另查 API；
     * 搵唔到就如實降級，仍然唔加附近站號。唔寫入搜尋紀錄（唔污染歷史）。
     */
    private fun openCard(card: RouteCard) {
        val target = NearbyCardOpen.pick(
            vm.state.value?.searchResults.orEmpty(),
            card.route, card.company, card.dest
        ) ?: NearbyCardOpen.fallback(card.route, card.company, card.dest)
        openDetail(
            SearchHistoryItem(
                company = target.company,
                route = target.route,
                dest = target.dest,
                bound = target.bound,
                note = "",
                joint = hk.eta.app.api.JointRoutes.isJointCompany(target.company)
            ),
            nearby = card
        )
    }

    /**
     * NEARBY_SOURCE_CARD — 搜尋列／附近卡共用嘅唯一詳情頁入口。
     * `nearby == null`（搜尋頁／歷史）時 EXTRA 同之前完全一致，畫面零變化；
     * `nearby != null`（定位附近路線撳卡）時額外帶：
     *   · 該卡嘅官方 stopId / stopName -> auto-select 揀返**附近站**做上車站，
     *     站序時間軸就會展開該站嘅官方三班次（即對照圖二）；
     *   · EXTRA_NEARBY_SOURCE=1 -> 紅頂標題仍然唔加站號（同圖一一致）；
     *   · packed trips + 距離 -> 詳情頁頂部即刻顯示返頭先嗰張附近站 ETA 卡，
     *     數字全部係已經查過嘅官方即時 ETA，唔重查、唔捏造。
     */
    private fun openDetail(item: SearchHistoryItem, nearby: RouteCard? = null) {
        startActivity(Intent(this, RouteDetailActivity::class.java).apply {
            putExtra(RouteDetailActivity.EXTRA_ROUTE, item.route)
            putExtra(RouteDetailActivity.EXTRA_COMPANY, item.company)
            putExtra(RouteDetailActivity.EXTRA_DEST, item.dest.removePrefix("往 ").trim())
            putExtra(RouteDetailActivity.EXTRA_BOUND, item.bound)
            if (nearby != null) {
                putExtra(RouteDetailActivity.EXTRA_STOP_ID, nearby.stopId)
                putExtra(RouteDetailActivity.EXTRA_STOP_NAME, nearby.stopName)
                putExtra(RouteDetailActivity.EXTRA_NEARBY_SOURCE, "1")
                putExtra(RouteDetailActivity.EXTRA_NEARBY_TRIPS,
                    NearbySourceCard.pack(nearby))
                putExtra(RouteDetailActivity.EXTRA_NEARBY_DISTANCE,
                    nearby.distanceNote)
            } else {
                putExtra(RouteDetailActivity.EXTRA_STOP_ID, "")
                putExtra(RouteDetailActivity.EXTRA_STOP_NAME, "")
            }
        })
    }

    // -------------------------------- 截圖式分類搜尋（SEARCH_UI_2026-11-23）
    // ★ 顏色約束：下面所有 setTextColor / setBackgroundResource 都只係
    //   套用既有 @color/search_* 同既有 drawable，**冇新增、冇修改任何色值**；
    //   values-night 亦刻意唔覆寫 search_*，所以系統切深／淺色都唔會變色。

    private fun bindSearchCategories() {
        for (i in catTabs.indices) {
            catTabs[i].setOnClickListener { selectCategory(i) }
        }
    }

    private fun bindSearchChips() {
        for (i in chips.indices) {
            chips[i].setOnClickListener { selectChip(i) }
        }
    }

    /** 選中分類：綠字＋綠底線；其餘用既有 search_text。chips 只喺巴士顯示。 */
    private fun selectCategory(index: Int) {
        searchCategory = index
        for (i in catTabs.indices) {
            val on = i == index
            catTabs[i].setTextColor(
                ContextCompat.getColor(
                    this,
                    if (on) R.color.search_green else R.color.search_text
                )
            )
            catUnderlines[i].visibility = if (on) View.VISIBLE else View.GONE
        }
        val bus = index == 1
        searchChipScroll.visibility = if (bus) View.VISIBLE else View.GONE
        val note = when (index) {
            0 -> getString(R.string.search_rail_hint)
            2 -> getString(R.string.search_gmb_hint)
            1 -> ""
            else -> getString(R.string.search_no_api)
        }
        tvCategoryNotice.l10nText = note
        tvCategoryNotice.visibility =
            if (bus || note.isEmpty()) View.GONE else View.VISIBLE
        renderSearch()
    }

    /** 選中營運商 chip：淺綠底深綠字／透明底白描邊，全部係既有 drawable。 */
    private fun selectChip(index: Int) {
        busChip = index
        for (i in chips.indices) {
            val on = i == index
            chips[i].setBackgroundResource(
                if (on) R.drawable.bg_chip_selected else R.drawable.bg_chip
            )
            chips[i].setTextColor(
                ContextCompat.getColor(
                    this,
                    if (on) R.color.search_green_text else R.color.search_text
                )
            )
        }
        val note = when (index) {
            2 -> if (GovServiceHours.Brand.hasData())
                getString(R.string.search_kmb_hint)
            else getString(R.string.search_brand_unknown)
            3 -> if (GovServiceHours.Brand.hasData())
                getString(R.string.search_lwb_hint)
            else getString(R.string.search_brand_unknown)
            5 -> getString(R.string.search_no_api)
            else -> ""
        }
        tvCategoryNotice.l10nText = note
        tvCategoryNotice.visibility = if (note.isEmpty()) View.GONE else View.VISIBLE
        renderSearch()
    }

    /**
     * HKE_MOBILITY_CATEGORIES: 還原香港出行易式分類 —— 每個類別／巴士公司
     * 按鈕只顯示屬於佢嘅官方目錄列。舊版「所有巴士類別」直接 `true`，連小巴
     * 同港鐵／輕鐵都撈埋入巴士頁；而家交畀純 Kotlin 決策層統一判定，
     * 聯營 JOINT 同時喺城巴／九巴兩個按鈕出現，其餘一律唔交叉。
     */
    private fun matchesCategory(company: String, route: String): Boolean =
        SearchCategoryRules.belongs(
            company, searchCategory, busChip, GovServiceHours.Brand.brand(route)
        )

    /** 點任何一列：記入搜尋紀錄，再帶方向開同一個「路線詳情（無地圖）」。 */
    private fun openHistoryItem(item: SearchHistoryItem) {
        SearchHistoryPrefs.add(this, item.copy(removable = true, preloaded = false))
        refreshHistory()
        openDetail(item)
    }

    /** 同一份 state.searchResults，按輸入／類別／chip 渲染截圖式版面。 */
    private fun renderSearch() {
        val state = vm.state.value ?: return
        val rows = state.searchResults
            .filter { matchesCategory(it.company, it.route) }
            .map { it.toHistoryItem(removable = false, preloaded = false) }
        if (!routeInput.text.isNullOrBlank()) {
            searchHomeView.visibility = View.GONE
            searchResultsView.visibility = View.VISIBLE
            searchAdapter.submit(rows)
            searchEmpty.l10nText = state.searchMessage.ifEmpty { getString(R.string.search_empty) }
            searchEmpty.visibility = if (rows.isEmpty()) View.VISIBLE else View.GONE
        } else {
            searchResultsView.visibility = View.GONE
            searchHomeView.visibility = View.VISIBLE
            refreshHistory(rows)
        }
    }

    /** 有歷史就顯示歷史；冇就顯示官方目錄預載（標明「目錄預載」、唔俾刪除）。 */
    private fun refreshHistory(preloaded: List<SearchHistoryItem>? = null) {
        val history = SearchHistoryPrefs.list(this)
        if (history.isNotEmpty()) {
            historyAdapter.submit(history)
            tvHistoryEmpty.visibility = View.GONE
            tvPreloadHint.visibility = View.GONE
        } else {
            val rows = preloaded ?: (vm.state.value?.searchResults ?: emptyList())
                .filter { matchesCategory(it.company, it.route) }
                .map { it.toHistoryItem(removable = false, preloaded = false) }
            // ALL_ROUTES: 唔再硬 take(6)、唔再每公司 3 列配額 —— 共用
            // `capPerCompany` 喺無上限模式直接返回**全部**官方目錄列，
            // 港鐵 tab 同時見到全部重鐵／輕鐵／接駁巴士，巴士公司按鈕
            // 亦各自顯示所屬公司嘅全部路線。RecyclerView 懶渲染頂得住。
            val shown = SearchCategoryRules.capPerCompany(rows) { it.company }
            historyAdapter.submit(
                shown.map { it.copy(removable = false, preloaded = true) }
            )
            tvHistoryEmpty.visibility = View.VISIBLE
            tvPreloadHint.visibility = View.VISIBLE
        }
    }

    /**
     * SEARCH_LOCAL_DATA — 恢復本地資料喺搜尋功能上。
     *
     * 讀 `RouteDataStore.meta()` ＋實際存在嘅 11 份快照檔（10 份目錄 ＋
     * 政府班次資料快取目錄），顯示「本機資料：
     * N/M 個來源 · 共 K 筆」，並把預載提示如實標成「本機資料」／「即時 API」。
     * 回傳指紋有冇變：由設定頁更新／清除返嚟就要重新 `searchRoutes()`，
     * 否則新快照要等用戶再撳過先會生效。
     */
    private fun renderLocalDataStatus(): Boolean {
        val report = RouteDataStore.meta()
        val files = arrayOf(
            RouteDataStore.KMB_ROUTES, RouteDataStore.KMB_STOPS,
            RouteDataStore.CTB_ROUTES, RouteDataStore.CTB_STOPS,
            RouteDataStore.NLB_ROUTES, RouteDataStore.NLB_STOPS,
            RouteDataStore.GMB_ROUTES, RouteDataStore.GMB_STOPS,
            RouteDataStore.MTR_LINES, RouteDataStore.LRT_STOPS,
            RouteDataStore.MTR_BUS_STOPS
        ).count { RouteDataStore.readText(it) != null }
        // GOV_IN_ROUTE_UPDATE: 政府班次資料快取都計入指紋，更新／清除即刻重載。
        val govFiles = RouteDataStore.serviceHoursDir()?.listFiles()?.size ?: 0
        // report.records 已經計埋政府來源，唔好重複加；govFiles 只入指紋。
        val info = LocalDataInfo(
            report.okCount, report.total, report.records,
            report.updatedAt, files + govFiles
        )
        val sig = SearchLocalData.signature(info)
        val changed = SearchLocalData.shouldReload(lastLocalSignature, sig)
        lastLocalSignature = sig
        tvLocalDataStatus.l10nText = if (SearchLocalData.hasSnapshot(info)) {
            getString(
                R.string.search_local_ok,
                info.okSources, info.totalSources, info.records
            )
        } else {
            getString(R.string.search_local_never)
        }
        // 如實標示預載列嘅來源：唔會把 live fallback 扮成本機資料。
        val tag = SearchLocalData.sourceTag(
            info,
            getString(R.string.search_local_source_local),
            getString(R.string.search_local_source_live)
        )
        findViewById<TextView>(R.id.tvPreloadHint).l10nText =
            getString(R.string.search_preload_hint) + " · " +
                getString(R.string.search_local_source_prefix) + tag
        return changed
    }

    /**
     * SEARCH_NO_ADVANCED — 截圖式搜尋主頁：頂部直接係分類 tab（唔顯示紅色
     * header 同狀態列），但**底部懸浮液態玻璃導航欄而家常駐喺主搜尋頁**。
     * 之前導航欄只喺「進階」站序模式先出現，主頁反而被頂部收起邏輯一併
     * GONE 咗；進階取消後直接移到主頁。
     */
    private fun showSearchHome() {
        stopSequenceView.visibility = View.GONE
        searchHomeView.visibility = View.VISIBLE
        searchResultsView.visibility = View.GONE
        hideChrome()
        renderSearch()
    }

    /** 只收起頂部紅色 header／狀態列；導航欄保留（SEARCH_NO_ADVANCED）。 */
    private fun hideChrome() {
        mainHeader.visibility = View.GONE
        statusText.visibility = View.GONE
        tvAutoRefreshStatus.visibility = View.GONE
        bottomTabs.visibility = View.VISIBLE
    }

    private fun restoreChrome() {
        mainHeader.visibility = View.VISIBLE
        statusText.visibility = View.VISIBLE
        tvAutoRefreshStatus.visibility = View.VISIBLE
        bottomTabs.visibility = View.VISIBLE
    }

    private fun refreshCurrent() {
        val selection = vm.state.value?.selection
        if (currentTab == 0 && selection == null) {
            // 下拉刷新都唔可以繞過「先授權、後自動定位」
            autoLocateIfAllowed()
        } else {
            // NO_NETWORK_GATE：唔預先擋低，直接交畀 ViewModel 如實查詢／降級。
            vm.refresh()
        }
    }

    // NAV_NO_FAV_TAB: 導航欄冇「★ 收藏」tab；pageFav 仍喺 index 1，
    // 由設定頁「★ 我的收藏」掣 selectTab(1) 開，唔再喺導航欄佔一粒。
    // NAV_FLIGHT_TAB / ONLINE_CHAT: 玻璃欄七粒；航班粒同聊天粒都對應獨立 Activity，用 -1 標記
    // 「唔係 MainActivity page」，所以 currentTab 永遠唔會變成 -1，
    // 亦唔會令下面六個 page 全部 GONE。
    private fun openFlightPage() {
        runCatching {
            startActivity(Intent(this, FlightActivity::class.java))
        }
    }

    /** ONLINE_CHAT: 玻璃懸浮導航欄「💬 聊天」-> 獨立聊天頁。 */
    private fun openChatPage() {
        runCatching {
            startActivity(Intent(this, ChatActivity::class.java))
        }
    }

    private fun selectTab(index: Int) {
        currentTab = index
        val tabs = listOf(tabHome, tabSearch, tabCrossing, tabSnapshot,
                          tabFlight, tabChat, tabMore)
        val tabPages = intArrayOf(0, 2, 4, 5, -1, -1, 3)
        val pages = listOf(pageHome, pageFav, pageSearch, pageMore, pageCrossing, pageSnapshot)
        for (i in pages.indices) {
            pages[i].visibility = if (i == index) View.VISIBLE else View.GONE
        }
        // DEVICE_PERF_CPP: 7 粒共用一次系統設定讀取，唔係 7 × 3 次。
        NavGlass.prepareSelection(this)
        for (i in tabs.indices) {
            // 唔再用實色蓋住玻璃：選中係半透明磨砂 pill，未選係透明
            NavGlass.selectTab(this, tabs[i], tabPages[i] == index)
        }
        if (index == 2) {
            // SEARCH_NO_ADVANCED: 冇進階模式可切，直接顯示截圖式搜尋主頁。
            showSearchHome()
        } else {
            restoreChrome()
        }
        if (index == 3) aboutPage.onShow()
        if (index == 4) crossingPage.onShow()
        if (index == 5) snapshotPage.onShow()
    }

    /**
     * AUTO-LOCATE, gated by consent. No button: on launch / refresh this either
     * locates immediately (permission already granted) or asks for permission
     * first and waits for the result. It NEVER calls the nearby API without
     * permission, so LocationHelper's Central fallback can never fake a
     * "nearby" list for a user who has not agreed to be located.
     */
    private fun autoLocateIfAllowed() {
        if (LocationHelper.hasPermission(this)) {
            permissionHint.visibility = View.GONE
            nearbyLoaded = true
            // AUTO_LOCATE_INITIAL_BACKGROUND: 開 App 嘅初次自動定位亦落
            // 背景 Tracker；前台只顯示新定位位置嘅車站。
            startLocationUpdates()
            return
        }
        // 未授權：清空舊卡片、顯示等待，然後先攞權限；唔註冊位置更新
        nearbyLoaded = false
        stopLocationUpdates()
        vm.awaitLocationPermission()
        showPermissionHint()
        if (!locationPromptShown) {
            locationPromptShown = true
            launchPermissionRequest()
        }
    }

    /**
     * LOCATION_AUTO_UPDATE — 授權後註冊位置更新。
     * 系統 LocationManager 回報新位置、且移動距離同時間都過咗閾值，
     * 先至重整附近路線；未授權／熄晒定位服務就直接收工。
     * BACKGROUND_AUTO_LOCATE / AUTO_LOCATE_INITIAL_BACKGROUND: 開 App、
     * 啱啱授權、改半徑嘅**初次自動定位**同之後嘅位置更新，全部由
     * LocationTracker 嘅單一背景 HandlerThread 發出 fix；只有
     * `onForeground` 入面嗰兩個顯示旗標落返 main，其餘（fix → 查站 →
     * 查車站所有路線 → 組卡 → 排序）全部交 ViewModel(IO) 喺背景做，
     * 前台只經 LiveData 顯示「新定位位置的車站」。
     */
    private fun startLocationUpdates() {
        if (!LocationHelper.hasPermission(this)) {
            stopLocationUpdates()
            return
        }
        LocationTracker.reset()
        LocationTracker.start(this, selectedRadius()) { fix ->
            // 前台只做「顯示」：兩個旗標／提示落返 main thread。
            LocationTracker.onForeground {
                nearbyLoaded = true
                permissionHint.visibility = View.GONE
            }
            // 其餘自動定位全部背景：直接用 tracker 嘅新 fix，唔再重定位。
            vm.loadNearbyRoutesFromFix(
                LocationHelper.Fix(fix.lat, fix.lng, fix.source),
                selectedRadius()
            )
        }
        locationUpdatesRunning = LocationTracker.isRunning()
        if (!locationUpdatesRunning) {
            // 極端情況：一個可用 provider 都冇（例如熄咗定位服務）。
            // 如實沿用原本一次性定位後備，但連入口都保持喺背景線程，
            // 唔還原 main 嘅 vm.loadNearbyRoutes() 直接呼叫。
            LocationTracker.onBackground {
                vm.loadNearbyRoutes(selectedRadius())
            }
        }
        renderAutoRefreshStatus()
    }

    /** 前景結束／權限被撤：即刻移除 listener 同 callback，唔留 background 定位。 */
    private fun stopLocationUpdates() {
        LocationTracker.stop(this)
        locationUpdatesRunning = false
        renderAutoRefreshStatus()
    }

    private fun launchPermissionRequest() {
        locationPermissions.launch(
            arrayOf(
                Manifest.permission.ACCESS_FINE_LOCATION,
                Manifest.permission.ACCESS_COARSE_LOCATION
            )
        )
    }

    /** Tapping the hint is CONSENT, not "relocate": re-ask or open Settings. */
    private fun requestLocationConsent() {
        if (LocationHelper.hasPermission(this)) {
            autoLocateIfAllowed()
            return
        }
        val canAskAgain = shouldShowRequestPermissionRationale(
            Manifest.permission.ACCESS_FINE_LOCATION
        ) || shouldShowRequestPermissionRationale(
            Manifest.permission.ACCESS_COARSE_LOCATION
        )
        if (canAskAgain || !locationPromptShown) {
            locationPromptShown = true
            launchPermissionRequest()
        } else {
            // 「不再詢問」：系統權限對話框唔會再彈，改去 App 設定頁
            val intent = Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS).apply {
                data = Uri.fromParts("package", packageName, null)
            }
            startActivity(intent)
        }
    }

    private fun showPermissionHint() {
        permissionHint.visibility = View.VISIBLE
        permissionHint.l10nText = if (locationPromptShown &&
            !shouldShowRequestPermissionRationale(Manifest.permission.ACCESS_FINE_LOCATION) &&
            !shouldShowRequestPermissionRationale(Manifest.permission.ACCESS_COARSE_LOCATION)
        ) {
            getString(R.string.location_permission_denied)
        } else {
            getString(R.string.location_permission_hint)
        }
    }

    private fun selectedCompany(): String =
        EtaViewModel.companyAt(companySpinner.selectedItemPosition)

    /** Radius now comes from 應用設置, not a Home-page Spinner. */
    private fun selectedRadius(): Int = NearbyRadiusPrefs.radiusMeters(this)

    private fun render(state: UiState) {
        titleText.l10nText = state.selection?.let {
            "HK ETA · ${state.route} → ${App1933Format.stopLabel(it.stopName, it.stopId)}"
        } ?: getString(R.string.app_title)

        val badge = if (AppUpdatePrefs.hasUpdate(this) &&
            AppUpdatePrefs.latestTag(this).isNotEmpty()
        ) {
            getString(
                R.string.app_update_new_badge,
                AppUpdatePrefs.latestTag(this)
            ) + " · "
        } else ""
        statusText.l10nText = badge + if (state.updatedAt > 0L) {
            "${state.message} · ${TimeUtils.hhmm(state.updatedAt)} 更新"
        } else {
            state.message
        }

        val cards = if (state.cards.isNotEmpty()) {
            state.cards
        } else {
            state.selection?.let {
                App1933Format.cardsFrom(state.etas, it.stopName, it.stopId, it.note)
            } ?: emptyList<RouteCard>()
        }
        cardAdapter.submit(cards)
        tvHomeEmpty.visibility = if (
            cards.isEmpty() && permissionHint.visibility != View.VISIBLE
        ) View.VISIBLE else View.GONE

        val query = state.searchQuery.trim()
        val visibleStops = state.stops.filter { stop ->
            val boundOk = state.activeBound.isEmpty() ||
                stop.bound == state.activeBound ||
                stop.bound == EtaRepository.NEARBY
            val queryOk = query.isEmpty() ||
                stop.stopName.contains(query, ignoreCase = true) ||
                stop.stopId.contains(query, ignoreCase = true)
            boundOk && queryOk
        }
        stopAdapter.submit(visibleStops)
        val dirLabel = if (state.activeBound.isEmpty()) "全部方向" else state.activeBound
        stopsHeader.l10nText = "車站／月台（${visibleStops.size}） · $dirLabel"

        // 截圖式搜尋：同一份官方目錄結果，按類別／營運商 chip 過濾後渲染
        renderSearch()

        val favs = vm.favorites()
        favoriteAdapter.submit(favs)
        tvFavEmpty.visibility = if (favs.isEmpty()) View.VISIBLE else View.GONE

        swipe.isRefreshing = state.loading
        renderAutoRefreshStatus()
    }

    /** Shared by render() and onResume() so the line never goes stale. */
    private fun renderAutoRefreshStatus() {
        val suffix = if (locationUpdatesRunning) {
            getString(R.string.location_tracking_on)
        } else ""
        tvAutoRefreshStatus.l10nText = EtaRefreshPrefs.statusLabel(this) + suffix
    }
}
