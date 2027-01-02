# 恢復 README_NOTES 1.0.0–1.0.6 各獨立版本

## 本輪做咩
上一輪「取消 1.0.0–1.0.6 README 嘅各獨立版本」刪咗兩套；呢輪**按名只恢復 `README_NOTES_v1.0.x.md` 一套**（7 份）＋索引，並喺 `README.md` 中英版本歷史加返對應說明句同每版連結。

- ✅ 恢復：`README_NOTES_v1.0.0.md` … `_v1.0.6.md`、`README_NOTES_INDEX.md`
- ❌ **唔恢復**：`README_v1.0.x.md` 版本專屬 README 系列（仍係取消狀態）
- ✅ 一直保留：7 份 `RELEASE_NOTES_v1.0.x.md`、3 份技術 md、`docs/NATIVE_CPP_REWRITE_ROADMAP.md`、全部 code／workflow／zip

## A 本機 git（推薦，一次過）
```
git clone https://github.com/benyeung08/hketa.git && cd hketa
unzip -o hketa-20260102-恢復README_NOTES各獨立版本.zip -d .
git add -A && git commit -m "Restore standalone README_NOTES 1.0.0-1.0.6" && git push
```

## B GitHub 網頁
根目錄 10 檔一次上載（`README.md` 要見「Replace existing file」），一次 Commit。
**唔好**撳「Re-run jobs」、唔好 Run unzip／backfill。

## 驗證
`All static checks passed.`｜preflight 256 檔｜22 個 md、失效連結 0｜10 條 checker needle 全保留｜七份指紋互斥 0 串版、唔依賴被取消系列｜`README_v1.0.` 殘留 0｜拼接殘句 0｜決定性模擬「取消後狀態 → 解壓本包」全套再綠。

⚠️ 如實：只恢復說明文件，冇重新編譯 APK、冇打 tag、未實機驗。
