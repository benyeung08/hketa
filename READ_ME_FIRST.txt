HK ETA — 仲剩 1 條 static FAIL？一步過搞掂（唔使重新上載）
========================================================
圖：442–445 全 OK，447「1 check(s) failed:
all XML / Kotlin resource references resolve」，448 exit 1。

【先講上一輪包嘅盲點（老實）】
hketa-fix-1-resource-fail.zip 只有 res/ 下嘅 XML，但 checker 亦會掃
app/src/main/java/hk/eta/app/ui/*.kt 入面嘅 R.string.* / R.color.*。
若你 repo 有舊 Kotlin 引用已刪字串，淨覆蓋 res 唔會轉綠。
v2 包補齊咗 28 個 ui Kotlin + AndroidManifest.xml。

【另一個最常見原因】
覆蓋 zip「唔會自動刪多餘檔」。網頁逐檔 upload 留低嘅舊／backup XML
仍會被 checker 讀到 → 得返呢一條紅。fix_resource_fail.py 會自動刪。

【做法｜放 repo 根目錄，兩行】
  unzip -o hketa-fix-1-resource-fail-v2.zip -d <repo 根目錄>
  cd <repo 根目錄> && python3 fix_resource_fail.py

腳本會：印 missing → 自動刪多餘 res XML → 本地跑一次 static。
見到「✅ 可以 git add -A && git commit && git push」先 push：
  git add -A && git commit -m "Sync res + ui sources" && git push origin main

【圖入面點解睇唔到 missing=['xxx']】
checker 嘅 [FAIL] 詳細行喺 441 之前（被截圖切走）；往上拉就會見到
「[FAIL] all XML / Kotlin resource references resolve missing=[...]」。
跑 fix_resource_fail.py 亦會直接印出嚟。

⚠️ 唔好改走 checker：呢條係資源完整性檢查，刪咗只會將 0s fail 推後去
AAPT / compileReleaseKotlin 爆「resource not found」。

本包 87 個檔全部來自已全綠最終版；唔使 hketa-github.zip、唔使打 tag。
呢邊冇代你 push、冇交付 APK；本機全綠唔等同 CI 成功。
