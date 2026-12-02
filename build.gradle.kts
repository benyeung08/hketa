plugins {
    // AGP_9_5_API_37: 9.6.0 只係 agp-preview 頁嘅 alpha（9.6.0-alpha03/04/06
    // 跟 Android Studio Stingray Canary 出），Google Maven 冇 9.6.0 stable
    // plugin marker，Gradle 9.8.2 會報 "Plugin ... :9.6.0 was not found"。
    // 穩定線係 9.5.x（官方 about-agp 範例 9.5.0；Rabbit 2 Patch 3 出 9.5.3），
    // 9.5 官方 compatibility table 一樣寫最高 API 37、最低 Gradle 9.6.0。
    id("com.android.application") version "9.5.3" apply false
    id("org.jetbrains.kotlin.android") version "2.4.20" apply false
}
