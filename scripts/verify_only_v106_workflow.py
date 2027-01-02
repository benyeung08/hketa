#!/usr/bin/env python3
"""HKETA_ONLY_V106_WORKFLOW_20260102 防漂移審計。

驗 build-apk.yml 只做 v1.0.6，唯一跨版本邏輯係延續 v1.0.5 app 簽名一致性。
用法：python3 verify_only_v106_workflow.py [workflow] [zip]
"""
import sys
import zipfile

import yaml

WF = sys.argv[1] if len(sys.argv) > 1 else "/data/workspace/v105_v106_work/build-apk.yml"
ZIP = sys.argv[2] if len(sys.argv) > 2 else "/data/workspace/v105_v106_work/hketa-20261224-純C++重寫第一期.zip"

s = open(WF, encoding="utf-8").read()
d = yaml.safe_load(s)
errs = []


def chk(ok, msg):
    if not ok:
        errs.append(msg)


chk(d.get("name") == "Build", "NAME_CHANGED")
chk(list(d["jobs"].keys()) == ["build-v106"], "JOBS_NOT_ONLY_V106 " + str(list(d["jobs"].keys())))
chk(d.get("permissions") == {"contents": "write"}, "PERMISSIONS_CHANGED")
if "build-v106" not in d["jobs"]:
    print("::error::V106_JOB_MISSING jobs=" + str(list(d["jobs"].keys())))
    sys.exit(1)
steps = d["jobs"]["build-v106"]["steps"]
chk(len(steps) == 13, "STEP_COUNT %d" % len(steps))

# 「只有 v1.0.6」：主線 v1.0.5 組裝／還原／backfill 全部唔准出現（計可執行行）
exec_lines = [l for l in s.splitlines() if not l.lstrip().startswith("#")]
for k in ["HKETA_ALWAYS_REPAIR", "Preflight - verify uploaded files",
          "PUBLISHED_RELEASE_BACKFILL", "Attach signed release APK",
          "HKETA_VALUES_EN_GUARD", "HKETA_CXX_SELFHEAL", "HKETA_KOTLIN_CONTRACT",
          "worktree add", "git push", "git commit",
          "app/build/outputs/apk/release/app-release.apk", "gradle assembleRelease --no-daemon --stacktrace"]:
    chk(not any(k in l for l in exec_lines), "MAINLINE_OR_BACKFILL_RESIDUE " + k)

for st in steps:
    chk("${{" not in st.get("run", ""), "EXPR_IN_RUN " + str(st.get("name")))

names = [st.get("name", "") for st in steps]
for n in ["Materialise pure-C++ source from root zip",
          "Resolve shared v1.0.5 <-> v1.0.6 signing keystore",
          "Assemble release APK (gradle, system Gradle)",
          "Assert APK contains no app bytecode",
          "Verify 16 KB alignment and signing",
          "Verify cross-version signing consistency (v1.0.5 <-> v1.0.6)",
          "Upload pure-C++ APK", "Publish v1.0.6 production Release"]:
    chk(n in names, "STEP_MISSING " + n)

# 自解壓、零 commit/push
m = next(st for st in steps if st.get("name") == "Materialise pure-C++ source from root zip")["run"]
chk("unzip -tq" in m and "-x '.github/workflows/*'" in m, "SOURCE_MATERIALISE_BAD")
chk("native_app/app/hketa-debug.keystore" in m, "NO_V105_DEV_KEY_GUARD")
# ZIP_DISCOVERY_20260102：唔准再寫死中文檔名（runner 上 V106_SOURCE_ZIP_MISSING）
chk("V106_SOURCE_ZIP_MISSING" not in m, "HARDCODED_ZIP_NAME_RETURNED")
for k in ["ZIP_CANDIDATES", "ZIP_SELECTED", "V106_NO_SOURCE_AND_NO_ZIP",
          "V106_SOURCE_ZIP_INVALID", "git ls-files '*.zip'", "ZIP_REJECT"]:
    chk(k in m, "ZIP_DISCOVERY_GATE_LOST " + k)
chk("len(names) == 99" in m, "ZIP_CONTENT_GUARD_LOST")
# ALREADY_MATERIALISED_20260102：圖 39 情境（已解壓樹、冇 zip）必須 rc=0
for k in ["check_source()", "NATIVE_APP_ALREADY_MATERIALISED",
          "already-materialised", "V106_SOURCE_INCOMPLETE",
          'versionName = "1.0.6-native"', "find native_app -type f"]:
    chk(k in m, "ALREADY_MATERIALISED_GATE_LOST " + k)
chk("if check_source; then" in m, "ALREADY_MATERIALISED_SHORTCUT_NOT_WIRED")

# gradle env 名對齊 native_app/app/build.gradle.kts
ks = next(st for st in steps if st["name"].startswith("Resolve shared"))["run"]
for k in ["HKETA_NATIVE_KEYSTORE=", "HKETA_KEYSTORE_PASSWORD=",
          "HKETA_KEY_ALIAS=", "HKETA_KEY_PASSWORD="]:
    chk(ks.count(k) >= 2, "GRADLE_ENV_BRANCH_MISSING " + k)
chk("HKETA_RELEASE_KEYSTORE=" in ks, "NO_PRODUCTION_KEY_BRANCH")
chk("DEV=native_app/app/hketa-debug.keystore" in ks, "V105_DEV_KEY_SOURCE_BAD")

# 唯一跨版本邏輯：顯式 v1.0.5 Release 錨 + 四重對帳，攞唔到要紅
cv = next(st for st in steps if st["name"].startswith("Verify cross-version"))["run"]
for k in ["gh release download v1.0.5 -p SIGNING_FINGERPRINT.txt",
          "v105-release-anchor.txt", "V105_RELEASE_ANCHOR_MISSING",
          "V105_RELEASE_ANCHOR_CONFLICT", "V105_V106_SIGNING_CONSISTENCY_FAIL",
          "CROSS_VERSION_SIGNING_MISMATCH", "V106_KEYSTORE_APK_MISMATCH"]:
    chk(k in cv, "SIGNING_GATE_LOST " + k)
chk(steps[names.index("Verify cross-version signing consistency (v1.0.5 <-> v1.0.6)")].get("env", {}).get("GH_TOKEN"),
    "CROSS_VERSION_GH_TOKEN_MISSING")

# v1.0.6 專屬閘
chk("PURE_CPP_VIOLATION" in s and "EXPECTED_4_ABI_SO" in s, "ZERO_DEX_GATE_LOST")
chk("set -euo pipefail" in s and "--rerun-tasks" in s, "PIPEFAIL_OR_RERUN_LOST")
chk("HKETA_V106_PRODUCTION_OK" in s, "V106_PRODUCTION_NOTICE_LOST")
chk("HKETA_ONLY_V106_WORKFLOW_20260102" in s, "REBUILD_NEEDLE_LOST")

z = zipfile.ZipFile(ZIP)
files = [x for x in z.namelist() if not x.endswith("/")]
chk(len(files) == 99, "ZIP_NOT_99 %d" % len(files))
chk("native_app/app/hketa-debug.keystore" in files, "ZIP_NO_V105_DEV_KEY")
g = z.read("native_app/app/build.gradle.kts").decode()
chk("versionName = \"1.0.6-native\"" in g and "versionCode = 7" in g, "ZIP_VERSION_BAD")
for k in ["HKETA_NATIVE_KEYSTORE", "HKETA_KEYSTORE_PASSWORD",
          "HKETA_KEY_ALIAS", "HKETA_KEY_PASSWORD"]:
    chk(k in g, "ZIP_GRADLE_ENV_MISSING " + k)

if errs:
    for e in errs:
        print("::error::" + e)
    print("HKETA_ONLY_V106_AUDIT_FAIL %d 項" % len(errs))
    sys.exit(1)
print("HKETA_ONLY_V106_AUDIT_OK: 1 job / 13 steps / 零主線與 backfill / "
      "gradle env 對齊 / v1.0.5 Release 顯式錨 + 四重對帳 / zip 99 檔")
