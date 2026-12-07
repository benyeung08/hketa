#include "hketa_batch2.h"
#include <iostream>
#include <string>
static int n=0;
static void ok(bool c,const std::string& m){++n;if(!c){std::cerr<<"FAIL: "<<m<<"\n";std::exit(1);}}
int main(){
    using namespace hketa::batch2;
    ok(classCount()==20,"20 batch2 classes");
    ok(pendingCount()==0,"ZERO PENDING");
    ok(completeCount()==9,"9 COMPLETE in batch2 (plus 3 from batch0/1 = 12)");
    ok(adapterCount()==11,"11 ADAPTER");
    ok(handlerCount()>=170,"handler registry populated");
    ok(state("TimeUtils")=="COMPLETE","TimeUtils COMPLETE");
    ok(state("HttpJson")=="ADAPTER","HttpJson ADAPTER");
    ok(state("NoSuch")=="UNKNOWN","unknown class");
    ok(statusJson().find("\"pending\":0")!=std::string::npos,"statusJson pending 0");
    ok(statusJson().find("HKETA_NATIVE/2")!=std::string::npos,"schema v2");
    // real C++ decisions, not markers
    ok(invoke("TimeUtils","hhmm",{"1796486400000"})=="00:00","TimeUtils.hhmm");
    ok(invoke("TimeUtils","parseHkIso",{"2026-12-05T08:35:00+08:00"})!="0","TimeUtils.parseHkIso");
    ok(invoke("AuditFixes","shouldSkip",{"-1"})=="1","AuditFixes.shouldSkip");
    ok(invoke("L10n","t2sSize",{"en"})=="501","L10n.t2sSize=501");
    ok(invoke("RouteFares","formatPrice",{"20.6"})=="$20.6","RouteFares.formatPrice");
    ok(invoke("CircularRoutes","displayTitle",{"KMB","12","循環線"}).find("12 往")==0,
       "CircularRoutes.displayTitle");
    ok(invoke("AppUpdate","humanSize",{"0"})=="大小未知","AppUpdate.humanSize");
    ok(invoke("JointRoutes","displayCompany",{std::string("KMB")+char(0x1f)+"CTB","X"})=="JOINT","JointRoutes.displayCompany");
    ok(invoke("NoSuch","x",{}).empty(),"unknown class returns empty, not a fake marker");
    std::cout<<"hketa_batch2_test OK: "<<n<<" assertions\n";
}
