plugins {
    // AGP_9_5_BUILTIN_KOTLIN: AGP 9.0+ 內置 Kotlin，唔好再 apply
    // kotlin-android plugin（兩個 plugin 會爭同一個 `kotlin` extension，
    // 真 CI 36s 報 "plugin is no longer required for Kotlin support
    // since AGP 9.0"）。Kotlin 支援由 com.android.application 自動提供。
    id("com.android.application")
}

android {
    namespace = "hk.eta.app"
    // AGP_9_5_API_37 / ANDROID_7_TO_17:
    // 支援範圍 **Android 7.0 (API 24) → Android 17 (API 37)**，minSdk 24
    // 保持不變（用户明確要 Android 7–17，唔係 8–17）。
    // AGP **9.5.3** 係穩定線最新 patch；官方 compatibility table 寫 9.5
    // 最高支援 API 37、最低 Gradle 9.6.0，所以 compileSdk 同 targetSdk
    // **一齊用 37**，撤走 AGP 8.5.2 時期「compileSdk 34」嘅權宜做法。
    // ⚠️ 上一版寫 9.6.0 係錯：9.6 只出咗 alpha（agp-preview 頁），
    // Google Maven 冇 `com.android.application.gradle.plugin:9.6.0`，
    // 真 CI 報 "Plugin [id: 'com.android.application', version: '9.6.0'] was
    // not found in any of the following sources ... Google / MavenRepo /
    // Gradle Central Plugin Repository"。9.5.3 先係已發佈嘅穩定 artifact。
    // AGP 9.x 冇強制 minSdk 下限高過 21，低版本相容由 app 自己 guard。
    // V105_VERSION_BUMP: versionName 1.0.5 / versionCode 6；簽章鏈不變。
    compileSdk = 37

    defaultConfig {
        applicationId = "hk.eta.app"
        minSdk = 24
        targetSdk = 37
        // Bump these before tagging vX.Y.Z: the in-app updater compares
        // versionName with the GitHub Release tag_name.
        versionCode = 6
        versionName = "1.0.5"
    }

    /**
     * Signature consistency for in-app updates.
     *
     * A public, development-only keystore is committed at app/hketa-debug.keystore.
     * Every debug build (local + every CI runner) is therefore signed with the SAME
     * certificate, so an updated APK can always overwrite the installed one.
     *
     * For tagged releases the CI can inject a real keystore via Secrets into
     * app/hketa-release.keystore. If it is absent, release falls back to the same
     * dev key, keeping the certificate stable. NEVER ship this dev key on Play.
     */
    signingConfigs {
        create("hketaDev") {
            storeFile = file("hketa-debug.keystore")
            storePassword = "hketa-dev-2026"
            keyAlias = "hketa"
            keyPassword = "hketa-dev-2026"
        }
        create("hketaRelease") {
            val injected = file("hketa-release.keystore")
            storeFile = if (injected.exists()) injected else file("hketa-debug.keystore")
            storePassword = System.getenv("HKETA_KEYSTORE_PASSWORD") ?: "hketa-dev-2026"
            keyAlias = System.getenv("HKETA_KEY_ALIAS") ?: "hketa"
            keyPassword = System.getenv("HKETA_KEY_PASSWORD") ?: "hketa-dev-2026"
        }
    }

    buildTypes {
        getByName("debug") {
            isMinifyEnabled = false
            signingConfig = signingConfigs.getByName("hketaDev")
        }
        getByName("release") {
            isMinifyEnabled = false
            signingConfig = signingConfigs.getByName("hketaRelease")
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    /**
     * FLIGHT_NATIVE_CPP — the HKIA flight-information API layer is now C++17.
     * AGP 9.5's officially tested default NDK is 28.2.13676358 (AGP 9.5.0
     * release notes); pinning it keeps local builds and CI identical.
     * Four ABIs cover Android 7.0 (API 24) → Android 17 (API 37) phones,
     * foldables, tablets and the 32/64-bit emulators. No third-party native
     * TLS/JSON library is linked: HTTPS stays on the platform stack.
     */
    ndkVersion = "28.2.13676358"

    defaultConfig {
        ndk {
            abiFilters += listOf("arm64-v8a", "armeabi-v7a", "x86", "x86_64")
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
    // AGP_9_5_BUILTIN_KOTLIN: 舊版由 kotlin-android plugin 提供嘅
    // jvmTarget 區塊已移除。官方「遷移到內置 Kotlin」講明內置 Kotlin 嘅
    // JVM target 默認就係上面 compileOptions.targetCompatibility，
    // 亦即 JavaVersion.VERSION_17，唔使再寫任何 Kotlin compiler DSL，
    // 亦避免 "Unresolved reference" 呢類 configuration 錯誤。
}

dependencies {
    implementation("androidx.core:core-ktx:1.13.1")
    implementation("androidx.activity:activity-ktx:1.9.1")
    implementation("androidx.appcompat:appcompat:1.7.0")
    implementation("com.google.android.material:material:1.12.0")
    implementation("androidx.recyclerview:recyclerview:1.3.2")
    implementation("androidx.swiperefreshlayout:swiperefreshlayout:1.1.0")
    implementation("androidx.lifecycle:lifecycle-viewmodel-ktx:2.8.4")
    implementation("androidx.lifecycle:lifecycle-livedata-ktx:2.8.4")
    implementation("androidx.lifecycle:lifecycle-runtime-ktx:2.8.4")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-android:1.8.1")
}
