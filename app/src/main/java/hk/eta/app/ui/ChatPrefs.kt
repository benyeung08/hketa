package hk.eta.app.ui

import android.content.Context
import hk.eta.app.api.HketaNative

/**
 * ONLINE_CHAT / ONLINE_CHAT_CPP — 線上聊天嘅本機狀態 I/O。
 *
 * **所有決策已搬去 C++17 `hketa_chat.cpp`**：HTTPS 端點白名單、
 * JSON history 讀寫、100 條上限、線上／本機模式判斷、狀態 key、
 * request body 同 reply 解析。呢個檔剩低 SharedPreferences 讀寫同
 * `HketaNative.invoke("Chat", ...)` delegate，**零 JSON 類別依賴／零決策**。
 *
 * 如實：本 App 冇內置聊天伺服器。未填 HTTPS 端點 = 本機模式，
 * 訊息只存喺 SharedPreferences，ChatActivity 明確顯示提示，
 * **絕不偽造一個對方回覆**（判斷由 C++ `decision()` 出）。
 */
object ChatPrefs {

    // SECURITY_BACKUP: 獨立 SharedPreferences 檔，backup_rules /
    // data_extraction_rules 明確 exclude，聊天記錄同端點唔會上雲或過機。
    // 舊 hketa_settings 入面嘅設定（語言／半徑／ETA）照舊保留。
    private const val PREF = "hketa_chat"
    private const val KEY_ENDPOINT = "chat_endpoint"
    private const val KEY_HISTORY = "chat_history"

    const val WHO_YOU = 0
    const val WHO_PEER = 1
    const val WHO_SYSTEM = 2

    data class Message(val who: Int, val text: String, val at: Long)

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("Chat", m, a)

    private fun prefs(c: Context) = c.getSharedPreferences(PREF, Context.MODE_PRIVATE)
    private fun raw(c: Context): String = prefs(c).getString(KEY_HISTORY, "") ?: ""

    fun endpoint(c: Context): String = prefs(c).getString(KEY_ENDPOINT, "") ?: ""

    /** 模式判斷交 C++，Kotlin 唔再自己 `isNotBlank()`。 */
    fun isOnline(c: Context): Boolean = call("mode", endpoint(c)) == "ONLINE"

    fun validEndpoint(url: String): Boolean = call("validEndpoint", url) == "1"

    /** 空白 = 清除（回到本機模式）；回傳 false 代表 C++ 拒絕咗無效地址。 */
    fun setEndpoint(c: Context, url: String): Boolean {
        val s = call("sanitizeEndpoint", url)
        if (s.isEmpty()) {
            prefs(c).edit().remove(KEY_ENDPOINT).apply()
            return true
        }
        if (!validEndpoint(s)) return false
        prefs(c).edit().putString(KEY_ENDPOINT, s).apply()
        return true
    }

    /** 逐格由 C++ 讀，Kotlin 唔 parse JSON。 */
    fun history(c: Context): List<Message> {
        val r = raw(c)
        val n = call("historySize", r).toIntOrNull() ?: 0
        if (n <= 0) return emptyList()
        return (0 until n).map { i ->
            val k = i.toString()
            Message(
                call("historyWho", r, k).toIntOrNull() ?: WHO_SYSTEM,
                call("historyText", r, k),
                call("historyAt", r, k).toLongOrNull() ?: 0L
            )
        }.filter { it.text.isNotEmpty() }
    }

    fun append(c: Context, who: Int, text: String) {
        if (text.isEmpty()) return
        val next = call("append", raw(c), who.toString(), text,
                        System.currentTimeMillis().toString())
        prefs(c).edit().putString(KEY_HISTORY, next).apply()
    }

    fun clear(c: Context) {
        prefs(c).edit().remove(KEY_HISTORY).apply()
    }

    fun statusKey(c: Context): String = call("statusKey", endpoint(c))
    fun offlineNoticeKey(): String = call("offlineNoticeKey")
}
