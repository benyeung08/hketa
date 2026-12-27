// HKETA_NATIVE — JNI bridge for the unified registry / dispatch layer.
// Zero API logic here; every decision lives in hketa_native.cpp (+ hk_flights.cpp).
#include <jni.h>

#include "hketa_jni_guard.h"

#include <cstdint>
#include <string>
#include <vector>

#include "hketa_native.h"
#include "hketa_batch3.h"

namespace {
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
Java_hk_eta_app_api_HketaNative_status(JNIEnv* env, jclass, jstring cls) {
    HKETA_JNI_TRY("HketaNative_status")
    return toJString(env, hketa::status(fromJString(env, cls)));

    HKETA_JNI_CATCH_RET("HketaNative_status", env->NewStringUTF(""))}

JNIEXPORT jstring JNICALL
Java_hk_eta_app_api_HketaNative_invoke(
        JNIEnv* env, jclass, jstring cls, jstring method, jobjectArray args) {
    HKETA_JNI_TRY("HketaNative_invoke")
    hketa::batch3::setJniEnv(env);   // same-thread Java transport callback
    return toJString(env, hketa::invoke(fromJString(env, cls),
                                        fromJString(env, method),
                                        fromArray(env, args)));

    HKETA_JNI_CATCH_RET("HketaNative_invoke", env->NewStringUTF(""))}

JNIEXPORT jstring JNICALL
Java_hk_eta_app_api_HketaNative_migrationJson(JNIEnv* env, jclass) {
    HKETA_JNI_TRY("HketaNative_migrationJson")
    return toJString(env, hketa::migrationJson());

    HKETA_JNI_CATCH_RET("HketaNative_migrationJson", env->NewStringUTF(""))}

JNIEXPORT jint JNICALL
Java_hk_eta_app_api_HketaNative_registrySize(JNIEnv*, jclass) {
    HKETA_JNI_TRY("HketaNative_registrySize")
    return hketa::registrySize();

    HKETA_JNI_CATCH_RET("HketaNative_registrySize", 0)}

JNIEXPORT jint JNICALL
Java_hk_eta_app_api_HketaNative_completeCount(JNIEnv*, jclass) {
    HKETA_JNI_TRY("HketaNative_completeCount")
    return hketa::completeCount();

    HKETA_JNI_CATCH_RET("HketaNative_completeCount", 0)}

JNIEXPORT jint JNICALL
Java_hk_eta_app_api_HketaNative_pendingCount(JNIEnv*, jclass) {
    HKETA_JNI_TRY("HketaNative_pendingCount")
    return hketa::pendingCount();

    HKETA_JNI_CATCH_RET("HketaNative_pendingCount", 0)}

JNIEXPORT jint JNICALL
Java_hk_eta_app_api_HketaNative_adapterCount(JNIEnv*, jclass) {
    HKETA_JNI_TRY("HketaNative_adapterCount")
    return hketa::adapterCount();

    HKETA_JNI_CATCH_RET("HketaNative_adapterCount", 0)}

// HKETA_JNI_NATIVEINIT_FIX_20261214: nativeInit 必須留喺 extern "C" 入面。
// C++ 唔喺 extern "C" 會 name-mangle 成 _Z42Java_..._nativeInit...，
// ART 用 dlsym 搵 Java_hk_eta_app_api_HketaNative_nativeInit 會搵唔到，
// HkEtaApp.onCreate() 第一句就 UnsatisfiedLinkError -> 一開 App 即閃退。
JNIEXPORT void JNICALL
Java_hk_eta_app_api_HketaNative_nativeInit(JNIEnv* env, jclass, jstring root) {
    HKETA_JNI_TRY("HketaNative_nativeInit")
    // UTF-16 round-trip, same convention as hk_flights_jni.cpp: never use
    // modified UTF-8 for paths that may contain non-BMP characters.
    if (root) {
        const jchar* u = env->GetStringChars(root, nullptr);
        if (u) {
            jsize n = env->GetStringLength(root);
            std::string utf8;
            for (jsize i = 0; i < n; ++i) {
                uint32_t cp = u[i];
                if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < n
                        && u[i + 1] >= 0xDC00 && u[i + 1] <= 0xDFFF) {
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (u[i + 1] - 0xDC00);
                    ++i;
                }
                if (cp <= 0x7F) utf8 += static_cast<char>(cp);
                else if (cp <= 0x7FF) {
                    utf8 += static_cast<char>(0xC0 | (cp >> 6));
                    utf8 += static_cast<char>(0x80 | (cp & 0x3F));
                } else if (cp <= 0xFFFF) {
                    utf8 += static_cast<char>(0xE0 | (cp >> 12));
                    utf8 += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                    utf8 += static_cast<char>(0x80 | (cp & 0x3F));
                } else {
                    utf8 += static_cast<char>(0xF0 | (cp >> 18));
                    utf8 += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
                    utf8 += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                    utf8 += static_cast<char>(0x80 | (cp & 0x3F));
                }
            }
            env->ReleaseStringChars(root, u);
            hketa::batch3::setFilesRoot(utf8);
        }
    }
    hketa::batch3::setJniEnv(env);

    HKETA_JNI_CATCH_VOID("HketaNative_nativeInit")}

}  // extern "C"
