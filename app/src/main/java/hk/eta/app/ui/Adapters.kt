package hk.eta.app.ui

import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.TextView
import androidx.recyclerview.widget.DiffUtil
import androidx.recyclerview.widget.RecyclerView
import hk.eta.app.R
import hk.eta.app.api.EtaModels.EtaItem
import hk.eta.app.api.EtaModels.StopOption
import hk.eta.app.api.EtaRepository
import hk.eta.app.api.GovServiceHours
import hk.eta.app.api.TimeUtils

/**
 * LARGE_SCREEN_PERF: 五個 RecyclerView 由全量 `notifyDataSetChanged()` 改為
 * 局部更新。ETA 每 15–60s 自動刷新、展開／摺合又會連環配置回調，全量重繪
 * 係比配置判定更頻密嘅持續熱點。
 *
 * 兩個如實嘅邊界：
 *  - DiffUtil.calculateDiff 喺主線程，對搜尋頁「所有路線」2559 列會 O(n²)，
 *    所以 > [MAX_DIFF_SIZE] 列一律退回全量刷新（唔會為咗「局部」而更慢）。
 *  - 舊 list 同新 list 係同一 instance 時直接 skip，連 DiffUtil 都唔行。
 * 全部 adapter 共用同一決策，唔逐個各寫一套。
 */
object DiffDispatch {
    const val MAX_DIFF_SIZE = 400

    /** Pure, offline-testable：大列表唔行 DiffUtil，避免主線程演算法變瓶頸。 */
    fun useDiff(oldSize: Int, newSize: Int): Boolean =
        oldSize <= MAX_DIFF_SIZE && newSize <= MAX_DIFF_SIZE

    fun <T> submit(
        old: List<T>,
        new: List<T>,
        sameItem: (T, T) -> Boolean,
        sameContent: (T, T) -> Boolean,
        replace: (List<T>) -> Unit,
        dispatch: (DiffUtil.DiffResult) -> Unit,
        fullRefresh: () -> Unit
    ) {
        if (old === new) return
        if (!useDiff(old.size, new.size)) {
            replace(new)
            fullRefresh()
            return
        }
        val result = DiffUtil.calculateDiff(object : DiffUtil.Callback() {
            override fun getOldListSize(): Int = old.size
            override fun getNewListSize(): Int = new.size
            override fun areItemsTheSame(o: Int, n: Int): Boolean =
                sameItem(old[o], new[n])
            override fun areContentsTheSame(o: Int, n: Int): Boolean =
                sameContent(old[o], new[n])
        })
        replace(new)
        dispatch(result)
    }
}

/** Stable identity / content keys for the Java data-layer objects. */
private fun stopIdentity(s: hk.eta.app.api.EtaModels.StopOption): String =
    listOf(s.company, s.route, s.bound, s.seq.toString(),
        s.stopId, s.serviceType.toString()).joinToString("|")

private fun stopContent(s: hk.eta.app.api.EtaModels.StopOption): String =
    stopIdentity(s) + "|" + listOf(s.stopName, s.ref, s.note,
        s.loopLastSeq.toString()).joinToString("|")

private fun etaIdentity(e: hk.eta.app.api.EtaModels.EtaItem): String =
    listOf(e.company, e.route, e.stopId, e.etaSeq.toString(),
        e.dir).joinToString("|")

private fun etaContent(e: hk.eta.app.api.EtaModels.EtaItem): String =
    etaIdentity(e) + "|" + listOf(e.destTc, e.etaIso, e.etaMillis.toString(),
        e.remarkTc, e.dataTimestampIso).joinToString("|")

/** KMB_LWB_SPLIT: 站序／ETA 列嘅公司名都按路線歸屬分開。 */
private fun operatorLabel(company: String, route: String): String =
    GovServiceHours.Brand.label(company, route)

private fun operatorColor(company: String): Int = when (company) {
    EtaRepository.KMB -> R.color.kmb
    EtaRepository.CTB -> R.color.ctb
    EtaRepository.NLB -> R.color.nlb
    EtaRepository.GMB -> R.color.gmb
    EtaRepository.MTR -> R.color.mtr
    EtaRepository.LRT -> R.color.lrt
    EtaRepository.MTRB -> R.color.mtrb
    else -> R.color.brand
}

private fun directionLabel(bound: String): String = when (bound.uppercase()) {
    "O" -> "去程"
    "I" -> "回程"
    "1" -> "去程"
    "2" -> "回程"
    "UP" -> "上行"
    "DOWN" -> "下行"
    "ALL" -> "雙方向"
    "NEARBY" -> "附近"
    "" -> "全部"
    else -> bound
}

class StopAdapter(private val onClick: (StopOption) -> Unit) :
    RecyclerView.Adapter<StopAdapter.VH>() {

    private var items: List<StopOption> = emptyList()

    fun submit(list: List<StopOption>) {
        DiffDispatch.submit(
            old = items, new = list,
            sameItem = { a, b -> stopIdentity(a) == stopIdentity(b) },
            sameContent = { a, b -> stopContent(a) == stopContent(b) },
            replace = { items = it },
            dispatch = { it.dispatchUpdatesTo(this) },
            fullRefresh = { notifyDataSetChanged() }
        )
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): VH =
        VH(LayoutInflater.from(parent.context).inflate(R.layout.item_stop, parent, false))

    override fun onBindViewHolder(holder: VH, position: Int) {
        val stop = items[position]
        holder.seq.l10nText = if (stop.bound == EtaRepository.NEARBY) {
            "${stop.seq} m"
        } else {
            "#${stop.seq}"
        }
        // APP1933 puts the stop id in brackets after the Chinese stop name.
        holder.name.l10nText = App1933Format.stopLabel(stop.stopName, stop.stopId)
        val bits = mutableListOf<String>()
        operatorLabel(stop.company, stop.route).takeIf { it.isNotEmpty() }
            ?.let { bits.add(it) }
        if (stop.bound != EtaRepository.NEARBY) {
            bits.add(directionLabel(stop.bound))
        }
        if (stop.note.isNotEmpty()) {
            bits.add(stop.note)
        }
        holder.meta.l10nText = bits.joinToString(" · ")
        holder.root.setOnClickListener { onClick(stop) }
    }

    override fun getItemCount(): Int = items.size

    class VH(view: View) : RecyclerView.ViewHolder(view) {
        val root: View = view.findViewById(R.id.stopRoot)
        val seq: TextView = view.findViewById(R.id.stopSeq)
        val name: TextView = view.findViewById(R.id.stopName)
        val meta: TextView = view.findViewById(R.id.stopMeta)
    }
}

class EtaAdapter : RecyclerView.Adapter<EtaAdapter.VH>() {

    private var items: List<EtaItem> = emptyList()

    fun submit(list: List<EtaItem>) {
        DiffDispatch.submit(
            old = items, new = list,
            sameItem = { a, b -> etaIdentity(a) == etaIdentity(b) },
            sameContent = { a, b -> etaContent(a) == etaContent(b) },
            replace = { items = it },
            dispatch = { it.dispatchUpdatesTo(this) },
            fullRefresh = { notifyDataSetChanged() }
        )
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): VH =
        VH(LayoutInflater.from(parent.context).inflate(R.layout.item_eta, parent, false))

    override fun onBindViewHolder(holder: VH, position: Int) {
        val eta = items[position]
        holder.route.l10nText = eta.route
        holder.dest.l10nText = eta.destTc.ifEmpty { "往總站" }

        val minutes = ((eta.etaMillis - System.currentTimeMillis()) / 60_000L)
            .toInt().coerceAtLeast(0)
        holder.minutes.l10nText = when {
            minutes <= 0 -> "即將到站"
            minutes <= 60 -> "$minutes 分鐘"
            else -> TimeUtils.hhmm(eta.etaMillis)
        }

        holder.company.l10nText = operatorLabel(eta.company, eta.route)
        holder.company.setTextColor(holder.company.context.getColor(operatorColor(eta.company)))
        holder.time.l10nText = TimeUtils.hhmm(eta.etaMillis) + " HKT"

        val stamp = TimeUtils.parseHkIso(eta.dataTimestampIso)
            .takeIf { it > 0L } ?: TimeUtils.parseHkCompact(eta.dataTimestampIso)
        val stampText = if (stamp > 0L) " · 資料 ${TimeUtils.hhmm(stamp)}" else ""
        holder.meta.l10nText = "第 ${eta.etaSeq} 班 · ${directionLabel(eta.dir)}$stampText"
        holder.remark.l10nText = eta.remarkTc.ifEmpty { "實時預計到站時間" }
    }

    override fun getItemCount(): Int = items.size

    class VH(view: View) : RecyclerView.ViewHolder(view) {
        val route: TextView = view.findViewById(R.id.etaRoute)
        val dest: TextView = view.findViewById(R.id.etaDest)
        val remark: TextView = view.findViewById(R.id.etaRemark)
        val meta: TextView = view.findViewById(R.id.etaMeta)
        val company: TextView = view.findViewById(R.id.etaCompany)
        val minutes: TextView = view.findViewById(R.id.etaMinutes)
        val time: TextView = view.findViewById(R.id.etaTime)
    }
}
