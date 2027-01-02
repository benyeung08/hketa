# README_NOTES · HK ETA `v1.0.3`（獨立版本說明 / standalone version note）

**語言 / Language：** [中文（繁體）](#zh) · [English](#en)

> 呢份係 **`1.0.0`–`1.0.6` 各獨立版本說明**嘅其中一份；**每版一份，唔合併、唔互相覆蓋**。
> 完整中英雙語 Release 內文喺 [RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md)；本檔只做版本指紋、收錄範圍同相鄰版本邊界嘅獨立索引。

---

<a id="zh"></a>

## 中文（繁體）

### 版本指紋
- `versionName = 1.0.3`／`versionCode = 4`／日期：2026-11-25 → 2026-11-27
- 收錄範圍：**2026-11-25 至最新（2026-11-27）**
- 完整說明：[RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md)；分期：[NATIVE_CPP_REWRITE_ROADMAP.md](docs/NATIVE_CPP_REWRITE_ROADMAP.md)（只適用 `v1.0.6`）

### 本版重點
開 App 更新線路資料一次、還原香港出行易式分類、官方 GTFS 服務時間／班次、Wi-Fi 與網絡預檢限制取消、審計後 P1/P2 修復

### 版本邊界
- 前一版：v1.0.2（2026-11-24）
- 後一版：v1.0.4（11-27 之後至 12-03）
- `RELEASE_NOTES_${TAG}.md` 按 tag 各自選用，本檔同其它六份**唔會重複、唔會互相覆寫**；改說明唔郁 APK／tag、唔使重跑 CI

### 如實備註
- 呢份係 README 版本歷史嘅獨立索引，唔係新 build；冇重新編譯 APK、冇打 tag
- 各版嘅「未實機驗／APK 由 CI 生成」等限制，以對應 [RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md) 嘅 ⚠️ 已知限制章節為準

---

<a id="en"></a>

## English

### Version fingerprint
- `versionName = 1.0.3` / `versionCode = 4` / date: 2026-11-25 → 2026-11-27
- Scope: **2026-11-25 through the latest (2026-11-27)**
- Full notes: [RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md); phases: [NATIVE_CPP_REWRITE_ROADMAP.md](docs/NATIVE_CPP_REWRITE_ROADMAP.md) (v1.0.6 only)

### Highlights of this version
one catalogue refresh per launch, restored HKeMobility-style categories, official GTFS service hours / trips, Wi-Fi & network pre-check removals, post-audit P1/P2 fixes

### Version boundary
- Previous: v1.0.2 (2026-11-24)
- Next: v1.0.4 (after 11-27 through 12-03)
- `RELEASE_NOTES_${TAG}.md` is chosen per tag; this file and the other six **never overlap or overwrite each other**. Editing notes never touches the APK / tag or needs a CI rerun

### Honest notes
- This is a standalone index for the README version history, not a new build; no APK recompiled, no tag created
- For each version's "no on-device verification / APK produced by CI" limits, see the ⚠️ Known limitations section of the corresponding [RELEASE_NOTES_v1.0.3.md](RELEASE_NOTES_v1.0.3.md)
