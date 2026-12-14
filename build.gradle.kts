plugins {
    // AGP_9_5_API_37 / AGP_9_5_BUILTIN_KOTLIN:
    // 9.6.0 只係 agp-preview 頁嘅 alpha（9.6.0-alpha03/04/06，跟 Android
    // Studio Stingray Canary 出），Google Maven 冇 9.6.0 stable plugin
    // marker，Gradle 9.8.2 會報 "Plugin ... :9.6.0 was not found"。
    // 穩定線係 9.5.x（官方 about-agp 範例 9.5.0；Rabbit 2 Patch 3 出 9.5.3），
    // 9.5 官方 compatibility table 一樣寫最高 API 37、最低 Gradle 9.6.0。
    //
    // 由 AGP 9.0 起 **內置 Kotlin（built-in Kotlin）默認啟用**，官方
    // 「遷移到內置 Kotlin」明确指出：唔再需要、亦唔可以再 apply
    // kotlin-android plugin，否則 Gradle configuration 階段直接 fail：
    //   "The 'org.jetbrains.kotlin.android' plugin is no longer required
    //    for Kotlin support since AGP 9.0."
    // 所以下面唔宣告任何 KGP plugin / version；AGP 9.5.3 自帶
    // runtime KGP 2.2.10，Kotlin 源碼由 AGP 自己編譯。
    id("com.android.application") version "9.5.3" apply false
}
