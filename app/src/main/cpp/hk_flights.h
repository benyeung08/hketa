#pragma once
// HKIA_FLIGHTS_NATIVE — C++17 decision layer for the Airport Authority Hong
// Kong "Flight Information" open data (DATA.GOV.HK aahk-team1-flight-info).
//
// FLIGHT_NATIVE_CPP: this file is PURE C++ — zero Android, zero JNI, zero IO,
// zero reflection, zero third-party JSON library. It can be compiled and
// tested offline with any C++17 compiler (g++/clang). The JNI bridge lives in
// hk_flights_jni.cpp; the actual HTTPS transfer stays in Kotlin's HttpJson.
//
// Honest scope: the official dataset is HISTORICAL (updated daily to the
// previous calendar day). We never present it as realtime, never invent a
// flight, and never fill an unreported field with a placeholder.

#include <cstdint>
#include <string>
#include <vector>

namespace hkflights {

inline constexpr int kMaxDaysBack = 90;

extern const char* const kBase;
extern const char* const kDataset;
extern const char* const kDataspec;
extern const char* const kLiveArrivals;
extern const char* const kLiveDepartures;
extern const char* const kHistoricalNote;

/** One official flight record. All strings are verbatim official values. */
struct Row {
    std::string time, place, status, statusCode;
    std::string terminal, aisle, gate, baggage, hall, stand;
    std::vector<std::string> flights;

    bool matches(const std::string& query) const;
    std::string line1() const;
    std::string line2() const;
    std::string line3() const;

    /** l1 US l2 US l3 US haystack — haystack is for native filtering only. */
    std::string pack() const;
};

/** Four-state app tag -> one of the three official `lang` values. */
std::string langForTag(const std::string& tag);
bool validLang(const std::string& lang);
/** Strict YYYY-MM-DD (range-checked), so no arbitrary query can be injected. */
bool validDate(const std::string& date);
/** Whitelist-only URL builder; returns "" when any parameter is invalid. */
std::string endpoint(const std::string& date, bool arrival, bool cargo,
                     const std::string& lang);
std::string liveWebUrl(bool arrival);
/** Asia/Hong_Kong (UTC+8, no DST) "N days back", independent of device TZ. */
std::string dateBack(std::int64_t nowMs, int daysBack);

/** Tolerant parse of official JSON (DataSpec Title Case + lowercase aliases). */
std::vector<Row> parseRows(const std::string& json);
/** Packed rows, ready to cross JNI as String[]. */
std::vector<std::string> parse(const std::string& json);
/** Local-only filter over packed rows; preserves official order, adds nothing. */
std::vector<std::string> filter(const std::vector<std::string>& rows,
                                const std::string& query);

}  // namespace hkflights
