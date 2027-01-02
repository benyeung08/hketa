# README_NOTES · HK ETA `v1.0.6-native`（獨立版本說明 / standalone version note）

**語言 / Language：** [中文（繁體）](#zh) · [English](#en)

> 呢份係 **`1.0.0`–`1.0.6` 各獨立版本說明**嘅其中一份；**每版一份，唔合併、唔互相覆蓋**。
> 完整中英雙語 Release 內文喺 [RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md)；本檔只做版本指紋、收錄範圍同相鄰版本邊界嘅獨立索引。

---

<a id="zh"></a>

## 中文（繁體）

### 版本指紋
- `versionName = 1.0.6-native`／`versionCode = 7`／日期：2026-12-25
- applicationId `hk.eta.app.native`（獨立專線）
- 收錄範圍：**純 C++ 重寫第一期（2026-12-25）**
- 完整說明：[RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md)；分期：[NATIVE_CPP_REWRITE_ROADMAP.md](docs/NATIVE_CPP_REWRITE_ROADMAP.md)（只適用 `v1.0.6`）

### 本版重點
NativeActivity＋hasCode=false、0 dex／0 .kt／0 .java、重用 42 個決策層；恢復 v1.0.5 三語（各 347 names）與 22 檔圖標、取消整個聊天功能

### 版本邊界
- 前一版：v1.0.5（現行正式版，唔覆蓋）
- 後一版：（roadmap 第 2–8 期，未交付）
- `RELEASE_NOTES_${TAG}.md` 按 tag 各自選用，本檔同其它六份**唔會重複、唔會互相覆寫**；改說明唔郁 APK／tag、唔使重跑 CI

### 如實備註
- 呢份係 README 版本歷史嘅獨立索引，唔係新 build；冇重新編譯 APK、冇打 tag
- 各版嘅「未實機驗／APK 由 CI 生成」等限制，以對應 [RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md) 嘅 ⚠️ 已知限制章節為準

---

<a id="en"></a>

## English

### Version fingerprint
- `versionName = 1.0.6-native` / `versionCode = 7` / date: 2026-12-25
- applicationId `hk.eta.app.native` (separate track)
- Scope: **pure-C++ rewrite phase 1 (2026-12-25)**
- Full notes: [RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md); phases: [NATIVE_CPP_REWRITE_ROADMAP.md](docs/NATIVE_CPP_REWRITE_ROADMAP.md) (v1.0.6 only)

### Highlights of this version
NativeActivity + hasCode=false, 0 dex / 0 .kt / 0 .java, 42 reused decision sources; v1.0.5 three languages (347 names each) and 22 icon files restored, chat removed

### Version boundary
- Previous: v1.0.5 (current stable, not replaced)
- Next: (roadmap phases 2–8, not delivered)
- `RELEASE_NOTES_${TAG}.md` is chosen per tag; this file and the other six **never overlap or overwrite each other**. Editing notes never touches the APK / tag or needs a CI rerun

### Honest notes
- This is a standalone index for the README version history, not a new build; no APK recompiled, no tag created
- For each version's "no on-device verification / APK produced by CI" limits, see the ⚠️ Known limitations section of the corresponding [RELEASE_NOTES_v1.0.6.md](RELEASE_NOTES_v1.0.6.md)
