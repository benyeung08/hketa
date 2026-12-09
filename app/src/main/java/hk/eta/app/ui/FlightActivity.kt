package hk.eta.app.ui

import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.view.ViewGroup
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import hk.eta.app.R
import hk.eta.app.api.HkFlightsNative
import hk.eta.app.api.HttpJson
import hk.eta.app.api.L10n
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

/**
 * FLIGHT_PAGE — 獨立航班資料頁（唔係 MainActivity 嘅第 6 粒 tab）。
 *
 * 資料來源：香港機場管理局「航班資料」官方開放數據（DATA.GOV.HK
 * aahk-team1-flight-info）。FLIGHT_NATIVE_CPP：拼 URL／日期／解析／篩選
 * 全部由 C++17 `hk_flights.cpp` 負責，經 [HkFlightsNative] JNI 宣告類暴露；
 * Kotlin 只負責 HTTPS 傳輸（HttpJson）、拆 packed row 同 render，零 API 決策。
 *
 * ⚠️ 如實：官方開放數據係**歷史航班紀錄（每日更新至前一日）**，唔係即時
 * 航班動態。本頁唔會把佢包裝成實時；「開啟官方即時航班網頁」按鈕用
 * ACTION_VIEW 交畀系統瀏覽器開官方 arrivals / departures 頁，唔偽造 API。
 *
 * 全部 HTTP 落 Dispatchers.IO、JSON 解析落 C++、前台只 render；CancellationException
 * 一律 propagate，Activity destroy 後唔會再 patch UI。官方回 HTML／WAF／
 * 連線失敗就如實留空，唔補假航班。結果用 RecyclerView 複用 View，
 * 唔會一次過 inflate 幾百行。
 *
 * 語言：同其餘三個 Activity 一樣喺 attachBaseContext 用 LocaleHelper.wrap，
 * 所有 setText 經 TextView.l10nText，英文／簡體／繁體四態一致。
 */
class FlightActivity : AppCompatActivity() {

    // TRAFFIC_NEWS_TICKER: 全部頁面共用嘅官方特別交通消息快訊條
    private var trafficNewsBar: TrafficNewsBar? = null

    private lateinit var dateView: TextView
    private lateinit var status: TextView
    private lateinit var query: EditText
    private lateinit var chipArrival: TextView
    private lateinit var chipDeparture: TextView
    private lateinit var chipPassenger: TextView
    private lateinit var chipCargo: TextView

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private var job: Job? = null
    private val adapter = FlightAdapter()

    /** 1 = 官方最新（前一日）；上限由 C++ 決策層提供。 */
    private var daysBack = 1
    private var arrival = true
    private var cargo = false
    private var loadedOk = false
    /** C++ parse() 回傳嘅 packed rows（l1 US l2 US l3 US haystack）。 */
    private var allRows: List<String> = emptyList()

    override fun attachBaseContext(newBase: android.content.Context) {
        super.attachBaseContext(LocaleHelper.wrap(newBase))
    }

    override fun onConfigurationChanged(newConfig: android.content.res.Configuration) {
        super.onConfigurationChanged(newConfig)
        ConfigChangeHelper.onChanged(this, newConfig)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_flight)

        // TRAFFIC_NEWS_TICKER: 呢個 Activity 都顯示交通快訊（官方即時 XML）
        trafficNewsBar = TrafficNewsBar(this, findViewById(R.id.trafficNewsBar))
        dateView = findViewById(R.id.flightDate)
        status = findViewById(R.id.flightStatus)
        query = findViewById(R.id.flightQuery)
        chipArrival = findViewById(R.id.chipFlightArrival)
        chipDeparture = findViewById(R.id.chipFlightDeparture)
        chipPassenger = findViewById(R.id.chipFlightPassenger)
        chipCargo = findViewById(R.id.chipFlightCargo)

        findViewById<RecyclerView>(R.id.flightRecycler).apply {
            // FLIGHT_PAGE: 尺寸由 parent 決定，內容增減唔改 RV 自身大小。
            setHasFixedSize(true)
            layoutManager = LinearLayoutManager(this@FlightActivity)
            adapter = this@FlightActivity.adapter
        }

        findViewById<TextView>(R.id.flightBack).setOnClickListener { finish() }
        findViewById<TextView>(R.id.flightPrev).setOnClickListener {
            if (daysBack < HkFlightsNative.maxDaysBack()) { daysBack++; load() }
        }
        findViewById<TextView>(R.id.flightNext).setOnClickListener {
            if (daysBack > 1) { daysBack--; load() }
        }
        findViewById<TextView>(R.id.btnFlightRefresh).setOnClickListener { load() }
        chipArrival.setOnClickListener { if (!arrival) { arrival = true; paint(); load() } }
        chipDeparture.setOnClickListener { if (arrival) { arrival = false; paint(); load() } }
        chipPassenger.setOnClickListener { if (cargo) { cargo = false; paint(); load() } }
        chipCargo.setOnClickListener { if (!cargo) { cargo = true; paint(); load() } }
        findViewById<TextView>(R.id.btnFlightQuery).setOnClickListener { applyFilter() }
        findViewById<TextView>(R.id.btnFlightLiveWeb).setOnClickListener { openLiveWeb() }

        paint()
        load()
    }

    private fun currentDate(): String =
        HkFlightsNative.dateBack(System.currentTimeMillis(), daysBack)

    private fun paint() {
        dateView.l10nText = getString(R.string.flight_date_label) + " " + currentDate()
        val on = ContextCompat.getColor(this, R.color.text)
        val off = ContextCompat.getColor(this, R.color.muted)
        chip(arrival, chipArrival, chipDeparture, on, off)
        chip(!cargo, chipPassenger, chipCargo, on, off)
    }

    private fun chip(first: Boolean, a: TextView, b: TextView, on: Int, off: Int) {
        a.setBackgroundResource(if (first) R.drawable.bg_chip_selected else R.drawable.bg_chip)
        b.setBackgroundResource(if (first) R.drawable.bg_chip else R.drawable.bg_chip_selected)
        a.setTextColor(if (first) on else off)
        b.setTextColor(if (first) off else on)
    }

    /** 唯一打官方 API 嘅入口：入頁／改日期／改類別／重新載入。 */
    private fun load() {
        job?.cancel()
        val date = currentDate()
        val lang = HkFlightsNative.langForTag(L10n.tag())
        val url = HkFlightsNative.endpoint(date, arrival, cargo, lang)
        if (url.isEmpty()) {
            // 參數唔合法就唔好出請求，如實留空（C++ 回 "" 代表白名單唔過）。
            loadedOk = false
            allRows = emptyList()
            adapter.submit(emptyList())
            status.l10nText = getString(R.string.flight_failed)
            return
        }
        status.l10nText = getString(R.string.flight_loading)
        job = scope.launch {
            val raw = withContext(Dispatchers.IO) {
                try {
                    HttpJson.get(url)
                } catch (e: kotlinx.coroutines.CancellationException) {
                    throw e
                } catch (e: Exception) {
                    ""
                }
            }
            if (!isActive) return@launch
            // C++ 決策層負責解析；官方回 HTML／WAF／壞 JSON 都會回空陣列。
            val rows = HkFlightsNative.parse(raw).toList()
            // 用 raw 第一個
            // 非空白字元係咪 JSON object 起始（ASCII 123）去區分「連線失敗」
            // 同「官方真的冇班」。唔用字串字面量，避免靜態括號對照被誤判。
            val trimmed = raw.trim()
            loadedOk = trimmed.isNotEmpty() && trimmed[0].code == 123
            allRows = rows
            applyFilter()
        }
    }

    /** 查閱只做本地篩選，唔重打官方 API、唔慳略官方順序。 */
    private fun applyFilter() {
        val q = query.text?.toString() ?: ""
        // 篩選亦喺 C++ 做；packed rows 原樣回傳，Kotlin 只拆三行顯示。
        val shown = HkFlightsNative.filter(allRows.toTypedArray(), q)
                .map { FlightRow.from(it) }
        adapter.submit(shown)
        status.l10nText = when {
            !loadedOk -> getString(R.string.flight_failed)
            allRows.isEmpty() -> getString(R.string.flight_empty)
            shown.isEmpty() -> getString(R.string.flight_no_filter, q)
            else -> getString(
                R.string.flight_count, currentDate(),
                getString(if (arrival) R.string.flight_arrival else R.string.flight_departure),
                shown.size
            )
        }
    }

    /** 官方即時航班動態唔喺開放 API 裡，如實交畀系統瀏覽器。 */
    private fun openLiveWeb() {
        val url = HkFlightsNative.liveWebUrl(arrival)
        val ok = runCatching {
            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url)))
        }.isSuccess
        if (!ok) {
            Toast.makeText(this, L10n.t(getString(R.string.flight_open_failed)),
                Toast.LENGTH_SHORT).show()
        }
    }

    override fun onPause() {
        trafficNewsBar?.onPause()  // TRAFFIC_NEWS_PERF: 停本地跑馬燈，唔燒背景 tick
        super.onPause()
    }

    override fun onDestroy() {
        trafficNewsBar?.close()
        job?.cancel()
        scope.cancel()
        super.onDestroy()
    }

    /** C++ pack() 嘅顯示部分；第 4 段 haystack 只供 native 篩選，唔顯示。 */
    private data class FlightRow(val l1: String, val l2: String, val l3: String) {
        companion object {
            fun from(packed: String): FlightRow {
                val p = packed.split('\u001F', limit = 4)
                return FlightRow(p.getOrElse(0) { "" }, p.getOrElse(1) { "" },
                    p.getOrElse(2) { "" })
            }
        }
    }

    /** 三行全部係官方原文字串；官方冇回報嘅欄位唔補「—」。 */
    private inner class FlightAdapter : RecyclerView.Adapter<FlightVH>() {
        private var items: List<FlightRow> = emptyList()

        fun submit(next: List<FlightRow>) {
            items = next
            notifyDataSetChanged()
        }

        override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): FlightVH {
            val ctx = parent.context
            val box = LinearLayout(ctx).apply {
                orientation = LinearLayout.VERTICAL
                setBackgroundResource(R.drawable.bg_card)
                setPadding(dp(10), dp(8), dp(10), dp(8))
                layoutParams = RecyclerView.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT,
                    ViewGroup.LayoutParams.WRAP_CONTENT
                ).apply { bottomMargin = dp(6) }
            }
            val l1 = TextView(ctx).apply {
                setTextColor(ContextCompat.getColor(ctx, R.color.text))
                textSize = 14f
            }
            val l2 = TextView(ctx).apply {
                setTextColor(ContextCompat.getColor(ctx, R.color.brand))
                textSize = 12f
            }
            val l3 = TextView(ctx).apply {
                setTextColor(ContextCompat.getColor(ctx, R.color.muted))
                textSize = 11f
            }
            box.addView(l1); box.addView(l2); box.addView(l3)
            return FlightVH(box, l1, l2, l3)
        }

        override fun onBindViewHolder(holder: FlightVH, position: Int) {
            val r = items[position]
            holder.l1.l10nText = r.l1
            holder.l2.l10nText = r.l2
            holder.l3.l10nText = r.l3
        }

        override fun getItemCount(): Int = items.size
    }

    private inner class FlightVH(
        view: android.view.View,
        val l1: TextView, val l2: TextView, val l3: TextView
    ) : RecyclerView.ViewHolder(view)

    private fun dp(v: Int): Int = (v * resources.displayMetrics.density).toInt()

    override fun onResume() {
        super.onResume()
        trafficNewsBar?.onResume()
    }

}
