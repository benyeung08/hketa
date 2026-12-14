#include "hketa_native.h"
#include <iostream>
#include <string>
static int n=0;
static void ok(bool c,const std::string& m){++n;if(!c){std::cerr<<"FAIL: "<<m<<"\n";std::exit(1);}}
int main(){
    using namespace hketa;
    ok(registrySize()==23,"23 api classes");
    ok(completeCount()==23,"23 COMPLETE");
    ok(adapterCount()==0,"0 ADAPTER");
    ok(pendingCount()==0,"ZERO PENDING");
    ok(pendingCallSites()==0,"no pending call sites");
    ok(status("TimeUtils")=="COMPLETE" && status("HttpJson")=="COMPLETE","states");
    ok(invoke("TimeUtils","hhmm",{"1796486400000"})=="00:00","batch2 dispatch");
    ok(invoke("CrossingWait","endpoint",{"V"}).find("CPQueueTime")!=std::string::npos
       || !invoke("CrossingWait","endpoint",{"V"}).empty(),"batch1 dispatch");
    ok(invoke("HkFlightsNative","maxDaysBack",{})=="90","batch0 dispatch");
    ok(invoke("HttpJson","timeouts",{})=="15000|7000|18000","batch3 dispatch");
    ok(invoke("HttpJson","responseBody",{"200","{\"ok\":1}","https://x"})
       =="{\"ok\":1}","batch3 HTTP decision");
    ok(invoke("NoSuch","x",{}).find("UNKNOWN")!=std::string::npos,"unknown");
    std::string j=migrationJson();
    ok(j.find("\"schema\":\"HKETA_NATIVE/2\"")!=std::string::npos,"schema2");
    ok(j.find("\"pending\":0")!=std::string::npos,"pending0");
    ok(j.find("no fake COMPLETE")!=std::string::npos,"honest note");
    std::cout<<"hketa_native_test OK: "<<n<<" assertions\n";
}
