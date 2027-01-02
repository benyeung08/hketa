# build-apk.yml 加 v1.0.6 ＋ 延續 v1.0.5 app 簽名一致性（2026-01-02）

## 「延續」係兩層，唔只係對比
1. **簽之前就同一身份**：`Assemble v1.0.6-native APK` step 用同主線
   `Pin expected signing fingerprint` **完全一樣**嘅 keystore 選擇邏輯
   （`app/hketa-release.keystore` + secrets 密碼／alias；冇就 fallback
   `app/hketa-debug.keystore` + `hketa-dev-2026`／alias `hketa`），
   經 env 注入 `native_app/app/build.gradle.kts` 嘅 `hketaDev` signingConfig。
   v1.0.6 由 v1.0.5 嗰張證書簽出，唔係簽完先至比較。
2. **簽之後硬閘**：`Verify v1.0.6-native signing parity` 做
   `FPM == FPV == FP105` 三重比對，唔一致 `rc=1`，唔會出到 Release。
   - `FPM` = 主線 `app-release.apk`（v1.0.5/6）apksigner 憑證
   - `FPV` = `hketa-v1.0.6-release.apk` apksigner 憑證
   - `FP105` = 已發佈 `v1.0.5` Release 嘅 `SIGNING_FINGERPRINT.txt`；
     攞唔到就 fallback `dev-signing-sha256.txt`（v1.0.5 正式版用嘅同一條 key）
   - tag build 再同 `expected_signing_sha256` pin 比對
   - 結果寫 `SIGNING_CONSISTENCY.txt` 落 Job Summary

## 本輪修好一個格式 bug
apksigner 輸出係 colon-hex（`FE:7B:...`），舊寫法 `tr -d ' '` 唔去冒號，
同 pin（無冒號大寫）格式唔一致。改成 `tr -d ' :'`，三邊統一 64 hex 大寫。
真 bash 對照已證：colon-hex 輸入正確轉成 64 hex 並同 pin 相等。

## 交付 5 檔 / 3 個落點
| 檔 | 落點 | 動作 |
| --- | --- | --- |
| `build-apk.yml` | `.github/workflows/` | **覆蓋（要用你本人身份）** |
| `verify_version_chain_signing.py` | `scripts/` | 新增（workflow 已接線，內嵌 tar 冇呢份） |
| `verify_v105_v106_signing_consistency.py` | `scripts/` | 可選，本機審計 |
| `hketa-20261224-純C++重寫第一期.zip` | repo 根 | **同名覆蓋**（99 檔，gradle signingConfig 有 env 覆蓋） |
| 本指引 | repo 根（可選） | — |

⚠️ `GITHUB_TOKEN` 唔可以 push 改動 `.github/workflows/*.yml` 嘅 commit，
所以 workflow 檔唔好放入由 runner 解壓 commit 嘅 zip。

## 你做
> **Reload／Sign in** → 解壓本包 → 上載上面 3 個落點 →
> 新 Build run（push 任意 commit 或手動 Run「Build HK ETA APK」）
> 見 `HKETA_V106_SIGNING_PARITY_OK` + `HKETA_V105_V106_SIGNING_CONSISTENCY_OK`
> + `HKETA_V106_BUILD_APK_OK` → Releases 頁 `v1.0.6-native` 下載

本機先驗：
```
python3 scripts/verify_v105_v106_signing_consistency.py
```

## 實證
`All static checks passed.`｜preflight 256 檔｜YAML 合法、build **42** + backfill **20** steps
（由現行 CI 完整基底 38+20 加 4 steps）｜內嵌 tar base64 **263,863 chars 逐 byte 不變**
（唔觸發 `ALWAYS_REPAIR_SELF_HASH`）｜新 3 個 run block 內 0 個 `${{ }}`｜
大 zip 99 檔、只改 1 檔、其餘 98 檔逐 byte 不變｜既有版本鏈
`verify_version_chain_signing.py` 接線保留。

**真 bash 正負向**：三邊同證書 → `rc=0` + 兩個 OK notice；
v1.0.5 錨漂移 → `rc=1 ::error::V105_V106_SIGNING_CONSISTENCY_FAIL`；
v1.0.6 憑證漂移 → `rc=1 ::error::V106_SIGNING_PARITY_FAIL`。

## 三個唔好
唔好撳「Re-run jobs」、唔好 Run backfill dispatch（用舊 tag source）、
唔好上載 `build-native-apk.yml`。

⚠️ 如實：本機冇 NDK／SDK／Gradle／真機，**未真跑 `gradle assembleRelease`、
未出 APK、未實機驗**；最終 APK 要 runner 出。若 `Assemble v1.0.6-native APK`
紅，睇 `build-v106.log`／貼 `::error::` 頭幾行。
