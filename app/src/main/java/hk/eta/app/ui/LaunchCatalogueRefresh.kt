package hk.eta.app.ui

import java.util.concurrent.atomic.AtomicBoolean

/**
 * LAUNCH_CATALOGUE_REFRESH / AUTO_ONLY_ON_LAUNCH —
 * 「更新路線資料」嘅**自動下載唯一時機 = 每次開應用程式**（Application.onCreate，
 * 一個 process 一次）。手動「立即更新線路資料」唔受呢個 gate 限制，用戶隨時撳
 * 隨時更新；但手動唔係「自動」，唔會喺其他時機自己觸發。
 *
 * 無 Android／無網絡／可離線測。只負責：
 *  1. [claimOnce]：每個 process 只放行一次。真實啟動順序永遠係
 *     Application.onCreate → Activity → ViewModel，所以正常情況由 Application
 *     攞到；**冇第二個自動入口**，按 Home 返前景、轉螢幕、切分頁、改半徑、
 *     入設定頁 onResume 都唔會再自動下載。
 *  2. [shouldRefresh]：任何網絡都放行，已經有 refresh 跑緊先讓路。
 *     刻意唔理 intervalDays / isDue，亦冇 Wi-Fi 限制 —— 每次開 App 都更新一次。
 *  3. [shouldMarkChecked]：只有真係成功寫入快照先更新「上次檢查」時間同通知 UI。
 *  4. [AUTO_SOURCE_FILES]：自動下載嘅官方內容清單 —— 路線／車站目錄
 *     （11 個）＋ 官方車資（1 個）。兩者都由同一個資料層 refresh() 一次過處理，
 *     唔會分開兩個時機、唔會「自動淨係更新車資」或者「自動淨係更新路線」。
 *
 * 設定頁「檢查頻率」spinner（0／1／3／7 日）**只供記錄**，唔會節流開 App
 * 嘅自動更新；App 版本檢查（GitHub Release）唔係官方路線資料下載，唔屬呢組。
 * 失敗唔自動重試，避免開 App 狂打 API。
 */
object LaunchCatalogueRefresh {

    /** 唯一被接受嘅自動 trigger。 */
    const val TRIGGER_APP_LAUNCH = "APP_LAUNCH"

    private val claimed = AtomicBoolean(false)

    /** 每個 process 只返一次 true；其後一律 false。 */
    fun claimOnce(): Boolean = claimed.compareAndSet(false, true)

    /** 離線測試用；正式 code 唔會呼叫。 */
    fun resetForTest() {
        claimed.set(false)
    }

    /** 任何網絡都放行；只喺 busy 時讓路（Wi-Fi 限制已取消）。 */
    fun shouldRefresh(alreadyBusy: Boolean): Boolean = !alreadyBusy

    /** 只有真正更新成功先 markChecked + 通知 UI 重新預載。 */
    fun shouldMarkChecked(busy: Boolean, skipped: Boolean, okCount: Int): Boolean =
        !busy && !skipped && okCount > 0

    /** AUTO_ONLY_ON_LAUNCH：任何其他 trigger 一律唔放行（手動由 call site 自己負責）。 */
    fun isAutoTrigger(trigger: String): Boolean = trigger == TRIGGER_APP_LAUNCH

    /**
     * AUTO_ONLY_ON_LAUNCH：每次開 App 自動下載嘅官方路線／車站目錄（11 個）
     * ＋ 官方車資（1 個），檔名同資料層常數逐字對齊，唔寫資料層 class 名
     * 以保持純決策層。官方車資有同日去重，但「檢查」每次開 App 都發生。
     */
    val AUTO_SOURCE_FILES = listOf(
        "kmb_routes.json", "kmb_stops.json",
        "ctb_routes.json", "ctb_stops.json",
        "nlb_routes.json", "nlb_stops.json",
        "gmb_routes.json", "gmb_stops.json",
        "mtr_lines_and_stations.csv",
        "light_rail_routes_and_stops.csv",
        "mtr_bus_stops.csv",
        "official_fares_live.txt"
    )

    /** Report.sources 有冇覆蓋晒「路線／車站 + 車資」兩部分。 */
    fun coversAutoSources(files: List<String>): Boolean =
        AUTO_SOURCE_FILES.all(files::contains)

    /** 兩部分如實計 ok / total，失敗來源照計入 total，唔扮成功。 */
    fun autoSummary(files: List<String>, ok: List<Boolean>): IntArray {
        var good = 0
        var total = 0
        for (i in files.indices) {
            if (!AUTO_SOURCE_FILES.contains(files[i])) continue
            total++
            if (i < ok.size && ok[i]) good++
        }
        return intArrayOf(good, total)
    }
}
