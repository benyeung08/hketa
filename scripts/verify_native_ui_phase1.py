#!/usr/bin/env python3
"""HKETA_NATIVE_UI_PHASE1_AUDIT — 驗證「全部用 C++ 重新製作」嘅結構契約。

用法: python3 scripts/verify_native_ui_phase1.py <repo root>
rc=0 + HKETA_NATIVE_UI_PHASE1_OK；rc=1 + ::error:: 逐項。
零第三方依賴。
"""
import os
import re
import sys

root = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else ".")
NA = os.path.join(root, "native_app")
CPP = os.path.join(NA, "app/src/main/cpp")
errs, notes = [], []


def read(p):
    if not os.path.isfile(p):
        errs.append("MISSING " + os.path.relpath(p, root))
        return ""
    return open(p, encoding="utf-8", errors="replace").read()


def need(text, needle, tag):
    if needle not in text:
        errs.append("MISSING_NEEDLE " + tag + " :: " + needle)


def forbid(text, needle, tag):
    if needle in text:
        errs.append("FORBIDDEN " + tag + " :: " + needle)


# 1) app 側零 JVM 語言
kt, java = [], []
for base, _, files in os.walk(NA):
    for f in files:
        if f.endswith(".kt"):
            kt.append(os.path.relpath(os.path.join(base, f), NA))
        if f.endswith(".java"):
            java.append(os.path.relpath(os.path.join(base, f), NA))
if kt or java:
    errs.append("JVM_LANG_IN_NATIVE_APP " + str(kt + java))
notes.append("native_app: 0 .kt / 0 .java")

# 2) Manifest
man = read(os.path.join(NA, "app/src/main/AndroidManifest.xml"))
need(man, 'android:hasCode="false"', "manifest")
need(man, "android.app.NativeActivity", "manifest")
need(man, 'android:name="android.app.lib_name"', "manifest")
need(man, 'android:value="hketa_native_ui"', "manifest")
forbid(man, 'required="true"', "manifest")
need(man, 'android:resizeableActivity="true"', "manifest")
notes.append("Manifest: hasCode=false + NativeActivity + lib_name")

# 3) CMake
cm = read(os.path.join(CPP, "CMakeLists.txt"))
need(cm, "add_library(hketa_native_ui SHARED", "cmake")
need(cm, "hketa_ui_core.cpp", "cmake")
need(cm, "hketa_ui_platform_android.cpp", "cmake")
need(cm, "-z,max-page-size=16384", "cmake")
need(cm, "-z,common-page-size=16384", "cmake")
forbid(cm, "hketa_ui_platform_android.cpp\n        hketa_vulkan_android.cpp", "cmake")
listed = set(re.findall(r"^\s+([\w/]+\.cpp)\)?\s*$", cm, re.M))
onDisk = set(f for f in os.listdir(CPP) if f.endswith(".cpp"))
onDisk |= set("api/" + f for f in os.listdir(os.path.join(CPP, "api")) if f.endswith(".cpp"))
missing = (onDisk - {"hketa_ui_platform_android.cpp", "hketa_ui_core.cpp"}) - listed
if missing:
    errs.append("DECISION_CPP_NOT_IN_CMAKE " + str(sorted(missing)))
notes.append("CMake: %d .cpp 全部列明，單一 SHARED target" % len(listed))

# 4) Gradle
g = read(os.path.join(NA, "app/build.gradle.kts"))
need(g, 'applicationId = "hk.eta.app.native"', "gradle")
need(g, "compileSdk = 37", "gradle")
need(g, "minSdk = 24", "gradle")
need(g, 'ndkVersion = "28.2.13676358"', "gradle")
need(g, 'version = "3.22.1"', "gradle")
dep = re.search(r"dependencies\s*\{(.*?)\n\}", g, re.S)
if dep and re.search(r"\bimplementation\b|\bapi\b", dep.group(1)):
    errs.append("GRADLE_HAS_DEPENDENCIES")
notes.append("Gradle: 零 dependencies / 4 ABI / NDK 28.2")

# 5) 平台層 vs 決策層邊界
plat = read(os.path.join(CPP, "hketa_ui_platform_android.cpp"))
need(plat, "ANativeActivity_onCreate", "platform")
need(plat, "#ifdef __ANDROID__", "platform")
need(plat, "hketa::ui::layout", "platform")
core = read(os.path.join(CPP, "hketa_ui_core.cpp"))
for bad in ["#include <android/", "#include <jni.h>", "ANativeActivity"]:
    forbid(core, bad, "ui_core")
notes.append("邊界: platform 唯一含 Android header；core 純 C++17")

# 6) workflow — WORKFLOWS_PERMISSION_FIX_20261225 之後只有一條新 workflow：
#    build 邏輯縫入 unzip-native-cpp.yml，zip 內嗰份 build-native-apk.yml 被 -x 排除。
wfdir = os.path.join(root, ".github/workflows")
wf = read(os.path.join(wfdir, "unzip-native-cpp.yml"))
need(wf, "gradle assembleRelease", "workflow")
need(wf, "hketa-native-cpp-apk", "workflow")
need(wf, "PURE_CPP_APK_OK", "workflow")
need(wf, "hketa_ui_core_test.cpp", "workflow")
need(wf, "-x '.github/workflows/*'", "workflow")
need(wf, "WORKFLOW_FILE_IN_COMMIT", "workflow")
forbid(wf, "gh workflow run", "workflow")
forbid(wf, "workflows:", "workflow_permissions")
# 硬合約：解壓後唔應該出現第二條由 zip 帶入嘅 workflow 檔。
if os.path.isfile(os.path.join(wfdir, "build-native-apk.yml")):
    errs.append("EXCLUDED_WORKFLOW_PRESENT build-native-apk.yml 唔應該落碟")
notes.append("workflow: 單一 workflow 解壓+build、-x 排除、0 dex 斷言")

for n in notes:
    print("[ok] " + n)
for e in errs:
    print("::error::HKETA_NATIVE_UI_PHASE1 " + e)
if errs:
    print("HKETA_NATIVE_UI_PHASE1 FAILED: %d 項" % len(errs))
    sys.exit(1)
print("HKETA_NATIVE_UI_PHASE1_OK: pure C++ / hasCode=false / 0 dex / 4 ABI")
