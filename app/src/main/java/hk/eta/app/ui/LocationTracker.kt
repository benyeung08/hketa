package hk.eta.app.ui

import android.annotation.SuppressLint
import android.content.Context
import android.location.Location
import android.location.LocationListener
import android.location.LocationManager
import android.os.Bundle
import android.os.Handler
import android.os.HandlerThread
import android.os.Looper
import kotlin.math.max

/**
 * LOCATION_AUTO_UPDATE — 喺「定位附近路線」嘅自動定位之上，加入**前景持續更新
 * 定位位置**。用法同既有 `autoLocateIfAllowed()` 一致：
 *
 *  - **先權限**：[start] 自己再 check 一次 `LocationHelper.hasPermission()`；
 *    MainActivity 同 EtaViewModel 亦各自有閘，未授權一律唔註冊、唔打 API、
 *    唔 fallback 中環。
 *  - **唔加按鈕**：上一輪已取消「📍 重新定位」掣，`permissionHint` 仍然只係
 *    「授予定位權限」提示；呢度係系統 LocationManager 自動回報，唔係用戶撳掣。
 *  - **BACKGROUND_AUTO_LOCATE / AUTO_LOCATE_INITIAL_BACKGROUND**：
 *    「開 App／啱啱授權／改半徑」嘅**初次自動定位**同「之後嘅位置更新」
 *    而家**共用同一條背景 HandlerThread** —— 唔再喺 main 直接開
 *    `vm.loadNearbyRoutes()` → `LocationHelper.current()` 第二條 IO 定位鏈。
 *    系統回報、lastKnown 篩選、一次性補定位、距離／時間去重、交 fix 全部
 *    行喺單一背景 `HandlerThread`；`Looper.getMainLooper()` 只餘
 *    [onForeground] 用嚟把「顯示」動作落返 UI thread，[onBackground]
 *    用嚟把極端後備載入保持喺背景。**前景生命週期不變**：Activity
 *    `onResume` 註冊／`onPause` + `onDestroy` 移除，唔用背景 Service、
 *    唔用 WorkManager、唔用 Google Play Services、唔申請 background location。
 *  - **唔狂打 API**：系統層 `minTime = 30s`／`minDistance = 半徑 1/4（最少 50m）`，
 *    再加一層 `deliver()` 距離＋時間去重，GPS jitter 唔會觸發重新載入。
 *  - 位置真係郁咗先 call `onFix` → `vm.loadNearbyRoutes()` 重新定位並重整
 *    附近路線；ETA 自動刷新照舊只重用已快取站點，兩條鏈唔互相打架。
 *
 * Android 34 把 `onProviderEnabled/Disabled` 嘅參數標咗 @NonNull，Kotlin 可
 * 覆寫簽名係 `String` 而唔係 `String?`；`onStatusChanged` 無 @NonNull 保持
 * `String?`。三個 legacy callback 全部保留（minSdk 24 仍係 abstract）。
 */
object LocationTracker {

    const val MIN_TIME_MS = 30_000L
    const val MIN_DISTANCE_M = 50f
    /** 同 LocationHelper.current() 對齊：2 分鐘內 lastKnown 當新鮮。 */
    const val MAX_LAST_FIX_AGE_MS = 2 * 60 * 1000L
    /** 同 LocationHelper.current() 對齊：一次性補定位 9s 後如實 fallback。 */
    const val FRESH_FIX_TIMEOUT_MS = 9_000L

    data class Fix(val lat: Double, val lng: Double, val source: String, val atMillis: Long)

    // BACKGROUND_AUTO_LOCATE: 一條長期背景 thread 承載所有自動定位工作。
    // 唔 quit：重複 start() 要用同一個 Looper；跟 process 生命週期回收。
    private val worker = HandlerThread("hketa-location").apply { start() }

    /** LocationManager / LocationHelper 嘅 callback 一律落呢個 Looper。 */
    fun backgroundLooper(): Looper = worker.looper

    // 唯一「前台」入口：只畀顯示層更新極少量 UI（旗標／提示），唔做定位。
    private val mainHandler = Handler(Looper.getMainLooper())

    fun onForeground(block: () -> Unit) {
        if (Looper.myLooper() == Looper.getMainLooper()) {
            block()
        } else {
            mainHandler.post { block() }
        }
    }

    /** 對稱嘅背景入口：連「冇 provider 時嘅後備載入」都唔落 main。 */
    fun onBackground(block: () -> Unit) {
        if (Looper.myLooper() == backgroundLooper()) {
            block()
        } else {
            Handler(backgroundLooper()).post(block)
        }
    }

    @Volatile private var listener: LocationListener? = null
    @Volatile private var lastAccepted: Fix? = null
    @Volatile private var minDistanceM = MIN_DISTANCE_M
    @Volatile private var onMoved: ((Fix) -> Unit)? = null

    /** 半徑越大，觸發重整所需嘅移動距離越大；最少 50 m 對應設定頁最小半徑。 */
    fun minDistanceForRadius(radiusMeters: Int): Float =
        max(MIN_DISTANCE_M, radiusMeters * 0.25f)

    fun isRunning(): Boolean = listener != null

    /** 每次返前景／改半徑重新建立基準，避免拎住舊位置做比較。 */
    fun reset() {
        lastAccepted = null
    }

    @SuppressLint("MissingPermission")
    @Suppress("DEPRECATION")
    fun start(context: Context, radiusMeters: Int, onFix: (Fix) -> Unit) {
        // 雙重閘門之一：就算 caller 誤 call，未授權都即刻收工。
        if (!LocationHelper.hasPermission(context)) {
            stop(context)
            return
        }
        // 冪等：重複 start 唔會累積 listener（onResume 會頻繁呼叫）。
        stop(context)
        val app = context.applicationContext
        val manager = app.getSystemService(Context.LOCATION_SERVICE) as? LocationManager
            ?: return
        val providers = listOf(LocationManager.GPS_PROVIDER, LocationManager.NETWORK_PROVIDER)
            .filter { runCatching { manager.isProviderEnabled(it) }.getOrDefault(false) }
        if (providers.isEmpty()) return

        minDistanceM = minDistanceForRadius(radiusMeters)
        onMoved = onFix
        val l = object : LocationListener {
            override fun onLocationChanged(location: Location) {
                deliver(location)
            }

            @Deprecated("Deprecated in Java")
            override fun onStatusChanged(provider: String?, status: Int, extras: Bundle?) = Unit
            override fun onProviderEnabled(provider: String) = Unit
            override fun onProviderDisabled(provider: String) = Unit
        }
        listener = l
        for (p in providers) {
            runCatching {
                manager.requestLocationUpdates(
                    p, MIN_TIME_MS, minDistanceM, l, backgroundLooper()
                )
            }
        }
        // AUTO_LOCATE_INITIAL_BACKGROUND: 開 App／啱啱授權／改半徑嘅「初次
        // 自動定位」都喺呢條背景 HandlerThread 做，deliver() → onMoved →
        // ViewModel(IO)。前台唔再有任何定位／載入入口，只經 LiveData 顯示
        // 「新定位位置的車站」。reset() 已清 lastAccepted，初次一定會 emit。
        Handler(backgroundLooper()).post {
            deliverInitial(app, manager, providers)
        }
    }

    /**
     * 初次 fix：完全行喺背景 HandlerThread。結果同 LocationHelper.current()
     * 逐字對齊（新鮮 lastKnown → 「裝置定位」；一次性回報 → 「裝置定位」；
     * 逾時 → 「上次定位（較舊）」／「定位逾時 · 預設位置（中環）」），
     * 所以**零行為改變**，只係換咗執行緒同少咗一條重複定位鏈。
     */
    private fun deliverInitial(
        app: Context,
        manager: LocationManager,
        providers: List<String>
    ) {
        if (!LocationHelper.hasPermission(app)) return
        val looper = backgroundLooper()
        val bg = Handler(looper)
        val now = System.currentTimeMillis()
        val last = providers.mapNotNull {
            runCatching { manager.getLastKnownLocation(it) }.getOrNull()
        }.maxByOrNull { it.time }
        if (last != null && now - last.time < MAX_LAST_FIX_AGE_MS) {
            deliverFix(Fix(last.latitude, last.longitude, "裝置定位", now))
            return
        }
        if (providers.isEmpty()) {
            emitInitialFallback(last)
            return
        }
        lateinit var oneShot: LocationListener
        oneShot = object : LocationListener {
            override fun onLocationChanged(location: Location) {
                runCatching { manager.removeUpdates(oneShot) }
                deliverFix(Fix(location.latitude, location.longitude,
                    "裝置定位", System.currentTimeMillis()))
            }

            @Deprecated("Deprecated in Java")
            override fun onStatusChanged(provider: String?, status: Int, extras: Bundle?) = Unit
            override fun onProviderEnabled(provider: String) = Unit
            override fun onProviderDisabled(provider: String) = Unit
        }
        runCatching {
            manager.requestSingleUpdate(providers[0], oneShot, looper)
        }
        bg.postDelayed({
            runCatching { manager.removeUpdates(oneShot) }
            // 持續更新可能已先 emit；唔好覆蓋較新嗰個 fix。
            if (lastAccepted == null) emitInitialFallback(last)
        }, FRESH_FIX_TIMEOUT_MS)
    }

    private fun emitInitialFallback(last: Location?) {
        val now = System.currentTimeMillis()
        if (last != null) {
            deliverFix(Fix(last.latitude, last.longitude,
                "上次定位（較舊）", now))
        } else {
            deliverFix(Fix(LocationHelper.DEFAULT_LAT, LocationHelper.DEFAULT_LNG,
                "定位逾時 · 預設位置（中環）", now))
        }
    }

    /**
     * 系統已經用 minTime/minDistance 篩過，呢度再防 GPS 抖動同重複回報。
     * BACKGROUND_AUTO_LOCATE: 成個函式（含 onMoved）行喺背景 HandlerThread，
     * 唔再喺 main Looper 做距離計算／觸發重整。
     */
    private fun deliver(location: Location) =
        deliverFix(Fix(location.latitude, location.longitude,
            "裝置定位更新", System.currentTimeMillis()))

    /** 初次 fix、持續更新、逾時 fallback 共用同一條距離／時間去重。 */
    private fun deliverFix(fix: Fix) {
        val prev = lastAccepted
        if (prev != null) {
            val moved = FloatArray(1)
            val measured = runCatching {
                Location.distanceBetween(prev.lat, prev.lng, fix.lat, fix.lng, moved)
            }.isSuccess
            if (!measured || moved[0] < minDistanceM) return
            if (fix.atMillis - prev.atMillis < MIN_TIME_MS) return
        }
        lastAccepted = fix
        onMoved?.invoke(fix)
    }

    @SuppressLint("MissingPermission")
    fun stop(context: Context) {
        val l = listener ?: return
        val app = context.applicationContext
        (app.getSystemService(Context.LOCATION_SERVICE) as? LocationManager)?.let { m ->
            runCatching { m.removeUpdates(l) }
        }
        // 清走 callback，避免 object 長期揸住 Activity 造成洩漏。
        listener = null
        onMoved = null
    }
}
