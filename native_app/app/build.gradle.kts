plugins {
    // AGP 9.5.3 內置 Kotlin 支援，但本專案完全唔 apply、唔用 Kotlin。
    id("com.android.application")
}

android {
    namespace = "hk.eta.app.native"
    compileSdk = 37

    defaultConfig {
        // 獨立 applicationId：唔會覆蓋已安裝嘅 hk.eta.app（v1.0.5／6）。
        applicationId = "hk.eta.app.native"
        minSdk = 24
        targetSdk = 37
        versionCode = 7
        versionName = "1.0.6-native"
        ndk {
            abiFilters += listOf("arm64-v8a", "armeabi-v7a", "x86", "x86_64")
        }
    }

    signingConfigs {
        create("hketaDev") {
            // HKETA_V106_SIGNING_PARITY_20260102：預設仍用隨包 dev key；
            // build-apk.yml 注入 env 後改用同主線 app 完全相同嘅 keystore /
            // alias / 密碼，令 v1.0.6 同原本 app 嘅簽章憑證一致。
            storeFile = file(System.getenv("HKETA_NATIVE_KEYSTORE") ?: "hketa-debug.keystore")
            storePassword = System.getenv("HKETA_KEYSTORE_PASSWORD") ?: "hketa-dev-2026"
            keyAlias = System.getenv("HKETA_KEY_ALIAS") ?: "hketa"
            keyPassword = System.getenv("HKETA_KEY_PASSWORD")
                ?: (System.getenv("HKETA_KEYSTORE_PASSWORD") ?: "hketa-dev-2026")
        }
    }

    buildTypes {
        getByName("release") {
            isMinifyEnabled = false
            signingConfig = signingConfigs.getByName("hketaDev")
        }
    }

    ndkVersion = "28.2.13676358"
    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
}

// 零 dependencies：唔要靠 AndroidX / AppCompat / Material / coroutines。
// UI 全部由 C++ 自繪，入口係 framework 嘅 android.app.NativeActivity。
dependencies {
}
