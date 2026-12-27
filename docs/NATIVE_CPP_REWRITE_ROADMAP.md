# 全部用 C++ 重新製作 APK — 分期 roadmap（保留全部功能逐頁重寫）

**用戶揀咗：保留全部功能逐頁重寫。** 本輪交 **第一期（可跑骨架 ＋ 主頁附近路線）**，
並交一個**完全獨立**嘅純 C++ 專案 `native_app/` 同埋一條新 CI workflow。
現有 `app/`、45 個 `.kt`、既有 `build-apk.yml` **一個字都冇郁**。

## 交付咩
```
native_app/                      獨立 Gradle project（零 dependencies）
  app/src/main/AndroidManifest.xml   android:hasCode="false" + android.app.NativeActivity
  app/src/main/cpp/CMakeLists.txt   單一 SHARED target: hketa_native_ui
  app/src/main/cpp/*.cpp            重用 42 個既有 C++17 決策層（零改動）
  app/src/main/cpp/api/*.cpp        25 個官方資料／ETA／transport 決策層
  app/src/main/cpp/hketa_ui_core.*  新：純 C++17 自繪 UI 決策層
  app/src/main/cpp/hketa_ui_platform_android.cpp  新：ANativeActivity/EGL/GLES2/touch
.github/workflows/build-native-apk.yml   新 workflow，唔郁現有 build-apk.yml
scripts/hketa_ui_core_test.cpp           UI 決策層 harness
scripts/verify_native_ui_phase1.py       結構契約審計
```

**「全部用 C++」嘅定義（如實）**：app-authored code 100% C++（0 個 `.java`／0 個 `.kt`／APK 0 個 `classes.dex`）；
入口 `android.app.NativeActivity` 係 **Android framework 嘅 Java class**，`EGL/GLES2`／`ANativeWindow`／
`AInputQueue` 係平台 NDK API，ART 仍然存在 —— 呢個係 Android 平台硬邊界，唔係「連 framework 都無 Java」。

## 第一期做到（真驗證）
- `hketa_ui_core.cpp`：Page／Card／DrawCmd／layout／hitTest／reduce，**零 Android header、零 JNI、零第三方庫**
- 主頁：紅色標頭、狀態列、附近路線卡（路線號／公司／中文原文／三班次／距離）、56dp 六粒藥丸導航
- touch：撳卡 → 詳情骨架；撳 nav → 轉頁；拖曳 → scroll 並 clamp
- 摺疊／平板／轉向：每幀讀 `ANativeWindow` 尺寸、`AConfiguration_getDensity`，唔靠 Activity 重建
- 平台層：EGL + GLES2 + 內建 5x7 ASCII atlas（64 glyphs）+ DrawCmd 執行
- **零捏造資料**：`eta[i] = -1` 一律畫「-」；無 packed rows 就顯示「LOADING / official catalogue pending」

### 實證（本機真跑）
| 項目 | 結果 |
| --- | --- |
| `g++ -std=c++17 -Werror` UI harness | **102 assertions, 0 FAIL** |
| 全量 CMake 44 個 `.cpp` 真編 + `g++ -shared` | **rc=0**，16 個 `Java_hk_eta_app_api_*` 導出符號 |
| 結構審計 `verify_native_ui_phase1.py` | `HKETA_NATIVE_UI_PHASE1_OK` |
| 負向對照（詳見下） | 注入退化即 `rc=1` |
| 既有全套 checker / harness | 未郁，沿用 HEAD |

## 分期（用戶要「保留全部功能」）
| 期 | 內容 | 狀態 |
| --- | --- | --- |
| **1** | 純 C++ NativeActivity 骨架、主頁附近路線、六粒 nav、touch/scroll、詳情骨架 | **本輪交付** |
| 2 | 中文字型 atlas（打包開源字型 + C++ rasteriser），取消「方框」降級 | 待做 |
| 3 | 官方 transport 接線：`ANativeActivity->vm` + `AttachCurrentThread` → `hketa_transport_framework.cpp`（JNI reflection 行 Android TLS），packed rows 填入 `buildHome()` | 待做 |
| 4 | 即時 ETA：8 營運商、三班次、15/30/45/60s 前景輪詢、429 退讓 | 待做 |
| 5 | 路線詳情：站序時間軸、循環線首尾、預計落車、官方 FULL_FARE 車資 | 待做 |
| 6 | 搜尋頁：8 tab／6 chips／本地快照／官方目錄／同號分卡／聯營顯示 | 待做 |
| 7 | 口岸交通、路況快拍、航班查閱、關於／設定、語言四態 | 待做 |
| 8 | 定位與權限、摺疊／平板精修、ALooper 事件驅動（取代 polling）、Vulkan 主渲染、16 KB 實機回歸 | 待做 |

每一期都係**先交純 C++ 決策層 + g++ harness，再接平台層**，唔會一次過宣布「全部功能已完成」。

## 上載（兩個位置，缺一不可）
1. `native_app/` 成個資料夾放入 repo 根（新增）
2. `.github/workflows/build-native-apk.yml` 放入 `.github/workflows/`（新增）
3. `scripts/` 兩個新檔放入 `scripts/`（新增）

Push 後 `on: push paths` 自動觸發 **Build HK ETA pure-C++ APK**；
或 Actions → 該 workflow → **Run workflow**。產物 artifact：`hketa-native-cpp-apk`。

**唔好**撳既有 `build-apk.yml` 嘅 Re-run jobs、唔好 Run unzip／backfill；
兩條 workflow 完全隔離。新 APK `applicationId = hk.eta.app.native`、`versionCode = 7`／`1.0.6-native`，
**唔會覆蓋**已安裝嘅 `hk.eta.app`（v1.0.5／6）。

## ⚠️ 如實限制（唔扮已完成）
- 本機**冇** aapt2／apksigner／zipalign／NDK／Android SDK／Gradle／kotlinc／真機：
  **未出 APK、未跑 `assembleRelease`、未實機驗**。可裝 APK 要由 CI 出。
- `hketa_ui_platform_android.cpp` 未經 NDK compiler 驗證（本機係空 TU）；
  CI 第一次 build 要睇 `gradle assembleRelease` log，有 `e:`／CMake error 就貼幾行逐個修。
- 第一期 **polling render loop（~30fps）**，耗電高過事件驅動；第 8 期改 ALooper。
- 第一期 **中文未自繪**：原文完整保留喺 `DrawCmd`，renderer 以方框標示待字型 atlas，唔係「畫到中文」。
- 第一期 **未接官方資料**：狀態列誠實顯示載入中，零假班次／假站名／假 ETA。
- `hketa_transport_framework.cpp` 用 JNI reflection 呼叫 `java.net.URL`：app 側無 Java，
  但 runtime 仍經 Android framework TLS棧（呢個係刻意保留嘅平台安全邊界）。
- 既有 `app/`（45 個 `.kt`、六頁 AppCompat UI、844 呼叫點）**原封不動**，唔係「刪走再改」。

版本：新專案 `1.0.6-native`／`7`；既有 repo 仍 `v1.0.5`／`6`。
