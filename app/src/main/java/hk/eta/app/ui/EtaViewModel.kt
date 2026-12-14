package hk.eta.app.ui

import android.app.Application
import android.os.Handler
import android.os.Looper
import androidx.lifecycle.AndroidViewModel

import androidx.lifecycle.LiveData
import androidx.lifecycle.MutableLiveData
import androidx.lifecycle.viewModelScope
import hk.eta.app.R
import hk.eta.app.api.EtaModels.EtaItem
import hk.eta.app.api.EtaModels.StopOption
import hk.eta.app.api.AppUpdate
import hk.eta.app.api.CircularRoutes
import hk.eta.app.api.EtaRepository
import hk.eta.app.api.GeoStops
import hk.eta.app.api.JointRoutes
import hk.eta.app.api.PredictedArrivals
import hk.eta.app.api.AuditFixes
import hk.eta.app.api.RouteSearch
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Deferred
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.async
import kotlinx.coroutines.awaitAll
import kotlinx.coroutines.coroutineScope
import kotlinx.coroutines.delay
import kotlinx.coroutines.Job
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.util.Locale

data class UiState(
    val route: String = "40",
    val company: String = EtaRepository.AUTO,
    val stops: List<StopOption> = emptyList(),
    val etas: List<EtaItem> = emptyList(),
    // APP1933 home cards. When empty, MainActivity derives cards from `etas`.
    val cards: List<RouteCard> = emptyList(),
    val activeBound: String = "",     // "" = all directions
    /** DIRECTION_TITLE_SYNC: 切換方向後嘅官方目的地，紅頂標題跟住轉。 */
    val activeDest: String = "",
    val searchQuery: String = "",     // stop-list filter
    // APP1933 route-search screen (red bar + route/destination rows + keypad)
    val searchResults: List<RouteSearch.Result> = emptyList(),
    val searchMessage: String = "",
    val selection: StopOption? = null,
    val loading: Boolean = false,
    val message: String = "輸入路線號，載入沿途車站後點選車站即可看到實時到站時間。",
    val updatedAt: Long = 0L,
    val stopAudit: String = "",  // CIRCULAR_NAME_CHECK summary for the detail page
    /** SECOND_STOP_PREDICTIONS: stopId -> (第一層「×× 分鐘」的字, 第二層「HH:mm」)。 */
    val stopPredictions: Map<String, Pair<String, String>> = emptyMap()
)

/** Kotlin layer: concurrency, 30-second polling and UI state. */
class EtaViewModel(app: Application) : AndroidViewModel(app) {

    private val repo = EtaRepository()
    private val favorites = Favorites(app)
    private val _state = MutableLiveData(UiState())
    val state: LiveData<UiState> = _state

    // BACKGROUND_AUTO_LOCATE: 背景鏈只計數，所有 LiveData 寫入一律落 main。
    // 主線程呼叫維持同步 setValue；背景呼叫 post 去下一幀，唔會
    // "Cannot invoke setValue on a background thread"。
    private val mainHandler = Handler(Looper.getMainLooper())
    /** PREDICTION_JOB_CANCEL: 新一輪逐站 ETA 取代舊一輪，避免重複打官方 API。 */
    private var predictionJob: Job? = null

    @Volatile private var refreshJob: kotlinx.coroutines.Job? = null
    private var searchJob: kotlinx.coroutines.Job? = null

    // PERF_ETA_REFRESH_SERIAL: 一條前景 ETA 更新鏈（自動 tick / 用戶撳站 /
    // 下拉）同一時間只准有一條喺度跑。舊版 refreshVisibleEta() 係
    // fire-and-forget，30s tick 會喺 2000m 半徑嗰輪（數百個官方請求、
    // 12 個一批 + 120ms）未完之前再開一輪 → 重疊 HTTP、撞 429、
    // 舊結果覆蓋新結果。新 job 取代舊 job，取消嘅舊鏈唔會再 patch state。
    @Volatile private var etaRefreshJob: kotlinx.coroutines.Job? = null

    init {
        // AUTO_ONLY_ON_LAUNCH：官方路線／車站 ＋ 車資嘅自動下載**只喺
        // HkEtaApp.onCreate** 發生。呢度唔再有後備自動入口，避免「每次
        // 建立 ViewModel／切頁／返前景」都變成一個新嘅自動下載時機。
        // App 版本檢查（GitHub Release）唔係官方路線資料下載，照舊保留。
        maybeAutoCheckAppUpdate()
    }

    /**
     * APP_UPDATE_NOTIFY: GitHub Release check — caches a badge AND emits one
     * system notification when a genuinely newer tag first appears.
     * 仍然唔下載／唔安裝 APK；未授予通知權限就如實靜默，只留設定頁 badge。
     * 沿用 24h isDue 節流，唔係背景 Service／FCM 推送。
     */
    private fun maybeAutoCheckAppUpdate() {
        val app = getApplication<Application>()
        viewModelScope.launch {
            try {
                if (!AppUpdatePrefs.isDue(app)) return@launch
                val repo = AppUpdatePrefs.repo(app)
                if (repo.isBlank()) return@launch   // keep "due" until the user fills it in
                val release = withContext(Dispatchers.IO) { AppUpdate.latest(repo) }
                val newer = AppUpdate.compareVersions(
                    AppUpdatePrefs.installedVersion(app), release.tag
                ) > 0
                AppUpdatePrefs.cacheResult(app, release.tag, newer)
                AppUpdatePrefs.markChecked(app)
                // 只有真係新版本 + 用戶開咗通知 + 呢個 tag 未通知過 + 已授權先發。
                // maybeNotify 自己 markNotified；未授權／失敗唔 mark，下次 due 再試。
                AppUpdateNotifier.maybeNotify(app, release.tag, release.name, newer)
            } catch (e: kotlinx.coroutines.CancellationException) {
                // 被取消嘅舊鏈唔好當「檢查失敗」靜默吞掉。
                throw e
            } catch (e: Exception) {
                if (e is kotlinx.coroutines.CancellationException) throw e
                // Silent: a failed version check must never disturb ETA queries.
            }
        }
    }

    companion object {
        /** Spinner positions must match R.array.company_labels. */
        fun companyAt(position: Int): String = when (position) {
            1 -> EtaRepository.KMB
            2 -> EtaRepository.CTB
            3 -> EtaRepository.NLB
            4 -> EtaRepository.GMB
            5 -> EtaRepository.MTR
            6 -> EtaRepository.LRT
            7 -> EtaRepository.MTRB
            else -> EtaRepository.AUTO
        }
    }

    /**
     * Nearby routes MUST NOT auto-locate before the user grants location
     * permission. Both the Activity and this ViewModel gate on the same
     * LocationHelper.hasPermission() check; this shows a clean waiting state
     * instead of silently falling back to Central.
     */
    fun awaitLocationPermission() {
        val app = getApplication<Application>()
        refreshJob?.cancel()
        patch {
            copy(
                loading = false,
                cards = emptyList(),
                stops = emptyList(),
                etas = emptyList(),
                selection = null,
                message = app.getString(R.string.location_waiting)
            )
        }
    }

    private fun locationGranted(): Boolean =
        LocationHelper.hasPermission(getApplication<Application>())

    fun favorites(): List<String> = favorites.all()

    fun addCurrentFavorite(): String? {
        val key = _state.value?.selection?.key() ?: return null
        favorites.add(key)
        return key
    }

    fun removeFavorite(key: String) {
        favorites.remove(key)
    }

    fun loadFavorite(key: String) {
        val parts = key.split("|")
        if (parts.size < 4) {
            patch { copy(message = "收藏資料格式不相容，請重新加入。") }
            return
        }
        val bound = if (parts.size >= 5) parts[4] else ""
        val selection = StopOption(parts[0], parts[1], bound, 0,
            parts[2], "", 1, parts[3], "")
        patch {
            copy(
                route = parts[1],
                company = parts[0],
                selection = selection,
                stops = emptyList(),
                etas = emptyList(),
                cards = emptyList(),
                activeBound = ""
            )
        }
        refresh()
        startAutoRefresh()
    }

    /**
     * APP1933 route search: every keystroke re-queries the official route
     * catalogues. Debounced so "1A" does not fire four separate downloads.
     */
    fun searchRoutes(input: String) {
        val q = input.trim()
        searchJob?.cancel()
        searchJob = viewModelScope.launch {
            delay(180L)
            // Empty input is NOT a blank screen: the search home PRELOADS
            // official catalogue rows so "12 往 海麗邨 ›" is visible on entry.
            val list = withContext(Dispatchers.IO) {
                if (q.isEmpty()) RouteSearch.preload() else RouteSearch.search(q)
            }
            patch {
                copy(
                    searchResults = list,
                    searchMessage = when {
                        list.isEmpty() && q.isEmpty() ->
                            getApplication<Application>().getString(R.string.search_preload_empty)
                        list.isEmpty() ->
                            getApplication<Application>().getString(R.string.search_no_result, q)
                        else -> ""
                    }
                )
            }
        }
    }

    /**
     * Load stops for one operator, or for all of them in AUTO mode.
     * onlyBound comes from a tapped search result ("往 尖沙咀碼頭" = "O").
     */
    fun loadStops(routeInput: String, company: String, onlyBound: String = "") {
        val route = routeInput.trim().uppercase(Locale.getDefault())
        if (route.isEmpty() && company != EtaRepository.LRT) {
            patch { copy(message = "請先輸入路線號；港鐵請填線路代碼（如 TML），輕鐵可留空。") }
            return
        }
        val effectiveRoute = if (company == EtaRepository.LRT && route.isEmpty()) {
            "ALL"
        } else {
            route
        }
        patch {
            copy(
                route = effectiveRoute,
                company = company,
                loading = true,
                message = "正在載入 $effectiveRoute 的車站／月台…",
                stops = emptyList(),
                etas = emptyList(),
                cards = emptyList(),
                activeBound = if (onlyBound == EtaRepository.NEARBY) "" else onlyBound,
                activeDest = "",
                searchQuery = "",
                selection = null
            )
        }
        refreshJob?.cancel()

        viewModelScope.launch {
            try {
                val targets = when {
                    company == EtaRepository.AUTO -> EtaRepository.OPERATORS.toList()
                    // JOINT_KMB_CTB: a 城巴/九巴 route queries BOTH bus
                    // operators, but never drags in the other 5 modes.
                    JointRoutes.isJointCompany(company) ->
                        listOf(EtaRepository.KMB, EtaRepository.CTB)
                    else -> listOf(company)
                }
                val raw = withContext(Dispatchers.IO) {
                    val jobs = targets.map { c ->
                        safeStops { repo.stops(effectiveRoute, c) }
                    }
                    jobs.awaitAll().flatten().sortedWith(
                        compareBy<StopOption>({ it.company }, { it.bound }, { it.seq })
                            .thenBy { it.serviceType }
                    )
                }
                // CIRCULAR_ONLY: ONLY a circular line keeps EACH operator's
                // OWN stop sequence / wording. A Citybus circular line is
                // shown the Citybus way, a KMB circular line the App1933 way;
                // they are never merged into one KMB-named joint sequence.
                // Normal (non-circular) joint routes keep the previous rule.
                val circular = CircularRoutes.isCircularSequence(raw)
                        || CircularRoutes.anyCircularNote(raw)
                val result = if (!circular && JointRoutes.isJointCompany(company)) {
                    JointRoutes.preferKmbStops(raw)
                } else {
                    raw
                }
                // CIRCULAR_NAME_CHECK: verify displayed line stop names against
                // the local official name table (best-effort, never invented).
                val auditCompany = if (CircularRoutes.supports(company)) company
                        else if (result.isNotEmpty()) result[0].company else company
                val audit = if (circular) {
                    withContext(Dispatchers.IO) {
                        CircularRoutes.audit(
                            result, auditCompany,
                            CircularRoutes.officialNames(auditCompany)
                        ).summary()
                    }
                } else {
                    ""
                }
                patch {
                    copy(
                        loading = false,
                        stops = result,
                        message = if (result.isEmpty()) {
                            "找不到資料。巴士請填路線號；港鐵重鐵填線路代碼（TML／ISL…）；輕鐵可留空顯示全部站；港鐵巴士填 K12／506 等。"
                        } else {
                            // API_AUDIT_A4: 特別班次站序而家會載入，如實講清楚，唔再靜靜漏資料。
                            val special = result.count { it.serviceType > 1 }
                            val suffix = if (special > 0) "（含 $special 個特別班次站序）" else ""
                            "找到 ${result.size} 個車站／月台$suffix，點選查看實時到站時間。"
                        },
                        stopAudit = audit
                    )
                }
            } catch (e: kotlinx.coroutines.CancellationException) {
                throw e
            } catch (e: Exception) {
                patch { copy(loading = false, message = "載入失敗：${e.message}") }
            }
        }
    }

    /** Locate the device, then list stops within the chosen radius. */
    fun loadNearby(radiusMeters: Int) {
        if (!locationGranted()) {
            awaitLocationPermission()
            return
        }
        patch {
            copy(
                loading = true,
                message = "正在定位並整理附近車站座標（首次需下載官方站點清單）…",
                stops = emptyList(),
                etas = emptyList(),
                cards = emptyList(),
                selection = null
            )
        }
        startAutoRefresh()
        viewModelScope.launch {
            try {
                val fix = LocationHelper.current(getApplication<Application>())
                val list = withContext(Dispatchers.IO) {
                    val base = repo.nearbyStops(fix.lat, fix.lng, radiusMeters, 40)
                    val gmb = gmbStopOptions(getApplication(), fix, radiusMeters)
                    NearbyMoreRoutes.withGmbStops(base, gmb)
                }
                patch {
                    copy(
                        loading = false,
                        stops = list,
                        message = if (list.isEmpty()) {
                            "${fix.source} · ${radiusMeters} m 內沒有可用的官方站點座標，可加大半徑或用路線模式。"
                        } else {
                            "${fix.source} · ${radiusMeters} m 內 ${list.size} 個站，點選查看該站全部路線 ETA。"
                        }
                    )
                }
            } catch (e: kotlinx.coroutines.CancellationException) {
                throw e
            } catch (e: Exception) {
                patch { copy(loading = false, message = "附近車站載入失敗：${e.message}") }
            }
        }
    }

    /**
     * APP1933 home page: locate, take the nearest few stops, query their
     * ALL-ROUTE ETA in parallel and shape the result into route cards showing
     * the next three arrivals each. The Java data layer is untouched.
     *
     * HARD GATE: auto-location only happens AFTER location permission is
     * granted. Without consent we show a waiting state and make NO API call.
     */
    /**
     * AUTO_LOCATE_INITIAL_BACKGROUND 嘅**極端後備**：Tracker 一個可用
     * provider 都冇時，由 [LocationTracker.onBackground] 喺背景线程呼叫，
     * 背景自行拎一次 fix。正常開 App／授權／改半徑已統一由 Tracker 嘅
     * 背景初次 fix → [loadNearbyRoutesFromFix] 驅動，唔再行呢條入口。
     * 簽名保持不變，權限閘、loading 狀態、自動 ETA 刷新不變。
     */
    fun loadNearbyRoutes(radiusMeters: Int) = loadNearby(radiusMeters, null)

    /**
     * BACKGROUND_AUTO_LOCATE / AUTO_LOCATE_INITIAL_BACKGROUND:
     * LocationTracker 已經喺**同一條背景 HandlerThread** 拎到 fix（開 App
     * 初次、之後位置更新、逾時 fallback 都係），直接用，唔再重定位。
     * 查站、查車站所有路線 ETA、併卡、排序全部喺 viewModelScope(IO) 行；
     * 前台只經 LiveData 收到「新定位位置的車站」並 render，
     * 唔再做任何定位／網絡／排序工作。
     */
    fun loadNearbyRoutesFromFix(fix: LocationHelper.Fix, radiusMeters: Int) =
        loadNearby(radiusMeters, fix)

    /** GMB_NEARBY: 官方小巴站目錄 -> StopOption（交同一條 ETA 鏈）。 */
    private fun gmbStopOptions(app: Application, fix: LocationHelper.Fix,
                               radiusMeters: Int): List<StopOption> {
        // 主線程零 IO 之後，喺真正讀官方座錄前喺 IO 線程冪等補一次。
        GmbNearbyCatalog.ensure(app)
        val lang = LocaleHelper.resolve(app, LocaleHelper.mode(app))
        val limit = DevicePerf.gmbNearbyLimit(
            DevicePerf.memoryClassMb(app), DevicePerf.isLargeScreen(app))
        return GeoStops.gmbNearby(fix.lat, fix.lng, radiusMeters, limit, lang)
            .map { n ->
                StopOption(
                    n.company ?: EtaRepository.GMB, "附近", EtaRepository.NEARBY,
                    0, n.stopId ?: "", n.name ?: "", 1, n.ref ?: "",
                    n.note ?: "", 0)
            }
    }

    private fun loadNearby(radiusMeters: Int, knownFix: LocationHelper.Fix?) {
        if (!locationGranted()) {
            awaitLocationPermission()
            return
        }
        patch {
            copy(
                loading = true,
                message = "正在定位並整理附近路線（會同時向官方 API 查到站時間）…",
                stops = emptyList(),
                etas = emptyList(),
                cards = emptyList(),
                selection = null
            )
        }
        startAutoRefresh()
        // BACKGROUND_AUTO_LOCATE: 成條鏈行喺 IO，唔係 main dispatcher。
        viewModelScope.launch(Dispatchers.IO) {
            try {
                // KOTLIN_APP_SCOPE: `app` 係主建構函數參數（無 val），唔係類別成員，
                // 喺成員函數入面唔可見；必須同 refreshNearbyCards() 一樣喺區塊內
                // 明確攞一次 Application，否則 compileReleaseKotlin 報
                // "Unresolved reference: app"。
                val app = getApplication<Application>()
                val fix = knownFix ?: LocationHelper.current(app)
                // ALL_ROUTES: 半徑內**全部**站點候選（CANDIDATE_LIMIT =
                // MAX_VALUE），再交近 NearbyMoreRoutes.select() 保留全部實體站
                // 同全部公司別名；資料層一個都冇改，只係改咗 limit 參數。
                val candidates = withContext(Dispatchers.IO) {
                    val base = repo.nearbyStops(fix.lat, fix.lng, radiusMeters,
                        NearbyMoreRoutes.CANDIDATE_LIMIT)
                    // GMB_NEARBY: 舊 bulk /stop 404 令小巴從來冇帶座標嘅站；
                    // 追加官方 4,777 站目錄計出嚟嘅最近小巴站，唔郁原有站序。
                    val gmb = gmbStopOptions(app, fix, radiusMeters)
                    NearbyMoreRoutes.withGmbStops(base, gmb)
                }
                val stops = NearbyMoreRoutes.select(candidates)
                val cards = NearbyMoreRoutes.sortCards(fetchCards(stops))
                val entities = NearbyMoreRoutes.entityCount(stops)
                patch {
                    copy(
                        loading = false,
                        stops = stops,
                        cards = cards,
                        updatedAt = System.currentTimeMillis(),
                        message = if (cards.isEmpty()) {
                            "${fix.source} · ${radiusMeters} m 內沒有可用班次，可加大半徑或到「搜尋」查路線。"
                        } else {
                            "${fix.source} · ${radiusMeters} m 內 ${entities} 個站 · ${cards.size} 條路線" +
                                app.getString(R.string.nearby_more_routes_tag)
                        }
                    )
                }
                EtaRefreshPrefs.markAutoRefreshed(app)
            } catch (e: Exception) {
                // PERF_ETA_REFRESH_SERIAL: 取消唔係失敗，唔好覆蓋新一輪結果。
                if (e is kotlinx.coroutines.CancellationException) throw e
                patch { copy(loading = false, message = "附近路線載入失敗：${e.message}") }
            }
        }
    }

    /** Direct lookup when the user already knows the stop / station ID. */
    fun queryDirect(routeInput: String, stopInput: String, company: String) {
        val route = routeInput.trim().uppercase(Locale.getDefault())
        val stopId = stopInput.trim()
        if (stopId.isEmpty()) {
            patch { copy(message = "請輸入站號／車站代碼。") }
            return
        }
        viewModelScope.launch {
            try {
                val selection = withContext(Dispatchers.IO) {
                    repo.directSelection(route, stopId, company)
                }
                patch {
                    copy(
                        route = route,
                        company = company,
                        selection = selection,
                        stops = emptyList(),
                        etas = emptyList(),
                        cards = emptyList(),
                        activeBound = ""
                    )
                }
                refresh()
                startAutoRefresh()
            } catch (e: kotlinx.coroutines.CancellationException) {
                throw e
            } catch (e: Exception) {
                patch { copy(message = "查站失敗：${e.message}") }
            }
        }
    }

    fun selectStop(stop: StopOption) {
        patch { copy(selection = stop, etas = emptyList(), cards = emptyList()) }
        refresh()
        startAutoRefresh()
    }

    /** APP1933 "轉換路線方向": cycle through the bounds present in the stop list. */
    fun toggleDirection() {
        val stops = _state.value?.stops ?: return
        val bounds = stops.map { it.bound }
            .filter { it.isNotEmpty() && it != EtaRepository.NEARBY }
            .distinct()
        if (bounds.size < 2) {
            patch { copy(message = "此結果只有單一方向，無需切換。") }
            return
        }
        val current = _state.value?.activeBound ?: ""
        val index = bounds.indexOf(current)
        val next = bounds[(index + 1 + bounds.size) % bounds.size]
        // DIRECTION_TITLE_SYNC: 官方目錄 dest_tc 優先；冇方向級目的地嘅公司
        // 就用官方站序終點站名降級。兩者都係官方資料，唔捏造。
        val st = _state.value
        val official = RouteSearch.destFor(
            st?.company ?: "", st?.route ?: "", next
        )
        val nextDest = official.ifEmpty {
            App1933Format.destinationForBound(stops, next)
        }
        patch {
            copy(activeBound = next, activeDest = nextDest,
                    message = "已切換方向：$next")
        }
    }

    /** Live filter of the route stop sequence (no API call). */
    fun filterStops(query: String) {
        patch { copy(searchQuery = query) }
    }

    /**
     * SECOND_STOP_PREDICTIONS — 由「第二站起」（即上車站之後嘅沿途站）
     * 逐站查**官方即時 ETA**，每站拎同路線最早一班，交畀詳情頁用兩層顯示：
     * 第一層「×× 分鐘」、第二層「××:××」。
     *
     * 唔係推算時間表、唔按站距估：數字同圖一上車站三班次同一個 API。
     * 官方冇回報就唔入 map，UI 如實顯示「—」。
     *
     * 每批 12 個 async + 120ms 讓路，最多 PredictedArrivals.MAX_STOPS 個站，
     * 唔跟 30 秒 ETA loop 重查（只喺入頁／轉方向／改上車站／下拉時呼叫），
     * 避免一條長路線撞官方 429。
     */
    fun loadStopPredictions(
        visible: List<StopOption>,
        selectedId: String,
        route: String,
        tappedPos: Int = -1
    ) {
        // AUDIT_FIX_E1: 轉方向後舊 selectedId 可能唔喺新 visible，
        // indexOfFirst 會變 -1；-1 會令 targets() 由第 0 站開始，
        // 「第二站起」錯成「第一站起」連上車站都重複查。
        // LOOP_TERMINI_FIX: 循環線首尾同一 stopId，由詳情頁傳入用户
        // 實際撳嘅 position；只喺失效先 fallback 按 id 搵（會還原做首站）。
        val found = if (tappedPos in visible.indices &&
                        visible[tappedPos].stopId == selectedId) tappedPos
                    else visible.indexOfFirst { it.stopId == selectedId }
        if (AuditFixes.SelectedIndex.shouldSkip(found)) {
            patch { copy(stopPredictions = emptyMap()) }
            return
        }
        val selectedIndex = AuditFixes.SelectedIndex.guard(found)
        val indices = PredictedArrivals.targets(
            visible.size, selectedIndex, PredictedArrivals.MAX_STOPS
        )
        if (indices.isEmpty()) {
            patch { copy(stopPredictions = emptyMap()) }
            return
        }
        // PREDICTION_JOB_CANCEL: 轉方向／改上車站／ETA 刷新都會再入呢個函式；
        // 舊 job 唔取消就會繼續打晒剩低嘅官方逐站請求，並用舊結果 patch state。
        predictionJob?.cancel()
        predictionJob = viewModelScope.launch {
            val out = LinkedHashMap<String, Pair<String, String>>()
            // NETWORK_BUDGET_DECOUPLED: 並發只由 RAM 決定，大屏唔放大官方請求。
            val memMb = DevicePerf.memoryClassMb(getApplication())
            val batchSize = DevicePerf.etaNetworkBatchSize(memMb)
            val batchDelay = DevicePerf.etaNetworkDelayMs(memMb)
            val batches = indices.toList().chunked(batchSize)
            // LAST_BATCH_NO_DELAY: 只喺批次之間讓，最後一批唔白等 120/160ms。
            val delays = DevicePerf.batchDelayCount(batches.size)
            batches.forEachIndexed { bi, batch ->
                val results = batch.map { i ->
                    async(Dispatchers.IO) {
                        val s = visible[i]
                        try {
                            // AUDIT_FIX_E4: predictions 唔打注定空嘅 partner。
                            s to repo.etaFor(s, AuditFixes.PartnerLookup.needed("predictions"))
                        } catch (e: Exception) {
                            // AUDIT_FIX_E3: CancellationException 要 propagate，
                            // 否則 Activity destroy 後協程照跑完 delay + patch。
                            if (e is kotlinx.coroutines.CancellationException) throw e
                            s to emptyList<EtaItem>()
                        }
                    }
                }.awaitAll()
                for ((s, etas) in results) {
                    val first = PredictedArrivals.firstForRoute(etas, route)
                    if (first != null) {
                        // AUDIT_FIX_E6: 用即時時間，唔用協程開始時嘅固定 now，
                        // 避免跨分鐘邊界「×× 分鐘」差 1。
                        out[s.stopId] = PredictedArrivals.minutesLabel(
                            first.etaMillis, System.currentTimeMillis()
                        ) to PredictedArrivals.clockLabel(first.etaMillis)
                    }
                }
                if (bi < delays && batchDelay > 0L) delay(batchDelay)
            }
            patch { copy(stopPredictions = out) }
        }
    }

    fun refresh() {
        val app = getApplication<Application>()
        // NO_NETWORK_GATE：唔預先擋低；下面 try/catch 會如實報「更新失敗」。
        val selection = _state.value?.selection
        if (selection == null) {
            patch { copy(message = "請先載入並點選車站，或輸入站號後按「查 ETA」。") }
            return
        }
        launchEtaRefresh {
            patch { copy(loading = true, message = "正在更新到站時間…") }
            try {
                val list = withContext(Dispatchers.IO) { repo.etaFor(selection) }.sortedBy { it.etaMillis }
                val label = selection.stopName.ifEmpty { selection.stopId }
                patch {
                    copy(
                        loading = false,
                        etas = list,
                        updatedAt = System.currentTimeMillis(),
                        message = if (list.isEmpty()) {
                            "$label 暫無到站班次（可能非服務時間、臨時改道或 API 暫停）。"
                        } else {
                            "${selection.route} → $label · 已更新 ${list.size} 班"
                        }
                    )
                }
                EtaRefreshPrefs.markAutoRefreshed(getApplication())
            } catch (e: Exception) {
                if (e is kotlinx.coroutines.CancellationException) throw e
                patch { copy(loading = false, message = "更新失敗：${e.message}") }
            }
        }
    }

    /**
     * AUTO_REFRESH_ETA — one foreground loop for EVERY visible ETA surface:
     *   - a selected stop / favourite / route-detail boarding stop -> refresh()
     *   - Home nearby-route cards -> re-query the CACHED stop list's ETA
     *     (no re-location, no re-download of the stop catalogue)
     *   - nothing loaded or location not granted -> no API call at all
     * The interval and on/off switch come from 應用程式設置, never hard-coded.
     */
    private fun startAutoRefresh() {
        refreshJob?.cancel()
        val interval = EtaRefreshPrefs.intervalMs(getApplication())
        if (interval <= 0L) return
        refreshJob = viewModelScope.launch {
            while (isActive) {
                delay(interval)
                refreshVisibleEta()
            }
        }
    }

    private fun refreshVisibleEta() {
        val state = _state.value ?: return
        // PERF_ETA_REFRESH_SERIAL: 上一輪未完就跳過今次 tick，唔排隊、
        // 唔疊請求；下一格 interval 自然會再試，狀態永遠係最新一輪。
        val running = etaRefreshJob
        if (running != null && running.isActive) return
        when {
            state.selection != null -> refresh()
            state.cards.isNotEmpty() && state.stops.isNotEmpty() ->
                refreshNearbyCards(state.stops)
            else -> return   // 未授權／未載入：唔打 API
        }
    }

    /** 單一 ETA 更新鏈：新請求取代舊請求，舊鏈被 cancel 後唔會再寫 state。 */
    private fun launchEtaRefresh(block: suspend kotlinx.coroutines.CoroutineScope.() -> Unit) {
        etaRefreshJob?.cancel()
        etaRefreshJob = viewModelScope.launch(block = block)
    }

    /** Re-query ETA for the SAME cached stops; does NOT call LocationHelper. */
    private fun refreshNearbyCards(stops: List<StopOption>) {
        launchEtaRefresh {
            try {
                // 重用已 expanded 嘅快取站點：自動 ETA 刷新都維持「同站更多路線」，
                // 唔重新定位、唔重新下載站點清單（既有設計唔變）。
                val cards = NearbyMoreRoutes.sortCards(fetchCards(stops))
                val app = getApplication<Application>()
                patch {
                    copy(
                        cards = cards,
                        updatedAt = System.currentTimeMillis(),
                        message = (if (cards.isEmpty()) {
                            "暫無可用班次"
                        } else {
                            "${NearbyMoreRoutes.entityCount(stops)} 個站 · ${cards.size} 條路線" +
                                app.getString(R.string.nearby_more_routes_tag)
                        }) + app.getString(R.string.eta_refresh_nearby_tag)
                    )
                }
                EtaRefreshPrefs.markAutoRefreshed(app)
            } catch (e: Exception) {
                if (e is kotlinx.coroutines.CancellationException) throw e
                patch { copy(message = "ETA 自動更新失敗：${e.message}") }
            }
        }
    }

    /** Called from Activity.onResume(): re-read settings and restart the loop. */
    fun onForeground() {
        startAutoRefresh()
        if (EtaRefreshPrefs.dueForForegroundRefresh(getApplication())) {
            refreshVisibleEta()
        }
    }

    /** Called from Activity.onPause(): no background polling, ever. */
    fun onBackground() {
        refreshJob?.cancel()
        etaRefreshJob?.cancel()
    }

    /** Shared by the initial nearby load and every automatic ETA refresh. */
    private suspend fun fetchCards(stops: List<StopOption>): List<RouteCard> =
        coroutineScope {
            // ALL_ROUTES: 全部站點別名都要查，唔再 take(12)。切成每批
            // ETA_BATCH_SIZE 個逐批 awaitAll()，批次之間讓一讓，避免一次過
            // 幾百個並行請求撞官方 429；rank 用原本嘅距離序，唔變。
            // PERF_DEDUPE_STOPS: GeoStops 對同一實體站可以出幾個公司別名，
            // 合併目錄更新後亦可能出現重複 (company, stopId)。同一個官方
            // 站查兩次 ETA 純屬浪費；distinctBy 用 IndexedValue 去重，
            // **保留原本距離序 index**，rank／分車站排序完全唔變。
            val indexed = stops.withIndex()
                .distinctBy { it.value.company + "|" + it.value.stopId }
                .toList()
            val pairs = ArrayList<Triple<StopOption, List<EtaItem>, Int>>(indexed.size)
            // NETWORK_BUDGET_DECOUPLED + LAST_BATCH_NO_DELAY：網絡預算只由
            // RAM 決定；批次之間先讓，最後一批唔白等，冷／熱加載都快一截。
            val memMb = DevicePerf.memoryClassMb(getApplication())
            val batchSize = DevicePerf.etaNetworkBatchSize(memMb)
            val batchDelay = DevicePerf.etaNetworkDelayMs(memMb)
            val batches = NearbyMoreRoutes.batches(indexed, batchSize)
            val delays = DevicePerf.batchDelayCount(batches.size)
            batches.forEachIndexed { bi, batch ->
                pairs.addAll(batch.map { (rank, s) ->
                    safeEta(s, rank) { repo.etaFor(s) }
                }.awaitAll())
                if (bi < delays && batchDelay > 0L &&
                    NearbyMoreRoutes.BATCH_DELAY_MS > 0L) {
                    delay(batchDelay)
                }
            }
            // JOINT_KMB_CTB_MERGE: GeoStops 對同一個實體附近站會各出一個
            // KMB / CTB StopOption（站號命名空間唔同）。先按中文站名併埋
            // 兩份 ETA 再一次過交畀 cardsFrom，主頁卡片先至會顯示
            // 「城巴/九巴」並逐班標「該班次：城巴／九巴」。
            // 配唔到名就各自成組，原有行為完全唔變。
            val buckets = LinkedHashMap<String, MutableList<Int>>()
            val circularFlags = LinkedHashMap<String, Boolean>()
            for (i in pairs.indices) {
                val name = pairs[i].first.stopName.trim().ifEmpty {
                    pairs[i].first.stopId
                }
                // CIRCULAR_ONLY: a circular route keeps its OWN operator's
                // card, so KMB and Citybus circular rows never share a bucket.
                val circular = pairs[i].second.any {
                    CircularRoutes.isCircularDest(it.destTc)
                }
                val key = (if (circular) pairs[i].first.company + "|" else "") + name
                buckets.getOrPut(key) { ArrayList() }.add(i)
                circularFlags[key] = circular
            }
            val cards = ArrayList<RouteCard>()
            for ((bucketKey, indices) in buckets) {
                // JOINT_KMB_NAME: keep the KMB StopOption as the fallback
                // (distance note / rank). Per-operator labels are resolved
                // below by CTB_STOP_NAME so Citybus cards use Citybus names.
                val preferred = indices.firstOrNull {
                    pairs[it].first.company == EtaRepository.KMB
                } ?: indices.first()
                val first = pairs[preferred]
                val s = first.first
                val merged = indices.flatMap { pairs[it].second }
                // CTB_STOP_NAME: one merged bucket can contain BOTH a KMB and
                // a CTB StopOption for the same physical stop. Remember each
                // operator's OWN official name / stop id, so a pure Citybus
                // card shows 城巴站名 + 城巴站號 instead of inheriting the
                // KMB wording. JOINT keeps the KMB label (previous request).
                val displays = LinkedHashMap<String, StopDisplay>()
                for (i in indices) {
                    val own = pairs[i].first
                    displays[own.company] = StopDisplay(
                        own.stopName, own.stopId
                    )
                }
                val kmbDisplay = displays[EtaRepository.KMB]
                if (kmbDisplay != null && !displays.containsKey(JointRoutes.JOINT)) {
                    displays[JointRoutes.JOINT] = kmbDisplay
                }
                cards.addAll(
                    App1933Format.cardsFrom(
                        merged, s.stopName, s.stopId, s.note, first.third,
                        displays, circularFlags[bucketKey] == true
                    )
                )
            }
            cards
        }

    private fun patch(block: UiState.() -> UiState) {
        val commit: () -> Unit = { _state.value = (_state.value ?: UiState()).block() }
        if (Looper.myLooper() == Looper.getMainLooper()) {
            commit()
        } else {
            mainHandler.post { commit() }
        }
    }

    override fun onCleared() {
        onBackground()
        searchJob?.cancel()
        etaRefreshJob?.cancel()
        predictionJob?.cancel()
        super.onCleared()
    }
}

private fun CoroutineScope.safeStops(
    block: () -> List<StopOption>
): Deferred<List<StopOption>> = async(Dispatchers.IO) {
    try {
        block()
    } catch (e: Exception) {
        // DEVICE_PERF_2: async 取消唔好吞，否則舊鏈照樣霸住 IO。
        if (e is kotlinx.coroutines.CancellationException) throw e
        emptyList()
    }
}

/** One nearby stop -> (stop, all-route ETA, distance rank). */
private fun CoroutineScope.safeEta(
    stop: StopOption,
    rank: Int,
    block: () -> List<EtaItem>
): Deferred<Triple<StopOption, List<EtaItem>, Int>> = async(Dispatchers.IO) {
    try {
        Triple(stop, block(), rank)
    } catch (e: Exception) {
        if (e is kotlinx.coroutines.CancellationException) throw e
        Triple(stop, emptyList<EtaItem>(), rank)
    }
}
