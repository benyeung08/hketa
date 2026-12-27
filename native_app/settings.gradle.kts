// 同既有 repo 完全一致：Google hosted Maven Central mirror 放前面，
// 避開 GitHub-hosted runner 共用 egress IP 被 repo.maven.apache.org 429。
// AGP 9.5.3 嘅 plugin marker 只喺 google()（dl.google.com）。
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

rootProject.name = "hketa-native-cpp"
include(":app")
