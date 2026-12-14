package hk.eta.app.ui

import android.content.Context
import hk.eta.app.api.RouteDataStore
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

/**
 * LAUNCH_CATALOGUE_REFRESH / AUTO_ONLY_ON_LAUNCH — **唯一自動入口**。
 *
 * 只有 `HkEtaApp.onCreate` 呼叫 [runOnce]；[LaunchCatalogueRefresh.claimOnce]
 * 保證成個 process 只會有一次真正下載。舊版 `EtaViewModel` 嘅安全後備入口已
 * 移除：自動下載**只喺每次開 App 發生**，按 Home 返前景、轉螢幕、切分頁、
 * 改半徑、入設定頁 onResume 都唔會再觸發。設定頁手動撳掣唔受呢個 gate 限制。
 * 一次 refresh() 同時下載官方路線／車站目錄 ＋ 官方車資，唔分兩個時機。
 *
 * `RouteDataStore.refresh()` 而家無參數、無網絡限制；原子寫入、`BUSY` 防重入、
 * `invalidateDownstream()` 全部沿用。成功後寫 `markChecked`（設定頁「上次更新」
 * 顯示正確）並通知搜尋頁重新預載。
 */
object CatalogueRefreshRunner {

    suspend fun runOnce(context: Context) {
        if (!LaunchCatalogueRefresh.claimOnce()) return
        val app = context.applicationContext
        // NO_NETWORK_GATE：唔再預先檢查「必須啟用手機網絡」；
        // 直接照發請求，冇可用連線時由 RouteDataStore.refresh() 嘅
        // 每個來源如實回報失敗，唔寫 markChecked、唔假裝成功。
        if (!LaunchCatalogueRefresh.shouldRefresh(RouteDataStore.refreshBusy())) return
        val report = withContext(Dispatchers.IO) { RouteDataStore.refresh() }
        if (LaunchCatalogueRefresh.shouldMarkChecked(
                report.busy, report.skipped, report.okCount
            )
        ) {
            RouteDataPrefs.markChecked(app)
            CatalogueRefreshNotifier.notifyCompleted(System.currentTimeMillis())
        }
    }
}
