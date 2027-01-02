#!/usr/bin/env python3
"""重做「只有 v1.0.6」嘅 build-apk.yml（HKETA_ONLY_V106_WORKFLOW_20260102）。

用户要求：build-apk.yml 只做 v1.0.6，唯一保留嘅跨版本嘢係
「延續 v1.0.5 嘅 app 簽名一致性」。

做法：由已驗證嘅 unzip-native-cpp.yml 抽出 v1.0.6 建構段（keystore →
JDK → SDK → gradle → 0-dex → 16KB → cross-version signing → artifact →
production Release），前面換成一個純 Checkout + 由根 zip 解壓（唔 commit、
唔 push），完全刪走：
  - 38 個主線 v1.0.5 steps（HKETA_ALWAYS_REPAIR / Preflight /
    Kotlin contract / apksigner attach 等）
  - 20 個 backfill steps
  - 任何 v1.0.5 組裝／attach／tag worktree

簽名一致性改為真正「延續」而非只用 zip 內 dev key 自比：
  baseline (v1.0.5 dev key，隨大 zip 附帶，keytool 真計)
  == v1.0.6 keystore == v1.0.6 APK cert == v1.0.5 已發佈 Release 錨
  (SIGNING_FINGERPRINT.txt)。錨攞唔到直接 rc=1，唔假綠。
"""
SRC = "/data/workspace/unzip-native-cpp.yml"
OUT = "/data/workspace/v105_v106_work/build-apk.yml"

s = open(SRC, encoding="utf-8").read()
start = s.index("      # ---- 以下同原本 build-native-apk.yml")
core = s[start:]

# 1) 開頭接縫註釋換成新說明
core = core.replace(
    "      # ---- 以下同原本 build-native-apk.yml，縫入同一 job 嘅同一工作區 ----\n",
    "      # ---- HKETA_ONLY_V106_WORKFLOW_20260102：本 workflow 只有 v1.0.6 ----\n"
    "      # 主線 v1.0.5 組裝、ALWAYS_REPAIR、Preflight、backfill 全部唔喺度。\n"
    "      # 唯一同 v1.0.5 有關嘅係下面兩段簽名一致性：\n"
    "      #   Resolve shared ... / Verify cross-version signing consistency ...\n",
    1,
)

# 2) baseline keystore 改由大 zip 解壓出嘅 v1.0.5 dev key（已 keytool 實證
#    同完整樹 app/hketa-debug.keystore 逐 byte 相同、指紋 FE7B35E1…）。
core = core.replace(
    "          DEV=app/hketa-debug.keystore\n"
    "          [ -f \"$DEV\" ] || { echo \"::error::V105_DEV_KEYSTORE_MISSING 搵唔到 v1.0.5 keystore\"; exit 1; }\n",
    "          # 大 zip 內 native_app/app/hketa-debug.keystore 就係 v1.0.5 嗰張\n"
    "          # dev 憑證（keytool SHA256 FE:7B:35:E1:…20:02:57，同完整樹\n"
    "          # app/hketa-debug.keystore 2790 B 逐 byte 一致）。\n"
    "          DEV=native_app/app/hketa-debug.keystore\n"
    "          [ -f \"$DEV\" ] || { echo \"::error::V105_DEV_KEYSTORE_MISSING 搵唔到 v1.0.5 keystore\"; exit 1; }\n",
    1,
)

# 3) gradle 讀嘅 env 名一定要寫入 GITHUB_ENV。
# 原 unzip workflow 只寫 HKETA_RELEASE_KEYSTORE，但 native_app gradle 嘅
# storeFile 讀 HKETA_NATIVE_KEYSTORE；注入 production key 時會出現
# 「keystore 用 zip 內 dev key、密碼用 production」→ 直接簽章失敗。
# 另外 secrets 未設時 step env 展開成空字串，System.getenv 拎到 "" 唔會行
# gradle 個 ?: fallback，所以兩分支都要明確寫 4 個名。
core = core.replace(
    "            echo \"HKETA_RELEASE_KEYSTORE=$PWD/native_app/app/hketa-release.keystore\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_KEYSTORE_PASSWORD=$HKETA_KEYSTORE_PASSWORD\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_KEY_ALIAS=${HKETA_KEY_ALIAS:-hketa}\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_KEY_PASSWORD=${HKETA_KEY_PASSWORD:-$HKETA_KEYSTORE_PASSWORD}\" >> \"$GITHUB_ENV\"\n",
    "            echo \"HKETA_RELEASE_KEYSTORE=$PWD/native_app/app/hketa-release.keystore\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_NATIVE_KEYSTORE=$PWD/native_app/app/hketa-release.keystore\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_KEYSTORE_PASSWORD=$HKETA_KEYSTORE_PASSWORD\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_KEY_ALIAS=${HKETA_KEY_ALIAS:-hketa}\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_KEY_PASSWORD=${HKETA_KEY_PASSWORD:-$HKETA_KEYSTORE_PASSWORD}\" >> \"$GITHUB_ENV\"\n",
    1,
)
core = core.replace(
    "          else\n"
    "            KS=\"$DEV\"\n"
    "            PASS=hketa-dev-2026\n"
    "            ALIAS=hketa\n"
    "            echo \"No HKETA_KEYSTORE_BASE64: falling back to committed dev key (identical certificate).\"\n"
    "          fi\n",
    "          else\n"
    "            KS=\"$DEV\"\n"
    "            PASS=hketa-dev-2026\n"
    "            ALIAS=hketa\n"
    "            # gradle signingConfig 明確指向同一張 v1.0.5 dev 憑證；\n"
    "            # 唔寫呢 4 個名，空 secrets 會令 gradle 用空密碼簽，直接紅。\n"
    "            echo \"HKETA_NATIVE_KEYSTORE=$PWD/$DEV\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_KEYSTORE_PASSWORD=hketa-dev-2026\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_KEY_ALIAS=hketa\" >> \"$GITHUB_ENV\"\n"
    "            echo \"HKETA_KEY_PASSWORD=hketa-dev-2026\" >> \"$GITHUB_ENV\"\n"
    "            echo \"No HKETA_KEYSTORE_BASE64: falling back to committed dev key (identical certificate).\"\n"
    "          fi\n",
    1,
)

# 4) cross-version step 補 env + 顯式 v1.0.5 Release 錨
old_head = """      - name: Verify cross-version signing consistency (v1.0.5 <-> v1.0.6)
        run: |
          set -euo pipefail
          python3 - <<'PY'
"""
new_head = """      - name: Verify cross-version signing consistency (v1.0.5 <-> v1.0.6)
        env:
          GH_TOKEN: ${{ github.token }}
          GH_REPO: ${{ github.repository }}
        run: |
          set -euo pipefail
          # 顯式 v1.0.5 錨：已發佈 Release 嘅 SIGNING_FINGERPRINT.txt。
          # 「延續 v1.0.5 app 簽名」唔可以只靠 zip 內 dev key 自比，
          # 一定要對返用户實際裝緊嗰份 v1.0.5 嘅憑證；攞唔到就紅，唔假綠。
          rm -rf /tmp/hketa-v105-anchor
          gh release download v1.0.5 -p SIGNING_FINGERPRINT.txt \\
            -D /tmp/hketa-v105-anchor --clobber --repo "$GITHUB_REPOSITORY" \\
            || { echo "::error::V105_RELEASE_ANCHOR_MISSING 攞唔到 v1.0.5 Release 簽章指紋"; exit 1; }
          grep -m1 'SHA-256:' /tmp/hketa-v105-anchor/SIGNING_FINGERPRINT.txt \\
            | cut -d: -f2- | tr -d ' :' | tr 'a-f' 'A-F' > v105-release-anchor.txt
          [ "$(wc -c < v105-release-anchor.txt)" -ge 64 ] \\
            || { echo "::error::V105_ANCHOR_FORMAT_BAD"; exit 1; }
          echo "v1.0.5 released anchor: $(cat v105-release-anchor.txt)"
          python3 - <<'PY'
"""
assert core.count(old_head) == 1
core = core.replace(old_head, new_head, 1)

# 4) Python 閘加入 anchor 對帳
core = core.replace(
    "          apk = norm((re.search(r'SHA-256 digest[^:]*:\\s*([0-9A-Fa-f: ]+)',\n"
    "                      rd('apksigner-output.txt')) or [None,''])[1])\n"
    "          baseline = pin or dev\n",
    "          apk = norm((re.search(r'SHA-256 digest[^:]*:\\s*([0-9A-Fa-f: ]+)',\n"
    "                      rd('apksigner-output.txt')) or [None,''])[1])\n"
    "          anchor = norm(rd('v105-release-anchor.txt'))\n"
    "          baseline = pin or dev\n",
    1,
)
core = core.replace(
    "          if ks and apk and ks != apk: errs.append('V106_KEYSTORE_APK_MISMATCH')\n",
    "          if ks and apk and ks != apk: errs.append('V106_KEYSTORE_APK_MISMATCH')\n"
    "          if len(anchor) != 64: errs.append('V105_ANCHOR_MISSING')\n"
    "          if len(anchor) == 64 and baseline and anchor != baseline:\n"
    "              errs.append('V105_RELEASE_ANCHOR_CONFLICT v1.0.5 Release=%s baseline=%s' % (anchor, baseline))\n"
    "          if len(anchor) == 64 and apk and anchor != apk:\n"
    "              errs.append('V105_V106_SIGNING_CONSISTENCY_FAIL v1.0.5=%s v1.0.6=%s' % (anchor, apk))\n",
    1,
)
core = core.replace(
    "              'v106_apk_cert   : ' + apk,\n",
    "              'v106_apk_cert   : ' + apk,\n"
    "              'v105_release_anchor : ' + anchor,\n",
    1,
)
core = core.replace(
    "              'baseline_source : ' + ('pinned expected_signing_sha256' if pin else 'app/hketa-debug.keystore'),\n",
    "              'baseline_source : ' + ('pinned expected_signing_sha256' if pin else 'native_app/app/hketa-debug.keystore (v1.0.5 dev key)'),\n",
    1,
)

# 「只有 v1.0.6」：Release notes／註釋都唔再描述舊版現況。
core = core.replace(
    "          # 之前只有 Actions artifact，Release 頁最新仍係 v1.0.5，用户會裝錯舊 APK。\n",
    "          # 由已驗證簽章嘅同一個 APK 建立／更新 v1.0.6-native Release asset。\n",
    1,
)
core = core.replace(
    "          v1.0.5 three languages (347 names each) and 22 icon files restored; chat module removed.\n",
    "          Three languages (347 names each) and 22 icon files restored; chat module removed.\n",
    1,
)

HEADER = """# HKETA_ONLY_V106_WORKFLOW_20260102
# 重做：呢份 build-apk.yml **只有 v1.0.6**。
# 刪走咗 38 個主線 v1.0.5 steps、20 個 backfill steps、ALWAYS_REPAIR
# 內嵌 tar、Preflight 256 檔、Kotlin contract、任何 v1.0.5 組裝／attach。
# 唯一保留嘅跨版本邏輯係「延續 v1.0.5 嘅 app 簽名一致性」：
#   Resolve shared v1.0.5 <-> v1.0.6 signing keystore
#   Verify cross-version signing consistency (v1.0.5 <-> v1.0.6)
# 真實 repo 狀態：根目錄只有 .github/workflows + 大 zip，
# 所以本 workflow 自解壓 source、自帶全部閘，零 scripts/、零 app/ 依賴。
name: Build
on:
  push:
    branches: [main]
  workflow_dispatch:

permissions:
  contents: write

jobs:
  build-v106:
    name: Build HK ETA v1.0.6 (pure C++ / NativeActivity)
    runs-on: ubuntu-24.04
    timeout-minutes: 45
    steps:
      - name: Checkout
        uses: actions/checkout@v5

      # 只由大 zip 還原純 C++ source；唔 commit、唔 push、唔掂 workflow 檔。
      # 舊 unzip-native-cpp.yml 第一個 step 會 commit + push，會撞
      # GITHUB_TOKEN 唔准 push workflow 檔嘅限制；本版唔需要。
      # ZIP_DISCOVERY_20260102：上一版寫死中文檔名，runner checkout 出嚟
      # 對唔上就 V106_SOURCE_ZIP_MISSING。
      # ALREADY_MATERIALISED_20260102：再上一版只識搵 zip，但真實 repo
      # 已經由 unzip workflow 解壓晒（根目錄有 native_app／scripts／docs／
      # README_NOTES，且 zip 已被刪走），結果報 V106_NO_ZIP_IN_ROOT。
      # 而家次序：已解壓 source 合格 → 直接跳過；否則先至自動搵 zip 解壓。
      # 兩條路都用同一套完整性條件，唔假綠。
      - name: Materialise pure-C++ source from root zip
        run: |
          set -euo pipefail
          echo '::group::Repo root diagnostics'
          ls -la
          echo 'Tracked zip files:'
          git ls-files '*.zip' || true
          echo '::endgroup::'
          # 完整性條件（zip 同已解壓樹共用）：gradle + v1.0.5 dev key +
          # versionName + native_app 下至少 90 個檔案（zip 本身恰好 99 檔）。
          check_source() {
            [ -f native_app/app/build.gradle.kts ] || return 1
            [ -f native_app/app/hketa-debug.keystore ] || return 1
            grep -q 'versionName = "1.0.6-native"' native_app/app/build.gradle.kts || return 1
            [ "$(find native_app -type f | wc -l)" -ge 90 ] || return 1
          }
          SOURCE_FROM=''
          if check_source; then
            SOURCE_FROM='already-materialised'
            echo "NATIVE_APP_ALREADY_MATERIALISED files=$(find native_app -type f | wc -l)"
          else
            ZIP="$(python3 - <<'PY' || exit 1
          import glob, os, sys, zipfile
          cands = sorted(set(glob.glob('*.zip') + glob.glob('*/*.zip') + glob.glob('*/*/*.zip')))
          cands = [p for p in cands if not p.startswith(('.git/', '.github/'))]
          print('ZIP_CANDIDATES ' + repr(cands), file=sys.stderr)
          if not cands:
              print('::error::V106_NO_SOURCE_AND_NO_ZIP 根目錄（連 2 層）冇「合格」已解壓 native_app'
                    '（可能殘缺／缺 gradle／缺 dev key／少過 90 檔），亦冇任何 .zip；'
                    '實際檔案：' + ', '.join(repr(x) for x in sorted(os.listdir('.'))), file=sys.stderr)
              sys.exit(1)
          ok = []
          for p in cands:
              try:
                  z = zipfile.ZipFile(p)
                  names = [n for n in z.namelist() if not n.endswith('/')]
                  if ('native_app/app/build.gradle.kts' in names and
                      'native_app/app/hketa-debug.keystore' in names and
                      len(names) == 99):
                      ok.append(p)
                  else:
                      print('ZIP_REJECT %r: %d 檔／缺 native_app source' % (p, len(names)), file=sys.stderr)
              except Exception as e:
                  print('ZIP_REJECT %r: %s' % (p, e), file=sys.stderr)
          if not ok:
              print('::error::V106_SOURCE_ZIP_INVALID 冇任何 zip 含 99 檔 native_app source + v1.0.5 dev key',
                    file=sys.stderr)
              sys.exit(1)
          print('ZIP_SELECTED ' + ok[0], file=sys.stderr)
          print(ok[0])
          PY
          )"
            echo "ZIP=$ZIP"
            unzip -tq "$ZIP"
            unzip -o -q -DD "$ZIP" -d . -x '.github/workflows/*'
            SOURCE_FROM="$ZIP"
          fi
          check_source || { echo "::error::V106_SOURCE_INCOMPLETE 解壓／已存在嘅 native_app 唔完整"; exit 1; }
          [ -f native_app/app/build.gradle.kts ] || { echo "::error::V106_GRADLE_MISSING"; exit 1; }
          [ -f native_app/app/hketa-debug.keystore ] || { echo "::error::V105_DEV_KEY_MISSING"; exit 1; }
          echo "HKETA_ONLY_V106_SOURCE_OK: native_app $(find native_app -type f | wc -l) 檔 + v1.0.5 dev key (from $SOURCE_FROM)"
          echo "### v1.0.6 source: \`$SOURCE_FROM\` (零 commit / 零 push)" >> "$GITHUB_STEP_SUMMARY"

"""

open(OUT, "w", encoding="utf-8").write(HEADER + core)
print("寫出", OUT, len((HEADER + core).encode()), "B")
