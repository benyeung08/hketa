// FATAL_PACKAGE_FIX_20261209: 舊檔案放喺 ui/ 但 declare `package hk.eta.app`，
// 編出嚟嘅類係 hk.eta.app.HkEtaApp；AndroidManifest 卻寫 `.ui.HkEtaApp`
// (= hk.eta.app.ui.HkEtaApp) -> 任何 Android 7–17 裝置一開 App 就
// ClassNotFoundException。改返同目錄一致；同包 import 順手移除。
package hk.eta.app.ui

import android.app.Application
import hk.eta.app.api.RouteDataStore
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
        // STARTUP_CRASH_GUARD_20261215: 之前十幾輪只做靜態符號對帳，從未喺
        // runtime 證實 dlopen 成功。UnsatisfiedLinkError / ExceptionInInitializerError
        // / ClassNotFoundException 全部係 Error 而唔係 Exception，catch(Exception)
        // 接唔住 -> Application.onCreate 拋 Error -> 一開 App 即黑屏閃退。
        // 呢度捕 Throwable：唔再閃退，並把完整堆疊落盤 + 顯示可讀原因，
        // 等真因可以被讀走，唔使再估第 N 個根因。
        installStartupCrashGuard()
        try {
            hk.eta.app.api.HketaNative.nativeInit(filesDir.absolutePath)
            // LANGUAGE_SWITCH: 先決定語言，再啟動任何會顯示字串嘅工作。
            LocaleHelper.init(this)
            RouteDataStore.init(this)
            // COLD_START_NO_MAIN_THREAD_IO / GMB_NEARBY: 舊版喺 Application.onCreate
            // 主線程同步複製 4,777 站目錄（StrictMode diskRead + 冷啟動第一幀延遲）。
            // 而家連同官方目錄 refresh 一齊落 IO；EtaViewModel.gmbStopOptions()
            // 喺真正查 GeoStops 之前會喺 IO 線程冪等 ensure() 一次，無競態。
            CoroutineScope(SupervisorJob() + Dispatchers.IO).launch {
                try {
                    GmbNearbyCatalog.ensure(this@HkEtaApp)
                    CatalogueRefreshRunner.runOnce(this@HkEtaApp)
                } catch (e: Exception) {
                    if (e is kotlinx.coroutines.CancellationException) throw e
                    // Silent: a failed catalogue update must never disturb startup.
                }
            }
        } catch (t: Throwable) {
            reportStartupFailure("onCreate", t)
        }
    }

    /** 任何漏出 onCreate 嘅 Throwable 都寫入本 App 私有檔，下次開可讀。 */
    private fun installStartupCrashGuard() {
        val previous = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { thread, throwable ->
            try { reportStartupFailure("uncaught:" + thread.name, throwable) } catch (_: Throwable) {}
            previous?.uncaughtException(thread, throwable)
        }
    }

    /** 完整堆疊落 filesDir/hketa_startup_crash.txt；同時 Toast 一個可讀原因。 */
    private fun reportStartupFailure(stage: String, t: Throwable) {
        val detail = buildString {
            append("HKETA_STARTUP_FAILURE\n")
            append("stage=").append(stage).append('\n')
            append("class=").append(t.javaClass.name).append('\n')
            append("message=").append(t.message ?: "(null)").append('\n')
            append(t.stackTraceToString())
        }
        try {
            java.io.File(filesDir, "hketa_startup_crash.txt").writeText(detail)
        } catch (_: Throwable) {}
        try {
            android.util.Log.e("HKETA_STARTUP", detail)
            android.os.Handler(android.os.Looper.getMainLooper()).post {
                try {
                    android.widget.Toast.makeText(
                        applicationContext,
                        "HK ETA 啟動失敗：" + t.javaClass.simpleName +
                            "（詳情已存 hketa_startup_crash.txt）",
                        android.widget.Toast.LENGTH_LONG
                    ).show()
                } catch (_: Throwable) {}
            }
        } catch (_: Throwable) {}
    }
}

/**
 * GMB_NEARBY — 只做一件事：把隨包嘅官方小巴站目錄複製到
 * `filesDir/route_data/`，因為 libhketa.so 讀唔到 APK assets。
 * 已存在就唔覆蓋（refresh() 會用新鮮 STOP_GMB.xml 更新）。
 */
internal object GmbNearbyCatalog {
    fun ensure(context: Application) {
        val out = java.io.File(context.filesDir, "route_data/gmb_stops_geo.txt")
        if (out.exists() && out.length() > 0L) return
        try {
            out.parentFile?.mkdirs()
            context.assets.open("gmb_stops_geo.txt").use { input ->
                java.io.FileOutputStream(out).use { output -> input.copyTo(output) }
            }
        } catch (_: Exception) {
            // 官方資料稍後由 RouteDataStore.refresh() 補上，唔阻塞開 App。
        }
    }
}
