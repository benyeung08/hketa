package hk.eta.app.ui

import android.widget.TextView
import hk.eta.app.api.L10n

/**
 * LANGUAGE_SWITCH — every `TextView.l10nText` assignment in the ui package goes
 * through this property, so runtime-built / interpolated Chinese labels
 * (e.g. "6 分鐘", "去程", "載入失敗：...") follow the in-app language:
 *   - English  -> phrase lookup (official proper nouns fall through unchanged)
 *   - 简体中文 -> L10n.simplify(), glyph-only Traditional-to-Simplified
 *   - 繁體中文 / 跟隨系統(非 en、非 Hans) -> unchanged
 * Deliberately a NEW property name (not an override of `text`): framework
 *
 * setText() is called directly, so there is no recursion and no reflection.
 * Same package as all ui Kotlin sources -> no imports needed at call sites.
 */
var TextView.l10nText: CharSequence?
    get() = text
    set(value) {
        setText(if (value == null) "" else L10n.t(value))
    }
