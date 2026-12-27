#pragma once
// HKETA_NATIVE BATCH 2 — the FINAL migration wave.
// Every remaining api/ class routes its decisions through here.
//
// States are honest:
//   COMPLETE = every public static decision runs in C++17 (Java is a thin delegate)
//   ADAPTER  = C++ owns validation / URL build / parse / format / label decisions;
//              Java retains ONLY platform transport (HttpURLConnection, File,
//              Context, SharedPreferences, AtomicBoolean). No native TLS/Context.
// There is NO "PENDING" state in batch 2: invoke() never returns a fallback
// marker; every (class, method) has a real C++ handler.
#include <string>
#include <vector>

namespace hketa {
namespace batch2 {

constexpr char RS = '\x1e';
constexpr char US = '\x1f';

std::vector<std::string> split(const std::string& s, char sep);
std::string join(const std::vector<std::string>& xs, char sep);
std::string trim(const std::string& s);
std::string lower(std::string s);
bool parseInt(const std::string& s, int& out);
bool parseLong(const std::string& s, long long& out);
bool yes(const std::string& s);

/** "COMPLETE" / "ADAPTER" / "UNKNOWN" for one api/ class. */
std::string state(const std::string& cls);
/** Unified dispatch: EVERY class has a real handler, never a PENDING marker. */
std::string invoke(const std::string& cls, const std::string& method,
                   const std::vector<std::string>& a);
int classCount();
int completeCount();
int adapterCount();
int pendingCount();      // always 0 in batch 2
int handlerCount();      // total (class, method) handlers registered
std::string statusJson();

}  // namespace batch2
}  // namespace hketa
