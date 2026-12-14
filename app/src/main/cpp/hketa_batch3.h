#pragma once
// HKETA_NATIVE BATCH 3 — the LAST Java responsibilities move to C++17.
//
// What moves here (all pure C++17, zero Android headers in this file):
//   * SHA-256 (replaces java.security.MessageDigest)
//   * App-private files, dirs, snapshots, state  (replaces File / SharedPreferences /
//     AtomicBoolean / Context.getFilesDir — path injected once via nativeInit)
//   * JSON + CSV readers  (replaces org.json.JSONObject / hand-rolled splitCsv)
//   * HTTP request construction, header policy, failover, 8KB error cap,
//     HTML/WAF detection, POST body, GitHub headers  (replaces HttpJson)
//   * complex-object marshalling  (Result / Info / Raw / StopOption / EtaItem)
//
// The ONLY thing C++17 cannot do by itself is TLS bytes. Two backends:
//   HKETA_PURE_CPP=ON  -> hketa_transport_openssl.cpp (OpenSSL, ZERO Java)
//   default            -> JNI callback to HketaPlatform.java, a ~25-line
//                         transparent byte pipe with ZERO decisions.
// setTransport() lets offline harnesses inject a fake transport and verify
// the whole HTTP decision layer without a network.
#include <functional>
#include <string>
#include <vector>

namespace hketa {
namespace batch3 {

constexpr char RS = '\x1e';
constexpr char US = '\x1f';

struct HttpRequest {
    std::string method, url, userAgent, accept, extraHeaders, body;
    int timeoutMs = 15000;
};
struct HttpResponse {
    int code = 0;
    std::string body;
    bool ok = false;              // transport-level success (no exception)
};
using Transport = std::function<HttpResponse(const HttpRequest&)>;

/** Inject a transport (OpenSSL, JNI platform shim, or a fake for tests). */
void setTransport(Transport t);
/** Current thread JNIEnv, set by the JNI invoke entry (same-thread callback). */
void setJniEnv(void* env);
void* jniEnv();
/** App-private root, injected once from Application.onCreate via JNI. */
void setFilesRoot(const std::string& path);
std::string filesRoot();

/** Honest residue report: 0 when HKETA_PURE_CPP, 1 transparent shim otherwise. */
int javaResidueFiles();
std::string transportName();

bool handles(const std::string& cls, const std::string& method);
std::string invoke(const std::string& cls, const std::string& method,
                   const std::vector<std::string>& a);
std::string statusJson();

// Exposed for the C++ harness (real computations, not string assertions).
std::string sha256Hex(const std::string& data);
std::string jsonGet(const std::string& json, const std::string& key);
std::vector<std::vector<std::string>> csvTable(const std::string& body);

}  // namespace batch3
}  // namespace hketa

namespace hketa { namespace batch3 {
// SECURITY_HOST_ALLOWLIST: exported for the JNI transport redirect check.
bool isSafeUrl(const std::string& u);
} }
