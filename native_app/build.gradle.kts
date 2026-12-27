// AGP_VERSION_FIX_20261225：之前 app/build.gradle.kts 只寫
//   id("com.android.application") 而全 repo 冇任何地方宣告 version，
// Gradle configuration 必定 "Plugin [id: 'com.android.application'] was not found"
// → assembleRelease exit 1。照既有 repo 用根 plugins block 釘死 9.5.3。
// AGP 9.0 起內置 Kotlin，唔好再 apply kotlin-android plugin。
plugins {
    id("com.android.application") version "9.5.3" apply false
}
