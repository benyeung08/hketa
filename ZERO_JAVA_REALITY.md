# 「C/C++ 取代所有 Java」喺 Android 上嘅現實邊界（2026-12-06）

用户要求「C/C++ 語言取代所有 Java 嘅嘢」。本文件如實講清楚做到邊、做唔到邊，
以及做唔到嘅**具體技術原因**，唔用「差唔多完成」冚過去。

## 已經做到：數據 / 決策 / transport 路徑 = 0 個 app-authored Java 檔

| 層 | 而家 |
| --- | --- |
| URL／header／UA／timeout／failover／422／HTML／8KB cap | 純 C++17 `hketa_batch3.cpp` |
| SHA-256 | 純 C++17（取代 `MessageDigest`） |
| 檔案／目錄／狀態／atomic | POSIX + C++（取代 `Context`／`File`／`SharedPreferences`） |
| JSON／CSV 解析 | 純 C++17 reader |
| HTTPS 位元組 | `hketa_transport_framework.cpp` 用 **JNI reflection 直接 call Android framework**；`-DHKETA_PURE_CPP=ON` 改 OpenSSL |
| transport 路徑嘅 app `.java` | **0 個**（`HketaPlatform.java` 已刪） |
| 決策 | **23 / 23 COMPLETE、0 PENDING、992/0 差異對照** |

`HketaCodec.java` 只係 **JNI 類型邊界**（packed 字串 ↔ JVM 物件），零決策；
`api/*.java` 淨低一行 delegate，零決策。

## 做唔到：Android 框架層必然有 Java/Kotlin

呢啲**唔係本項目嘅技術債，係 Android 平台定義**：

1. **Manifest 要指向一個 Java/Kotlin class**
   `<activity android:name="...">` 必須係 `android.app.Activity` 子類。
   唯一例外係 framework 自帶嘅 `android.app.NativeActivity`（見下）。
2. **UI 全部係 Java View**
   `RecyclerView`、`TextView`、`ImageView`、`Material`、玻璃懸浮導航、
   `NavGlass`、`LruCache`、`Adapter`、`ViewHolder`、60+ 個 XML layout ——
   全部由 ART 嘅 Java class 實例化。C++ 冇 `android.view.View`。
3. **平台服務只有 Java API**
   `NotificationManager`、`LocationManager`、`PackageManager`（APK 簽章比對）、
   `FileProvider`、`SharedPreferences`、`ACTION_VIEW`、`POST_NOTIFICATIONS`、
   多語系 `Configuration`/`Locale`、`ActivityManager` —— NDK 冇完整對應。
4. **ART runtime 本身**
   `.so` 要由 `System.loadLibrary()`（Java）載入；JNI 嘅 `JNIEnv` 本身就係
   通往 Java VM 嘅指標。**用 JNI 就已經用緊 Java runtime**。
5. **Kotlin 協程／ViewModel／LiveData**
   全部係 JVM 物件；844 個呼叫點、110 處 `l10nText`、語系切換 `recreate()`
   都建基於呢層。

所以「0 個 `.java`／`.kt` 檔」喺保留現有功能下**不可能**。

## 唯一真正 0 app Java 嘅路線：`NativeActivity` + 自繪 UI

- Manifest 改 `android.app.NativeActivity`，`android:name` 指 framework class
- 用 `android_native_app_glue` 收 `ANativeActivity` callbacks
- **自己用 OpenGL ES / Vulkan 畫晒 6 個頁面**、自己寫文字排版（FreeType）、
  自己處理 touch / 手勢 / 摺疊機 `AConfiguration` / 輸入法 / 無障礙
- 通知、定位、FileProvider、WebView、語言切換、APK 安裝全部要改由
  C++ 經 JNI reflection 逐個 call framework（即係**仍然行緊 Java framework**，
  只係唔寫 `.java` 檔）
- 60+ XML layout、三語 334 字串、Material 元件、RecyclerView 複用、
  玻璃液態動畫 —— **全部作廢重寫**

**代價**：等於由零重寫一個 App，風險遠高於收益；而且依然要 ART。
本輪**冇行呢條路**，因為用戶一路要求保留既有功能（附近路線、口岸、
快拍、航班、通知、多語系、車資、玻璃欄）。

## BATCH 5 之後嘅補充

「C++ 檔 1:1 取代 .java 檔」仍然做唔到 —— Kotlin compiler 要見到 JVM class。
做到嘅係 **25 個 .java → 25 個 .kt object**，符號殼由 Kotlin 承載、
決策 100% 喺 C++、`repo/app/src/main` ZERO `.java`。詳見 `ZERO_JAVA_FILES_PLAN.md`。

## 結論（一句講完）

> C++ 已經食咗**所有決策同所有 transport code**；
> 食唔到嘅係 **Android 自己嘅 UI / Activity / 平台服務**，
> 呢層由 Google 定義，唔係由項目言語選擇決定。

想行 `NativeActivity` 重寫，要明確接受「現有 UI 全部丟棄」，
我可以另出一份搬遷評估同 skeleton；唔會喺呢個包入面扮做咗。

⚠️ 本機冇 NDK／Android SDK／真機：`hketa_transport_framework.cpp` 嘅
`__ANDROID__` 分支只做桌面 `-Werror` 語法檢查（非 Android 分支）同靜態
JNI 符號對照，**未真跑 `externalNativeBuild`、未實機驗證 reflection
各個 `GetMethodID` 簽名**。CI 下一次 `assembleRelease` 先算數。
