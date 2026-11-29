#!/usr/bin/env python3
"""
HK ETA — 一步過修返「all XML / Kotlin resource references resolve」
放喺 repo 根目錄（同 README.md / app/ / scripts/ 同一層）跑：python3 fix_resource_fail.py

做三件事：
  1) 印出 checker 眼中缺咩資源 + 邊個檔引用
  2) 自動刪走 app/src/main/res/ 下「唔喺最終版清單」嘅多餘／備份 XML
     （覆蓋 zip 唔會自動刪多餘檔，呢個係上一輪最常剩低 1 條紅嘅原因）
  3) 如果有 scripts/check_api_fields.py，即刻本地跑一次，印 0 FAIL 先收工

只會刪 res/ 下嘅多餘 XML；唔郁任何 source code、唔改 checker、唔 push。
"""
from pathlib import Path
import re, subprocess, sys

root = Path('.')
RES = root / 'app/src/main/res'
UI = root / 'app/src/main/java/hk/eta/app/ui'
MANIFEST = root / 'app/src/main/AndroidManifest.xml'
LIST = root / 'RES_FILE_LIST.txt'
EXTERNAL = {'Widget.MaterialComponents.Button.OutlinedButton'}


def scan():
    defined, refs = set(), {}
    for p in sorted(RES.rglob('*.xml')):
        t = p.read_text(encoding='utf-8', errors='replace')
        par = p.parent.name
        if par.startswith('values'):
            for tag in ('string', 'color', 'style', 'string-array'):
                defined |= set(re.findall(rf'<{tag}\s+name="([^"]+)"', t))
        for r in re.findall(r'@(?:string|color|drawable|style|mipmap)/([A-Za-z0-9_.]+)', t):
            refs.setdefault(r, []).append(str(p))
    for p in sorted(RES.rglob('*')):
        if not p.is_file(): continue
        par = p.parent.name
        if (par.startswith('drawable') or par.startswith('mipmap')) and p.suffix in ('.xml','.png','.webp','.jpg'):
            defined.add(p.stem)
        elif par.startswith('layout') and p.suffix == '.xml':
            defined.add(p.stem)
    if MANIFEST.is_file():
        for r in re.findall(r'@(?:string|color|drawable|style|mipmap)/([A-Za-z0-9_.]+)', MANIFEST.read_text(encoding='utf-8')):
            refs.setdefault(r, []).append(str(MANIFEST))
    for p in sorted(UI.glob('*.kt')):
        t = p.read_text(encoding='utf-8', errors='replace')
        for k in ('string', 'color'):
            for r in re.findall(rf'R\.{k}\.([A-Za-z0-9_]+)', t):
                refs.setdefault(r, []).append(str(p))
    return sorted(set(refs) - defined - EXTERNAL), refs


missing, refs = scan()
print('missing =', missing if missing else '[]  （已全綠）')
for m in missing:
    print(f'  {m}  <- ' + ', '.join(sorted(set(refs[m]))[:4]))

removed = []
if LIST.is_file():
    expected = {l.strip() for l in LIST.read_text(encoding='utf-8').splitlines() if l.strip()}
    for p in sorted(RES.rglob('*.xml')):
        rel = str(p.relative_to(root))
        if rel not in expected:
            p.unlink()
            removed.append(rel)
print('\n自動刪走嘅多餘 XML：', removed if removed else '（無）')

missing2, _ = scan()
if missing2:
    print('\n⚠️ 仍有 missing：', missing2)
    print('   → 代表某個同名 XML／Kotlin 仍係舊版：請先 unzip -o 覆蓋包，再跑多次呢個腳本。')
else:
    print('✅ 資源引用已全部 resolve')

checker = root / 'scripts/check_api_fields.py'
if checker.is_file():
    r = subprocess.run([sys.executable, str(checker)], cwd=root, capture_output=True, text=True)
    lines = (r.stdout + r.stderr).splitlines()
    fails = [l for l in lines if '[FAIL]' in l]
    print(f'\n本地 static：rc={r.returncode}  FAIL={len(fails)}')
    for l in fails[:5]: print('  ', l.strip()[:180])
    if r.returncode == 0:
        print('✅ 可以 git add -A && git commit && git push，然後 Re-run jobs')
