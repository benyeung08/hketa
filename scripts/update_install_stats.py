#!/usr/bin/env python3
"""Refresh the repo-side cumulative-download snapshot from GitHub Releases API.

ABOUT_APP_PAGE / GITHUB_DOWNLOAD_STATS —「用 GitHub 做後端顯示實時累計下載數量」。

檔名沿用歷史 install_stats.json；**語義已由「累計安裝裝置數量」改為
「實時累計下載數量」**。GitHub 根本冇「已安裝裝置數」API，本版唔再聲稱、
唔再推算任何裝置數，只如實累加官方真正有嘅 download_count。

呢個腳本讀 Releases API 嘅 .apk asset download_count，累加成
「所有 Release APK 嘅累計下載次數」並寫入 repo 根目錄嘅
install_stats.json（kind=download_total）。**App 本身唔讀呢份檔**：
App 直接打實時 Releases API 攞最新數字；呢份只係可讀快照／CI 產物。

失敗一律 exit 1 且**唔郁舊檔**，避免用 0 冒充統計。
"""
from __future__ import annotations

import argparse
import datetime
import json
import os
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "install_stats.json"
API = "https://api.github.com/repos/{repo}/releases?per_page=100"
UA = "hketa-android/1.0 (download stats generator)"


def fetch(repo: str, attempts: int = 3) -> dict:
    if not repo or "/" not in repo:
        raise ValueError("repo 要係 owner/repo 格式")
    last = ""
    for i in range(attempts):
        req = urllib.request.Request(
            API.format(repo=repo),
            headers={
                "User-Agent": UA,
                "Accept": "application/vnd.github+json",
                "X-GitHub-Api-Version": "2022-11-28",
            },
        )
        token = os.environ.get("GITHUB_TOKEN", "").strip()
        if token:
            req.add_header("Authorization", "Bearer " + token)
        try:
            with urllib.request.urlopen(req, timeout=25) as r:
                raw = r.read()
            data = json.loads(raw)
            break
        except urllib.error.HTTPError as e:
            last = "HTTP " + str(e.code) + " " + str(e.reason)
            if e.code not in (403, 429) or i == attempts - 1:
                raise RuntimeError(last)
            time.sleep(2 * (i + 1))
        except Exception as e:
            last = str(e)
            if i == attempts - 1:
                raise
            time.sleep(2 * (i + 1))
    else:
        raise RuntimeError(last)
    if not isinstance(data, list):
        msg = data.get("message", "not a release array") if isinstance(data, dict) else "not a release array"
        raise RuntimeError("GitHub: " + str(msg))
    total = 0
    apks = 0
    for rel in data:
        for a in rel.get("assets", []):
            if str(a.get("name", "")).lower().endswith(".apk"):
                apks += 1
                total += int(a.get("download_count", 0) or 0)
    return {
        "count": total,
        "releases": len(data),
        "apk_assets": apks,
        "latest_tag": (data[0].get("tag_name", "") if data else ""),
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default="benyeung08/hketa")
    args = ap.parse_args()
    now = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M UTC")
    try:
        s = fetch(args.repo)
    except Exception as e:
        print("讀取 GitHub Releases 失敗：" + str(e), file=sys.stderr)
        print("install_stats.json 保持不變，唔補假數字。", file=sys.stderr)
        return 1
    doc = {
        "kind": "download_total",
        "count": s["count"],
        "releases": s["releases"],
        "apk_assets": s["apk_assets"],
        "latest_tag": s["latest_tag"],
        "updated_at": now,
        "source": "github_release_download_count",
        "note": "GitHub Releases API 每個 .apk asset 嘅官方 download_count 累加 = "
                "實時累計下載次數；計「次」唔計「部機」、唔去重、唔等於已安裝裝置數／活躍裝置。"
                "App 直接讀實時 Releases API，呢份只係 repo 端可讀快照／CI 產物。",
    }
    tmp = OUT.with_suffix(".json.tmp")
    tmp.write_text(json.dumps(doc, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    tmp.replace(OUT)
    print("wrote", OUT, "count=", doc["count"], "kind=", doc["kind"])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
