# 📚 README_NOTES 各獨立版本索引（1.0.0 → 1.0.6）

> 本輪**只恢復 `README_NOTES_v1.0.x.md` 呢一套**（7 份）；`README_v1.0.x.md` 版本專屬 README 系列**維持上一輪取消狀態，冇還原**。
> 全部純文字／Markdown，唔影響 build、唔使傳 workflow／gradle／zip、唔使撳 Re-run jobs。

## 兩套唔好撈亂

| 系列 | 狀態 | 內容 |
| --- | --- | --- |
| `README_NOTES_v1.0.0.md` … `_v1.0.6.md` | ✅ **本輪恢復** | 版本指紋、收錄範圍、本版重點、相鄰版本邊界、如實備註 |
| `README_v1.0.0.md` … `_v1.0.6.md` | ❌ 仍取消 | 版本卡／雙語重點節錄／上下版導航（版本專屬 README） |
| `RELEASE_NOTES_v1.0.0.md` … `_v1.0.6.md` | ✅ 一直保留 | 完整中英雙語 Release 內文，`RELEASE_NOTES_${TAG}.md` 按 tag 選用 |

`README.md` 中英版本歷史每項而家有 **完整內文 ＋ 獨立說明**兩個連結，冇「版本 README」連結。

## 版本指紋對照

| 版本 | versionCode | 收錄範圍 | 獨立說明 |
| --- | --- | --- | --- |
| `v1.0.0` | 1 | 截至 2026-11-19 | `README_NOTES_v1.0.0.md` |
| `v1.0.1` | 2 | 2026-11-20 起（當時「至最新」） | `README_NOTES_v1.0.1.md` |
| `v1.0.2` | 3 | 2026-11-24 | `README_NOTES_v1.0.2.md` |
| `v1.0.3` | 4 | 2026-11-25 → 11-27 | `README_NOTES_v1.0.3.md` |
| `v1.0.4` | 5 | 11-27 之後 → 12-03 | `README_NOTES_v1.0.4.md` |
| `v1.0.5` | 6 | 12-06 → 12-15（現行正式版） | `README_NOTES_v1.0.5.md` |
| `v1.0.6-native` | 7 | 2026-12-25 純 C++ 重寫第一期 | `README_NOTES_v1.0.6.md` |

七份指紋互斥、0 串版；`v1.0.6` 係獨立 `hk.eta.app.native` 專線，唔覆蓋已裝嘅 `v1.0.5`。

## 交付清單（10 檔）

| 檔 | 落點 | 動作 |
| --- | --- | --- |
| `README.md` | repo 根 | 覆蓋（加返獨立說明句＋中英各 7 個連結） |
| `README_NOTES_v1.0.0.md` … `_v1.0.6.md`（7） | repo 根 | 新增 |
| `README_NOTES_INDEX.md` | repo 根 | 本檔 |
| `RESTORE_GUIDE.md` | repo 根 | 上載指引 |

## 上載方法

**A 本機 git（推薦）**
```
git clone https://github.com/benyeung08/hketa.git && cd hketa
unzip -o hketa-20260102-恢復README_NOTES各獨立版本.zip -d .
git add -A && git commit -m "Restore standalone README_NOTES 1.0.0-1.0.6" && git push
```

**B GitHub 網頁**：根目錄 10 檔一次上載（`README.md` 要見「Replace existing file」），一次 Commit。

## 驗證

`All static checks passed.`｜preflight 256 檔｜失效連結 0｜10 條 checker needle 全保留｜七份指紋互斥 0 串版｜`README_v1.0.` 殘留 0｜拼接殘句 0｜決定性模擬「取消後狀態 → 解壓本包」全套再綠。

⚠️ 如實：只恢復說明文件，**冇重新編譯 APK、冇打 tag、未實機驗**。
