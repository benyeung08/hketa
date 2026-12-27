// HKETA_TRAFFIC_NEWS — TD "Special Traffic News" decision layer (C++17).
// ZERO Android / JNI / network: Kotlin owns HTTPS, this owns every decision.
#pragma once
#include <string>
#include <vector>

namespace hketa { namespace trafficnews {

struct Row {
    std::string id;
    std::string date;
    std::string status;
    std::string text;
    std::string source;   // "TD_V2" / "TD_V1"
};

const char RS = '\x1e';
const char US = '\x1f';

// Handles only "news*" methods so TrafficSnapshots' snapshot handlers stay intact.
bool handles(const std::string& method);

// Dispatch: see hketa_traffic_news.cpp for the method table.
std::string invoke(const std::string& method, const std::vector<std::string>& a);

// --- exported for the C++ harness / differential tests ---
std::string endpointForTag(const std::string& tag, int generation);
bool isSafeUrl(const std::string& url);
std::vector<Row> parse(const std::string& xml, int generation, const std::string& tag);
std::string pack(const std::vector<Row>& rows);
std::vector<Row> unpack(const std::string& packed);
std::string headline(const std::vector<Row>& rows);
// TRAFFIC_NEWS_MARQUEE: up to maxItems official headlines (newest first),
// RS-separated, each status-prefixed and capped for a one-line ticker.
std::string marquee(const std::vector<Row>& rows, int maxItems);
std::string fullText(const std::vector<Row>& rows);
int refreshThrottleMs();

} }  // namespace hketa::trafficnews
