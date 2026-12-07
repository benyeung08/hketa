// HKETA_NATIVE BATCH 3 — OPTIONAL ZERO-JAVA transport backend.
// Build with -DHKETA_PURE_CPP=ON and link OpenSSL (see CMakeLists.txt).
// When enabled, HketaPlatform.java is not compiled into the APK at all:
// every HTTPS byte is produced/consumed by this C++ file.
#include "hketa_batch3.h"

#if defined(HKETA_PURE_CPP)
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/x509v3.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <string>

namespace hketa {
namespace batch3 {
namespace {
static std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> o; size_t a = 0;
    for (;;) { size_t b = s.find(sep, a);
        if (b == std::string::npos) { o.push_back(s.substr(a)); break; }
        o.push_back(s.substr(a, b - a)); a = b + 1; }
    return o;
}
std::string hostOf(const std::string& url) {
    size_t p = url.find("://"); if (p == std::string::npos) return "";
    p += 3; size_t e = url.find('/', p);
    std::string h = url.substr(p, e == std::string::npos ? std::string::npos : e - p);
    size_t c = h.find(':'); return c == std::string::npos ? h : h.substr(0, c);
}
std::string pathOfUrl(const std::string& url) {
    size_t p = url.find("://"); if (p == std::string::npos) return "/";
    p += 3; size_t e = url.find('/', p);
    return e == std::string::npos ? "/" : url.substr(e);
}
}  // namespace

HttpResponse platformHttp(const HttpRequest& r) {
    HttpResponse out;
    const std::string host = hostOf(r.url), path = pathOfUrl(r.url);
    if (host.empty()) { out.body = "bad url"; return out; }
    SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) { out.body = "no ctx"; return out; }
    SSL_CTX_set_default_verify_paths(ctx);
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);
    SSL* ssl = SSL_new(ctx);
    BIO* bio = BIO_new_ssl_connect(ctx);
    if (!bio) { SSL_free(ssl); SSL_CTX_free(ctx); out.body = "no bio"; return out; }
    BIO_set_conn_hostname(bio, (host + ":443").c_str());
    BIO_get_ssl(bio, &ssl);
    SSL_set_tlsext_host_name(ssl, host.c_str());
    if (BIO_do_connect(bio) <= 0 || BIO_do_handshake(bio) <= 0) {
        out.body = "TLS handshake failed"; BIO_free_all(bio); SSL_CTX_free(ctx); return out;
    }
    std::string req = r.method + " " + path + " HTTP/1.1\r\n"
        "Host: " + host + "\r\nUser-Agent: " + r.userAgent + "\r\n"
        "Accept: " + r.accept + "\r\nConnection: close\r\n";
    for (const auto& line : split(r.extraHeaders, '\n')) if (!line.empty()) req += line + "\r\n";
    if (!r.body.empty()) req += "Content-Length: " + std::to_string(r.body.size()) + "\r\n";
    req += "\r\n" + r.body;
    BIO_write(bio, req.data(), static_cast<int>(req.size()));
    std::string raw; char buf[8192]; int n;
    while ((n = BIO_read(bio, buf, sizeof(buf))) > 0) raw.append(buf, static_cast<size_t>(n));
    BIO_free_all(bio); SSL_CTX_free(ctx);
    size_t hdrEnd = raw.find("\r\n\r\n");
    if (hdrEnd == std::string::npos) { out.body = "bad HTTP"; return out; }
    std::string head = raw.substr(0, hdrEnd);
    size_t sp = head.find(' ');
    if (sp != std::string::npos) {
        try { out.code = std::stoi(head.substr(sp + 1, 3)); } catch (...) { out.code = 0; }
    }
    // Chunked transfer decoding (official endpoints use it).
    std::string body = raw.substr(hdrEnd + 4);
    if (head.find("Transfer-Encoding: chunked") != std::string::npos ||
        head.find("transfer-encoding: chunked") != std::string::npos) {
        std::string dec; size_t p = 0;
        while (p < body.size()) {
            size_t e = body.find("\r\n", p); if (e == std::string::npos) break;
            size_t sz = 0; try { sz = std::stoul(body.substr(p, e - p), nullptr, 16); } catch (...) { break; }
            if (sz == 0) break;
            p = e + 2; if (p + sz > body.size()) break;
            dec += body.substr(p, sz); p += sz + 2;
        }
        body = dec;
    }
    out.body = std::move(body); out.ok = out.code != 0;
    return out;
}
}  // namespace batch3
}  // namespace hketa
#endif  // HKETA_PURE_CPP
