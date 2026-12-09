#!/usr/bin/env bash
# 把 hketa-github.zip 正確覆蓋到 GitHub repo（strip 外層 hketa/ 目錄）。
# 用法：  bash sync_to_repo.sh /path/to/hketa-github.zip /path/to/hketa-repo [--push]
set -euo pipefail
ZIP="${1:?請畀 zip 路徑}"; REPO="${2:?請畀 repo 路徑}"; PUSH="${3:-}"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
unzip -q -o "$ZIP" -d "$TMP"
SRC="$TMP/hketa"
[ -d "$SRC/.github" ] || { echo "❌ zip 結構唔啱，搵唔到 .github/"; exit 1; }
# 覆蓋（保留 .git），但先清走舊樹，避免網頁上傳殘留嘅舊 .java
rm -rf "$REPO/app/src" "$REPO/scripts" "$REPO/.github" 2>/dev/null || true
cp -a "$SRC/." "$REPO/"
cp -f "$TMP/READ_ME_FIRST.txt" "$REPO/" 2>/dev/null || true
echo "=== 本地自檢 ==="
cd "$REPO"
python3 scripts/preflight.py | grep -E "preflight OK" || { echo "❌ preflight 失敗"; exit 1; }
python3 scripts/check_api_fields.py | tail -1
N_JAVA=$(find . -path ./.git -prune -o -name '*.java' -print | wc -l)
N_KT=$(find app/src/main/java/hk/eta/app/ui -name '*.kt' | wc -l)
echo ".java=$N_JAVA  ui/.kt=$N_KT"
[ "$N_JAVA" -eq 0 ] || { echo "❌ 仍有舊 .java（web upload 只加唔刪）"; exit 1; }
[ "$N_KT" -eq 45 ] || { echo "❌ ui/.kt 唔係 45"; exit 1; }
for f in ZERO_JAVA_REALITY.md MIGRATION_STATUS.md \
         app/src/main/java/hk/eta/app/ui/HketaApi.kt \
         app/src/main/res/layout/activity_chat.xml \
         app/src/main/res/values-en/strings.xml \
         app/src/main/res/xml/data_extraction_rules.xml \
         .github/workflows/build-apk.yml .gitignore; do
  [ -f "$f" ] || { echo "❌ 缺 $f"; exit 1; }
done
echo "✅ 乾淨樹自檢全綠"
if [ "$PUSH" = "--push" ]; then
  git add -A          # 關鍵：要 stage 埋「刪除舊 .java」
  git commit -m "Full sync v1.0.5 (APP_PRIVATE_STORE + RES_SANITIZE_ALLOWLIST)"
  git push origin main
  echo "✅ 已 push，睇新一條 Actions run"
else
  echo "未 push。確認無誤後： git add -A && git commit -m 'Full sync' && git push origin main"
fi
