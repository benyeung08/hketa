package hk.eta.app.ui

import android.content.Context
import android.content.pm.PackageManager
import android.os.Build
import androidx.core.content.pm.PackageInfoCompat
import hk.eta.app.R

/** SharedPreferences for the "更新應用程式" section in Settings. */
object AppUpdatePrefs {

    private const val PREF = "hketa_app_update"
    private const val KEY_REPO = "github_repo"
    private const val KEY_AUTO = "auto_check"
    private const val KEY_LAST_CHECK = "last_check"
    private const val KEY_LATEST_TAG = "latest_tag"
    private const val KEY_HAS_UPDATE = "has_update"
    // APP_UPDATE_NOTIFY: 通知開關 + 「已通知過嘅 tag」去重
    private const val KEY_NOTIFY = "notify_enabled"
    private const val KEY_NOTIFIED_TAG = "notified_tag"

    const val CHECK_INTERVAL_MS = 24L * 60L * 60L * 1000L

    private fun prefs(context: Context) =
        context.getSharedPreferences(PREF, Context.MODE_PRIVATE)

    /** Falls back to R.string.default_github_repo, which the repo owner edits once. */
    fun repo(context: Context): String =
        prefs(context).getString(KEY_REPO, null)
            ?: context.getString(R.string.default_github_repo)

    fun setRepo(context: Context, value: String) {
        prefs(context).edit().putString(KEY_REPO, value.trim()).apply()
    }

    fun autoCheck(context: Context): Boolean =
        prefs(context).getBoolean(KEY_AUTO, true)

    fun setAutoCheck(context: Context, enabled: Boolean) {
        prefs(context).edit().putBoolean(KEY_AUTO, enabled).apply()
    }

    fun lastCheck(context: Context): Long =
        prefs(context).getLong(KEY_LAST_CHECK, 0L)

    fun markChecked(context: Context) {
        prefs(context).edit().putLong(KEY_LAST_CHECK, System.currentTimeMillis()).apply()
    }

    fun isDue(context: Context): Boolean =
        autoCheck(context) &&
                System.currentTimeMillis() - lastCheck(context) >= CHECK_INTERVAL_MS

    fun cacheResult(context: Context, latestTag: String, hasUpdate: Boolean) {
        prefs(context).edit()
            .putString(KEY_LATEST_TAG, latestTag)
            .putBoolean(KEY_HAS_UPDATE, hasUpdate)
            .apply()
    }

    fun latestTag(context: Context): String =
        prefs(context).getString(KEY_LATEST_TAG, "") ?: ""

    fun hasUpdate(context: Context): Boolean =
        prefs(context).getBoolean(KEY_HAS_UPDATE, false)

    /** 用戶可關；默認跟「自動檢查」一樣開，但兩個設定彼此獨立。 */
    fun notifyEnabled(context: Context): Boolean =
        prefs(context).getBoolean(KEY_NOTIFY, true)

    fun setNotifyEnabled(context: Context, enabled: Boolean) {
        prefs(context).edit().putBoolean(KEY_NOTIFY, enabled).apply()
    }

    fun notifiedTag(context: Context): String =
        prefs(context).getString(KEY_NOTIFIED_TAG, "") ?: ""

    /**
     * 只在「真係有新版本 + 用戶開咗通知 + 呢個 tag 未通知過」時放行。
     * 同一個 Release 唔會每次開 App／每次撳檢查更新都再彈一次。
     */
    fun shouldNotify(context: Context, latestTag: String, newer: Boolean): Boolean =
        notifyEnabled(context)
                && newer
                && latestTag.isNotEmpty()
                && latestTag != notifiedTag(context)

    /** 只有通知真係成功发出先 mark；未授權／失敗唔 mark，下次 due 再試。 */
    fun markNotified(context: Context, tag: String) {
        prefs(context).edit().putString(KEY_NOTIFIED_TAG, tag).apply()
    }

    private fun packageInfo(context: Context) =
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            context.packageManager.getPackageInfo(
                context.packageName, PackageManager.PackageInfoFlags.of(0L)
            )
        } else {
            @Suppress("DEPRECATION")
            context.packageManager.getPackageInfo(context.packageName, 0)
        }

    fun installedVersion(context: Context): String = runCatching {
        packageInfo(context).versionName ?: "0"
    }.getOrDefault("0")

    fun installedVersionCode(context: Context): Long = runCatching {
        PackageInfoCompat.getLongVersionCode(packageInfo(context))
    }.getOrDefault(0L)
}
