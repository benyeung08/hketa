// HKETA_NATIVE BATCH 4 — ZERO app-authored Java files in the transport path.
//
// Replaces HketaPlatform.java entirely. C++ holds EVERY decision (URL whitelist,
// headers, UA failover, timeouts, 8KB cap, HTML detection, redirect policy).
// It calls the Android framework TLS stack DIRECTLY through JNI reflection:
//   java.net.URL -> HttpURLConnection -> InputStream/OutputStream
// No app .java file is involved, no OpenSSL prebuilt needed, and the platform
// certificate store / TLS policy stays in force.
//
// Optional -DHKETA_PURE_CPP=ON still switches to hketa_transport_openssl.cpp
// for a literally 0-Java-runtime transport (needs OpenSSL for 4 ABIs in CI).
#include "hketa_batch3.h"

#include <string>
#include <vector>

#if defined(__ANDROID__)
#include <jni.h>
#endif

namespace hketa {
namespace batch3 {

#if defined(__ANDROID__)
// SECURITY_REDIRECT: 最多手動跟 3 跳，每跳都要過官方 host 白名單。
static thread_local int kRedirectHop = 0;
#endif

HttpResponse platformHttp(const HttpRequest& r) {
    HttpResponse out;
#if defined(__ANDROID__)
    JNIEnv* env = static_cast<JNIEnv*>(jniEnv());
    if (!env) { out.body = "no JNIEnv"; return out; }

    // --- java.net.URL(String) ---
    jclass urlCls = env->FindClass("java/net/URL");
    if (!urlCls) { out.body = "no java.net.URL"; return out; }
    jmethodID urlCtor = env->GetMethodID(urlCls, "<init>", "(Ljava/lang/String;)V");
    jmethodID openConn = env->GetMethodID(urlCls, "openConnection",
                                          "()Ljava/net/URLConnection;");
    jstring jurl = env->NewStringUTF(r.url.c_str());
    jobject url = env->NewObject(urlCls, urlCtor, jurl);
    env->DeleteLocalRef(jurl);
    if (!url || env->ExceptionCheck()) { env->ExceptionClear(); out.body = "bad URL"; return out; }

    jobject conn = env->CallObjectMethod(url, openConn);
    env->DeleteLocalRef(url);
    env->DeleteLocalRef(urlCls);          // JNI_LOCAL_REF_FIX: 一個 invoke 內
                                          // firstOf() 可連打 N 個 URL x 2 UA，
                                          // 唔 delete 會累積到 512 local ref 上限
    if (!conn || env->ExceptionCheck()) {
        env->ExceptionClear(); out.body = "openConnection failed"; return out;
    }
    jclass c = env->GetObjectClass(conn);
    auto mid = [&](const char* n, const char* sig) {
        return env->GetMethodID(c, n, sig);
    };
    jmethodID setMethod = mid("setRequestMethod", "(Ljava/lang/String;)V");
    jmethodID setProp   = mid("setRequestProperty",
                              "(Ljava/lang/String;Ljava/lang/String;)V");
    jmethodID setTO     = mid("setConnectTimeout", "(I)V");
    jmethodID setRO     = mid("setReadTimeout", "(I)V");
    jmethodID setCaches = mid("setUseCaches", "(Z)V");
    jmethodID setOutput = mid("setDoOutput", "(Z)V");
    jmethodID getOut    = mid("getOutputStream", "()Ljava/io/OutputStream;");
    jmethodID getCode   = mid("getResponseCode", "()I");
    jmethodID getIn     = mid("getInputStream", "()Ljava/io/InputStream;");
    jmethodID getErr    = mid("getErrorStream", "()Ljava/io/InputStream;");
    jmethodID disconnect= mid("disconnect", "()V");
    jmethodID setFollow = mid("setInstanceFollowRedirects", "(Z)V");
    jmethodID getHeader= mid("getHeaderField",
                             "(Ljava/lang/String;)Ljava/lang/String;");

    jstring jm = env->NewStringUTF(r.method.c_str());
    env->CallVoidMethod(conn, setMethod, jm); env->DeleteLocalRef(jm);
    env->CallVoidMethod(conn, setTO, static_cast<jint>(r.timeoutMs));
    env->CallVoidMethod(conn, setRO, static_cast<jint>(r.timeoutMs));
    env->CallVoidMethod(conn, setCaches, JNI_FALSE);
    // SECURITY_REDIRECT: HttpURLConnection 默認自動跟 301/302/307/308，
    // 官方 host 一旦 302 去第三方就 bypass 咗 C++ 嘅 URL 白名單。
    // 關掉自動跟隨，改由 C++ 讀 Location 並用 isSafeUrl() 複驗。
    if (setFollow) env->CallVoidMethod(conn, setFollow, JNI_FALSE);

    auto setHeader = [&](const std::string& k, const std::string& v) {
        jstring jk = env->NewStringUTF(k.c_str());
        jstring jv = env->NewStringUTF(v.c_str());
        env->CallVoidMethod(conn, setProp, jk, jv);
        env->DeleteLocalRef(jk); env->DeleteLocalRef(jv);
    };
    // Headers are decided in C++ (hketa_batch3.cpp); this loop only emits them.
    setHeader("User-Agent", r.userAgent);
    setHeader("Accept", r.accept);
    for (const auto& line : [&]{
        std::vector<std::string> v; size_t a = 0; const std::string& s = r.extraHeaders;
        for (;;) { size_t b = s.find('\n', a);
            if (b == std::string::npos) { v.push_back(s.substr(a)); break; }
            v.push_back(s.substr(a, b - a)); a = b + 1; }
        return v;
    }()) {
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string k = line.substr(0, colon), v = line.substr(colon + 1);
        while (!k.empty() && (k.front() == ' ' || k.front() == '\t')) k.erase(k.begin());
        while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(v.begin());
        if (!k.empty()) setHeader(k, v);
    }

    if (!r.body.empty()) {
        env->CallVoidMethod(conn, setOutput, JNI_TRUE);
        jobject os = env->CallObjectMethod(conn, getOut);
        if (os && !env->ExceptionCheck()) {
            jbyteArray jb = env->NewByteArray(static_cast<jsize>(r.body.size()));
            env->SetByteArrayRegion(jb, 0, static_cast<jsize>(r.body.size()),
                                    reinterpret_cast<const jbyte*>(r.body.data()));
            jclass osCls = env->GetObjectClass(os);
            jmethodID write = env->GetMethodID(osCls, "write", "([B)V");
            jmethodID close = env->GetMethodID(osCls, "close", "()V");
            env->CallVoidMethod(os, write, jb);
            env->CallVoidMethod(os, close);
            env->DeleteLocalRef(jb); env->DeleteLocalRef(os);
            env->DeleteLocalRef(osCls);
        } else env->ExceptionClear();
    }

    jint code = env->CallIntMethod(conn, getCode);
    if (env->ExceptionCheck()) { env->ExceptionClear(); code = 0; }

    // ---- SECURITY_REDIRECT (2026-12-08) ---------------------------------
    if (code >= 300 && code < 400) {
        std::string loc;
        if (getHeader) {
            jstring jkey = env->NewStringUTF("Location");
            jobject jval = env->CallObjectMethod(conn, getHeader, jkey);
            env->DeleteLocalRef(jkey);
            if (jval && !env->ExceptionCheck()) {
                const char* p = env->GetStringUTFChars(static_cast<jstring>(jval), nullptr);
                if (p) { loc = p; env->ReleaseStringUTFChars(static_cast<jstring>(jval), p); }
                env->DeleteLocalRef(jval);
            } else env->ExceptionClear();
        }
        env->CallVoidMethod(conn, disconnect);
        env->DeleteLocalRef(c);
        env->DeleteLocalRef(conn);
        if (loc.empty()) {
            out.code = static_cast<int>(code); out.ok = true;
            out.body = "@ERR@redirect without Location"; return out;
        }
        // 相對 Location 只准留喺原本官方 host；絕對 URL 要過白名單。
        std::string base = r.url;
        size_t slash = base.find('/', 8);
        if (slash != std::string::npos) base = base.substr(0, slash);
        if (loc.rfind("https://", 0) != 0) {
            loc = (loc.front() == '/') ? base + loc : base + "/" + loc;
        }
        if (kRedirectHop < 3 && isSafeUrl(loc)) {
            HttpRequest next = r; next.url = loc;
            ++kRedirectHop;
            HttpResponse again = platformHttp(next);
            --kRedirectHop;
            return again;
        }
        out.code = static_cast<int>(code); out.ok = true;
        out.body = "@ERR@unsafe redirect"; return out;
    }
    // ---------------------------------------------------------------------

    jobject in = (code >= 200 && code < 300)
        ? env->CallObjectMethod(conn, getIn) : env->CallObjectMethod(conn, getErr);
    if (env->ExceptionCheck()) { env->ExceptionClear(); in = nullptr; }

    std::string body;
    if (in) {
        jclass inCls = env->GetObjectClass(in);
        jmethodID read = env->GetMethodID(inCls, "read", "([B)I");
        jmethodID close = env->GetMethodID(inCls, "close", "()V");
        jbyteArray buf = env->NewByteArray(8192);
        // BODY_CAP: 2xx 原本無上限（static_cast<size_t>(-1)），一個壞端點
        // 可以不斷 stream 到 OOM。32 MiB 足夠官方最大 RSTOP_BUS.xml(20 MB)，
        // error stream 仍維持 8 KB cap。
        const size_t kMaxBody = 32u * 1024u * 1024u;
        const size_t cap = (code >= 200 && code < 300) ? kMaxBody : 8192;
        for (;;) {
            if (body.size() >= cap) break;
            jint n = env->CallIntMethod(in, read, buf);
            if (env->ExceptionCheck()) { env->ExceptionClear(); break; }
            if (n <= 0) break;
            size_t take = static_cast<size_t>(n);
            if (body.size() + take > cap) take = cap - body.size();
            std::vector<jbyte> tmp(static_cast<size_t>(n));
            env->GetByteArrayRegion(buf, 0, n, tmp.data());
            body.append(reinterpret_cast<const char*>(tmp.data()), take);
        }
        env->DeleteLocalRef(buf);
        env->CallVoidMethod(in, close);
        env->DeleteLocalRef(in);
        env->DeleteLocalRef(inCls);
    }
    env->CallVoidMethod(conn, disconnect);
    env->DeleteLocalRef(c);
    env->DeleteLocalRef(conn);

    out.code = static_cast<int>(code);
    out.body = std::move(body);
    out.ok = code != 0;
#else
    // Desktop / CI unit-test path: harnesses inject a fake Transport via
    // setTransport(); a real call here is an honest failure, never fake data.
    (void)r;
    out.code = 0; out.ok = false;
    out.body = "offline: no Android framework (inject a Transport or build HKETA_PURE_CPP=ON)";
#endif
    return out;
}

}  // namespace batch3
}  // namespace hketa
