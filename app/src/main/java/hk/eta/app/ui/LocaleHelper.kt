package hk.eta.app.ui

import android.content.Context
import android.content.res.Configuration
import hk.eta.app.api.L10n
import java.util.Locale

/**
 * LANGUAGE_SWITCH — in-app language for Android 7.0 (API 24) → Android 17 (API 37).
 *
 * Four modes, stored in a private SharedPreferences:
 *   system   -> English for en*, Simplified Chinese for zh-Hans / zh-CN / zh-SG,
 *               Traditional Chinese otherwise
 *   zh-Hant  -> force Traditional Chinese
 *   zh-Hans  -> force Simplified Chinese
 *   en       -> force English
 *
 * Uses only public, non-deprecated APIs: Configuration#setLocale (API 17+) +
 * Context#createConfigurationContext (API 17+) + Locale#getScript (API 21+).
 * No android:configChanges change, no AppCompatDelegate application-locales
 * API (API 33+ only), no resources updateConfiguration, no Activity restart
 * loop. Each Activity wraps its base context in attachBaseContext; recreating
 * after a mode change re-reads values / values-en / values-zh-rCN immediately.
 *
 * L10n.setTag() keeps the pure-Java runtime-string layer in sync with the same
 * decision, so hardcoded interpolated UI text and resource strings never
 * disagree. In English mode official proper nouns are intentionally left
 * untranslated; in Simplified mode they receive glyph conversion only.
 */
object LocaleHelper {

    const val MODE_SYSTEM = "system"
    const val MODE_ZH = "zh-Hant"
    const val MODE_ZH_HANS = "zh-Hans"
    const val MODE_EN = "en"

    private const val PREF = "hketa_language"
    private const val KEY = "mode"
    val MODES = arrayOf(MODE_SYSTEM, MODE_ZH, MODE_ZH_HANS, MODE_EN)

    private fun prefs(c: Context) =
        c.getSharedPreferences(PREF, Context.MODE_PRIVATE)

    fun mode(c: Context): String = prefs(c).getString(KEY, MODE_SYSTEM) ?: MODE_SYSTEM

    /** Pure decision: which language tag a mode resolves to on this device. */
    fun resolve(c: Context, m: String): String = when (m) {
        MODE_ZH -> L10n.TAG_ZH
        MODE_ZH_HANS -> L10n.TAG_ZH_HANS
        MODE_EN -> L10n.TAG_EN
        else -> systemTag(c)
    }

    /**
     * Follow-system decision. Locale.getScript() is API 21+, so API 24+ is
     * safe. zh-Hant / zh-TW / zh-HK / any non-en, non-Hans locale -> Traditional.
     */
    private fun systemTag(c: Context): String = try {
        val locales = c.resources.configuration.locales
        if (locales.isEmpty) L10n.TAG_ZH
        else {
            val l = locales[0]
            when {
                l.language.equals("en", ignoreCase = true) -> L10n.TAG_EN
                l.language.equals("zh", ignoreCase = true) -> {
                    val script = l.script
                    val country = l.country.uppercase(Locale.US)
                    val hans = script.equals("Hans", ignoreCase = true) ||
                        (script.isEmpty() && (country == "CN" || country == "SG"))
                    if (hans) L10n.TAG_ZH_HANS else L10n.TAG_ZH
                }
                else -> L10n.TAG_ZH
            }
        }
    } catch (e: Exception) {
        L10n.TAG_ZH
    }

    fun localeFor(tag: String): Locale = when (tag) {
        L10n.TAG_EN -> Locale.ENGLISH
        L10n.TAG_ZH_HANS -> Locale.SIMPLIFIED_CHINESE
        else -> Locale.TRADITIONAL_CHINESE
    }

    /** Called by HkEtaApp.onCreate and by every Activity#attachBaseContext. */
    fun init(c: Context) {
        L10n.setTag(resolve(c, mode(c)))
    }

    fun setMode(c: Context, m: String) {
        val safe = if (m in MODES) m else MODE_SYSTEM
        prefs(c).edit().putString(KEY, safe).apply()
        L10n.setTag(resolve(c, safe))
    }

    fun wrap(base: Context): Context {
        init(base)
        val loc = localeFor(L10n.tag())
        val cfg = Configuration(base.resources.configuration)
        cfg.setLocale(loc)
        cfg.setLayoutDirection(loc)
        return base.createConfigurationContext(cfg)
    }
}
