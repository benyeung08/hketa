package hk.eta.app.ui

import android.content.Context
import android.os.Handler
import android.os.Looper
import hk.eta.app.api.HketaNative
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import kotlinx.coroutines.withTimeoutOrNull
import java.io.File

/**
 * TRAFFIC_NEWS_PERF — process-wide single source of truth for 「交通快訊」.
 *
 * Before this class every Activity constructed its own TrafficNewsBar with an
 * empty `packed`, so the 60 s throttle never applied across pages: walking
 * Home -> Flights -> Route detail -> Settings issued 4 separate official
 * fetches (V1 fallback could cost 2.2 s each). Now:
 *
 *  P0-1  ONE state + ONE in-flight Job for the whole process; N bars subscribe.
 *  P0-2  Cache-first / stale-while-revalidate: the last successful payload is
 *        rendered immediately on cold start (0 ms perceived latency) while a
 *        background fetch refreshes it. The cache remembers its own language
 *        tag, so switching language never shows stale foreign-language news.
 *  P0-3  onResume throttle = 300 s (the publisher's own `s-maxage=300`,
 *        probed 2026-12-06) so switching pages never re-downloads a fresh
 *        document. REAL_TIME (user chose live over request-count saving):
 *        while at least one page is VISIBLE, a foreground 60 s tick checks
 *        the 2nd-edition feed. The CDN serves the identical XML inside its
 *        5-minute window, so an UNCHANGED payload is compared by content and
 *        does NOT emit — the marquee keeps its current item and never flickers.
 *        cost: one 1.4 KB / ~0.21 s request per minute, V2 only.
 *  P1    Explicit 8 s total timeout, exponential failure backoff (15/30/60 s),
 *        and V1 fallback ONLY when V2 fails AND there is no cache — a slow
 *        cross-region 1st-edition request never blocks a cached first paint.
 *
 * All URL / XML / ranking decisions remain C++17 in hketa_traffic_news.cpp,
 * reached through HketaNative.invoke("TrafficSnapshots", "news*").
 * This is NOT a background poller: no Service, no WorkManager, no timer.
 * The tick exists ONLY while a subscribed bar is resumed; onPause() removes
 * the last listener and the Handler callbacks are cancelled immediately.
 */
object TrafficNewsRepo {

    data class State(
        val packed: String = "",
        val generation: Int = 2,
        val fromCache: Boolean = false,
        val cachedAt: Long = 0L,
        val lastOkAt: Long = 0L,
        val failed: Boolean = false,
        val loading: Boolean = false,
        val tag: String = ""
    )

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private val listeners = LinkedHashSet<(State) -> Unit>()
    private var state = State()
    private var inFlight: Job? = null
    private var failures = 0
    private var nextRetryAt = 0L
    private var cacheReady = false
    private var appContext: Context? = null
    private var lastTag = ""

    private const val TIMEOUT_MS = 8_000L
    private const val MAX_BACKOFF_MS = 60_000L
    /** REAL_TIME: foreground-visible check interval; V2 only, no V1 fallback. */
    const val REVALIDATE_MS = 60_000L

    private val handler = Handler(Looper.getMainLooper())
    private var revalidateTick: Runnable? = null
    private var currentTag = ""

    // ---------------------------------------------------------------- attach

    /** Called from every bar's constructor. Context is the APPLICATION context. */
    fun attach(activity: android.app.Activity) {
        if (appContext == null) appContext = activity.applicationContext
        if (!cacheReady) {
            cacheReady = true
            val c = readCache()
            if (c != null) {
                state = State(
                    packed = c.rows, generation = c.gen,
                    fromCache = true, cachedAt = c.at,
                    lastOkAt = 0L, failed = false, tag = c.tag
                )
                lastTag = c.tag
            }
        }
    }

    fun subscribe(listener: (State) -> Unit) {
        listeners.add(listener)
        listener(state)                       // immediate paint, zero network
        if (currentTag.isNotEmpty()) scheduleRevalidate()
    }

    fun unsubscribe(listener: (State) -> Unit) {
        listeners.remove(listener)
        if (listeners.isEmpty()) stopRevalidate()   // REAL_TIME: 冇觀眾即停
    }

    private fun emit(next: State) {
        state = next
        for (l in listeners) {
            try { l(next) } catch (e: Exception) { /* one bad view must not break others */ }
        }
    }

    // ------------------------------------------------------------ entry points

    /** Activity#onResume. Returns immediately when fresh or already flying. */
    fun onResume(activity: android.app.Activity, tag: String) {
        attach(activity)
        currentTag = tag
        val now = System.currentTimeMillis()
        val throttle = HketaNative.invoke(
            "TrafficSnapshots", "newsThrottleMs", emptyArray()
        ).toLongOrNull() ?: 300_000L

        if (tag != lastTag) {
            // LANGUAGE_SWITCH: never display another language's cached news.
            lastTag = tag
            state = state.copy(packed = "", fromCache = false, failed = false, tag = tag)
            emit(state.copy(loading = true))
            revalidate(tag, allowV1 = true, force = true)
            return
        }
        if (state.packed.isNotEmpty() && !state.failed &&
            now - state.lastOkAt < throttle
        ) {
            emit(state.copy(loading = false))   // 0 requests, 0 ms
            return
        }
        revalidate(tag, allowV1 = state.packed.isEmpty(), force = false)
        scheduleRevalidate()
    }

    /** 「↻」 tap — always bypasses throttle and backoff, but still single-flight. */
    fun forceRefresh(activity: android.app.Activity, tag: String) {
        attach(activity)
        lastTag = tag
        currentTag = tag
        revalidate(tag, allowV1 = state.packed.isEmpty(), force = true)
        scheduleRevalidate()
    }

    private fun revalidate(tag: String, allowV1: Boolean, force: Boolean) {
        if (inFlight?.isActive == true) return          // P0-1: ONE flying job
        val now = System.currentTimeMillis()
        if (!force && now < nextRetryAt) return         // P1: backoff
        emit(state.copy(loading = state.packed.isEmpty()))
        inFlight = scope.launch {
            val result = withTimeoutOrNull(TIMEOUT_MS) {
                withContext(Dispatchers.IO) { fetch(tag, allowV1) }
            }
            inFlight = null
            apply(result, tag)
        }
    }

    private fun apply(result: Fetch?, tag: String) {
        val now = System.currentTimeMillis()
        when {
            result != null && !result.cached && !result.failed -> {
                failures = 0
                nextRetryAt = 0L
                // REAL_TIME: official returned a byte-identical document (the
                // CDN's s-maxage window). Do NOT emit: the marquee keeps its
                // current ①/②/③ item, no rebind, no flicker, no index reset.
                // Only slide the freshness clock forward silently.
                if (result.rows == state.packed && result.gen == state.generation) {
                    state = state.copy(lastOkAt = now, loading = false)
                    return
                }
                writeCache(tag, result.gen, result.rows, now)
                emit(
                    State(
                        packed = result.rows, generation = result.gen,
                        fromCache = false, cachedAt = now, lastOkAt = now,
                        failed = false, loading = false, tag = tag
                    )
                )
            }
            result != null && result.cached -> {
                // Cached paint is honest, but schedule a quiet retry instead
                // of hammering the endpoint on every onResume.
                failures++
                nextRetryAt = now + backoff(failures)
                emit(
                    State(
                        packed = result.rows, generation = result.gen,
                        fromCache = true, cachedAt = result.cachedAt,
                        lastOkAt = 0L, failed = false, loading = false, tag = tag
                    )
                )
            }
            else -> {
                failures++
                nextRetryAt = now + backoff(failures)
                emit(state.copy(failed = true, loading = false, tag = tag))
            }
        }
    }

    // --------------------------------------------------- REAL_TIME foreground tick

    /** Starts ONLY when a page is visible. Never a background Service. */
    private fun scheduleRevalidate() {
        if (listeners.isEmpty() || currentTag.isEmpty()) return
        stopRevalidate()
        val r = object : Runnable {
            override fun run() {
                if (listeners.isEmpty()) { revalidateTick = null; return }
                // V2 only (0.21 s). V1 is never touched by the live tick —
                // its 1–2.2 s cross-region latency must not delay the marquee.
                revalidate(currentTag, allowV1 = false, force = false)
                handler.postDelayed(this, REVALIDATE_MS)
            }
        }
        revalidateTick = r
        handler.postDelayed(r, REVALIDATE_MS)
    }

    private fun stopRevalidate() {
        revalidateTick?.let { handler.removeCallbacks(it) }
        revalidateTick = null
    }

    private fun backoff(n: Int): Long {
        var ms = 15_000L
        repeat(n - 1) { ms = (ms * 2).coerceAtMost(MAX_BACKOFF_MS) }
        return ms.coerceAtMost(MAX_BACKOFF_MS)
    }

    // ------------------------------------------------------------------ fetch

    private data class Fetch(
        val rows: String, val gen: Int,
        val cached: Boolean, val failed: Boolean, val cachedAt: Long
    )

    /** Runs on Dispatchers.IO. V1 only when allowed (no cache to show). */
    private fun fetch(tag: String, allowV1: Boolean): Fetch {
        val gens = if (allowV1) intArrayOf(2, 1) else intArrayOf(2)
        for (gen in gens) {
            try {
                val url = HketaNative.invoke(
                    "TrafficSnapshots", "newsEndpoint", arrayOf(tag, gen.toString())
                )
                if (HketaNative.invoke(
                        "TrafficSnapshots", "newsIsSafeUrl", arrayOf(url)
                    ) != "1"
                ) continue
                // REAL_API_XML_FIX / REAL_API_LOADING: 用專用 getXml
                // （7s + XML Accept）；舊 get(15s) 會喺 8s withTimeoutOrNull
                // 之後繼續霸住 IO 線，快訊 XML 亦曾被當 HTML 200 丟棄。
                val xml = HketaNative.invoke("HttpJson", "getXml", arrayOf(url))
                if (xml.startsWith("@ERR@")) continue
                if (!xml.contains("<list") && !xml.contains("<body")) continue
                val rows = HketaNative.invoke(
                    "TrafficSnapshots", "newsParse", arrayOf(xml, gen.toString(), tag)
                )
                val count = HketaNative.invoke(
                    "TrafficSnapshots", "newsCount", arrayOf(rows)
                ).toIntOrNull() ?: 0
                // V2 returning zero messages is a legitimate success.
                if (gen == 2 || count > 0)
                    return Fetch(rows, gen, cached = false, failed = false, cachedAt = 0L)
            } catch (e: java.util.concurrent.CancellationException) {
                throw e
            } catch (e: Exception) {
                // try the next generation / the cache below
            }
        }
        val c = readCache()
        if (c != null && c.tag == tag)
            return Fetch(c.rows, c.gen, cached = true, failed = false, cachedAt = c.at)
        return Fetch("", 2, cached = false, failed = true, cachedAt = 0L)
    }

    // ------------------------------------------------------------------ cache

    private data class Cache(val at: Long, val tag: String, val gen: Int, val rows: String)

    private fun cacheFile(): File? = appContext?.let { File(it.filesDir, "traffic_news_cache.txt") }

    private fun readCache(): Cache? {
        return try {
            val f = cacheFile() ?: return null
            if (!f.exists()) return null
        val parts = f.readText().split("\n", limit = 4)
        if (parts.size == 4) {
            Cache(
                parts[0].toLongOrNull() ?: 0L, parts[1],
                parts[2].toIntOrNull() ?: 2, parts[3]
            )
        } else if (parts.size == 2) {
            // Backward compatible with the earlier 2-line format.
            Cache(parts[0].toLongOrNull() ?: 0L, "", 2, parts[1])
            } else null
        } catch (e: Exception) { null }
    }

    private fun writeCache(tag: String, gen: Int, rows: String, at: Long) {
        try {
            cacheFile()?.writeText("$at\n$tag\n$gen\n$rows")
        } catch (e: Exception) { /* best-effort */ }
    }

    /** Used by the bar to label a cached paint with the real cache time. */
    fun cachedStamp(state: State): Long =
        if (state.cachedAt > 0) state.cachedAt else state.lastOkAt
}
