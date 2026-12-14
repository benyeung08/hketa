package hk.eta.app.ui

import android.content.Context
import android.graphics.Typeface
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.LinearLayout
import android.widget.TextView
import androidx.recyclerview.widget.RecyclerView
import hk.eta.app.R
import hk.eta.app.api.JointRoutes
import hk.eta.app.api.GovServiceHours
import hk.eta.app.api.RouteSearch

// JOINT_KMB_CTB: one central label so card meta, search rows and the detail
// screen all show the SAME "城巴/九巴" for a jointly-operated route.
private fun cardOperatorLabel(company: String, route: String): String =
    App1933Format.companyLabel(company, route)

/**
 * APP1933 home page:
 *  NEARBY_BY_STATION — 最頂「所有最近的車站路線」總覽，之後逐個車站
 *  一個標題 + 該站全部路線卡片。三種 view type 共用同一個 RecyclerView，
 *  卡片仍然 inflate 既有 item_route_card.xml（唔加新 layout／色值／drawable）。
 */
class RouteCardAdapter(
    private val onClick: (RouteCard) -> Unit
) : RecyclerView.Adapter<RecyclerView.ViewHolder>() {

    companion object {
        const val TYPE_SUMMARY = 0
        const val TYPE_STATION = 1
        const val TYPE_ROUTE = 2
    }

    /** 對外入口保持 `List<RouteCard>`：MainActivity / EtaViewModel 一行都唔使改。 */
    private var items: List<NearbyMoreRoutes.NearbyRow> = emptyList()

    fun submit(list: List<RouteCard>) {
        // NEARBY_SOONEST_FIRST: buildRows() 已按「站際距離序 + 站內最快
        // 到達序」排好，adapter 唔再自行排序，直接照 rows 顯示就得。
        val rows = NearbyMoreRoutes.buildRows(list)
        DiffDispatch.submit(
            old = items, new = rows,
            sameItem = { a, b ->
                NearbyMoreRoutes.rowId(a) == NearbyMoreRoutes.rowId(b)
            },
            sameContent = { a, b -> a == b },
            replace = { items = it },
            dispatch = { it.dispatchUpdatesTo(this) },
            fullRefresh = { notifyDataSetChanged() }
        )
    }

    override fun getItemViewType(position: Int): Int = when (items[position]) {
        is NearbyMoreRoutes.NearbyRow.Summary -> TYPE_SUMMARY
        is NearbyMoreRoutes.NearbyRow.Station -> TYPE_STATION
        is NearbyMoreRoutes.NearbyRow.Route -> TYPE_ROUTE
    }

    override fun onCreateViewHolder(
        parent: ViewGroup, viewType: Int
    ): RecyclerView.ViewHolder {
        val ctx = parent.context
        return when (viewType) {
            TYPE_SUMMARY -> {
                val root = LinearLayout(ctx).apply {
                    orientation = LinearLayout.VERTICAL
                    setBackgroundResource(R.drawable.bg_card)
                    val pad = dp(ctx, 14)
                    setPadding(pad, pad, pad, pad)
                }
                val title = TextView(ctx).apply {
                    text = ctx.getString(R.string.nearby_group_summary_title)
                    setTextColor(ctx.getColor(R.color.brand))
                    textSize = 15f
                    setTypeface(typeface, Typeface.BOLD)
                }
                val meta = TextView(ctx).apply {
                    setTextColor(ctx.getColor(R.color.muted))
                    textSize = 11f
                }
                val lines = TextView(ctx).apply {
                    setTextColor(ctx.getColor(R.color.text))
                    textSize = 12f
                    setPadding(0, dp(ctx, 6), 0, 0)
                }
                root.addView(title)
                root.addView(meta)
                root.addView(lines)
                root.layoutParams = itemParams(ctx)
                SummaryVH(root, meta, lines)
            }
            TYPE_STATION -> {
                val label = TextView(ctx).apply {
                    setTextColor(ctx.getColor(R.color.brand))
                    textSize = 14f
                    setTypeface(typeface, Typeface.BOLD)
                    val side = dp(ctx, 12)
                    setPadding(side, dp(ctx, 10), side, dp(ctx, 2))
                    layoutParams = itemParams(ctx, top = 4)
                }
                StationVH(label, label)
            }
            else -> VH(
                LayoutInflater.from(ctx)
                    .inflate(R.layout.item_route_card, parent, false)
            )
        }
    }

    override fun onBindViewHolder(holder: RecyclerView.ViewHolder, position: Int) {
        when (val row = items[position]) {
            is NearbyMoreRoutes.NearbyRow.Summary -> {
                val h = holder as SummaryVH
                h.meta.l10nText = h.meta.context.getString(
                    R.string.nearby_group_summary_meta,
                    row.data.stationCount, row.data.routeCount
                )
                // 每站全部路線號，一行一站，唔 truncate、唔捏造。
                h.lines.l10nText = row.data.lines.joinToString("\n")
            }
            is NearbyMoreRoutes.NearbyRow.Station -> {
                val h = holder as StationVH
                val g = row.group
                val dist = if (g.distanceNote.isEmpty()) {
                    ""
                } else {
                    " · " + g.distanceNote
                }
                h.label.l10nText = h.label.context.getString(
                    R.string.nearby_group_station, g.name, g.cardCount, dist
                )
            }
            is NearbyMoreRoutes.NearbyRow.Route -> bindCard(holder as VH, row.card)
        }
    }

    override fun getItemCount(): Int = items.size

    private fun bindCard(holder: VH, card: RouteCard) {
        holder.route.l10nText = card.route
        holder.dest.l10nText = if (card.dest.isEmpty()) "往總站" else "往 " + card.dest
        holder.stop.l10nText = App1933Format.stopLabel(card.stopName, card.stopId)
        // CIRCULAR_DISPLAY: 九巴循環線 / 城巴循環線 badge, so the two
        // operator ways are visible on the home card as well.
        val style = if (card.circular && card.style.isNotEmpty()) {
            " · " + card.style
        } else {
            ""
        }
        val meta = cardOperatorLabel(card.company, card.route) + style +
            if (card.distanceNote.isEmpty()) "" else " · " + card.distanceNote
        holder.meta.l10nText = meta.removePrefix(" · ")

        val chips = arrayOf(holder.trip1, holder.trip2, holder.trip3)
        for (i in chips.indices) {
            if (i < card.trips.size) {
                val t = card.trips[i]
                val numeric = t.label.isNotEmpty() && t.label.all { it.isDigit() }
                val base = if (numeric) t.label + " 分鐘" else t.label
                var text = if (t.tag.isEmpty()) base else base + " · " + t.tag
                // JOINT_KMB_CTB: "該班次：城巴" / "該班次：九巴" on joint routes.
                val tripOp = App1933Format.tripOperatorText(t, card.route)
                if (tripOp.isNotEmpty()) {
                    text = text + " · " + tripOp
                }
                chips[i].l10nText = text
                chips[i].visibility = View.VISIBLE
            } else {
                chips[i].visibility = View.GONE
            }
        }

        val first = card.trips.firstOrNull()
        holder.minutes.l10nText = first?.label ?: "—"
        val numericFirst = first != null && first.label.isNotEmpty() &&
            first.label.all { it.isDigit() }
        holder.unit.l10nText = if (numericFirst) {
            holder.unit.context.getString(R.string.unit_minutes)
        } else {
            ""
        }
        holder.clock.l10nText = first?.clock ?: ""
        holder.root.setOnClickListener { onClick(card) }
    }

    private fun dp(ctx: Context, value: Int): Int =
        (value * ctx.resources.displayMetrics.density).toInt()

    private fun itemParams(ctx: Context, top: Int = 8): RecyclerView.LayoutParams {
        val lp = RecyclerView.LayoutParams(
            RecyclerView.LayoutParams.MATCH_PARENT,
            RecyclerView.LayoutParams.WRAP_CONTENT
        )
        val side = dp(ctx, 12)
        lp.setMargins(side, dp(ctx, top), side, 0)
        return lp
    }

    class SummaryVH(
        view: View, val meta: TextView, val lines: TextView
    ) : RecyclerView.ViewHolder(view)

    class StationVH(
        view: View, val label: TextView
    ) : RecyclerView.ViewHolder(view)

    class VH(view: View) : RecyclerView.ViewHolder(view) {
        val root: View = view.findViewById(R.id.cardRoot)
        val route: TextView = view.findViewById(R.id.cardRoute)
        val dest: TextView = view.findViewById(R.id.cardDest)
        val stop: TextView = view.findViewById(R.id.cardStop)
        val meta: TextView = view.findViewById(R.id.cardMeta)
        val trip1: TextView = view.findViewById(R.id.cardTrip1)
        val trip2: TextView = view.findViewById(R.id.cardTrip2)
        val trip3: TextView = view.findViewById(R.id.cardTrip3)
        val minutes: TextView = view.findViewById(R.id.cardMinutes)
        val unit: TextView = view.findViewById(R.id.cardUnit)
        val clock: TextView = view.findViewById(R.id.cardClock)
    }
}

/** Favourites tab: tap to open, long-press to remove. */
class FavoriteAdapter(
    private val onClick: (String) -> Unit,
    private val onRemove: (String) -> Unit
) : RecyclerView.Adapter<FavoriteAdapter.VH>() {

    private var items: List<String> = emptyList()

    fun submit(list: List<String>) {
        DiffDispatch.submit(
            old = items, new = list,
            sameItem = { a, b -> a == b },
            sameContent = { _, _ -> true },
            replace = { items = it },
            dispatch = { it.dispatchUpdatesTo(this) },
            fullRefresh = { notifyDataSetChanged() }
        )
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): VH =
        VH(
            LayoutInflater.from(parent.context)
                .inflate(R.layout.item_favorite, parent, false)
        )

    override fun onBindViewHolder(holder: VH, position: Int) {
        val key = items[position]
        val parts = key.split("|")
        holder.title.l10nText = if (parts.size >= 3) {
            parts[1] + " · " + parts[2]
        } else {
            key
        }
        holder.meta.l10nText = key.replace("|", " · ")
        holder.root.setOnClickListener { onClick(key) }
        holder.root.setOnLongClickListener {
            onRemove(key)
            true
        }
    }

    override fun getItemCount(): Int = items.size

    class VH(view: View) : RecyclerView.ViewHolder(view) {
        val root: View = view.findViewById(R.id.favRoot)
        val title: TextView = view.findViewById(R.id.favTitle)
        val meta: TextView = view.findViewById(R.id.favMeta)
    }
}

/**
 * APP1933 route-search result: big route number, "往 destination", an
 * optional operator / DATA.GOV.HK attribution line and a chevron.
 * Tapping a row opens that route's stop sequence (unchanged Java layer).
 */
class RouteResultAdapter(
    private val onClick: (RouteSearch.Result) -> Unit
) : RecyclerView.Adapter<RouteResultAdapter.VH>() {

    private var items: List<RouteSearch.Result> = emptyList()

    fun submit(list: List<RouteSearch.Result>) {
        DiffDispatch.submit(
            old = items, new = list,
            sameItem = { a, b ->
                a.company == b.company && a.route == b.route &&
                    a.dest == b.dest && a.bound == b.bound
            },
            sameContent = { a, b -> resultContent(a) == resultContent(b) },
            replace = { items = it },
            dispatch = { it.dispatchUpdatesTo(this) },
            fullRefresh = { notifyDataSetChanged() }
        )
    }

    /** 官方目錄 Result 係 Java class（無 equals），逐欄位做 content key。 */
    private fun resultContent(r: RouteSearch.Result): String = listOf(
        r.company, r.route, r.dest, r.bound, r.serviceType.toString(),
        r.note, r.exact.toString(), r.joint.toString(),
        r.circular.toString(), r.style
    ).joinToString("|")

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): VH =
        VH(
            LayoutInflater.from(parent.context)
                .inflate(R.layout.item_route_result, parent, false)
        )

    override fun onBindViewHolder(holder: VH, position: Int) {
        val item = items[position]
        holder.route.l10nText = item.route
        holder.dest.l10nText = item.dest
        // JOINT_KMB_CTB: the joint label must never disappear even if the
        // catalogue row has no attribution note of its own.
        val note = if (item.joint && item.note.isEmpty()) {
            GovServiceHours.Brand.jointLabel(item.route)
        } else {
            item.note
        }
        holder.note.l10nText = note
        holder.note.visibility = if (note.isEmpty()) View.GONE else View.VISIBLE
        holder.root.setOnClickListener { onClick(item) }
    }

    override fun getItemCount(): Int = items.size

    class VH(view: View) : RecyclerView.ViewHolder(view) {
        val root: View = view.findViewById(R.id.resultRoot)
        val route: TextView = view.findViewById(R.id.resultRoute)
        val dest: TextView = view.findViewById(R.id.resultDest)
        val note: TextView = view.findViewById(R.id.resultNote)
    }
}
