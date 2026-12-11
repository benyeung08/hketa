# HKIA_FLIGHTS_NATIVE — pure C++17 decision layer + JNI bridge.
# AGP 9.5.3 default NDK is 28.2.13676358 (official AGP 9.5 release notes).
cmake_minimum_required(VERSION 3.22.1)
project(hketa_flights LANGUAGES CXX)

# ANDROID_15_16KB_PAGE_SIZE — Android 15 (API 35) 起 64-bit 裝置可以用
# 16 KB memory page；ELF 若仍以 4 KB max-page-size 對齊，libhketa.so /
# libhkflights.so / libhketa_vulkan.so 會喺 16 KB 內核上 dlopen 失敗，
# 直接拖垮冷啟動同 Vulkan/GLES fallback。NDK 28.2 嘅 lld 支援
# -z max-page-size=16384；顯式固定，唔靠工具鏈默認，覆蓋全部 SHARED lib。
# API 24–34 (4 KB) 裝置一樣兼容（16 KB 對齊 ELF 可喺 4 KB 內核載入）。
if(ANDROID)
    # ANDROID_15_16KB_COMMON_PAGE — 只設 max-page-size 時 lld 仍可能用
    # 4 KB common page 排 LOAD segment，zipalign -c -P 16 / llvm-objdump -p
    # 會報「APK does not support 16 KB devices」。兩個 flag 一齊固定，
    # 覆蓋 hkflights / hketa / hketa_vulkan 三個 SHARED lib；
    # API 24–34 (4 KB kernel) 一樣可向後載入。
    set(CMAKE_SHARED_LINKER_FLAGS
        "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384")
endif()

add_library(hkflights SHARED
        hk_flights.cpp
        hk_flights_jni.cpp)

target_compile_features(hkflights PRIVATE cxx_std_17)
target_compile_options(hkflights PRIVATE -fvisibility=hidden -Wall -Wextra)
target_include_directories(hkflights PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# No third-party JSON / HTTP / TLS dependency: the decision layer is pure C++
# and the transport layer calls the Android framework TLS stack directly
# via JNI reflection (hketa_transport_framework.cpp); 0 app-authored .java.
find_library(android-log log)
target_link_libraries(hkflights ${android-log})

# HKETA_NATIVE: unified registry / dispatch layer for ALL 23 api/ classes.
# It links batch0 (flights), batch1 (crossing/snapshots) and batch2 (all
# remaining classes) + batch3 (platform layer). ZERO PENDING: 23 COMPLETE.
# BATCH 4: the DEFAULT backend is hketa_transport_framework.cpp — C++ calls
# the Android framework TLS stack DIRECTLY through JNI reflection. There is
# NO app-authored .java file in the transport path and no extra native dep.
# -DHKETA_PURE_CPP=ON switches to OpenSSL for a literally 0-Java-runtime
# transport (CI must supply OpenSSL for the 4 ABIs).
option(HKETA_PURE_CPP "Use OpenSSL TLS; 0 Java runtime transport" OFF)

add_library(hketa SHARED
        hketa_perf.cpp
        hketa_native.cpp
        hketa_native_jni.cpp
        hketa_batch1.cpp
        hketa_batch2.cpp
        hketa_batch3.cpp
        hk_flights.cpp
        hketa_api_folder.cpp
        hketa_traffic_news.cpp
        hketa_symbols.cpp
        hketa_chat.cpp
        hketa_gmb_nearby.cpp
        ../java/hk/eta/app/api/AppUpdate.cpp
        ../java/hk/eta/app/api/AuditFixes.cpp
        ../java/hk/eta/app/api/CircularRoutes.cpp
        ../java/hk/eta/app/api/CrossingWait.cpp
        ../java/hk/eta/app/api/EtaModels.cpp
        ../java/hk/eta/app/api/EtaRepository.cpp
        ../java/hk/eta/app/api/GeoStops.cpp
        ../java/hk/eta/app/api/GithubInstallStats.cpp
        ../java/hk/eta/app/api/GmbCircularEta.cpp
        ../java/hk/eta/app/api/GovServiceHours.cpp
        ../java/hk/eta/app/api/HkFlightsNative.cpp
        ../java/hk/eta/app/api/HketaCodec.cpp
        ../java/hk/eta/app/api/HketaNative.cpp
        ../java/hk/eta/app/api/HttpJson.cpp
        ../java/hk/eta/app/api/JointRoutes.cpp
        ../java/hk/eta/app/api/L10n.cpp
        ../java/hk/eta/app/api/LocalServiceHours.cpp
        ../java/hk/eta/app/api/LoopTermini.cpp
        ../java/hk/eta/app/api/MtrCatalog.cpp
        ../java/hk/eta/app/api/PredictedArrivals.cpp
        ../java/hk/eta/app/api/RouteDataStore.cpp
        ../java/hk/eta/app/api/RouteFares.cpp
        ../java/hk/eta/app/api/RouteSearch.cpp
        ../java/hk/eta/app/api/TimeUtils.cpp
        ../java/hk/eta/app/api/TrafficSnapshots.cpp
        hketa_refresh.cpp
        hketa_refresh_policy.cpp)

if(HKETA_PURE_CPP)
    find_package(OpenSSL REQUIRED)
    target_sources(hketa PRIVATE hketa_transport_openssl.cpp)
    target_compile_definitions(hketa PRIVATE HKETA_PURE_CPP=1)
    target_link_libraries(hketa OpenSSL::SSL OpenSSL::Crypto)
else()
    target_sources(hketa PRIVATE hketa_transport_framework.cpp)
endif()
target_compile_features(hketa PRIVATE cxx_std_17)
target_compile_options(hketa PRIVATE -fvisibility=hidden -Wall -Wextra)
target_include_directories(hketa PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../java/hk/eta/app/api)
target_link_libraries(hketa ${android-log})

# BATCH 6: api/ folder is C++ ONLY — 25 .cpp replace 25 .kt.

# TRAFFIC_NEWS_TICKER: TD Special Traffic News decision layer (C++17).

# VULKAN_FIRST — 用户改口：有 Vulkan 直接用；無 Vulkan 先用 Android OpenGL ES。
# 呢個 SHARED library 由 android.app.NativeActivity 直接 dlopen，
# 唔經任何 app-authored Java/Kotlin；Vulkan WSI 只認 VK_KHR_android_surface，
# 後備路徑用 EGL + GLESv2（兩條都係 Android 平台，其他平台 WSI 仍拒）。
# 桌面／CI 無 NDK 時 hketa_vulkan_android.cpp 係空 TU，
# 決策層由 hketa_vulkan_test.cpp 用 g++ -Werror 真跑。
add_library(hketa_vulkan SHARED
        hketa_vulkan.cpp
        hketa_vulkan_android.cpp)
target_compile_features(hketa_vulkan PRIVATE cxx_std_17)
target_compile_options(hketa_vulkan PRIVATE -fvisibility=hidden -Wall -Wextra)
target_include_directories(hketa_vulkan PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
if(ANDROID)
    find_library(vulkan-lib vulkan)
    find_library(egl-lib EGL)
    find_library(gles-lib GLESv2)
    target_link_libraries(hketa_vulkan ${vulkan-lib} ${egl-lib} ${gles-lib}
            ${android-log} android)
    target_compile_definitions(hketa_vulkan PRIVATE HKETA_VULKAN_FIRST=1)
endif()
