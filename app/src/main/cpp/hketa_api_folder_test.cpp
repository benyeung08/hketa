#include <cstdio>
#include <cstring>
#include <string>
#include <set>
extern "C" int hketa_api_folder_count();
extern "C" const char* hketa_api_folder_class(int);
extern "C" int hketa_api_folder_all_cpp();
int main() {
    int n = hketa_api_folder_count();
    if (n != 25) { std::printf("FAIL count=%d\n", n); return 1; }
    std::set<std::string> seen;
    for (int i = 0; i < n; ++i) {
        const char* c = hketa_api_folder_class(i);
        if (!*c || !seen.insert(c).second) { std::printf("FAIL dup/empty %d\n", i); return 1; }
    }
    if (!hketa_api_folder_all_cpp()) { std::puts("FAIL backend"); return 1; }
    std::printf("hketa_api_folder_test OK: 25 C++ modules, 0 .kt, all COMPLETE\n");
    return 0;
}
