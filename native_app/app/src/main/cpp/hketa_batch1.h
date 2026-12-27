#pragma once
// HKETA_NATIVE BATCH 1 — C++17 decision layer for two official open-data APIs.
//
// CrossingWait     : Immigration Department land-boundary crossing wait times
// TrafficSnapshots : Transport Department traffic-snapshot camera catalogue
//
// PURE C++17: zero Android, zero JNI, zero IO, zero reflection, zero third-party
// JSON library. Compilable and testable offline with any C++17 compiler.
// The Java classes are now thin delegates; HTTPS / assets / JPEG download stay
// in Kotlin's HttpJson and the platform TLS stack (no native curl/OpenSSL).
//
// Equivalence contract: every public static method of the two original Java
// classes is reproduced here with the same inputs/outputs. See
// hketa_batch1_test.cpp + Batch1EquivHarness for the cross-language comparison.
#include <string>
#include <vector>

namespace hketa {
namespace batch1 {

constexpr char RS = '\x1e';  // packed row separator (same as hketa_native.cpp)
constexpr char US = '\x1f';  // packed field separator

std::vector<std::string> split(const std::string& s, char sep);
std::string trim(const std::string& s);
bool parseInt(const std::string& s, int& out);

// ---- CrossingWait ----------------------------------------------------------
namespace crossing {
struct Row {
    std::string code, nameZh, nameEn;
    int arrival = -1, departure = -1;
    bool reported = false;
    int worst() const;                 // max(busyLevel(arrival), busyLevel(departure))
    std::string pack() const;          // code US zh US en US arr US dep US reported
    static Row unpack(const std::string& s);
};
bool isVisitor(const std::string& which);
std::string endpoint(const std::string& which);
std::string nameZh(const std::string& code);
std::string nameEn(const std::string& code);
std::string label(int code, bool visitor);
int busyLevel(int code);
std::string tone(int code);
std::vector<Row> parse(const std::string& json, bool visitor);
std::vector<Row> missing();
int busyCount(const std::vector<Row>& rows);
std::string invoke(const std::string& method, const std::vector<std::string>& a);
}  // namespace crossing

// ---- TrafficSnapshots ------------------------------------------------------
namespace snapshot {
struct Camera {
    std::string key, region, district, description, url;
    bool isPort() const;
    std::string pack() const;          // key US region US district US desc US url
    static Camera unpack(const std::string& s);
};
bool isPortDescription(const std::string& description);
std::string keyFromUrl(const std::string& url);
bool isSafeKey(const std::string& key);
std::string jpegUrl(const std::string& key);
std::string xmlUrl(const std::string& key);
std::vector<Camera> parse(const std::string& catalog);
std::vector<Camera> filter(const std::vector<Camera>& all, const std::string& group);
int maxConcurrent();
int maxRedirects();
std::string invoke(const std::string& method, const std::vector<std::string>& a);
}  // namespace snapshot

}  // namespace batch1
}  // namespace hketa
