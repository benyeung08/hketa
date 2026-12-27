// HKETA_JNI_BOUNDARY_GUARD_20261215
//
// 原生層最徹底防線：16 個 `extern "C"` JNI 入口之前完全冇 catch。
// C++ exception 一旦穿過 C ABI（ART 用 dlsym 呼叫）就係 std::terminate
// -> abort() -> SIGABRT / signal 6。呢個唔係 Java Throwable：
// Kotlin 嘅 catch(Throwable) / safe() / CoroutineExceptionHandler /
// UncaughtExceptionHandler 全部接唔住，crash 檔同 Toast 都由 Java catch 寫，
// 所以症狀係「一開 App 即閃退 + 零頁面 + 零報告」。
//
// 只用 header，唔加 .cpp、唔改 CMake、唔改任何 JNI 符號名。
// Android 上用 __android_log_print（CMake 兩個 target 都已 link android-log）；
// 桌面 / CI 用 fprintf，等同一份源碼可以真編真跑負向對照。
#pragma once

#include <exception>
#include <cstdio>

#if defined(__ANDROID__)
#include <android/log.h>
#endif

namespace hketa {
namespace jni_guard {

/** 只記錄，唔 rethrow、唔 throw、唔 abort。 */
inline void report(const char* tag, const char* what) noexcept {
#if defined(__ANDROID__)
    __android_log_print(ANDROID_LOG_ERROR, "HKETA_JNI", "%s: %s", tag, what);
#else
    std::fprintf(stderr, "HKETA_JNI %s: %s\n", tag, what);
#endif
}

}  // namespace jni_guard
}  // namespace hketa

// 每個 JNI 入口主體由呢兩個 macro 包住；FALLBACK 係安全降級值
// （jstring -> 空字串、jint -> 0、jobjectArray -> nullptr、void -> return）。
// catch (...) 必需：bad_alloc、std::system_error、以及任何非 std::exception
// 嘅 throw 都要擋住，唔可以只 catch(std::exception&)。
#define HKETA_JNI_TRY(TAG) try {
#define HKETA_JNI_CATCH_RET(TAG, FALLBACK)                                   \
    } catch (const std::exception& e) {                                     \
        ::hketa::jni_guard::report(TAG, e.what());                          \
    } catch (...) {                                                         \
        ::hketa::jni_guard::report(TAG, "unknown C++ exception");           \
    }                                                                       \
    return FALLBACK;
#define HKETA_JNI_CATCH_VOID(TAG)                                           \
    } catch (const std::exception& e) {                                     \
        ::hketa::jni_guard::report(TAG, e.what());                          \
    } catch (...) {                                                         \
        ::hketa::jni_guard::report(TAG, "unknown C++ exception");           \
    }                                                                       \
    return;
