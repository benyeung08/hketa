// HKIA_FLIGHTS_NATIVE — JNI bridge. This file contains NO API logic: every
// URL, date, parse and filter decision lives in hk_flights.cpp (pure C++17).
#include <jni.h>

#include "hketa_jni_guard.h"

#include <cstdint>
#include <string>
#include <vector>

#include "hk_flights.h"

namespace {

/** Java String (UTF-16) -> standard UTF-8, correctly joining surrogate pairs. */
std::string fromJString(JNIEnv* env, jstring s) {
    if (!s) return std::string();
    const jchar* u = env->GetStringChars(s, nullptr);
    if (!u) return std::string();
    const jsize n = env->GetStringLength(s);
    std::string out;
    auto emit = [&out](std::uint32_t cp) {
        if (cp <= 0x7F) out += static_cast<char>(cp);
        else if (cp <= 0x7FF) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp <= 0xFFFF) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    };
    for (jsize i = 0; i < n; ++i) {
        std::uint32_t cp = u[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < n &&
            u[i + 1] >= 0xDC00 && u[i + 1] <= 0xDFFF) {
            cp = 0x10000 + ((cp - 0xD800) << 10) + (u[i + 1] - 0xDC00);
            ++i;
        } else if (cp >= 0xD800 && cp <= 0xDFFF) cp = 0xFFFD;
        emit(cp);
    }
    env->ReleaseStringChars(s, u);
    return out;
}

/** Standard UTF-8 -> Java String via NewString (NOT NewStringUTF: official
 *  place names may contain supplementary-plane CJK glyphs). */
jstring toJString(JNIEnv* env, const std::string& u8) {
    std::u16string u16;
    for (size_t i = 0; i < u8.size();) {
        unsigned char c = static_cast<unsigned char>(u8[i]);
        std::uint32_t cp = 0; size_t n = 1;
        if (c < 0x80) cp = c;
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 4; }
        else cp = 0xFFFD;
        for (size_t k = 1; k < n && i + k < u8.size(); ++k)
            cp = (cp << 6) | (static_cast<unsigned char>(u8[i + k]) & 0x3F);
        i += n;
        if (cp <= 0xFFFF) u16.push_back(static_cast<char16_t>(cp));
        else {
            cp -= 0x10000;
            u16.push_back(static_cast<char16_t>(0xD800 + (cp >> 10)));
            u16.push_back(static_cast<char16_t>(0xDC00 + (cp & 0x3FF)));
        }
    }
    return env->NewString(reinterpret_cast<const jchar*>(u16.data()),
                          static_cast<jsize>(u16.size()));
}

jobjectArray toArray(JNIEnv* env, const std::vector<std::string>& xs) {
    jclass cls = env->FindClass("java/lang/String");
    if (!cls) return nullptr;
    jobjectArray a = env->NewObjectArray(static_cast<jsize>(xs.size()), cls,
                                         env->NewStringUTF(""));
    if (!a) return nullptr;
    for (size_t i = 0; i < xs.size(); ++i) {
        jstring s = toJString(env, xs[i]);
        env->SetObjectArrayElement(a, static_cast<jsize>(i), s);
        env->DeleteLocalRef(s);
    }
    return a;
}

std::vector<std::string> fromArray(JNIEnv* env, jobjectArray a) {
    std::vector<std::string> out;
    if (!a) return out;
    const jsize n = env->GetArrayLength(a);
    out.reserve(static_cast<size_t>(n));
    for (jsize i = 0; i < n; ++i) {
        auto* s = static_cast<jstring>(env->GetObjectArrayElement(a, i));
        out.push_back(fromJString(env, s));
        if (s) env->DeleteLocalRef(s);
    }
    return out;
}

}  // namespace

extern "C" {

JNIEXPORT jstring JNICALL
Java_hk_eta_app_api_HkFlightsNative_endpoint(
        JNIEnv* env, jclass, jstring date, jboolean arrival,
        jboolean cargo, jstring lang) {
    HKETA_JNI_TRY("HkFlightsNative_endpoint")
    return toJString(env, hkflights::endpoint(fromJString(env, date),
                                              arrival == JNI_TRUE,
                                              cargo == JNI_TRUE,
                                              fromJString(env, lang)));

    HKETA_JNI_CATCH_RET("HkFlightsNative_endpoint", env->NewStringUTF(""))}

JNIEXPORT jstring JNICALL
Java_hk_eta_app_api_HkFlightsNative_dateBack(
        JNIEnv* env, jclass, jlong nowMs, jint daysBack) {
    HKETA_JNI_TRY("HkFlightsNative_dateBack")
    return toJString(env, hkflights::dateBack(static_cast<std::int64_t>(nowMs),
                                              static_cast<int>(daysBack)));

    HKETA_JNI_CATCH_RET("HkFlightsNative_dateBack", env->NewStringUTF(""))}

JNIEXPORT jstring JNICALL
Java_hk_eta_app_api_HkFlightsNative_langForTag(JNIEnv* env, jclass, jstring tag) {
    HKETA_JNI_TRY("HkFlightsNative_langForTag")
    return toJString(env, hkflights::langForTag(fromJString(env, tag)));

    HKETA_JNI_CATCH_RET("HkFlightsNative_langForTag", env->NewStringUTF(""))}

JNIEXPORT jstring JNICALL
Java_hk_eta_app_api_HkFlightsNative_liveWebUrl(JNIEnv* env, jclass, jboolean arrival) {
    HKETA_JNI_TRY("HkFlightsNative_liveWebUrl")
    return toJString(env, hkflights::liveWebUrl(arrival == JNI_TRUE));

    HKETA_JNI_CATCH_RET("HkFlightsNative_liveWebUrl", env->NewStringUTF(""))}

JNIEXPORT jint JNICALL
Java_hk_eta_app_api_HkFlightsNative_maxDaysBack(JNIEnv*, jclass) {
    HKETA_JNI_TRY("HkFlightsNative_maxDaysBack")
    return hkflights::kMaxDaysBack;

    HKETA_JNI_CATCH_RET("HkFlightsNative_maxDaysBack", 0)}

JNIEXPORT jstring JNICALL
Java_hk_eta_app_api_HkFlightsNative_historicalNote(JNIEnv* env, jclass) {
    HKETA_JNI_TRY("HkFlightsNative_historicalNote")
    return toJString(env, hkflights::kHistoricalNote);

    HKETA_JNI_CATCH_RET("HkFlightsNative_historicalNote", env->NewStringUTF(""))}

JNIEXPORT jobjectArray JNICALL
Java_hk_eta_app_api_HkFlightsNative_parse(JNIEnv* env, jclass, jstring json) {
    HKETA_JNI_TRY("HkFlightsNative_parse")
    return toArray(env, hkflights::parse(fromJString(env, json)));

    HKETA_JNI_CATCH_RET("HkFlightsNative_parse", nullptr)}

JNIEXPORT jobjectArray JNICALL
Java_hk_eta_app_api_HkFlightsNative_filter(
        JNIEnv* env, jclass, jobjectArray rows, jstring q) {
    HKETA_JNI_TRY("HkFlightsNative_filter")
    return toArray(env, hkflights::filter(fromArray(env, rows),
                                          fromJString(env, q)));

    HKETA_JNI_CATCH_RET("HkFlightsNative_filter", nullptr)}

}  // extern "C"
