// MAVEN_CENTRAL_MIRROR_20261210
// ------------------------------------------------------------------
// 2026-12-10 真實 CI log：Gradle 9.8.2 喺 "configuring root project"
// 階段就死，46+ 個 artifact 全部 "Received status code 429 from server:
// Too Many Requests"（repo.maven.apache.org）。一次 429 之後 Gradle 會把
// 整個 MavenRepo（連 Google repo）標記 "disabled due to earlier error"，
// 所以 "There are 46 more failures with identical causes" 唔係 46 個
// 獨立錯，係一條連鎖。BUILD FAILED in 10s，根本未去到 compile / AAPT2。
//
// 根因：GitHub-hosted runner 共用 egress IP，Maven Central 對 aggregate
// traffic 限流。Sonatype 官方 429 FAQ：減少對 Central 嘅不必要流量係最佳
// 解，提前重試只會令 block 持續更久（最長可達 24h）；JetBrains 官方
// 建議改用公共鏡像，例如 Google hosted Maven Central mirror。
//
// 做法：鏡像放喺 mavenCentral() / gradlePluginPortal() **之前**。
// AGP 9.5.3 嘅 plugin marker 只喺 google()（dl.google.com），鏡像代理嘅
// 係 Maven Central 座標，唔會拎走 AGP；google() 仍保留。
// 兩個 block 都寫同一個字面量 URL（唔抽 top-level val），避免 Kotlin DSL
// pluginManagement scope 嘅編譯期差異。
// mavenCentral() / gradlePluginPortal() 保留做最後 fallback，唔刪除。

pluginManagement {
    repositories {
        maven { url = uri("https://maven-central-eu.storage-download.googleapis.com/maven2/") }
        google()
        gradlePluginPortal()
        mavenCentral()
    }
}

dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories {
        google()
        maven { url = uri("https://maven-central-eu.storage-download.googleapis.com/maven2/") }
        mavenCentral()
    }
}

rootProject.name = "hketa"
include(":app")
