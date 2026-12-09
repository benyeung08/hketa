# Keep the plain-Java open-data layer (accessed from Kotlin by name).
-keep class hk.eta.app.api.** { *; }

# --- R8_READY (LARGE_SCREEN_PERF) -------------------------------------------
# 呢份 keep rules 係「準備好」：release 目前仍然 isMinifyEnabled = false，
# 未經真 Gradle / R8 驗證唔會盲開。開關前先確認下面三點：
#  1. NavGlassCompat 嘅全部反射目標都係 framework class（android.view.Window /
#     WindowManager / RenderNode），唔喺 APK 入面，R8 唔會改佢哋嘅名；
#  2. 自己 code 入面唯一「按名」存取嘅係 Java 資料層（下面第一條已 keep）；
#  3. manifest 嘅 application / activity / provider 目標要保留。
# 刻意唔加 -dontoptimize、唔關 android.enableR8.fullMode（官方兩個都係反模式）。
-keep class hk.eta.app.ui.HkEtaApp { *; }
-keep class hk.eta.app.ui.MainActivity { *; }
-keep class hk.eta.app.ui.SettingsActivity { *; }
-keep class hk.eta.app.ui.RouteDetailActivity { *; }
-keep class androidx.core.content.FileProvider { *; }
