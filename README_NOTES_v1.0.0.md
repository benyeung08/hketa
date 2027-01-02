# README_NOTES · HK ETA `v1.0.0`（獨立版本說明 / standalone version note）

**語言 / Language：** [中文（繁體）](#zh) · [English](#en)

> 呢份係 **`1.0.0`–`1.0.6` 各獨立版本說明**嘅其中一份；**每版一份，唔合併、唔互相覆蓋**。
> 完整中英雙語 Release 內文喺 [RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md)；本檔只做版本指紋、收錄範圍同相鄰版本邊界嘅獨立索引。

---

<a id="zh"></a>

## 中文（繁體）

### 版本指紋
- `versionName = 1.0.0`／`versionCode = 1`／日期：2026-11-19
- 收錄範圍：**截至 2026-11-19**
- 完整說明：[RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md)；分期：[NATIVE_CPP_REWRITE_ROADMAP.md](docs/NATIVE_CPP_REWRITE_ROADMAP.md)（只適用 `v1.0.6`）

### 本版重點
APP1933 版面、無地圖路線詳情、定位授權、懸浮導航欄、ETA 自動刷新

### 版本邊界
- 前一版：（首版，無前一版）
- 後一版：v1.0.1（2026-11-20 起）
- `RELEASE_NOTES_${TAG}.md` 按 tag 各自選用，本檔同其它六份**唔會重複、唔會互相覆寫**；改說明唔郁 APK／tag、唔使重跑 CI

### 如實備註
- 呢份係 README 版本歷史嘅獨立索引，唔係新 build；冇重新編譯 APK、冇打 tag
- 各版嘅「未實機驗／APK 由 CI 生成」等限制，以對應 [RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md) 嘅 ⚠️ 已知限制章節為準

---

<a id="en"></a>

## English

### Version fingerprint
- `versionName = 1.0.0` / `versionCode = 1` / date: 2026-11-19
- Scope: **through 2026-11-19**
- Full notes: [RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md); phases: [NATIVE_CPP_REWRITE_ROADMAP.md](docs/NATIVE_CPP_REWRITE_ROADMAP.md) (v1.0.6 only)

### Highlights of this version
APP1933 layout, map-free route detail, location permission, floating nav bar, ETA auto-refresh

### Version boundary
- Previous: (first release, no predecessor)
- Next: v1.0.1 (from 2026-11-20)
- `RELEASE_NOTES_${TAG}.md` is chosen per tag; this file and the other six **never overlap or overwrite each other**. Editing notes never touches the APK / tag or needs a CI rerun

### Honest notes
- This is a standalone index for the README version history, not a new build; no APK recompiled, no tag created
- For each version's "no on-device verification / APK produced by CI" limits, see the ⚠️ Known limitations section of the corresponding [RELEASE_NOTES_v1.0.0.md](RELEASE_NOTES_v1.0.0.md)
