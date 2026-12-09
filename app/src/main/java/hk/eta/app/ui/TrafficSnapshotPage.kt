package hk.eta.app.ui

import android.app.Activity
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.util.LruCache
import android.view.View
import android.view.ViewGroup
import android.widget.ImageView
import android.widget.LinearLayout
import android.widget.TextView
import androidx.core.content.ContextCompat
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import hk.eta.app.R
import hk.eta.app.api.TrafficSnapshots
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.BufferedReader
import java.io.InputStreamReader
import java.net.HttpURLConnection
import java.net.URL
import java.io.ByteArrayOutputStream
import java.io.InputStream
import java.util.concurrent.TimeUnit
import java.util.concurrent.Semaphore

/**
 * 路況快打分頁 —— 運輸署「交通情況快拍圖像」官方開放數據。
 *
 * 鏡頭清單係隨包嘅官方 CSV 衍生快照（assets/traffic_cameras.txt，2026-12-06），
 * 每張 JPEG 都係**撳入／捲到先即時**由 https://tdcctv.data.one.gov.hk/{KEY}.JPG
 * 下載，唔預載 1013 張、唔並發轟炸官方。
 * DEVICE_PERF_CPP (2026-12-08)：實打官方 JPEG 30,803 B，但舊版無取樣、
 * 無位元組上限、ARGB_8888 全尺寸 decode，低 RAM API 24 快速捲動會 OOM；
 * Semaphore.acquire() 亦唔理協程取消。而家 tryAcquire 有界等待 + readCapped
 * + inJustDecodeBounds/inSampleSize + 低 RAM RGB_565，決策全喺 C++。
 * 官方可能回 301/302，呢度手動跟重定向
 * 並只准同一官方 host。失敗如實留空，唔用假圖、唔補「估計路況」。
 */
class TrafficSnapshotPage(private val activity: Activity, root: View) {

    private val recycler: RecyclerView = root.findViewById(R.id.snapshotRecycler)
    private val status: TextView = root.findViewById(R.id.snapshotStatus)
    private val chipPort: TextView = root.findViewById(R.id.snapshotChipPort)
    private val chipRoad: TextView = root.findViewById(R.id.snapshotChipRoad)
    private val chipAll: TextView = root.findViewById(R.id.snapshotChipAll)
    private val refresh: TextView = root.findViewById(R.id.snapshotRefresh)

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    // DEVICE_PERF: 固定 24 張喺低 RAM 直板機（API 24）會推高 decode 峰值，
    // 喺平板／摺疊展開又浪費。改按 ActivityManager.getMemoryClass() 動態。
    private val gate = Semaphore(
        minOf(TrafficSnapshots.maxConcurrent(),
              DevicePerf.maxImageConcurrent(DevicePerf.memoryClassMb(activity)))
    )
    // LRU_CACHE_KILOBYTES: Android LruCache 默認 sizeOf()=1，即「24 張」
    // 其實係 24 個條目、無 byte 上限。override 成 byteCount/1024 之後，
    // maxSize 就係真正嘅 KB 上限（低 RAM 直板 4MB／大屏 24MB）。
    private val cache = object : LruCache<String, Bitmap>(
        DevicePerf.bitmapCacheKb(
            DevicePerf.memoryClassMb(activity), DevicePerf.isLargeScreen(activity)
        )
    ) {
        override fun sizeOf(key: String, value: Bitmap): Int =
            (value.byteCount / 1024).coerceAtLeast(1)
    }

    private var group = TrafficSnapshots.GROUP_PORT
    private var cameras: List<TrafficSnapshots.Camera> = emptyList()
    private var shown: List<TrafficSnapshots.Camera> = emptyList()

    init {
        recycler.layoutManager = LinearLayoutManager(activity)
        recycler.setHasFixedSize(false)
        DevicePerf.tune(recycler)
        chipPort.setOnClickListener { setGroup(TrafficSnapshots.GROUP_PORT) }
        chipRoad.setOnClickListener { setGroup(TrafficSnapshots.GROUP_ROAD) }
        chipAll.setOnClickListener { setGroup(TrafficSnapshots.GROUP_ALL) }
        refresh.setOnClickListener {
            cache.evictAll()
            recycler.adapter?.notifyDataSetChanged()
        }
        paintChips()
        loadCatalog()
    }

    /** 由 MainActivity.selectTab 呼叫；清單係隨包，唔使每次入頁重新讀。 */
    fun onShow() = Unit

    fun close() = scope.cancel()

    private fun setGroup(next: String) {
        if (group == next) return
        group = next
        paintChips()
        applyGroup()
    }

    private fun paintChips() {
        val on = ContextCompat.getColor(activity, R.color.text)
        val off = ContextCompat.getColor(activity, R.color.muted)
        for (pair in listOf(
            TrafficSnapshots.GROUP_PORT to chipPort,
            TrafficSnapshots.GROUP_ROAD to chipRoad,
            TrafficSnapshots.GROUP_ALL to chipAll)) {
            val selected = pair.first == group
            pair.second.setBackgroundResource(
                if (selected) R.drawable.bg_chip_selected else R.drawable.bg_chip)
            pair.second.setTextColor(if (selected) on else off)
        }
    }

    private fun loadCatalog() {
        val text = try {
            activity.assets.open("traffic_cameras.txt").use { stream ->
                BufferedReader(InputStreamReader(stream, "UTF-8")).use { it.readText() }
            }
        } catch (e: Exception) {
            ""
        }
        cameras = TrafficSnapshots.parse(text)
        applyGroup()
    }

    private fun applyGroup() {
        shown = TrafficSnapshots.filter(cameras, group)
        if (shown.isEmpty()) {
            status.l10nText = activity.getString(R.string.snapshot_failed)
        } else {
            status.l10nText = activity.getString(R.string.snapshot_count, shown.size)
        }
        recycler.adapter = SnapshotAdapter(shown)
    }

    /** 一屏只 bind 可見項；每個 VH 一條可取消 job，recycle 即刻 cancel。 */
    private inner class SnapshotAdapter(
        private val items: List<TrafficSnapshots.Camera>) : RecyclerView.Adapter<SnapshotVH>() {

        override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): SnapshotVH {
            val ctx = parent.context
            val box = LinearLayout(ctx)
            box.orientation = LinearLayout.VERTICAL
            box.setPadding(dp(12), dp(8), dp(12), dp(8))
            val title = TextView(ctx)
            title.setTextColor(ContextCompat.getColor(ctx, R.color.text))
            title.textSize = 12f
            val image = ImageView(ctx)
            image.layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(240))
            image.scaleType = ImageView.ScaleType.FIT_CENTER
            image.adjustViewBounds = true
            image.setBackgroundColor(ContextCompat.getColor(ctx, R.color.input_bg))
            box.addView(title)
            box.addView(image)
            return SnapshotVH(box, title, image)
        }

        override fun onBindViewHolder(holder: SnapshotVH, position: Int) {
            val cam = items[position]
            holder.title.l10nText = cam.description
            holder.image.setImageBitmap(null)
            holder.job?.cancel()
            val cached = cache.get(cam.key)
            if (cached != null) {
                holder.image.setImageBitmap(cached)
                return
            }
            val url = TrafficSnapshots.jpegUrl(cam.key)
            holder.job = scope.launch {
                val bitmap = withContext(Dispatchers.IO) { fetchBitmap(url) }
                if (isActive && bitmap != null) {
                    cache.put(cam.key, bitmap)
                    holder.image.setImageBitmap(bitmap)
                }
            }
        }

        override fun onViewRecycled(holder: SnapshotVH) {
            holder.job?.cancel()
            holder.job = null
        }

        override fun getItemCount(): Int = items.size
    }

    private inner class SnapshotVH(
        view: View,
        val title: TextView,
        val image: ImageView,
        var job: Job? = null) : RecyclerView.ViewHolder(view)

    /** 有界讀取：壞端點／無限 stream 唔會推到 OOM（決策由 C++ 出）。 */
    private fun readCapped(stream: InputStream, cap: Int): ByteArray? {
        val out = ByteArrayOutputStream()
        val buf = ByteArray(8192)
        var total = 0
        while (true) {
            val n = stream.read(buf)
            if (n <= 0) break
            if (total + n > cap) return null
            out.write(buf, 0, n)
            total += n
        }
        return out.toByteArray()
    }

    /** 先 bounds 再取樣 decode；低 RAM 用 RGB_565，記憶體減半。 */
    private fun decodeSampled(bytes: ByteArray): Bitmap? {
        val mem = DevicePerf.memoryClassMb(activity)
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeByteArray(bytes, 0, bytes.size, bounds)
        val dm = activity.resources.displayMetrics
        val maxW = DevicePerf.windowWidthPx(dm.widthPixels, recycler.width)
        val maxH = dp(240)
        val opts = BitmapFactory.Options().apply {
            inSampleSize = DevicePerf.jpegSampleSize(
                bounds.outWidth, bounds.outHeight, maxW, maxH)
            if (DevicePerf.jpegUse565(mem)) inPreferredConfig = Bitmap.Config.RGB_565
        }
        return runCatching {
            BitmapFactory.decodeByteArray(bytes, 0, bytes.size, opts)
        }.getOrNull()
    }

    private fun fetchBitmap(url: String): Bitmap? {
        if (url.isEmpty()) return null
        var target = url
        val acquired = booleanArrayOf(false)
        val cap = DevicePerf.jpegMaxBytes(DevicePerf.memoryClassMb(activity))
        val tmo = DevicePerf.imageTimeoutMs()
        try {
            // DEVICE_PERF_CPP: 有界等待，協程取消後唔會無限期霸住 IO 線。
            if (!gate.tryAcquire(DevicePerf.imageGateWaitMs(), TimeUnit.MILLISECONDS)) {
                return null
            }
            acquired[0] = true
            for (hop in 0 until TrafficSnapshots.maxRedirects()) {
                val conn = URL(target).openConnection() as HttpURLConnection
                try {
                    conn.instanceFollowRedirects = false
                    conn.useCaches = false
                    conn.connectTimeout = tmo
                    conn.readTimeout = tmo
                    conn.setRequestProperty("User-Agent", "hketa-android/1.0 open data")
                    conn.setRequestProperty("Accept", "image/jpeg,image/*,*/*")
                    conn.setRequestProperty("Connection", "close")
                    val code = conn.responseCode
                    if (code in 300..399) {
                        val loc = conn.getHeaderField("Location")
                        if (loc.isNullOrBlank()) return null
                        target = if (loc.startsWith("https://") || loc.startsWith("http://"))
                            loc else URL(URL(target), loc).toString()
                        if (!target.startsWith(TrafficSnapshots.IMAGE_BASE)) return null
                        continue
                    }
                    if (code != 200) return null
                    val bytes = conn.inputStream.use { readCapped(it, cap) } ?: return null
                    return decodeSampled(bytes)
                } finally {
                    conn.disconnect()
                }
            }
            return null
        } catch (e: kotlinx.coroutines.CancellationException) {
            // DEVICE_PERF: 捲走／關閉頁面時唔好把取消吞成「一張空圖」，
            // 否則舊 job 會靜靜完成、白白霸住 semaphore 一個位。
            throw e
        } catch (e: Exception) {
            return null
        } finally {
            if (acquired[0]) gate.release()
        }
    }

    private fun dp(v: Int): Int =
        (v * activity.resources.displayMetrics.density).toInt()
}
