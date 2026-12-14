package hk.eta.app.ui

import android.content.Context
import android.os.Bundle
import android.view.Gravity
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import hk.eta.app.R
import hk.eta.app.api.HttpJson
import hk.eta.app.api.HketaNative
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

/**
 * ONLINE_CHAT — 玻璃懸浮導航欄第 7 粒「💬 聊天」打開嘅獨立頁面。
 *
 * 資料流：EditText -> C++17 `hketa_chat.cpp` buildRequest/reply* 決策 ->
 * HttpJson.postJson() -> libhketa.so（BATCH 3 postJson transport，Android TLS）
 * -> 對方服務回覆 -> C++ 解析 -> render。Kotlin 零 JSON 類別依賴／零決策。
 * 全部 HTTP 落 Dispatchers.IO；CancellationException 由 scope.cancel() 傳播，
 * Activity destroy 後唔會再 patch UI。
 *
 * ⚠️ 如實：本 App **冇內置聊天伺服器**。設定頁未填 HTTPS 端點時係
 * 「本機模式」：訊息只存喺 SharedPreferences，頁面明確顯示
 * chat_offline_notice，**唔會生成假回覆、唔會靜靜地假扮線上**。
 * 填咗端點先會真發 POST；服務回 HTML／WAF／錯誤就如實顯示，唔補假資料。
 */
class ChatActivity : AppCompatActivity() {

    private lateinit var messages: LinearLayout
    private lateinit var scroll: ScrollView
    private lateinit var input: EditText
    private lateinit var status: TextView
    private var trafficNewsBar: TrafficNewsBar? = null
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private var sending = false

    /** ONLINE_CHAT_CPP: 所有決策 delegate 去純 C++17 chat 模組。 */
    private fun chat(m: String, vararg a: String): String =
        HketaNative.invoke("Chat", m, a)

    /** C++ 出嘅字串 key -> Android 生成嘅 R.string id（純 UI 對照）。 */
    private fun stringRes(key: String): Int = when (key) {
        "chat_status_online" -> R.string.chat_status_online
        "chat_status_offline" -> R.string.chat_status_offline
        "chat_offline_notice" -> R.string.chat_offline_notice
        else -> R.string.chat_empty
    }

    override fun attachBaseContext(newBase: Context) {
        super.attachBaseContext(LocaleHelper.wrap(newBase))
    }

    override fun onConfigurationChanged(newConfig: android.content.res.Configuration) {
        super.onConfigurationChanged(newConfig)
        ConfigChangeHelper.onChanged(this, newConfig)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_chat)
        trafficNewsBar = TrafficNewsBar(this, findViewById(R.id.trafficNewsBar))

        messages = findViewById(R.id.chatMessages)
        scroll = findViewById(R.id.chatScroll)
        input = findViewById(R.id.etChatInput)
        status = findViewById(R.id.tvChatStatus)

        findViewById<TextView>(R.id.btnChatBack).setOnClickListener { finish() }
        findViewById<Button>(R.id.btnChatSend).setOnClickListener { send() }
        findViewById<Button>(R.id.btnChatClear).setOnClickListener {
            ChatPrefs.clear(this)
            renderAll()
            Toast.makeText(this, R.string.chat_clear_done, Toast.LENGTH_SHORT).show()
        }

        renderAll()
        updateStatus()
    }

    override fun onResume() {
        super.onResume()
        trafficNewsBar?.onResume()
        updateStatus()
    }

    override fun onPause() {
        trafficNewsBar?.onPause()
        super.onPause()
    }

    override fun onDestroy() {
        scope.cancel()
        trafficNewsBar?.close()
        trafficNewsBar = null
        super.onDestroy()
    }

    private fun updateStatus() {
        // ONLINE_CHAT_CPP: 邊個狀態 key 由 C++ `statusKey()` 決定。
        val key = ChatPrefs.statusKey(this)
        val online = key == "chat_status_online"
        status.setText(stringRes(key))
        status.setTextColor(ContextCompat.getColor(this,
            if (online) R.color.brand else R.color.muted))
    }

    private fun renderAll() {
        messages.removeAllViews()
        val list = ChatPrefs.history(this)
        if (list.isEmpty()) {
            addBubble(ChatPrefs.WHO_SYSTEM, getString(R.string.chat_empty))
        } else {
            for (m in list) addBubble(m.who, m.text)
        }
        scrollToBottom()
    }

    private fun addBubble(who: Int, text: String) {
        val tv = TextView(this)
        tv.text = when (who) {
            ChatPrefs.WHO_YOU -> getString(R.string.chat_you) + "  " + text
            ChatPrefs.WHO_PEER -> getString(R.string.chat_peer) + "  " + text
            else -> text
        }
        tv.textSize = 14f
        tv.setPadding(12, 8, 12, 8)
        val lp = LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        )
        lp.topMargin = 6
        tv.layoutParams = lp
        tv.gravity = if (who == ChatPrefs.WHO_YOU) Gravity.END else Gravity.START
        tv.setBackgroundResource(if (who == ChatPrefs.WHO_SYSTEM)
            R.drawable.bg_card else R.drawable.bg_stop_bubble)
        tv.setTextColor(ContextCompat.getColor(this,
            if (who == ChatPrefs.WHO_SYSTEM) R.color.muted else R.color.text))
        messages.addView(tv)
    }

    private fun scrollToBottom() {
        scroll.post { scroll.fullScroll(ScrollView.FOCUS_DOWN) }
    }

    private fun send() {
        val text = input.text.toString().trim()
        if (text.isEmpty() || sending) return
        input.setText("")
        ChatPrefs.append(this, ChatPrefs.WHO_YOU, text)
        addBubble(ChatPrefs.WHO_YOU, text)
        scrollToBottom()

        val endpoint = ChatPrefs.endpoint(this)
        // SECURITY_BACKUP: SharedPreferences 可以被備份還原／Root 改寫，
        // 傳送前再用 C++ 白名單覆核一次，唔會對 cleartext／壞 host 發 POST。
        if (endpoint.isNotEmpty() && chat("validEndpoint", endpoint) != "1") {
            val msg = getString(R.string.chat_endpoint_invalid)
            ChatPrefs.append(this, ChatPrefs.WHO_SYSTEM, msg)
            addBubble(ChatPrefs.WHO_SYSTEM, msg)
            scrollToBottom()
            return
        }
        // ONLINE_CHAT_CPP: 本機模式由 C++ `decision()` 判定，
        // 只出 system notice，絕唔生成一個 PEER 回覆、唔偽造對方回覆。
        if (chat("decision", endpoint) == "LOCAL") {
            val notice = getString(stringRes(ChatPrefs.offlineNoticeKey()))
            ChatPrefs.append(this, ChatPrefs.WHO_SYSTEM, notice)
            addBubble(ChatPrefs.WHO_SYSTEM, notice)
            scrollToBottom()
            return
        }

        sending = true
        scope.launch {
            val result = runCatching {
                withContext(Dispatchers.IO) { request(endpoint, text) }
            }
            sending = false
            val pair = result.getOrNull()
            val kind = pair?.first ?: "ERR"
            val body = when {
                pair == null -> getString(R.string.chat_error) +
                    (result.exceptionOrNull()?.message?.take(160) ?: "")
                kind == "EMPTY" -> getString(R.string.chat_reply_empty)
                kind == "ERR" -> getString(R.string.chat_error) + pair.second
                else -> pair.second
            }
            // 只有 C++ 判 OK 先係「對方」；ERR／EMPTY 一律 SYSTEM，唔扮對方。
            val who = if (kind == "OK") ChatPrefs.WHO_PEER else ChatPrefs.WHO_SYSTEM
            ChatPrefs.append(this@ChatActivity, who, body)
            addBubble(who, body)
            scrollToBottom()
        }
    }

    /** 決策全喺 C++：buildRequest / replyKind / replyText；TLS 交 BATCH 3。 */
    private fun request(endpoint: String, text: String): Pair<String, String> {
        val lang = LocaleHelper.resolve(this, LocaleHelper.mode(this))
        val body = chat("buildRequest", text, lang)
        val raw = HttpJson.postJson(endpoint, body)
        return chat("replyKind", raw) to chat("replyText", raw)
    }
}
