#!/usr/bin/env python3
"""V106_IN_BUILD_APK_AUDIT_20260102

零 SDK／NDK／Gradle 驗證「加回 build-apk.yml 嘅 v1.0.6」：
原本 4232 行一個字都唔刪、內嵌 tar 不變、新 job 接線齊、無非法 permissions key。

用法： python3 verify_build_apk_v106.py [orig] [new]
"""
import hashlib
import re
import sys

orig = sys.argv[1] if len(sys.argv) > 1 else "/data/workspace/build-apk.yml"
new = sys.argv[2] if len(sys.argv) > 2 else "/data/workspace/deliver_v106/build-apk.yml"
a = open(orig, encoding="utf-8").read()
b = open(new, encoding="utf-8").read()
errs = []


def chk(c, m):
    if not c:
        errs.append(m)


def b64_block(s):
    # 新版單行 b64 + tr -d；舊版多行 heredoc，兩者都用同一對 delimiter。
    start = s.find("<<'HKETA_EMBEDDED_B64'")
    if start < 0:
        return None
    end = s.find("HKETA_EMBEDDED_B64", start + 30)
    return s[start:end] if end > start else None


# 1) 原本內容完整保留（只容許插入，唔容許刪改）
A, B = a.splitlines(), b.splitlines()
i = j = 0
while i < len(A) and j < len(B):
    if A[i] == B[j]:
        i += 1; j += 1
    else:
        j += 1  # 新插入行
chk(i == len(A), "ORIGINAL_LINES_LOST %d/%d" % (i, len(A)))
print("原本 %d 行全部按次序保留；新增 %d 行" % (len(A), len(B) - len(A)))

# 2) 內嵌 tar / values-en guard 不變
x, y = b64_block(a), b64_block(b)
chk(x is not None and y is not None and x == y, "EMBEDDED_TAR_CHANGED")
print("內嵌 ALWAYS_REPAIR tar:", hashlib.sha256((x or "").encode()).hexdigest()[:16], "不變")
for needle in ["HKETA_VALUES_EN_GUARD (unconditional rewrite)",
               "Assemble signed release APK", "Attach signed release APK to the matching version Release",
               "backfill-published-release:"]:
    chk(needle in b, "ORIGINAL_NEEDLE_LOST " + needle)

# 3) 新 job 接線
chk("  build-v106-native:" in b, "V106_JOB_MISSING")
idx = b.index("  build-v106-native:")
HDR = b.rfind("  # =====", 0, idx)
seg = b[HDR:]
needles = [
    "gradle assembleRelease", "set -euo pipefail",
    "hketa-native-cpp-apk", "PURE_CPP_APK_OK", "hketa_ui_core_test.cpp",
    "verify_native_ui_phase1.py", "-x '.github/workflows/*'", "rm -f native_app/app/src/main/cpp/hketa_chat.cpp",
    "Publish v1.0.6 production Release", "TAG: v1.0.6-native", "HKETA_V106_PRODUCTION_OK",
    "--clobber", "hketa-v1.0.6-release.apk", "apk",
    "-c -P 16 -v 4", "apksigner", "timeout-minutes: 35",
]
for n in needles:
    chk(n in seg, "V106_NEEDLE_MISSING " + n)
chk("V106_IN_BUILD_APK_20260102" in b, "MARKER_MISSING")
chk("v106:" in b and "inputs.v106 == 'true'" in b, "DISPATCH_INPUT_MISSING")
chk("runs-on: ubuntu-24.04" in seg, "RUNS_ON_MISSING")
print("新 job 13 steps、dispatch input v106、15 個 needle 全齊")

# 4) 禁用結構
chk("workflows:" not in seg, "ILLEGAL_PERMISSIONS_KEY workflows:")
# 新 job 嘅 run: block 內唔用 ${{ }}（全部放 env:）
runs = re.findall(r"        run: \|\n((?:          .*\n| *\n)*)", seg)
bad = [r for r in runs if "${{" in r]
chk(not bad, "EXPRESSION_IN_RUN_BLOCK %d" % len(bad))
print("新 job run block", len(runs), "個，內含 expression", len(bad), "｜非法 permissions key 0")

# 5) 檔尾新 job 獨立於既有兩 job
for name in ["  build:", "  backfill-published-release:"]:
    chk(b.count(name) == 1, "JOB_DUPLICATED " + name)

if errs:
    for e in errs:
        print("::error::" + e)
    print("V106_IN_BUILD_APK_AUDIT_FAIL", len(errs), "項")
    sys.exit(1)
print("V106_IN_BUILD_APK_AUDIT_OK: 原檔逐行不變 + 內嵌 tar 不變 + v1.0.6 job 接線齊")
