# HKETA_CPP_UI_PHASE1 — 全部用 C++ 重新製作 APK：單一 SHARED library。
# android.app.NativeActivity dlopen("libhketa_native_ui.so") -> ANativeActivity_onCreate
cmake_minimum_required(VERSION 3.22.1)
project(hketa_native_ui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ANDROID_15_16KB_PAGE_SIZE：16 KB 內核上 ELF 唔對齊會 dlopen 失敗。
if(ANDROID)
    set(CMAKE_SHARED_LINKER_FLAGS
        "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384")
endif()

# --- 重用現有官方資料／ETA／transport 決策層（42 個 .cpp，零改動） ---
set(HKETA_DECISION_SOURCES
        hk_flights.cpp
        hk_flights_jni.cpp
        hketa_api_folder.cpp
        hketa_batch1.cpp
        hketa_batch2.cpp
        hketa_batch3.cpp
        hketa_chat.cpp
        hketa_gmb_nearby.cpp
        hketa_native.cpp
        hketa_native_jni.cpp
        hketa_perf.cpp
        hketa_refresh.cpp
        hketa_refresh_policy.cpp
        hketa_symbols.cpp
        hketa_traffic_news.cpp
        hketa_transport_framework.cpp
        hketa_vulkan.cpp
        api/AppUpdate.cpp
        api/AuditFixes.cpp
        api/CircularRoutes.cpp
        api/CrossingWait.cpp
        api/EtaModels.cpp
        api/EtaRepository.cpp
        api/GeoStops.cpp
        api/GithubInstallStats.cpp
        api/GmbCircularEta.cpp
        api/GovServiceHours.cpp
        api/HkFlightsNative.cpp
        api/HketaCodec.cpp
        api/HketaNative.cpp
        api/HttpJson.cpp
        api/JointRoutes.cpp
        api/L10n.cpp
        api/LocalServiceHours.cpp
        api/LoopTermini.cpp
        api/MtrCatalog.cpp
        api/PredictedArrivals.cpp
        api/RouteDataStore.cpp
        api/RouteFares.cpp
        api/RouteSearch.cpp
        api/TimeUtils.cpp
        api/TrafficSnapshots.cpp)

# --- 本輪新增：純 C++ 自繪 UI 決策層 + Android 平台層 ---
set(HKETA_UI_SOURCES
        hketa_ui_core.cpp
        hketa_ui_platform_android.cpp)

add_library(hketa_native_ui SHARED ${HKETA_DECISION_SOURCES} ${HKETA_UI_SOURCES})

target_compile_features(hketa_native_ui PRIVATE cxx_std_17)
target_compile_options(hketa_native_ui PRIVATE -fvisibility=hidden -Wall -Wextra)
target_include_directories(hketa_native_ui PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/api)

if(ANDROID)
    find_library(log-lib log)
    find_library(egl-lib EGL)
    find_library(gles-lib GLESv2)
    target_link_libraries(hketa_native_ui ${log-lib} ${egl-lib} ${gles-lib} android)
    target_compile_definitions(hketa_native_ui PRIVATE HKETA_CPP_UI_PHASE1=1)
endif()

# ⚠️ 如實：hketa_transport_framework.cpp 用 JNI reflection 行 Android TLS（已有
# JNIEnv 需求）；第一期 UI 尚未接 packed rows，第二期用 ANativeActivity->vm 的
# AttachCurrentThread 注入。現階段唔捏造任何班次／站名／ETA。
