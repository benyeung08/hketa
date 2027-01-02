#!/usr/bin/env python3
"""HKETA_V105_V106_SIGNING_CONSISTENCY_AUDIT_20260102

零 SDK／NDK／Gradle 驗證「build-apk.yml 嘅 v1.0.6 同 v1.0.5 app 簽名一致性」：
  - YAML 合法、build 42 / 其他 job 19 steps
  - 內嵌 ALWAYS_REPAIR tar 逐 byte 不變（唔觸發 SELF_HASH 還原）
  - 4 個新 step 齊、新 run block 內 0 個 ${{ }}
  - v1.0.5 顯式錨 needles、三重比對、SIGNING_CONSISTENCY.txt
  - 大 zip 99 檔、只改 1 檔、其餘 98 檔逐 byte 不變
用法： python3 verify_v105_v106_signing_consistency.py [舊workflow] [新workflow] [舊zip] [新zip]
"""
import sys, re, zipfile, hashlib

old_wf = sys.argv[1] if len(sys.argv) > 1 else "/tmp/wf_full_base.yml"
new_wf = sys.argv[2] if len(sys.argv) > 2 else "build-apk.yml"
old_zip = sys.argv[3] if len(sys.argv) > 3 else "/data/workspace/hketa-20261224-純C++重寫第一期.zip"
new_zip = sys.argv[4] if len(sys.argv) > 4 else "hketa-20261224-純C++重寫第一期.zip"
errs = []


def chk(c, m):
    if not c:
        errs.append(m)


def p(*a):
    print(*a)


o = open(old_wf, encoding="utf-8").read()
n = open(new_wf, encoding="utf-8").read()

# 1) YAML
try:
    import yaml
    d = yaml.safe_load(n)
    chk(isinstance(d, dict) and "jobs" in d, "YAML_JOBS_MISSING")
    jobs = d.get("jobs", {})
    build_steps = jobs.get("build", {}).get("steps", [])
    other = [k for k in jobs if k != "build"]
    bf_steps = sum(len(jobs[k].get("steps", [])) for k in other)
    p("YAML: build steps =", len(build_steps), "| 其他 job steps =", bf_steps)
    chk(len(build_steps) == 42, "BUILD_STEPS_NOT_42 %d" % len(build_steps))
    old_d = yaml.safe_load(o)
    old_bf = sum(len(old_d["jobs"][k].get("steps", [])) for k in old_d["jobs"] if k != "build")
    chk(bf_steps == old_bf, "BACKFILL_STEPS_CHANGED %d != %d" % (bf_steps, old_bf))
    chk(len(build_steps) - len(old_d["jobs"]["build"]["steps"]) == 4, "STEP_DELTA_NOT_4")
    names = [s.get("name", "") for s in build_steps]
    for nm in ["Assemble v1.0.6-native APK (same signing identity as main app)",
               "Verify v1.0.6-native signing parity",
               "Upload v1.0.6-native APK artifact",
               "Publish v1.0.6-native Release"]:
        chk(nm in names, "STEP_MISSING " + nm)
except ImportError:
    p("PyYAML 冇裝，改用文本計 steps")
    chk(n.count("\n      - name: ") - o.count("\n      - name: ") == 4, "STEP_DELTA_NOT_4")
except Exception as e:
    errs.append("YAML_PARSE_FAIL " + str(e))

# 2) 內嵌 tar base64 區塊逐 byte 不變
def b64block(s):
    # 現行 CI 版用 single-line b64 + tr -d + base64 -di；相容舊 heredoc 格式。
    pats = [r"tr -d '\[:space:\]' <<'HKETA_EMBEDDED_B64' \| base64 -di \| tar -xzf - -C \. -m --no-same-owner\n(.*?)\n\s*HKETA_EMBEDDED_B64",
            r"base64 -d <<'HKETA_EMBEDDED_B64' \| tar -xzf - -C \. -m --no-same-owner\n(.*?)\n\s*HKETA_EMBEDDED_B64"]
    for pat in pats:
        m = re.search(pat, s, re.S)
        if m:
            return m.group(1)
    return None
bo, bn = b64block(o), b64block(n)
chk(bo is not None and bn is not None, "EMBEDDED_B64_BLOCK_MISSING")
if bo and bn:
    chk(bo == bn, "EMBEDDED_TAR_CHANGED")
    p("內嵌 tar base64:", len(bo), "chars, SHA", hashlib.sha256(bo.encode()).hexdigest()[:12], "不變")

# 3) 新 step 嘅 run: 內 0 個 ${{ }}
start = n.index("      - name: Assemble v1.0.6-native APK")
end = n.index("      # 只附一個 .apk", start)
seg = n[start:end]
runs = re.findall(r"        run: \|\n((?:          .*\n| *\n)*)", seg)
chk(len(runs) == 3, "NEW_RUN_BLOCKS_NOT_3 %d" % len(runs))
for i, r in enumerate(runs):
    chk("${{" not in r, "EXPRESSION_IN_RUN_%d" % i)
p("新 steps 嘅 3 個 run block 內 ${{ }} =", sum("${{" in r for r in runs))

# 4) needles（原有 + 本輪 v1.0.5 錨）
needles = ["HKETA_V106_BUILD_APK_20260102", "HKETA_V106_SIGNING_PARITY_20260102",
           "HKETA_V105_V106_SIGNING_CONSISTENCY_20260102",
           "HKETA_NATIVE_KEYSTORE", "HKETA_KEYSTORE_PASSWORD", "HKETA_KEY_ALIAS",
           "HKETA_KEY_PASSWORD", "V106_SIGNING_PARITY_FAIL", "V106_PIN_PARITY_FAIL",
           "V105_FP_UNREADABLE", "V105_V106_SIGNING_CONSISTENCY_FAIL",
           "HKETA_V106_SIGNING_PARITY_OK", "HKETA_V105_V106_SIGNING_CONSISTENCY_OK",
           "HKETA_V106_BUILD_APK_OK", "HKETA_VERSION_CHAIN_SIGNING_20260102",
           "verify_version_chain_signing.py", "v1.0.6-native", "gradle assembleRelease",
           "--clobber", "set -euo pipefail",
           "gh release download v1.0.5 -p SIGNING_FINGERPRINT.txt",
           "SIGNING_CONSISTENCY.txt", "dev-signing-sha256.txt",
           'FPM == FPV == FP105', 'if [ "$FPM" != "$FP105" ] || [ "$FPV" != "$FP105" ]']
for x in needles:
    chk(x in n, "NEEDLE_MISSING " + x)
for x in ["HKETA_V106_BUILD_APK_20260102", "HKETA_NATIVE_KEYSTORE",
          "HKETA_V105_V106_SIGNING_CONSISTENCY_20260102"]:
    chk(x not in o, "OLD_WF_ALREADY_HAS " + x)
chk("HKETA_VERSION_CHAIN_SIGNING_20260102" in o, "VERSION_CHAIN_BASE_LOST")

# 5) gradle signingConfig + 大 zip
z = zipfile.ZipFile(new_zip)
chk(z.testzip() is None, "NEW_ZIP_CORRUPT")
names = [x for x in z.namelist() if not x.endswith("/")]
chk(len(names) == 99, "NEW_ZIP_NOT_99 %d" % len(names))
g = z.read("native_app/app/build.gradle.kts").decode()
for x in ["HKETA_V106_SIGNING_PARITY_20260102", "HKETA_NATIVE_KEYSTORE",
          "HKETA_KEYSTORE_PASSWORD", "HKETA_KEY_ALIAS", "hketa-debug.keystore",
          "hketa-dev-2026", 'versionName = "1.0.6-native"', "versionCode = 7"]:
    chk(x in g, "GRADLE_NEEDLE_MISSING " + x)
chk('create("hketaDev")' in g, "SIGNING_CONFIG_LOST")
zo = zipfile.ZipFile(old_zip)
diff = [x for x in names if x != "native_app/app/build.gradle.kts" and zo.read(x) != z.read(x)]
chk(not diff, "ZIP_OTHER_FILES_CHANGED " + str(diff))
p("大 zip: 99 檔, 只改 1 檔, 其餘 98 檔逐 byte 不變")

if errs:
    for e in errs:
        print("::error::" + e)
    print("HKETA_V105_V106_SIGNING_CONSISTENCY_AUDIT_FAIL", len(errs), "項")
    sys.exit(1)
print("HKETA_V105_V106_SIGNING_CONSISTENCY_AUDIT_OK: %d+%d steps / 內嵌 tar 不變 / 4 新 steps / v1.0.5 顯式錨 / 三重簽名硬閘 全綠" % (len(build_steps), bf_steps))
