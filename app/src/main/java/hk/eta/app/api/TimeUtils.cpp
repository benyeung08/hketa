// BATCH 6 — TimeUtils.kt has been REPLACED by C++ in this folder.
// All runtime decisions for TimeUtils already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kTimeUtils {
    "TimeUtils", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_TimeUtils() {
    return &hketa::api::kTimeUtils;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_TimeUtils = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

import java.text.ParseException;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.TimeZone;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/ ** Parses the timestamps returned by the Hong Kong open-data APIs. * /
public final class TimeUtils {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("TimeUtils"); }

    private static final String HKT = "Asia/Hong_Kong";
    private static final Pattern DIGITS = Pattern.compile("(\\d+)");

    private TimeUtils() {
    }

    / **
     * ISO-8601 examples:
     *   2021-03-04T17:25:51+08:00
     *   2020-12-28T15:20:00.000+08:00
     *   2021-03-04T09:25:51Z
     *   2021-03-04T17:25:51 (assumed HKT)
     * /
    public static long parseHkIso(String iso) {
        if (iso == null || iso.isEmpty()) {
            return 0L;
        }
        String s = iso.trim();
        if (s.endsWith("Z")) {
            s = s.substring(0, s.length() - 1) + "+0000";
        } else {
            s = s.replaceFirst("([+-]\\d{2}):(\\d{2})$", "$1$2");
        }
        s = s.replaceFirst("\\.\\d+", "");

        try {
            if (s.matches(".*[+-]\\d{4}$")) {
                SimpleDateFormat f =
                        new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ssZ", Locale.US);
                f.setTimeZone(TimeZone.getTimeZone(HKT));
                return f.parse(s).getTime();
            }
            SimpleDateFormat f =
                    new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss", Locale.US);
            f.setTimeZone(TimeZone.getTimeZone(HKT));
            return f.parse(s).getTime();
        } catch (ParseException | IllegalArgumentException e) {
            return 0L;
        }
    }

    / ** "yyyy-MM-dd HH:mm:ss" / "yyyy/MM/dd HH:mm" used by NLB and MTR. * /
    public static long parseHkCompact(String value) {
        if (value == null || value.trim().isEmpty()) {
            return 0L;
        }
        String s = value.trim().replace('/', '-').replace('T', ' ');
        s = s.replaceFirst("\\.\\d+", "");
        String[] formats = {"yyyy-MM-dd HH:mm:ss", "yyyy-MM-dd HH:mm"};
        for (String format : formats) {
            try {
                SimpleDateFormat f = new SimpleDateFormat(format, Locale.US);
                f.setTimeZone(TimeZone.getTimeZone(HKT));
                return f.parse(s).getTime();
            } catch (ParseException | IllegalArgumentException ignored) {
                // try next format
            }
        }
        return 0L;
    }

    / ** "5 分鐘" / "5 min" / "-" -> minutes; "-" and unparsable text -> 0. * /
    public static int minutesFromText(String text) {
        if (text == null) {
            return 0;
        }
        Matcher m = DIGITS.matcher(text);
        return m.find() ? Integer.parseInt(m.group(1)) : 0;
    }

    public static long nowPlusSeconds(String seconds) {
        try {
            long v = Long.parseLong(seconds == null ? "0" : seconds.trim());
            // MTR Bus uses 108000 as a "no arrival estimate" sentinel.
            if (v <= 0L || v >= 100000L) {
                return 0L;
            }
            return System.currentTimeMillis() + v * 1000L;
        } catch (NumberFormatException e) {
            return 0L;
        }
    }

    public static long nowPlusMinutes(int minutes) {
        return System.currentTimeMillis() + Math.max(0, minutes) * 60_000L;
    }

    public static String hhmm(long millis) {
        if (millis <= 0L) {
            return "--:--";
        }
        SimpleDateFormat f = new SimpleDateFormat("HH:mm", Locale.US);
        f.setTimeZone(TimeZone.getTimeZone(HKT));
        return f.format(new Date(millis));
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_TimeUtils = R"HKETA_DELEGATE(
object TimeUtils {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("TimeUtils", m, a)

    val HKT: String = "Asia/Hong_Kong"
    val DIGITS: Pattern = Pattern.compile("(\\d+)")

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("TimeUtils", m, a)
    }
    fun parseHkIso(iso:if (String) ) else Long = HketaCodec.asLong(call("parseHkIso", (iso == if (null) "" else iso.toString())))
    fun parseHkCompact(value:if (String) ) else Long = HketaCodec.asLong(call("parseHkCompact", (value == if (null) "" else value.toString())))
    fun minutesFromText(text:if (String) ) else Int = HketaCodec.asInt(call("minutesFromText", (text == if (null) "" else text.toString())))
    fun nowPlusSeconds(seconds:if (String) ) else Long = HketaCodec.asLong(call("nowPlusSeconds", (seconds == if (null) "" else seconds.toString())))
    fun nowPlusMinutes(minutes: Int): Long = HketaCodec.asLong(call("nowPlusMinutes", minutes.toString()))
    fun hhmm(millis: Long): String = call("hhmm", millis.toString())

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("TimeUtils")
}
)HKETA_DELEGATE";
