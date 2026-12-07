package hk.eta.app

import android.app.Application
import hk.eta.app.api.RouteDataStore
import hk.eta.app.ui.CatalogueRefreshRunner
import hk.eta.app.ui.LocaleHelper
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.launch

/**
 * Initialises the private route-data directory once, before any Activity starts.
 *
 * LAUNCH_CATALOGUE_REFRESH / AUTO_ONLY_ON_LAUNCH: **唯一自動下載時機**就係
 * 呢度（開 App）。放喺 Application 而唔係 Activity／ViewModel，因為 `onCreate`
 * 每個 process 只行一次 —— 按 Home 再返嚟、轉螢幕、切分頁、改半徑、入設定頁
 * onResume 都唔會重複下載。一次 `RouteDataStore.refresh()` 同時下載官方路線／
 * 車站目錄 ＋ 官方車資；任何網絡都更新；失敗靜默跳過，唔干擾 ETA 查詢。
 * 設定頁手動「立即更新線路資料」唔受呢個 gate 限制，用戶隨時撳隨時更新。
 */
class HkEtaApp : Application() {
    override fun onCreate() {
        super.onCreate()
        hk.eta.app.api.HketaNative.nativeInit(filesDir.absolutePath)
        // LANGUAGE_SWITCH: 先決定語言，再啟動任何會顯示字串嘅工作。
        LocaleHelper.init(this)
        RouteDataStore.init(this)
        CoroutineScope(SupervisorJob() + Dispatchers.IO).launch {
            try {
                CatalogueRefreshRunner.runOnce(this@HkEtaApp)
            } catch (e: Exception) {
                // Silent: a failed catalogue update must never disturb startup.
            }
        }
    }
}
