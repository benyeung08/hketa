#include "hketa_batch3.h"
#include "hketa_refresh.h"
#include <iostream>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
static int n=0;
static void ok(bool c,const std::string& m){++n;if(!c){std::cerr<<"FAIL: "<<m<<"\n";std::exit(1);}}
int main(){
    using namespace hketa::batch3;
    // ---- SHA-256 (real vectors, replaces java.security.MessageDigest) ----
    ok(sha256Hex("abc")=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad","sha256 abc");
    ok(sha256Hex("")=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855","sha256 empty");
    ok(sha256Hex("hketa")!=sha256Hex("hketa "),"sha256 differs");
    // ---- JSON reader (replaces org.json for the native data path) ----
    ok(jsonGet("{\"tag_name\":\"v1.0.5\",\"prerelease\":false}","tag_name")=="v1.0.5","json string");
    ok(jsonGet("{\"count\":1234}","count")=="1234","json number");
    ok(jsonGet("{\"x\":null}","x").empty(),"json null");
    ok(invoke("HttpJson","responseBody",{"200","{\"ok\":1}","https://www.td.gov.hk/x"})=="{\"ok\":1}","2xx pass");
    ok(invoke("HttpJson","responseBody",{"403","<html>WAF",
        "https://www.td.gov.hk/x"}).find("HTTP 403")!=std::string::npos,"403 error");
    ok(invoke("HttpJson","responseBody",{"200","<html>fake","https://www.td.gov.hk/x"})
       .find("HTML 200")!=std::string::npos,"HTML 200 rejected");
    ok(invoke("HttpJson","responseBody",{"500",std::string(9000,'x'),"https://www.td.gov.hk/x"}).size()<300,
       "8KB error cap");
    ok(invoke("HttpJson","readAll",{std::string(9000,'x'),"8192"}).size()==8192,"readAll cap");
    // REAL_API_XML_FIX — 2026-12-08 實打四個官方 XML 端點全部 200 + "<?xml"。
    const std::string v2 = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<list xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"><news/></list>";
    const std::string v1 = "<?xml version='1.0' encoding='utf-8'?>\n<body xmlns:xsi='http://www.w3.org/2001/XMLSchema-instance'><message/></body>";
    const std::string fares = "<?xml version=\"1.0\"?><dataroot><ROUTE><FULL_FARE>12.5</FULL_FARE></ROUTE></dataroot>";
    ok(invoke("HttpJson","responseBody",{"200",v2,"https://www.td.gov.hk/tc/special_news/trafficnews.xml"})==v2,
       "XML1 TD 2nd-edition official XML passthrough (was wrongly HTML 200)");
    ok(invoke("HttpJson","responseBody",{"200",v1,"https://resource.data.one.gov.hk/td/tc/specialtrafficnews.xml"})==v1,
       "XML2 DATA.GOV.HK 1st-edition <body> XML passthrough");
    ok(invoke("HttpJson","responseBody",{"200",fares,"https://static.data.gov.hk/td/routes-fares-xml/ROUTE_BUS.xml"})==fares,
       "XML3 official ROUTE_BUS.xml fares passthrough");
    ok(invoke("HttpJson","responseBody",{"200","<HTML><head>WAF</head><body>Blocked</body></HTML>","https://www.td.gov.hk/x"})
       .find("HTML 200")!=std::string::npos,"XML4 real HTML WAF page still rejected");
    ok(invoke("HttpJson","responseBody",{"200","<!DOCTYPE html><html>login</html>","https://www.td.gov.hk/x"})
       .find("HTML 200")!=std::string::npos,"XML5 captive-portal DOCTYPE rejected");
    ok(invoke("HttpJson","responseBody",{"200","{\"generated_timestamp\":\"2026-12-08\"}","https://www.td.gov.hk/x"})
       =="{\"generated_timestamp\":\"2026-12-08\"}","XML6 JSON unchanged");
    ok(invoke("HttpJson","xmlTimeout",{}) =="7000","XML7 getXml shorter timeout decision");
    // ---- CSV ----
    auto t=csvTable("a,b,c\n1,\"x,y\",3\n");
    ok(t.size()==2 && t[1][1]=="x,y","csv quoted comma");
    // ---- files + state (replaces Context / File / SharedPreferences / AtomicBoolean) ----
    char dir[]="/tmp/hketa_b3_XXXXXX";
    ok(mkdtemp(dir)!=nullptr,"mkdtemp");
    setFilesRoot(dir);
    ok(invoke("RouteDataStore","init",{})=="1","rds init");
    ok(invoke("RouteDataStore","readText",{"nope.txt"})=="@NULL@","missing file null");
    ok(invoke("RouteDataStore","readJson",{"route_data/nope.json"})=="@NULL@","missing json null");
    ok(invoke("HttpJson","timeouts",{})=="15000|7000|18000","timeout policy");
    ok(invoke("RouteDataStore","officialFaresFile",{}).find("official_fares_live.txt")!=std::string::npos,
       "fares path");
    ok(invoke("RouteDataStore","serviceHoursDir",{}).find("service_hours")!=std::string::npos,
       "service hours path");
    ok(invoke("RouteDataStore","setBusy",{"1"})=="1" && invoke("RouteDataStore","refreshBusy",{})=="1",
       "atomic busy flag");
    ok(invoke("RouteDataStore","setBusy",{"0"})=="1" && invoke("RouteDataStore","refreshBusy",{})=="0",
       "atomic clear");
    ok(invoke("RouteDataStore","cacheStop",{"a","b","c"})=="1","cacheStop");
    ok(invoke("RouteDataStore","clear",{})=="1" && invoke("RouteDataStore","refreshBusy",{})=="0",
       "clear resets flags");
    // ---- HTTP decision layer with injected fake transport ----
    std::vector<HttpRequest> seen;
    setTransport([&](const HttpRequest& r)->HttpResponse{
        seen.push_back(r);
        HttpResponse o; o.ok=true;
        if(r.userAgent.find("Mozilla")!=std::string::npos){o.code=200;o.body="{\"ok\":2}";return o;}
        o.code=403; o.body="<html>blocked"; return o;
    });
    std::string body=invoke("HttpJson","getFirst",{"https://static.data.gov.hk/a"});
    ok(body=="{\"ok\":2}","UA failover app->browser");
    ok(seen.size()==2,"two attempts");
    ok(seen[0].accept=="application/json, text/plain, */*","accept header");
    ok(seen[0].timeoutMs==15000,"default timeout");
    ok(invoke("HttpJson","getFirstFast",{"https://www.td.gov.hk/x"}).find("HTTP 403")==std::string::npos
       || invoke("HttpJson","getFirstFast",{"https://www.td.gov.hk/x"})=="{\"ok\":2}","CTB fast timeout path");
    seen.clear();
    setTransport([&](const HttpRequest& r)->HttpResponse{
        seen.push_back(r); HttpResponse o; o.ok=true; o.code=422; o.body="bad param"; return o;
    });
    ok(invoke("HttpJson","getFirst",{std::string("https://data.etabus.gov.hk/a")+char(0x1e)+"https://rt.data.gov.hk/b"})
       .find("HTTP 422")!=std::string::npos,"422 reported");
    ok(seen.size()==2,"422 skips browser UA, 1 attempt per URL");
    // ---- per-class handlers registered ----
    const std::vector<std::pair<std::string,std::string>> hs={
      {"HttpJson","get"},{"HttpJson","getFirst"},{"HttpJson","postJson"},{"HttpJson","getGitHub"},
      {"AppUpdate","sha256Hex"},{"AppUpdate","latest"},{"AppUpdate","download"},
      {"EtaRepository","clearCaches"},{"GeoStops","all"},{"GithubInstallStats","parseReleases"},
      {"GmbCircularEta","sortByMillis"},{"LocalServiceHours","lookup"},
      {"MtrCatalog","heavyRailStations"},{"RouteDataStore","readText"},
      {"RouteSearch","destFor"},{"EtaModels","packEtaItem"}};
    for(auto& h:hs) ok(handles(h.first,h.second),"handles "+h.first+"."+h.second);
    ok(statusJson().find("HKETA_NATIVE/3")!=std::string::npos,"schema v3");
    ok(statusJson().find("\"javaDecisions\":0")!=std::string::npos,"zero java decisions");
    // APK_INTEGRITY_FIX_20261209 — downloadVerified 而家真校 size + sha256
    const std::string sha = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    const std::string bad = "0000000000000000000000000000000000000000000000000000000000000000";
    ok(invoke("AppUpdate","apkVerdict",{"1234",sha,"","0"})=="NO_DIGEST",
       "apkVerdict: no digest -> honest NO_DIGEST (legacy Release)");
    ok(invoke("AppUpdate","apkVerdict",{"1234",sha,"", "1234"})=="NO_DIGEST",
       "apkVerdict: size matches but no digest");
    ok(invoke("AppUpdate","apkVerdict",{"1234",sha,sha,"1234"})=="OK",
       "apkVerdict: size + sha256 both match -> OK");
    ok(invoke("AppUpdate","apkVerdict",{"999",sha,sha,"1234"})=="SIZE",
       "apkVerdict: Release size mismatch -> reject BEFORE write");
    ok(invoke("AppUpdate","apkVerdict",{"1234",sha,bad,"1234"})=="SHA",
       "apkVerdict: sha256 mismatch -> reject BEFORE write");
    ok(invoke("AppUpdate","apkVerdict",{"1234",sha,"XYZ","1234"})=="NO_DIGEST",
       "apkVerdict: malformed digest is not silently treated as valid");
    // ---- APP_PRIVATE_STORE_20261209: 全部官方原件落盤 + 逐份讀返 ----
    ok(hketa::refresh::storeRootKind()==std::string("APP_PRIVATE_INTERNAL"),
       "store root is app-private internal");
    ok(hketa::refresh::isAppPrivateRel("route_data/ROUTE_BUS.xml"),
       "private route_data accepted");
    ok(!hketa::refresh::isAppPrivateRel("/etc/passwd"), "absolute path rejected");
    ok(!hketa::refresh::isAppPrivateRel("route_data/../../etc/passwd"),
       "traversal rejected");
    ok(!hketa::refresh::isAppPrivateRel("external/x.json"),
       "external storage rejected");
    ok(hketa::refresh::officialArtifacts().size()==18,
       "18 official artifacts enumerated");
    const std::string mj = hketa::refresh::manifestJson(
        1LL, {{"route_data/ROUTE_BUS.xml", 42, "deadbeef"}});
    ok(mj.find("HKETA_OFFICIAL_STORE/1")!=std::string::npos &&
       mj.find("\"presentCount\":1")!=std::string::npos &&
       mj.find("\"totalBytes\":42")!=std::string::npos &&
       mj.find("\"present\":true")!=std::string::npos &&
       mj.find("\"present\":false")!=std::string::npos,
       "manifestJson honest present/missing + bytes");
    ok(handles("RouteDataStore","officialStore") &&
       handles("RouteDataStore","officialStoreRead"),
       "officialStore methods registered in handles()");
    setTransport([](const HttpRequest& r)->HttpResponse{
        HttpResponse o; o.ok=true; o.code=200;
        if (r.url.find(".xml")!=std::string::npos ||
            r.accept.find("xml")!=std::string::npos)
            o.body="<?xml version=\"1.0\"?><dataroot><ROUTE ROUTE_NAME=\"1A\" FULL_FARE=\"12.5\"/></dataroot>";
        else
            o.body="{\"generated_timestamp\":\"2026-12-09\",\"data\":[]}";
        return o;
    });
    invoke("RouteDataStore","refresh",{});
    ok(invoke("RouteDataStore","officialStoreRead",{"route_data/ROUTE_BUS.xml"})
         .find("<?xml")!=std::string::npos, "ROUTE_BUS.xml original persisted");
    ok(invoke("RouteDataStore","officialStoreRead",{"route_data/ROUTE_GMB.xml"})
         .find("<?xml")!=std::string::npos, "ROUTE_GMB.xml original persisted");
    const std::string stopXml = invoke("RouteDataStore","officialStoreRead",
                                        {"route_data/STOP_GMB.xml"});
    ok(stopXml!="@NULL@" && !stopXml.empty(),
       "STOP_GMB.xml original persisted and readable");
    ok(invoke("RouteDataStore","officialStoreRead",{"route_data/meta.json"})
         .find("updatedAt")!=std::string::npos, "meta.json written where lastUpdated reads");
    const std::string man = invoke("RouteDataStore","officialStoreRead",
                                   {"route_data/official_catalog_manifest.json"});
    ok(man.find("HKETA_OFFICIAL_STORE/1")!=std::string::npos &&
       man.find("APP_PRIVATE_INTERNAL")!=std::string::npos &&
       man.find("sha256")!=std::string::npos,
       "manifest readable with sha256 per artifact");
    const std::string st = invoke("RouteDataStore","officialStore",{});
    const char SEP='\x1f';
    const size_t p0=st.find(SEP), pLast=st.rfind(SEP);
    ok(p0!=std::string::npos && pLast!=std::string::npos && pLast>p0,
       "officialStore 5-field packed");
    ok(std::stoi(st.substr(0,p0))>=8, "officialStore really read >=8 artifacts");
    ok(st.substr(p0+1,pLast-p0-1).find("APP_PRIVATE_INTERNAL")!=std::string::npos,
       "officialStore reports private root");
    ok(st.substr(pLast+1)=="1", "officialStore reports manifest present");
    ok(invoke("RouteDataStore","officialStoreRead",{"/etc/passwd"})=="@NULL@",
       "officialStoreRead blocks absolute");
    ok(invoke("RouteDataStore","officialStoreRead",{"route_data/../x"})=="@NULL@",
       "officialStoreRead blocks traversal");
    ok(invoke("RouteDataStore","officialStoreRead",{"external/x"})=="@NULL@",
       "officialStoreRead blocks external");
    // ---- G. SECURITY_HOST_DIGIT_FIX_20261215：白名單同 isSafeUrl 唔准自相矛盾 ----
    // 直接調 hketa_batch3.h 導出嘅 isSafeUrl()，真编真跑，唔係文本 needle。
    const std::vector<std::string> kOfficial = {
        "data.etabus.gov.hk", "rt.data.gov.hk", "data.etagmb.gov.hk",
        "opendata.mtr.com.hk", "static.data.gov.hk", "resource.data.one.gov.hk",
        "www.td.gov.hk", "tdcctv.data.one.gov.hk",
        "secure1.info.gov.hk", "www.immd.gov.hk",
        "api.github.com", "github.com", "objects.githubusercontent.com",
        "www.hongkongairport.com", "flightinfo-rest.hongkongairport.com"
    };
    for (const auto& host : kOfficial) {
        ok(isSafeUrl("https://" + host + "/x"),
           "G1 official host accepted: " + host);
    }
    ok(isSafeUrl("https://secure1.info.gov.hk/immd/mobileapps/2bb9ae17/data/CPQueueTimeV.json"),
       "G2 real crossing-wait V endpoint accepted");
    ok(isSafeUrl("https://secure1.info.gov.hk/immd/mobileapps/2bb9ae17/data/CPQueueTimeR.json"),
       "G3 real crossing-wait R endpoint accepted");
    // IP literal / 全數字 host 仍然要擋，唔好為咗修好而放寬
    ok(!isSafeUrl("https://127.0.0.1/x"), "G4 IPv4 loopback rejected");
    ok(!isSafeUrl("https://192.168.1.1/x"), "G5 IPv4 private rejected");
    ok(!isSafeUrl("https://2130706433/x"), "G6 all-digit host rejected");
    ok(!isSafeUrl("https://10.0.0.1:8080/x"), "G7 IPv4 with port rejected");
    // 其餘既有防線唔准退化
    ok(!isSafeUrl("https://user@www.td.gov.hk/x"), "G8 userinfo still rejected");
    ok(!isSafeUrl("http://www.td.gov.hk/x"), "G9 cleartext still rejected");
    ok(!isSafeUrl("https://evil.example/x"), "G10 foreign host still rejected");
    ok(!isSafeUrl("https://secure1.info.gov.hk.evil.example/x"),
       "G11 suffix-spoof host still rejected");
    ok(!isSafeUrl(""), "G12 empty url rejected");

    std::cout<<"hketa_batch3_test OK: "<<n<<" assertions\n";
}
