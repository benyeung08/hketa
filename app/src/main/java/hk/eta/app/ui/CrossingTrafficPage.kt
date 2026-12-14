package hk.eta.app.ui

import android.app.Activity
import android.view.View
import android.widget.LinearLayout
import android.widget.TextView
import androidx.core.content.ContextCompat
import hk.eta.app.R
import hk.eta.app.api.CrossingWait
import hk.eta.app.api.HttpJson
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * 口岸交通分頁 —— 入境事務處「陸路邊境管制站等候時間」官方開放數據。
 *
 * 全部網絡／JSON 解析落 [Dispatchers.IO]，前台只做 render。
 * 官方回報嘅係狀態碼（概括評估），唔係精確分鐘；分鐘範圍由純 Java
 * [CrossingWait.label] 按官方 Data Dictionary 提供，唔推斷、唔補假數字。
 * 官方實時缺某啲站（例如落馬洲 LMC）就顯示「官方未回報」，唔當正常。
 */
class CrossingTrafficPage(private val activity: Activity, root: View) {

    private val rows: LinearLayout = root.findViewById(R.id.crossingRows)
    private val status: TextView = root.findViewById(R.id.crossingStatus)
    private val chipVisitor: TextView = root.findViewById(R.id.crossingChipVisitor)
    private val chipResident: TextView = root.findViewById(R.id.crossingChipResident)
    private val refresh: TextView = root.findViewById(R.id.crossingRefresh)

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)

    @Volatile private var which = "V"   // V = 訪港旅客, R = 香港居民
    @Volatile private var loaded = false
    private var job: Job? = null

    init {
        chipVisitor.setOnClickListener { setWhich("V") }
        chipResident.setOnClickListener { setWhich("R") }
        refresh.setOnClickListener { load(force = true) }
        paintChips()
    }

    /** 由 MainActivity.selectTab 呼叫：第一次入頁先載入，之後唔重複打官方 API。 */
    fun onShow() {
        if (!loaded) load(force = false)
    }

    fun close() {
        job?.cancel()
        scope.cancel()
    }

    private fun setWhich(next: String) {
        if (which == next) return
        which = next
        paintChips()
        load(force = true)
    }

    private fun paintChips() {
        val visitor = CrossingWait.isVisitor(which)
        val on = ContextCompat.getColor(activity, R.color.text)
        val off = ContextCompat.getColor(activity, R.color.muted)
        chipVisitor.setBackgroundResource(if (visitor) R.drawable.bg_chip_selected else R.drawable.bg_chip)
        chipResident.setBackgroundResource(if (visitor) R.drawable.bg_chip else R.drawable.bg_chip_selected)
        chipVisitor.setTextColor(if (visitor) on else off)
        chipResident.setTextColor(if (visitor) off else on)
    }

    private fun load(force: Boolean) {
        if (!force && loaded) return
        job?.cancel()
        status.l10nText = activity.getString(R.string.crossing_loading)
        val w = which
        job = scope.launch {
            val raw = withContext(Dispatchers.IO) {
                try {
                    HttpJson.get(CrossingWait.endpoint(w))
                } catch (e: Exception) {
                    ""
                }
            }
            if (!isActive) return@launch
            val visitor = CrossingWait.isVisitor(w)
            val data = CrossingWait.parse(raw, visitor)
            if (raw.isEmpty()) {
                status.l10nText = activity.getString(R.string.crossing_failed)
            } else {
                val stamp = SimpleDateFormat("HH:mm", Locale.getDefault()).format(Date())
                status.l10nText = activity.getString(
                    R.string.crossing_updated, stamp, CrossingWait.busyCount(data), data.size)
            }
            render(data, visitor)
            loaded = true
        }
    }

    /** 最繁忙嘅站排最頂；每站兩行入境／出境，沿用既有 @color，0 新色值。 */
    private fun render(data: List<CrossingWait.Row>, visitor: Boolean) {
        rows.removeAllViews()
        val sorted = data.sortedByDescending { it.worst() }
        for (r in sorted) {
            val name = TextView(activity)
            name.l10nText = r.nameZh
            name.setTextColor(ContextCompat.getColor(activity, R.color.text))
            name.textSize = 14f
            name.setPadding(0, dp(8), 0, dp(2))
            rows.addView(name)
            rows.addView(line(r.arrival, visitor, R.string.crossing_arr))
            rows.addView(line(r.departure, visitor, R.string.crossing_dep))
        }
    }

    private fun line(code: Int, visitor: Boolean, prefixRes: Int): TextView {
        val tone = CrossingWait.tone(code)
        val colorRes = when (tone) {
            "busy_high" -> R.color.brand
            "busy_mid" -> R.color.text
            else -> R.color.muted
        }
        val tv = TextView(activity)
        tv.l10nText = activity.getString(prefixRes).toString() + CrossingWait.label(code, visitor)
        tv.setTextColor(ContextCompat.getColor(activity, colorRes))
        tv.textSize = 12f
        tv.setPadding(dp(8), 0, 0, 0)
        return tv
    }

    private fun dp(v: Int): Int =
        (v * activity.resources.displayMetrics.density).toInt()
}
