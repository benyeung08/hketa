package hk.eta.app.ui

import android.app.Activity
import android.content.res.Configuration
import android.view.View

/**
 * FOLD_CONFIG — 摺疊機展開／摺合、平板旋轉、分割畫面調整尺寸時，
 * 四個獨立 Activity 唔再被系統重建（AndroidManifest 已宣告尺寸類
 * configChanges），所以唔會流失 RecyclerView 捲動位置、唔會重新 inflate
 * 60+ 個 View、唔會重新跑一次 onCreate 嘅網絡綁定。
 *
 * 刻意**唔**攔 density / fontScale / uiMode / locale：呢幾類變化仍然交
 * 系統重建，確保字體縮放、深色模式、語言切換（LocaleHelper 喺
 * attachBaseContext wrap）即時生效。MainActivity 原本已有全套處理，
 * 呢個 helper 只服務其餘四頁，零網絡、零狀態改動。
 */
object ConfigChangeHelper {
    fun onChanged(activity: Activity, @Suppress("UNUSED_PARAMETER") newConfig: Configuration) {
        // 用 decorView 而唔係 framework 嘅 content id：避免静态资源检查
        // 把 framework id 誤判成缺失嘅本 app R.id。
        val root: View? = activity.window?.decorView
        if (root != null) DevicePerf.applyToRoot(root)   // 重新套用 RAM／大屏預取參數
    }
}
