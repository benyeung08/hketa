// FATAL_PACKAGE_FIX_20261209: 舊檔案放喺 ui/ 但 declare `package hk.eta.app`，
// 編出嚟嘅類係 hk.eta.app.HkEtaApp；AndroidManifest 卻寫 `.ui.HkEtaApp`
// (= hk.eta.app.ui.HkEtaApp) -> 任何 Android 7–17 裝置一開 App 就
// ClassNotFoundException。改返同目錄一致；同包 import 順手移除。
package hk.eta.app.ui

import android.app.Application
import hk.eta.app.api.RouteDataStore
import kotlinx.coroutines.CoroutineExceptionHandler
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
    /**
     * NO_BLANK_SCREEN_20261215：Activity 嘅 attachBaseContext → LocaleHelper.wrap
     * → L10n.setTag → HketaNative.invoke 係**構造期** native 呼叫，唔喺任何 try 入面。
     * native 一失敗，Application 個 catch(Throwable) 靜默吞咗，但 Activity 喺
     * super.onCreate 之前就拋 Error → 進程死、Toast 來不及 post → 「無顯示任何頁面」。
     * 呢個 flag 係跨 Application→Activity 嘅唯一可靠通道，等 UI 層可以短路。
     */
    companion object {
        @Volatile var nativeReady = false
        @Volatile var nativeFailure: String? = null
    }

    /**
     * PRE_ONCREATE_GUARD_20261215：Android 真正嘅啟動次序係
     *   Application.attachBaseContext  →  installContentProviders(FileProvider)
     *   →  Application.onCreate  →  Activity.attachBaseContext  →  onCreate
     * 舊版把 crash guard 放喺 onCreate，即係**ContentProvider 之後**。
     * 若 FileProvider.onCreate 或任何由 dependency merge 入嚟嘅 provider
     * 拋 Throwable，進程喺 guard 安裝之前已死 → 冇報告、冇頁、冇 Toast，
     * 正正係「仍然是個 app 開啟就閃退與無顯示任何頁面」最後一個盲區。
     * 呢度係最早可覆寫嘅 Java 入口；super 先行確保 mBase 已設，
     * 之後先至用 filesDir／getExternalFilesDir／packageManager。
     */
    override fun attachBaseContext(base: android.content.Context) {
        super.attachBaseContext(base)
        installStartupCrashGuard()
        writeStartupHealth()
    }

    override fun onCreate() {
        super.onCreate()
        // STARTUP_CRASH_GUARD_20261215: 之前十幾輪只做靜態符號對帳，從未喺
        // runtime 證實 dlopen 成功。UnsatisfiedLinkError / ExceptionInInitializerError
        // / ClassNotFoundException 全部係 Error 而唔係 Exception，catch(Exception)
        // 接唔住 -> Application.onCreate 拋 Error -> 一開 App 即黑屏閃退。
        // 呢度捕 Throwable：唔再閃退，並把完整堆疊落盤 + 顯示可讀原因，
        // 等真因可以被讀走，唔使再估第 N 個根因。
        // guard 已移去 attachBaseContext（更早、覆蓋 ContentProvider 階段）。
        try {
            // STARTUP_NATIVE_STAGE_20261215: HketaNative.<clinit> 喺呢句觸發
            // System.loadLibrary("hketa")。獨立分一段 stage，等 crash 報告可以
            // 一眼分開「dlopen 失敗」定「dlopen 成功後 invoke 崩」。
            try {
                hk.eta.app.api.HketaNative.nativeInit(filesDir.absolutePath)
                nativeReady = true
                nativeFailure = null
            } catch (t: Throwable) {
                nativeReady = false
                nativeFailure = t.javaClass.name + ": " + (t.message ?: "(null)")
                reportStartupFailure("loadLibrary+nativeInit", t)
                return
            }
            // LANGUAGE_SWITCH: 先決定語言，再啟動任何會顯示字串嘅工作。
            // NO_CONSTRUCTION_NATIVE_20261215: init 只計純 Kotlin tag（零 native），
            // syncL10n 先至喺確認 nativeInit 成功之後同步去 C++ 層。
            LocaleHelper.init(this)
            LocaleHelper.syncL10n()
            RouteDataStore.init(this)
            // COLD_START_NO_MAIN_THREAD_IO / GMB_NEARBY: 舊版喺 Application.onCreate
            // 主線程同步複製 4,777 站目錄（StrictMode diskRead + 冷啟動第一幀延遲）。
            // 而家連同官方目錄 refresh 一齊落 IO；EtaViewModel.gmbStopOptions()
            // 喺真正查 GeoStops 之前會喺 IO 線程冪等 ensure() 一次，無競態。
            // STARTUP_BACKGROUND_ERROR_SURVIVE_20261215：呢個協程喺
            // Application.onCreate 開，早過 Activity 第一幀。舊版 catch(Exception)
            // 接唔住 Error（UnsatisfiedLinkError／ExceptionInInitializerError／
            // NoClassDefFoundError），一漏出去就經 DefaultUncaughtExceptionHandler
            // 由 Android kill 個 process -> 真機「一開就閃退、零頁面」，CI 永遠
            // 唔會遇到（CI 唔執行 runtime 網絡／native 路徑）。
            // 而家兩層：CoroutineExceptionHandler 食咗子協程嘅漏網之魚，
            // launch 本體改 catch(Throwable)，兩者都只記錄、唔 rethrow。
            val startupErrorHandler = CoroutineExceptionHandler { _, t ->
                try { reportStartupFailure("startupCoroutine", t) }
                catch (_: Throwable) {}
            }
            CoroutineScope(SupervisorJob() + Dispatchers.IO + startupErrorHandler).launch {
                try {
                    GmbNearbyCatalog.ensure(this@HkEtaApp)
                    CatalogueRefreshRunner.runOnce(this@HkEtaApp)
                } catch (t: Throwable) {
                    if (t is kotlinx.coroutines.CancellationException) throw t
                    // 只記錄，唔殺進程：Activity 仍然畫得出第一幀。
                    try { reportStartupFailure("startupCatalogue", t) }
                    catch (_: Throwable) {}
                }
            }
        } catch (t: Throwable) {
            // NO_CONSTRUCTION_NATIVE_20261215: 舊版呢度只 report 唔降 flag ->
            // MainActivity 仍以為 native 就緒，attachBaseContext 再撞一次已失敗嘅
            // HketaNative，喺 super.onCreate 之前拋 Error = 無頁面。而家任何
            // Application 階段失敗都即刻降級去診斷頁。
            nativeReady = false
            nativeFailure = "onCreate: " + t.javaClass.name + ": " + (t.message ?: "(null)")
            reportStartupFailure("onCreate", t)
        }
    }

    /** 任何漏出 onCreate 嘅 Throwable 都寫入本 App 私有檔，下次開可讀。 */
    private fun installStartupCrashGuard() {
        val previous = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { thread, throwable ->
            try { reportStartupFailure("uncaught:" + thread.name, throwable) } catch (_: Throwable) {}
            // STARTUP_BACKGROUND_ERROR_SURVIVE_20261215：舊版無條件 rethrow
            // 去 Android 預設 kill handler。背景線程（Dispatchers.IO／
            // LocationTracker／transport）一個 Error 就即刻殺成個進程，
            // 而 Activity 可能仲未 setContentView -> 閃退 + 無任何頁面。
            // 背景線程而家只記錄、唔 kill；主線程保持原行為，避免吞咗令 App 卡死。
            val isMain = thread == android.os.Looper.getMainLooper().thread
            if (isMain) {
                previous?.uncaughtException(thread, throwable)
            } else {
                try {
                    android.util.Log.e("HKETA_STARTUP",
                        "background error contained: " + thread.name, throwable)
                } catch (_: Throwable) {}
            }
        }
    }

    /**
     * STARTUP_EVIDENCE_FIX_20261215：上一版只寫 filesDir（/data/data/...），
     * 無 root／無 adb 嘅普通手機根本讀唔到，所以「取證」其實攞唔到；
     * Toast 亦只印 class 名，而 dlopen failed 嘅真正原因全部喺 message 入面。
     * 而家：私有檔 + getExternalFilesDir（檔案管理器可直接開）+ message 上屏。
     */
    private fun writeStartupReport(detail: String, name: String = "hketa_startup_crash.txt") {
        try { java.io.File(filesDir, name).writeText(detail) } catch (_: Throwable) {}
        try {
            val ext = getExternalFilesDir(null)
            if (ext != null) {
                ext.mkdirs()
                java.io.File(ext, name).writeText(detail)
            }
        } catch (_: Throwable) {}
    }

    /** 設備環境落盤：pageSize / ABI / SDK，直接判定係咪 16KB 頁或 ABI 缺檔。 */
    private fun deviceHealth(): String = buildString {
        append("guard=PRE_ONCREATE_GUARD_20261215\n")
        append("sdk=").append(android.os.Build.VERSION.SDK_INT).append('\n')
        append("abis=").append(android.os.Build.SUPPORTED_ABIS.joinToString(",")).append('\n')
        append("device=").append(android.os.Build.MANUFACTURER).append('/')
            .append(android.os.Build.MODEL).append('\n')
        try {
            // android.system.Os 由 API 21 起有，minSdk 24 安全。
            append("pageSize=")
                .append(android.system.Os.sysconf(android.system.OsConstants._SC_PAGESIZE))
                .append('\n')
        } catch (_: Throwable) { append("pageSize=unknown\n") }
        try {
            append("externalFiles=").append(getExternalFilesDir(null)?.absolutePath ?: "null").append('\n')
        } catch (_: Throwable) { append("externalFiles=unknown\n") }
        // APK_INSTALL_FINGERPRINT_20261215：一眼分辦「裝咗新 APK」定
        // 「仍係 12-14 舊 Release asset」，唔使 adb、唔使估。
        try {
            val pi = packageManager.getPackageInfo(packageName, 0)
            append("version=").append(pi.versionName ?: "?").append('\n')
            append("firstInstall=").append(pi.firstInstallTime).append('\n')
            append("lastUpdate=").append(pi.lastUpdateTime).append('\n')
        } catch (_: Throwable) { append("installFingerprint=unknown\n") }
    }

    /** 每次冷啟動都寫一份環境快照，正常機都可讀，用嚟對照失敗機。 */
    private fun writeStartupHealth() {
        // 必須用另一個檔名：否則第二次開 App 會覆蓋返上一次嘅 crash 報告。
        try { writeStartupReport("HKETA_STARTUP_HEALTH (no crash)\n" + deviceHealth(),
                                 "hketa_startup_health.txt") }
        catch (_: Throwable) {}
    }

    /** 完整堆疊 + 設備環境；message 直接上屏，唔使 adb 都睇到真因。 */
    private fun reportStartupFailure(stage: String, t: Throwable) {
        val msg = t.message ?: "(null)"
        val detail = buildString {
            append("HKETA_STARTUP_FAILURE\n")
            append(deviceHealth())
            append("stage=").append(stage).append('\n')
            append("class=").append(t.javaClass.name).append('\n')
            append("message=").append(msg).append('\n')
            append(t.stackTraceToString())
        }
        writeStartupReport(detail)
        try {
            android.util.Log.e("HKETA_STARTUP", detail)
            // Toast 最多幾行，揀最有診斷力嘅：class + message（含 dlopen failed 全文）
            // + 堆疊頭 3 幀。上一版只有 class 名，等於冇講原因。
            val head = t.stackTrace.take(3).joinToString("\n") { "  at $it" }
            val shown = "HK ETA 啟動失敗 [$stage]\n" +
                t.javaClass.simpleName + ": " + msg.take(300) +
                (if (head.isNotEmpty()) "\n" + head else "") +
                "\n報告：Android/data/hk.eta.app/files/hketa_startup_crash.txt"
            android.os.Handler(android.os.Looper.getMainLooper()).post {
                try {
                    android.widget.Toast.makeText(
                        applicationContext, shown, android.widget.Toast.LENGTH_LONG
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
