// Desktop differential-test CLI: routes through the SAME unified hketa::invoke
// used by the Android JNI bridge. Hex-encoded args avoid locale/UTF-8 issues.
#include "hketa_native.h"
#include <iostream>
#include <string>
#include <vector>
static std::string unhex(const std::string& h) {
    std::string o;
    auto v=[](char c){ return c>='0'&&c<='9'?c-'0':(c>='a'&&c<='f'?c-'a'+10:c-'A'+10); };
    for(size_t i=0;i+1<h.size();i+=2) o+=static_cast<char>((v(h[i])<<4)|v(h[i+1]));
    return o;
}
static std::string hex(const std::string& s) {
    static const char* D="0123456789abcdef"; std::string o; o.reserve(s.size()*2);
    for(unsigned char c:s){o+=D[c>>4];o+=D[c&15];} return o;
}
int main(int argc,char**argv){
    if(argc<3) return 2;
    std::vector<std::string> a;
    for(int i=3;i<argc;++i) a.push_back(unhex(argv[i]));
    std::string cls=unhex(argv[1]), m=unhex(argv[2]);
    std::string r;
    if(m=="status") r=hketa::status(cls);
    else if(m=="migrationJson") r=hketa::migrationJson();
    else r=hketa::invoke(cls,m,a);
    std::cout<<hex(r); return 0;
}
