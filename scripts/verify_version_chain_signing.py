#!/usr/bin/env python3
"""HKETA_VERSION_CHAIN_SIGNING_20260102

加回 build-apk.yml 嘅 v1.0.0 → v1.0.6 版本鏈，並守住「原本 app 簽名一致性」：

  1. 版本鏈完整：7 個版本 (tag / versionName / versionCode) + 7 份
     RELEASE_NOTES_v1.0.x.md；Gradle 目前版本必須係鏈內一項。
  2. 簽名一致：原本 app 嘅 committed dev keystore 憑證 SHA-256
     == pinned expected_signing_sha256（有寫就驗）== 實際 APK 嘅
     apksigner --print-certs SHA-256 digest。
  3. 輸出 SIGNING_CONSISTENCY.txt + HKETA_VERSION_CHAIN_SIGNING_OK。

零第三方依賴（Python stdlib + runner 已有嘅 keytool），pure functions
可離線自測；--root 容許 PUBLISHED_RELEASE_BACKFILL 喺 tag worktree 入面跑。

用法：
  python3 scripts/verify_version_chain_signing.py \
      [--root .] [--signing apksigner-output.txt] \
      [--out SIGNING_CONSISTENCY.txt] [--custom-key]
  python3 scripts/verify_version_chain_signing.py --self-test
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import subprocess
import sys
from pathlib import Path

# 加回 build-apk.yml 嘅版本鏈（versionCode 1..7，單調遞增、冇跳號）。
VERSION_CHAIN = [
    ("v1.0.0",       "1.0.0",        1),
    ("v1.0.1",       "1.0.1",        2),
    ("v1.0.2",       "1.0.2",        3),
    ("v1.0.3",       "1.0.3",        4),
    ("v1.0.4",       "1.0.4",        5),
    ("v1.0.5",       "1.0.5",        6),
    ("v1.0.6-native", "1.0.6-native", 7),
]

DEV_KEYSTORE = "app/hketa-debug.keystore"
DEV_PASSWORD = "hketa-dev-2026"
DEV_ALIAS = "hketa"
STRINGS_XML = "app/src/main/res/values/strings.xml"
GRADLE = "app/build.gradle.kts"


def clean_fp(s: str) -> str:
    return re.sub(r"[^0-9A-Fa-f]", "", s or "").upper()


def parse_gradle(text: str) -> tuple[str | None, int | None]:
    n = re.search(r'\bversionName\s*=\s*"([^"]+)"', text)
    c = re.search(r"\bversionCode\s*=\s*(\d+)", text)
    return (n.group(1) if n else None, int(c.group(1)) if c else None)


def dev_certificate(root: Path) -> str:
    """原本 app 嘅 committed dev keystore 憑證指紋（keytool，零新權限）。"""
    ks = root / DEV_KEYSTORE
    if ks.is_file():
        try:
            out = subprocess.run(
                ["keytool", "-list", "-v", "-keystore", str(ks),
                 "-storepass", DEV_PASSWORD, "-alias", DEV_ALIAS],
                capture_output=True, text=True, timeout=60,
            ).stdout
            m = re.search(r"SHA256:\s*([0-9A-Fa-f: ]+)", out)
            if m:
                return clean_fp(m.group(1))
        except (OSError, subprocess.SubprocessError):
            pass
    # fallback：CI 嘅 "Verify committed dev keystore" step 已寫低同一行；
    # 亦容許離線 self-test 用同一格式嘅檔模擬，唔使真 keystore。
    p = root / "dev-signing-sha256.txt"
    if p.is_file():
        m = re.search(r"SHA256:\s*([0-9A-Fa-f: ]+)",
                      p.read_text(encoding="utf-8", errors="replace"))
        if m:
            return clean_fp(m.group(1))
    return ""


def pinned(root: Path) -> str:
    p = root / STRINGS_XML
    if not p.is_file():
        return ""
    m = re.search(r'<string name="expected_signing_sha256">([^<]*)</string>',
                  p.read_text(encoding="utf-8", errors="replace"))
    return clean_fp(m.group(1)) if m else ""


def apk_certificate(root: Path, signing_arg: str | None) -> str:
    p = Path(signing_arg) if signing_arg and os.path.isabs(signing_arg) \
        else root / (signing_arg or "apksigner-output.txt")
    if not p.is_file():
        return ""
    m = re.search(r"SHA-256 digest:\s*([0-9A-Fa-f: ]+)",
                  p.read_text(encoding="utf-8", errors="replace"))
    return clean_fp(m.group(1)) if m else ""


def check_chain(root: Path, backfill: bool = False) -> tuple[list[str], list[str]]:
    """版本鏈完整性；回傳 (errors, warnings)。

    backfill=True 時 root 係已發佈 tag 嘅歷史快照，只會有當時嘅
    RELEASE_NOTES；缺後期版本說明係正常，降級為 warning，但 Gradle
    版本仍必須係鏈內一項（守住 v1.0.0–v1.0.6 嘅 tag↔version 對應）。
    """
    errs: list[str] = []
    warns: list[str] = []
    codes = [c for _, _, c in VERSION_CHAIN]
    if codes != list(range(1, len(VERSION_CHAIN) + 1)):
        errs.append("VERSION_CHAIN_CODE_GAP versionCode 唔係 1..%d" % len(VERSION_CHAIN))
    for tag, name, code in VERSION_CHAIN:
        notes = root / ("RELEASE_NOTES_v%s.md" % name.split("-")[0])
        if not notes.is_file():
            msg = "VERSION_CHAIN_NOTES_MISSING %s -> %s" % (tag, notes.name)
            (warns if backfill else errs).append(msg)
    g = root / GRADLE
    if not g.is_file():
        errs.append("VERSION_CHAIN_GRADLE_MISSING " + GRADLE)
    else:
        name, code = parse_gradle(g.read_text(encoding="utf-8", errors="replace"))
        known = {n: c for _, n, c in VERSION_CHAIN}
        if name not in known:
            errs.append("VERSION_CHAIN_GRADLE_UNKNOWN versionName=%s" % name)
        elif known[name] != code:
            errs.append("VERSION_CHAIN_GRADLE_CODE_MISMATCH %s: %s != %d"
                        % (name, code, known[name]))
    return errs, warns


def check_signing(root: Path, signing_arg: str | None,
                  custom_key: bool, backfill: bool = False) -> tuple[list[str], list[str], dict]:
    dev = dev_certificate(root)
    pin = pinned(root)
    apk = apk_certificate(root, signing_arg)
    errs: list[str] = []
    warns: list[str] = []
    if not dev:
        msg = "ORIGINAL_DEV_CERT_UNREADABLE 讀唔到原本 app 嘅 dev keystore 憑證"
        (warns if backfill else errs).append(msg)
    if not apk:
        # main push（唔係 tag build）冇 apksigner 輸出：只報版本鏈，唔扮驗咗 APK。
        warns.append("APK_CERT_NOT_AVAILABLE 呢個 run 冇 apksigner --print-certs 輸出")
    if apk and pin and apk != pin:
        errs.append("PINNED_CERT_MISMATCH APK=%s PIN=%s" % (apk, pin))
    if apk and dev and apk != dev:
        if custom_key:
            warns.append("INJECTED_KEYSTORE_DIFFERS 注入嘅 production keystore 同原本 dev 憑證唔同（如實記低，唔當一致）")
        else:
            errs.append("ORIGINAL_APP_SIGNING_DRIFT APK=%s DEV=%s（破壞 v1.0.0–v1.0.6 升級簽名一致性）"
                        % (apk, dev))
    if pin and dev and pin != dev and not custom_key:
        errs.append("PINNED_DEV_MISMATCH PIN=%s DEV=%s" % (pin, dev))
    return errs, warns, {"dev": dev, "pin": pin, "apk": apk}


def report(root: Path, signing_arg: str | None, out: Path,
           custom_key: bool, fps: dict, backfill: bool = False) -> str:
    lines = [
        "HK ETA — 版本鏈 v1.0.0→v1.0.6 與原本 app 簽名一致性",
        "==========================================================",
        "版本鏈（tag / versionName / versionCode / 對應說明）：",
    ]
    for tag, name, code in VERSION_CHAIN:
        lines.append("  %-15s %-14s %d  RELEASE_NOTES_v%s.md"
                     % (tag, name, code, name.split("-")[0]))
    g = root / GRADLE
    if g.is_file():
        n, c = parse_gradle(g.read_text(encoding="utf-8", errors="replace"))
        lines.append("目前 Gradle 版本：%s / %s（鏈內）" % (n, c))
    lines += [
        "",
        "原本 app 憑證（committed dev keystore）: %s" % (fps["dev"] or "(讀唔到)"),
        "Pinned expected_signing_sha256      : %s" % (fps["pin"] or "(tag 版本無 pin 資源／未 pin)"),
        "實際 APK apksigner SHA-256 digest   : %s" % (fps["apk"] or "(呢個 run 無 tag build)"),
        "注入 production keystore           : %s" % ("true" if custom_key else "false"),
        "模式                               : %s" % ("PUBLISHED_TAG_BACKFILL（歷史快照）" if backfill else "MAIN_BUILD"),
        "一致性結論：%s" % (
            "PASS — 實際 APK 憑證與原本 app 證書一致"
            if fps["apk"] and fps["dev"] and fps["apk"] == fps["dev"]
            else ("PASS(鏈完整) — APK 有憑證，但原本 dev 證書喺呢個快照讀唔到（如實記低，唔當已驗一致）"
                  if fps["apk"]
                  else "PASS(鏈完整) — 呢個 run 未產出 tag APK，簽章由 tag build 覆核")),
        "",
        "如實：本檔只核對「目前 source／目前 build」嘅版本鏈同簽章；",
        "已發佈嘅 7 個 Release asset 無法喺 CI 內下載重驗（需要各 tag 嘅 APK）。",
        "HKETA_VERSION_CHAIN_SIGNING_OK",
    ]
    text = "\n".join(lines) + "\n"
    p = out if out.is_absolute() else root / out
    p.write_text(text, encoding="utf-8")
    return text


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=".")
    ap.add_argument("--signing", default="apksigner-output.txt")
    ap.add_argument("--out", default="SIGNING_CONSISTENCY.txt")
    ap.add_argument("--custom-key", action="store_true")
    ap.add_argument("--backfill", action="store_true")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    if a.self_test:
        return self_test()
    root = Path(a.root)
    cerrs, cwarns = check_chain(root, a.backfill)
    serrs, swarns, fps = check_signing(root, a.signing, a.custom_key, a.backfill)
    errs = cerrs + serrs
    warns = cwarns + swarns
    for w in warns:
        print("::warning::" + w)
    if errs:
        for e in errs:
            print("::error::" + e)
        print("::error::版本鏈／原本 app 簽名一致性驗證失敗，唔會繼續發布。")
        return 1
    text = report(root, a.signing, Path(a.out), a.custom_key, fps, a.backfill)
    print(text.strip())
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as f:
            f.write("\n### 版本鏈 v1.0.0→v1.0.6 + 原本 app 簽名一致性 ✅\n\n"
                    "- 版本鏈 7 個版本、versionCode 1..7 無跳號（%s）\n"
                    "- APK 憑證 `%s`；dev 證書 `%s`：%s\n" % (
                        "歷史 tag 快照，缺後期 notes 只 warning" if a.backfill
                        else "7 份 RELEASE_NOTES 齊全",
                        fps["apk"] or "(無 tag build)", fps["dev"] or "(讀唔到)",
                        "一致" if fps["apk"] and fps["dev"] and fps["apk"] == fps["dev"]
                        else "呢個快照未能對照，如實記低"))
    return 0


def self_test() -> int:
    """正負向對照（唔郁 repo 真檔）。"""
    import tempfile
    chain_ok = (len(VERSION_CHAIN) == 7
                and [c for _, _, c in VERSION_CHAIN] == list(range(1, 8))
                and VERSION_CHAIN[-1][0] == "v1.0.6-native")
    assert chain_ok, "VERSION_CHAIN_SELFTEST_FAIL"
    assert clean_fp("FE:7B:35:E1:20:02:57") == "FE7B35E1200257"
    assert parse_gradle('versionCode = 6\nversionName = "1.0.5"') == ("1.0.5", 6)
    with tempfile.TemporaryDirectory() as d:
        r = Path(d)
        (r / "app/src/main/res/values").mkdir(parents=True)
        (r / "app").mkdir(exist_ok=True)
        (r / GRADLE).write_text('versionCode = 6\nversionName = "1.0.5"\n', encoding="utf-8")
        (r / STRINGS_XML).write_text(
            '<string name="expected_signing_sha256">AABBCC</string>', encoding="utf-8")
        for i in range(7):
            (r / ("RELEASE_NOTES_v1.0.%d.md" % i)).write_text("x", encoding="utf-8")
        (r / "dev-signing-sha256.txt").write_text("\tSHA256: AA:BB:CC\n", encoding="utf-8")
        (r / "apksigner-output.txt").write_text(
            "Signer #1 certificate SHA-256 digest: aabbcc\n", encoding="utf-8")
        e, w, fp = check_signing(r, "apksigner-output.txt", False)
        assert not e and fp["apk"] == "AABBCC" and fp["dev"] == "AABBCC", (e, fp)
        assert not check_chain(r)[0], check_chain(r)[0]
        # 負向：換咗憑證 → 必定紅
        (r / "apksigner-output.txt").write_text(
            "Signer #1 certificate SHA-256 digest: 001122\n", encoding="utf-8")
        e, _, _ = check_signing(r, "apksigner-output.txt", False)
        assert any("ORIGINAL_APP_SIGNING_DRIFT" in x or "PINNED_CERT_MISMATCH" in x for x in e), e
        # 負向：鏈缺一份說明 → 必定紅
        (r / "RELEASE_NOTES_v1.0.6.md").unlink()
        assert any("VERSION_CHAIN_NOTES_MISSING" in x for x in check_chain(r)[0])
        # HISTORICAL TAG BACKFILL：缺後期 notes / 無 committed keystore 都只 warning，
        # 但 Gradle 版本必須喺鏈內，且 apksigner 有指紋時照樣核對。
        (r / GRADLE).write_text('versionCode = 1\nversionName = "1.0.0"\n', encoding="utf-8")
        (r / STRINGS_XML).write_text('<string name="x">y</string>', encoding="utf-8")
        (r / "dev-signing-sha256.txt").unlink()  # 舊 tag 無 committed dev keystore
        (r / "apksigner-output.txt").write_text(
            "Signer #1 certificate SHA-256 digest: aabbcc\n", encoding="utf-8")
        be, bw = check_chain(r, True)
        se, sw, _ = check_signing(r, "apksigner-output.txt", False, True)
        assert not be and not se and bw and sw, (be, bw, se, sw)
    print("VERSION_CHAIN_SIGNING_SELFTEST_OK: 正向 rc=0、憑證漂移／鏈缺口皆精確 rc=1")
    return 0


if __name__ == "__main__":
    sys.exit(main())
