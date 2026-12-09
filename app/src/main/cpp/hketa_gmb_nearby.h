// GMB_NEARBY — 專線小巴「定位附近路線」嘅純 C++17 決策層。
//
// 2026-12-09 審計：舊 GeoStops.gmbStops() 用 data.etagmb.gov.hk/stop
// （bulk）拎全量站，實打 **404**，所以 GMB 從來冇任何帶座標嘅站入到
// nearby → 定位附近路線永遠冇小巴。呢個模組還原真正可用嘅官方來源：
//
//   * static.data.gov.hk/td/routes-fares-xml/STOP_GMB.xml
//       4,777 個 <STOP>，含 HK1980 方格網 X/Y（Easting/Northing）
//   * RSTOP_GMB.xml / ROUTE_GMB.xml
//       站名（繁／簡／英）＋路線號，離線烘焙成 assets/gmb_stops_geo.txt
//   * HK80 → WGS84：香港測繪處官方反橫軸墨卡托 + 基準平移
//       (φ0=22.3121333333333°, λ0=114.178555555556°, k0=1,
//        FE=836694.05, FN=819069.8, International 1924 橢球；
//        WGS84 lat = HK80 lat − 5.5″, WGS84 lng = HK80 lng + 8.8″)
//       對 /stop/{stop_id} 官方 WGS84 實測誤差 < 1 m。
//   * data.etagmb.gov.hk/eta/stop/{stop_id}
//       一個請求拎晒該小巴站全部路線嘅 ETA（實打 200）。
//
// 零 Android／JNI／第三方 JSON 依賴，全部可由 g++ -Werror 真跑。
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace hketa {
namespace gmb_nearby {

struct Stop {
    std::string id;
    std::string tc;
    std::string sc;
    std::string en;
    std::string codes;
    double lat = 0.0;
    double lng = 0.0;
};

constexpr char US = '\x1f';
constexpr char RS = '\x1e';

/** 官方 HK1980 方格網 → WGS84（誤差 < 1 m，見 harness 實測對照）。 */
std::pair<double, double> hk80ToWgs84(double easting, double northing);

/** Haversine，單位米。 */
double distanceMeters(double lat1, double lng1, double lat2, double lng2);

/** 解析逐行 US 分隔嘅精簡目錄；跳過 '#' 註解同空行。 */
std::vector<Stop> parseCatalog(const std::string& text);

/** 解析官方 STOP_GMB.xml：回傳 (stopId, (E, N))。 */
std::vector<std::pair<std::string, std::pair<double, double>>>
parseStopXml(const std::string& xml);

/** 用新鮮官方 X/Y 更新既有目錄座標；保留既有站名／路線號，唔捏造新站。 */
std::vector<Stop> mergeCatalog(const std::vector<Stop>& base,
                               const std::string& stopXml);

/** 依語言揀站名：zh-Hans→sc、en→en，其餘→tc。 */
std::string nameFor(const Stop& s, const std::string& lang);

/**
 * 附近小巴站：半徑過濾 → 距離升序 → 去重合併 → 最多 maxStops 個。
 * 回傳 RS 串起嘅 NearStop packed（7 格）：
 *   company US stopId US name US ref US note US lat US lng
 */
std::string nearby(double lat, double lng, int radiusMeters, int maxStops,
                   const std::string& catalogText, const std::string& lang);

/** 低 RAM 直板慳 API，大屏／平板容許多少少；clamp 8..24。 */
int budget(int memoryClassMb, bool largeScreen);

std::string etaUrl(const std::string& stopId);
std::string stopRouteUrl(const std::string& stopId);
std::string stopUrl(const std::string& stopId);
std::string status();

bool handles(const std::string& method);
std::string invoke(const std::string& method,
                   const std::vector<std::string>& args);

}  // namespace gmb_nearby
}  // namespace hketa
