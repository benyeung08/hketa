package hk.eta.app.ui

import android.app.Activity
import android.content.Context
import android.view.View
import android.widget.ScrollView
import android.widget.TextView
import androidx.core.content.ContextCompat
import hk.eta.app.R
import hk.eta.app.api.AppUpdatePrefs
import hk.eta.app.api.GithubInstallStats
import hk.eta.app.api.HttpJson
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * 「關於應用程式」頁兩塊內容：
 *
 *  A. ABOUT_APP_PAGE —— v1.0.5 更新功能內容。讀隨包
 *     assets/release_notes_v1.0.5.txt（離線、零網絡），10 組中英標題＋重點，
 *     可「展開全部／收起」。完整中英雙語仍喺 RELEASE_NOTES_v1.0.5.md。
 *
 *  B. GITHUB_DOWNLOAD_STATS —— **用 GitHub 做後端顯示實時累計下載數量**。
 *     唯一來源 = GitHub Releases API
 *     `/repos/{owner}/{repo}/releases?per_page=100`，逐個 .apk asset 嘅官方
 *     `download_count` 累加 = 所有 Release APK 嘅累計下載次數（實時）。
 *     上一版「累計安裝裝置數量（代理指標／可選 install_stats.json 後端）」
 *     已依需求改為下載數量：唔再聲稱／推算任何已安裝裝置數。
 *     未登入 API 每小時限 60 次，撞 403／連線失敗就用上次成功快取並如實標
 *     「上次」，兩層都失敗顯示「—」，**絕唔補假數字**。
 *     如實註腳：download_count 計「次」唔計「部機」、唔去重、
 *     唔等於已安裝裝置數／活躍裝置。
 *
 *  唔係 FCM／推送、唔係背景 Service、唔係定時輪詢、唔上報裝置識別碼：
 *  第一次入頁讀一次，之後只有用戶撳「重新整理」先再讀（10 秒節流）。
 *  全部 HTTP／JSON 落 Dispatchers.IO，前台只 render。
 */
class AboutAppPage(private val activity: Activity, root: View) {

    private val scroll: ScrollView = root.findViewById(R.id.aboutExtraScroll)
    private val notesBody: TextView = root.findViewById(R.id.tvAboutNotesBody)
    private val notesToggle: TextView = root.findViewById(R.id.btnAboutNotesToggle)
    // R.id 沿用歷史命名（tvInstall* / btnInstall*），顯示語義已改為下載數量
    private val downloadCount: TextView = root.findViewById(R.id.tvInstallCount)
    private val downloadMeta: TextView = root.findViewById(R.id.tvInstallMeta)
    private val refresh: TextView = root.findViewById(R.id.btnInstallRefresh)
    // NAV_FLIGHT_TAB: 航班查閱入口已由本頁搬去玻璃懸浮導航欄第 6 粒；
    // 本頁淨低「更新功能內容」＋「實時累計下載數量」兩塊，唔再開 Activity。

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private var statsJob: Job? = null
    @Volatile private var statsLoaded = false
    @Volatile private var lastAttemptMs = 0L
    private var expanded = false
    private var noteLines: List<String> = emptyList()

    private val cache = activity.getSharedPreferences(
        "hketa_download_stats", Context.MODE_PRIVATE)

    init {
        loadNotes()
        notesToggle.setOnClickListener {
            expanded = !expanded
            renderNotes()
        }
        refresh.setOnClickListener { loadStats(force = true) }
    }

    /** MainActivity.selectTab(3) 呼叫：第一次入頁先讀，之後唔自動輪詢。 */
    fun onShow() {
        if (!statsLoaded) loadStats(force = false)
    }

    fun close() {
        statsJob?.cancel()
        scope.cancel()
    }

    // ---------------------------------------------------------- A. 更新功能內容

    private fun loadNotes() {
        val raw = try {
            activity.assets.open("release_notes_v1.0.5.txt").use { stream ->
                java.io.BufferedReader(
                    java.io.InputStreamReader(stream, "UTF-8")
                ).use { it.readText() }
            }
        } catch (e: Exception) {
            ""
        }
        noteLines = raw.split("\n")
            .map { it.trim() }
            .filter { it.isNotEmpty() && !it.startsWith("#") }
            .map { line ->
                val p = line.split("|", limit = 4)
                if (p.size < 4) line
                else "${p[0].trim()} ${p[1].trim()} / ${p[2].trim()}\n    ${p[3].trim()}"
            }
        renderNotes()
    }

    private fun renderNotes() {
        if (noteLines.isEmpty()) {
            notesBody.l10nText = activity.getString(R.string.about_notes_loading)
            notesToggle.visibility = View.GONE
            return
        }
        val shown = if (expanded) noteLines else noteLines.take(SUMMARY_LINES)
        notesBody.l10nText = buildString {
            append(activity.getString(R.string.about_notes_hint)).append('\n')
            append(shown.joinToString("\n"))
            if (!expanded && noteLines.size > SUMMARY_LINES) {
                append("\n… 共 ").append(noteLines.size).append(" 組")
            }
        }
        notesToggle.setText(
            if (expanded) R.string.about_notes_collapse else R.string.about_notes_expand)
        notesToggle.setTextColor(ContextCompat.getColor(activity, R.color.text))
        scroll.post { scroll.scrollTo(0, 0) }
    }

    // -------------------------------------------------- B. GitHub 實時下載統計

    private fun loadStats(force: Boolean) {
        if (!force && statsLoaded) return
        val now = System.currentTimeMillis()
        // 連撳「重新整理」有 10 秒節流，避免撞 GitHub 未登入每小時 60 次限額。
        if (force && statsLoaded &&
            !GithubInstallStats.allowRefresh(lastAttemptMs, now)) {
            downloadMeta.l10nText = activity.getString(R.string.about_download_throttled)
            return
        }
        lastAttemptMs = now
        statsJob?.cancel()
        downloadCount.l10nText = activity.getString(R.string.about_download_loading)
        downloadMeta.l10nText = activity.getString(R.string.about_download_loading_meta)
        // 字串喺主線程預先取好，IO 唔碰 Activity resources。
        val rateLimitMsg = activity.getString(R.string.about_download_rate_limit)
        val failedMsg = activity.getString(R.string.about_download_failed)
        statsJob = scope.launch {
            val result = withContext(Dispatchers.IO) {
                fetchStats(rateLimitMsg, failedMsg)
            }
            if (!isActive) return@launch
            renderStats(result)
            statsLoaded = true
        }
    }

    /** 實時 GitHub Releases API -> 上次成功快取 -> 如實失敗。全部喺 IO 執行。 */
    private fun fetchStats(rateLimitMsg: String,
                           failedMsg: String): GithubInstallStats.Result {
        val repo = AppUpdatePrefs.repo(activity)
        if (!GithubInstallStats.validRepo(repo)) {
            return GithubInstallStats.failure("invalid_repo")
        }
        val releases = try {
            HttpJson.get(
                GithubInstallStats.releasesUrl(repo),
                "hketa-android/1.0 (GitHub release download stats)",
                RELEASES_TIMEOUT_MS,
                "application/vnd.github+json, application/json, */*"
            )
        } catch (e: Exception) {
            ""
        }
        val live = GithubInstallStats.parseReleases(releases)
        if (live.ok) {
            saveCache(live)
            return live
        }
        // 如實回落：有上次成功就顯示「上次」，冇就留「—」
        val c = readCache()
        return c ?: GithubInstallStats.failure(
            if ("rate limit" in live.note.lowercase(Locale.US)) rateLimitMsg else failedMsg
        )
    }

    private fun renderStats(r: GithubInstallStats.Result) {
        downloadCount.l10nText = GithubInstallStats.headline(r)
        downloadCount.setTextColor(
            ContextCompat.getColor(
                activity,
                if (r.ok) R.color.brand else R.color.muted
            )
        )
        downloadMeta.l10nText = when (GithubInstallStats.sourceKey(r)) {
            "download_total" -> buildString {
                append(
                    activity.getString(
                        R.string.about_download_live,
                        GithubInstallStats.headline(r),
                        GithubInstallStats.breakdown(r),
                        now()
                    )
                )
                append('\n')
                append(activity.getString(R.string.about_download_note))
            }
            "cached" -> activity.getString(
                R.string.about_download_cached,
                GithubInstallStats.headline(r),
                r.updatedAt.ifEmpty { "—" }
            )
            else -> if (r.note.isNotEmpty()) r.note
            else activity.getString(R.string.about_download_failed)
        }
    }

    private fun saveCache(r: GithubInstallStats.Result) {
        cache.edit()
            .putLong(K_COUNT, r.count)
            .putString(K_SOURCE, r.source)
            .putString(K_AT, r.updatedAt.ifEmpty { now() })
            .apply()
    }

    /** 只喺實時讀取失敗先用；如實標「上次成功」，唔扮即時。 */
    private fun readCache(): GithubInstallStats.Result? {
        val n = cache.getLong(K_COUNT, -1L)
        if (n <= 0L) return null
        return GithubInstallStats.cached(
            n,
            cache.getString(K_SOURCE, GithubInstallStats.SOURCE_DOWNLOADS) ?: "",
            cache.getString(K_AT, "") ?: ""
        )
    }

    private fun now(): String =
        SimpleDateFormat("yyyy-MM-dd HH:mm", Locale.getDefault()).format(Date())

    private companion object {
        const val SUMMARY_LINES = 4
        const val RELEASES_TIMEOUT_MS = 12000
        const val K_COUNT = "count"
        const val K_SOURCE = "source"
        const val K_AT = "at"
    }
}
