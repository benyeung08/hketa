#include "hketa_batch3.h"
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
    ok(invoke("HttpJson","responseBody",{"200","{\"ok\":1}","https://x"})=="{\"ok\":1}","2xx pass");
    ok(invoke("HttpJson","responseBody",{"403","<html>WAF",
        "https://x"}).find("HTTP 403")!=std::string::npos,"403 error");
    ok(invoke("HttpJson","responseBody",{"200","<html>fake","https://x"})
       .find("HTML 200")!=std::string::npos,"HTML 200 rejected");
    ok(invoke("HttpJson","responseBody",{"500",std::string(9000,'x'),"https://x"}).size()<300,
       "8KB error cap");
    ok(invoke("HttpJson","readAll",{std::string(9000,'x'),"8192"}).size()==8192,"readAll cap");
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
    std::string body=invoke("HttpJson","getFirst",{"https://data.gov.hk/a"});
    ok(body=="{\"ok\":2}","UA failover app->browser");
    ok(seen.size()==2,"two attempts");
    ok(seen[0].accept=="application/json, text/plain, */*","accept header");
    ok(seen[0].timeoutMs==15000,"default timeout");
    ok(invoke("HttpJson","getFirstFast",{"https://x"}).find("HTTP 403")==std::string::npos
       || invoke("HttpJson","getFirstFast",{"https://x"})=="{\"ok\":2}","CTB fast timeout path");
    seen.clear();
    setTransport([&](const HttpRequest& r)->HttpResponse{
        seen.push_back(r); HttpResponse o; o.ok=true; o.code=422; o.body="bad param"; return o;
    });
    ok(invoke("HttpJson","getFirst",{std::string("https://a")+char(0x1e)+"https://b"})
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
    std::cout<<"hketa_batch3_test OK: "<<n<<" assertions\n";
}
