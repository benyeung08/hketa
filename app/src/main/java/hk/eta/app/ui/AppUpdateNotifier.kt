package hk.eta.app.ui

import android.Manifest
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import androidx.core.app.NotificationCompat
import androidx.core.app.NotificationManagerCompat
import androidx.core.content.ContextCompat
import hk.eta.app.R

/**
 * APP_UPDATE_NOTIFY — 應用程式更新通知。
 *
 * 觸發點沿用既有嘅「檢查 GitHub Release」：EtaViewModel 開 App（24h due）
 * 同 SettingsActivity 檢查更新兩個入口，發現新版本就出**一則**系統通知，
 * 點擊開「關於應用程式 → 更新應用程式」。唔係 FCM／推送、唔係背景 Service、
 * 唔係定時輪詢、唔會靜默安裝 APK。
 *
 * 三層防護：
 *  1. [AppUpdatePrefs.shouldNotify] 同一 tag 只通知一次、用戶可關
 *  2. Android 13+ 未授予 POST_NOTIFICATIONS 就如實返 false，唔彈對話框、
 *     唔 throw SecurityException；設定頁 badge 仍然睇到
 *  3. NotificationManagerCompat.notify() 用 runCatching 包住，
 *     任何 ROM 特例都唔會干擾 ETA 查詢
 */
object AppUpdateNotifier {

    const val CHANNEL_ID = "hketa_app_update"
    const val NOTIFICATION_ID = 1001
    const val EXTRA_OPEN_APP_UPDATE = "open_app_update"
    const val PERMISSION = Manifest.permission.POST_NOTIFICATIONS

    /** Android 13 以下系統冇呢個 runtime permission，視為已授予。 */
    fun hasPermission(context: Context): Boolean =
        Build.VERSION.SDK_INT < Build.VERSION_CODES.TIRAMISU ||
                ContextCompat.checkSelfPermission(
                    context, Manifest.permission.POST_NOTIFICATIONS
                ) == PackageManager.PERMISSION_GRANTED

    /**
     * 唯一對外入口。回傳 true = 真係發咗通知（caller 先 markNotified）。
     * 未開通知／冇新版本／同一 tag／未授權／系統拒絕 → false，全部靜默。
     */
    fun maybeNotify(
        context: Context,
        latestTag: String,
        releaseName: String,
        newer: Boolean
    ): Boolean {
        if (!AppUpdatePrefs.shouldNotify(context, latestTag, newer)) return false
        if (!hasPermission(context)) return false
        val ok = show(context, latestTag, releaseName)
        if (ok) AppUpdatePrefs.markNotified(context, latestTag)
        return ok
    }

    private fun show(context: Context, tag: String, name: String): Boolean = runCatching {
        ensureChannel(context)
        val intent = Intent(context, SettingsActivity::class.java).apply {
            putExtra(EXTRA_OPEN_APP_UPDATE, true)
            flags = Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_CLEAR_TOP
        }
        val pending = PendingIntent.getActivity(
            context, 0, intent,
            PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
        )
        val title = context.getString(R.string.app_update_notify_title)
        val text = context.getString(R.string.app_update_notify_text, tag)
        val big = if (name.isBlank() || name == tag) text
        else context.getString(R.string.app_update_notify_big, tag, name)
        val notification = NotificationCompat.Builder(context, CHANNEL_ID)
            .setSmallIcon(R.drawable.ic_stat_update)
            .setContentTitle(title)
            .setContentText(text)
            .setStyle(NotificationCompat.BigTextStyle().bigText(big))
            .setContentIntent(pending)
            .setAutoCancel(true)
            .setOnlyAlertOnce(true)
            .setPriority(NotificationCompat.PRIORITY_DEFAULT)
            .setCategory(NotificationCompat.CATEGORY_RECOMMENDATION)
            .build()
        NotificationManagerCompat.from(context).notify(NOTIFICATION_ID, notification)
        true
    }.getOrDefault(false)

    private fun ensureChannel(context: Context) {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.O) return
        val manager = context.getSystemService(NotificationManager::class.java) ?: return
        if (manager.getNotificationChannel(CHANNEL_ID) != null) return
        val channel = NotificationChannel(
            CHANNEL_ID,
            context.getString(R.string.app_update_notify_channel),
            NotificationManager.IMPORTANCE_DEFAULT
        ).apply {
            description = context.getString(R.string.app_update_notify_channel_desc)
        }
        manager.createNotificationChannel(channel)
    }
}
