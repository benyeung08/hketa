package hk.eta.app.ui

import android.app.Activity
import android.os.Handler
import android.os.Looper
import android.text.TextUtils
import android.view.View
import android.widget.TextView
import hk.eta.app.R
import hk.eta.app.api.HketaNative
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * TRAFFIC_NEWS_TICKER + TRAFFIC_NEWS_MARQUEE — 「交通快訊」on EVERY page.
 *
 * The bar is now a pure VIEW. All state, network, caching and throttling live
 * in the process-wide TrafficNewsRepo (one flying job, cache-first, 300 s
 * throttle aligned to the official s-maxage, failure backoff). This class
 * only subscribes and renders.
 *
 * MARQUEE: the newest THREE official messages rotate on one line every 4.5 s,
 * with the platform's own `ellipsize=marquee` scrolling any over-long line.
 * Honest: if the publisher returns fewer than three (today's 2nd-edition feed
 * has exactly 1), ONLY the real ones rotate — no repeats, no cached padding,
 * no fabricated text. Tapping still expands to ALL messages with dates.
 *
 * The rotation is LOCAL UI only (Handler on the main looper): it is NOT network
 * polling, no Service / WorkManager / timer. It is stopped in onPause() so a
 * background Activity never burns a handler tick. Zero new dependencies,
 * drawables, colours, permissions or string resources.
 */
class TrafficNewsBar(private val activity: Activity, bar: View) {

    private val title: TextView = bar.findViewById(R.id.tvTrafficNewsTitle)
    private val body: TextView = bar.findViewById(R.id.tvTrafficNewsText)
    private val meta: TextView = bar.findViewById(R.id.tvTrafficNewsMeta)
    private val hint: TextView = bar.findViewById(R.id.tvTrafficNewsHint)
    private val note: TextView = bar.findViewById(R.id.tvTrafficNewsNote)
    private val refresh: TextView = bar.findViewById(R.id.tvTrafficNewsRefresh)

    private val handler = Handler(Looper.getMainLooper())
    private val listener: (TrafficNewsRepo.State) -> Unit = { render(it) }
    private val circled = arrayOf("① ", "② ", "③ ")

    private var marqueeItems: List<String> = emptyList()
    private var marqueeIdx = 0
    private var ticker: Runnable? = null
    private var expanded = false
    private var resumed = false
    private var last: TrafficNewsRepo.State = TrafficNewsRepo.State()

    init {
        TrafficNewsRepo.attach(activity)
        title.l10nText = activity.getString(R.string.traffic_news_title)
        refresh.l10nText = activity.getString(R.string.traffic_news_refresh)
        note.l10nText = activity.getString(R.string.traffic_news_note)
        // DEVICE_PERF: 四個 Activity 共用同一個 content view，喺呢度遍歷
        // 一次就幫全部頁面嘅 RecyclerView 套用預取／快取（API 24+ 安全）。
        DevicePerf.applyToRoot(bar.rootView)
        bar.setOnClickListener { toggle() }
        refresh.setOnClickListener { TrafficNewsRepo.forceRefresh(activity, tag()) }
        render(TrafficNewsRepo.State(loading = true))
    }

    /** Activity#onResume — subscribe, revalidate (throttled), start rotating. */
    fun onResume() {
        resumed = true
        TrafficNewsRepo.subscribe(listener)
        TrafficNewsRepo.onResume(activity, tag())
        startMarquee()
    }

    /** Activity#onPause — stop the local ticker; state stays in the repo. */
    fun onPause() {
        resumed = false
        stopMarquee()
        TrafficNewsRepo.unsubscribe(listener)
    }

    fun close() = onPause()

    private fun tag(): String = LocaleHelper.resolve(activity, LocaleHelper.mode(activity))

    // ------------------------------------------------------------------ render

    private fun render(s: TrafficNewsRepo.State) {
        last = s
        val count = HketaNative.invoke(
            "TrafficSnapshots", "newsCount", arrayOf(s.packed)
        ).toIntOrNull() ?: 0
        val mq = HketaNative.invoke(
            "TrafficSnapshots", "newsMarquee", arrayOf(s.packed, "3")
        )
        marqueeItems = if (mq.isEmpty()) emptyList() else mq.split("\u001e")
        if (marqueeIdx >= marqueeItems.size) marqueeIdx = 0

        if (s.failed && s.packed.isEmpty()) {
            stopMarquee()
            body.isSelected = false
            body.ellipsize = TextUtils.TruncateAt.END
            body.maxLines = 2
            body.l10nText = activity.getString(R.string.traffic_news_failed)
            meta.l10nText = activity.getString(R.string.traffic_news_unavailable)
            hint.l10nText = activity.getString(R.string.traffic_news_expand)
            note.visibility = View.GONE
            return
        }
        if (s.loading && s.packed.isEmpty()) {
            stopMarquee()
            body.isSelected = false
            body.ellipsize = TextUtils.TruncateAt.END
            body.maxLines = 2
            body.l10nText = activity.getString(R.string.traffic_news_loading)
            meta.l10nText = ""
            return
        }

        if (expanded) {
            stopMarquee()
            body.isSelected = false
            body.ellipsize = null
            body.maxLines = 200
            body.l10nText = if (count == 0)
                activity.getString(R.string.traffic_news_empty)
            else HketaNative.invoke(
                "TrafficSnapshots", "newsFullText", arrayOf(s.packed)
            )
            note.visibility = View.VISIBLE
            hint.l10nText = activity.getString(R.string.traffic_news_collapse)
        } else {
            body.ellipsize = TextUtils.TruncateAt.MARQUEE
            body.maxLines = 1
            body.isSelected = true
            note.visibility = View.GONE
            hint.l10nText = activity.getString(R.string.traffic_news_expand)
            paintCurrent()
            if (resumed) startMarquee()
        }

        val stamp = if (s.fromCache)
            activity.getString(R.string.traffic_news_cached) + " " +
                SimpleDateFormat("HH:mm", Locale.getDefault())
                    .format(Date(TrafficNewsRepo.cachedStamp(s)))
        else
            SimpleDateFormat("HH:mm", Locale.getDefault())
                .format(Date(if (s.lastOkAt > 0) s.lastOkAt else System.currentTimeMillis()))
        meta.l10nText = activity.getString(
            R.string.traffic_news_meta, count, stamp,
            if (s.generation == 2)
                activity.getString(R.string.traffic_news_v2)
            else activity.getString(R.string.traffic_news_v1)
        )
    }

    private fun paintCurrent() {
        if (marqueeItems.isEmpty()) {
            body.l10nText = activity.getString(R.string.traffic_news_empty)
            return
        }
        val prefix = circled.getOrElse(marqueeIdx % circled.size) { "" }
        body.l10nText = prefix + marqueeItems[marqueeIdx % marqueeItems.size]
    }

    // ----------------------------------------------------------------- marquee

    private fun startMarquee() {
        stopMarquee()
        if (!resumed || expanded || marqueeItems.size <= 1) return
        val r = object : Runnable {
            override fun run() {
                if (!resumed || expanded) return
                marqueeIdx = (marqueeIdx + 1) % marqueeItems.size
                paintCurrent()
                handler.postDelayed(this, 4_500L)
            }
        }
        ticker = r
        handler.postDelayed(r, 4_500L)
    }

    private fun stopMarquee() {
        ticker?.let { handler.removeCallbacks(it) }
        ticker = null
    }

    private fun toggle() {
        expanded = !expanded
        render(last)
    }
}
