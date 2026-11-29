#!/usr/bin/env python3
# HK ETA — 搵出「all XML / Kotlin resource references resolve」到底缺咩
# 只讀：唔改任何檔。放喺 repo 根目錄跑：python3 find_missing.py
from pathlib import Path
import re

root = Path('.')
RES = root / 'app/src/main/res'
UI = root / 'app/src/main/java/hk/eta/app/ui'
manifest = root / 'app/src/main/AndroidManifest.xml'
EXTERNAL = {'Widget.MaterialComponents.Button.OutlinedButton'}

defined = set()
sources = {}
for p in sorted(RES.rglob('*.xml')):
    t = p.read_text(encoding='utf-8', errors='replace')
    sources[p] = t
    par = p.parent.name
    if par.startswith('values'):
        for tag in ('string', 'color', 'style', 'string-array'):
            defined |= set(re.findall(rf'<{tag}\s+name="([^"]+)"', t))
for p in sorted(RES.rglob('*')):
    if not p.is_file(): continue
    par = p.parent.name
    if (par.startswith('drawable') or par.startswith('mipmap')) and p.suffix in ('.xml','.png','.webp','.jpg'):
        defined.add(p.stem)
    elif par.startswith('layout') and p.suffix == '.xml':
        defined.add(p.stem)

refs = {}
for p, t in sources.items():
    for r in re.findall(r'@(?:string|color|drawable|style|mipmap)/([A-Za-z0-9_.]+)', t):
        refs.setdefault(r, []).append(str(p))
if manifest.is_file():
    for r in re.findall(r'@(?:string|color|drawable|style|mipmap)/([A-Za-z0-9_.]+)',
                        manifest.read_text(encoding='utf-8')):
        refs.setdefault(r, []).append(str(manifest))
for p in sorted(UI.glob('*.kt')):
    t = p.read_text(encoding='utf-8', errors='replace')
    for k in ('string', 'color'):
        for r in re.findall(rf'R\.{k}\.([A-Za-z0-9_]+)', t):
            refs.setdefault(r, []).append(str(p))

missing = sorted(set(refs) - defined - EXTERNAL)
print('missing =', missing if missing else '[]  （已全綠）')
for m in missing:
    print(f'  {m}  <- ' + ', '.join(sorted(set(refs[m]))[:4]))

expected = set()
lst = root / 'RES_FILE_LIST.txt'
if lst.is_file():
    expected = {l.strip() for l in lst.read_text(encoding='utf-8').splitlines() if l.strip()}
extra = sorted(str(p.relative_to(root)) for p in RES.rglob('*.xml')
               if expected and str(p.relative_to(root)) not in expected)
print('\n疑似殘留 XML（唔喺最終版清單，最可能係網頁 upload 留低）:')
print('  ' + ('\n  '.join(extra) if extra else '（無）'))
if missing or extra:
    print('\n下一步：覆蓋 hketa-fix-1-resource-fail.zip 入面同名檔；仍有 extra 就 Delete 佢。')
