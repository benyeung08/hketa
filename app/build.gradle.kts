plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "hk.eta.app"
    // AGP_9_6_API_37: AGP 9.6.0 官方 compatibility table 明確寫「支援最高
    // API 級別 37」，配 Gradle 9.8.2 / SDK Build Tools 37.0.0 / JDK 17 /
    // KGP 2.4.20。所以 compileSdk 同 targetSdk **一齊用 37**，唔再需要
    // 上一輪「compileSdk 34 + targetSdk 37」嘅權宜做法 —— 嗰個只係因為
    // AGP 8.5.2 內置最高已知 API = 34，會令 checkReleaseAarMetadata
    // 把 android-37 當未知 preview（apiLevel -1）而誤判 30 個 AAR。
    // AAR metadata 檢查而家由 AGP 9.6.0 原生認得 37，30 個依賴（最高
    // minCompileSdk 34）全部正常通過；唔關檢查、唔降依賴、唔降版本。
    // AGP_9_6_API_37 / ANDROID_7_TO_17:
    // 支援範圍 **Android 7.0 (API 24) → Android 17 (API 37)**：
    // minSdk 24 保持不變（用户明確要 Android 7–17，唔係 8–17）。
    // AGP 9.x 冇強制 minSdk 下限高過 21（AGP 9.0.1 config-phase 實測），
    // 低版本相容由 app 自己嘅 minSdk + SDK_INT guard 負責；
    // 最高 API 37 則由 AGP 9.6.0 原生認得，唔使再降 compileSdk。
    // versionName 1.0.4 / versionCode 5 / 簽章鏈全部保持不變。
    compileSdk = 37

    defaultConfig {
        applicationId = "hk.eta.app"
        minSdk = 24
        targetSdk = 37
        // Bump these before tagging vX.Y.Z: the in-app updater compares
        // versionName with the GitHub Release tag_name.
        versionCode = 5
        versionName = "1.0.4"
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

    kotlinOptions {
        jvmTarget = "17"
    }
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
