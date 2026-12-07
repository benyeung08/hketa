# HKIA_FLIGHTS_NATIVE — pure C++17 decision layer + JNI bridge.
# AGP 9.5.3 default NDK is 28.2.13676358 (official AGP 9.5 release notes).
cmake_minimum_required(VERSION 3.22.1)
project(hketa_flights LANGUAGES CXX)

add_library(hkflights SHARED
        hk_flights.cpp
        hk_flights_jni.cpp)

target_compile_features(hkflights PRIVATE cxx_std_17)
target_compile_options(hkflights PRIVATE -fvisibility=hidden -Wall -Wextra)
target_include_directories(hkflights PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# No third-party JSON / HTTP / TLS dependency: the decision layer is pure C++
# and the platform owns HTTPS via Kotlin's HttpJson.
find_library(android-log log)
target_link_libraries(hkflights ${android-log})

# HKETA_NATIVE: unified registry / dispatch facade for ALL 23 api/ classes.
# It links batch0 (flights), batch1 (crossing/snapshots) and batch2 (all
# remaining classes) + batch3 (platform layer). ZERO PENDING: 23 COMPLETE.
# BATCH 4: the DEFAULT backend is hketa_transport_framework.cpp — C++ calls
# the Android framework TLS stack DIRECTLY through JNI reflection. There is
# NO app-authored .java file in the transport path and no extra native dep.
# -DHKETA_PURE_CPP=ON switches to OpenSSL for a literally 0-Java-runtime
# transport (CI must supply OpenSSL for the 4 ABIs).
option(HKETA_PURE_CPP "Use OpenSSL TLS; 0 Java runtime transport" OFF)

add_library(hketa SHARED
        hketa_native.cpp
        hketa_native_jni.cpp
        hketa_batch1.cpp
        hketa_batch2.cpp
        hketa_batch3.cpp
        hk_flights.cpp
        hketa_api_folder.cpp
        hketa_traffic_news.cpp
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
        ../java/hk/eta/app/api/TrafficSnapshots.cpp)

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
