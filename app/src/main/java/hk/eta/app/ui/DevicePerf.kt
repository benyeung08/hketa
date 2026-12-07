package hk.eta.app.ui

import android.app.ActivityManager
import android.content.Context
import android.view.View
import android.view.ViewGroup
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView

/**
 * DEVICE_PERF — Android 7.0 (API 24) → 17 (API 37) 直板機／摺疊機／平板共用
 * 嘅效能決策層。全部只用 API 24 已有嘅 public API：
 *   ActivityManager.getMemoryClass()（API 1+）
 *   Runtime.maxMemory()（Java）
 *   RecyclerView.setItemViewCacheSize / setInitialPrefetchItemCount（API 21+）
 *   Configuration.smallestScreenWidthDp（API 13+）
 * 刻意唔用 WindowMetrics（API 30+）／Jetpack WindowManager（額外依賴），
 * 所以摺疊展開、分割畫面、API 24 舊機全部同一套邏輯，唔使 guard。
 *
 * 全部純函式可離線對照（見 tools/device_perf_decision_test.py）。
 */
object DevicePerf {

    const val CACHE_MIN = 12
    const val CACHE_MAX = 64
    const val CACHE_DEFAULT = 24          // 上一版固定值，做 fallback
    const val LARGE_SCREEN_SW_DP = 600    // 同 NavGlass.isLargeScreen 一致

    /** 低 RAM 直板機慳 memory，大屏／平板先放大；永遠 clamp 12..64。 */
    fun bitmapCacheSize(memoryClassMb: Int, isLargeScreen: Boolean): Int {
        if (memoryClassMb <= 0) return CACHE_DEFAULT
        // 每張 320×240 ARGB_8888 ≈ 300 KB；用 heap class 嘅 1/8 做上限，
        // 再除以 300 KB，最少 12 張、最多 64 張。
        val byHeap = (memoryClassMb / 8 * 1024) / 300
        val bonus = if (isLargeScreen) 8 else 0
        return (byHeap + bonus).coerceIn(CACHE_MIN, CACHE_MAX)
    }

    /** 低 RAM 機把並發 JPEG 下載由 4 降到 2，避免 decode 峰值 OOM。 */
    fun maxImageConcurrent(memoryClassMb: Int): Int =
        if (memoryClassMb in 1..95) 2 else 4

    /** 直板 vs 大屏嘅 RecyclerView 預取量；大屏一屏見到更多列。 */
    fun initialPrefetch(isLargeScreen: Boolean): Int = if (isLargeScreen) 6 else 4

    fun itemViewCacheSize(isLargeScreen: Boolean): Int = if (isLargeScreen) 12 else 8

    fun memoryClassMb(context: Context): Int = try {
        val am = context.getSystemService(Context.ACTIVITY_SERVICE) as? ActivityManager
        am?.memoryClass ?: (Runtime.getRuntime().maxMemory() / (1024 * 1024)).toInt()
    } catch (e: Exception) {
        (Runtime.getRuntime().maxMemory() / (1024 * 1024)).toInt()
    }

    fun isLargeScreen(context: Context): Boolean =
        context.resources.configuration.smallestScreenWidthDp >= LARGE_SCREEN_SW_DP

    /**
     * 對一個已經有 LayoutManager 嘅 RecyclerView 套用預取／快取。
     * setHasFixedSize 刻意唔郁：item_detail_stop 展開三班次時高度會變，
     * 硬設 true 會令 requestLayout 行為錯。
     */
    fun tune(rv: RecyclerView, large: Boolean = isLargeScreen(rv.context)) {
        try {
            rv.setItemViewCacheSize(itemViewCacheSize(large))
            (rv.layoutManager as? LinearLayoutManager)
                ?.setInitialPrefetchItemCount(initialPrefetch(large))
        } catch (e: Exception) { /* 特殊容器／舊 ROM 唔 crash */ }
    }

    /**
     * 由 TrafficNewsBar.init 呼叫一次：四個 Activity 嘅 content view 全部
     * 已 inflate，遍歷一次就覆蓋主頁／收藏／搜尋／口岸／快拍／詳情／航班／
     * 設定頁所有 RecyclerView。之後先建立 LM 嘅 Page 會自己再 tune()。
     */
    fun applyToRoot(root: View) {
        val large = isLargeScreen(root.context)
        walk(root, large)
    }

    private fun walk(v: View, large: Boolean) {
        if (v is RecyclerView) tune(v, large)
        if (v is ViewGroup) {
            for (i in 0 until v.childCount) {
                val c = v.getChildAt(i)
                if (c != null) walk(c, large)
            }
        }
    }
}
