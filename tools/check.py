# SPDX-License-Identifier: GPL-3.0-only
"""Offline checks. Neither game nor the proprietary SDK is required."""
import ast
import csv
import hashlib
import re
import sys
from collections import Counter
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'jiuli/tools'))
from fasthash_check import fasthash

if not __debug__:
    sys.exit('Validation requires assertions')
for area in ['tools', 'chiyou', 'jiuli/tools']:
    for path in (root/area).glob('*.py'):
        ast.parse(path.read_text(encoding='utf-8-sig'), filename=str(path))
with (root/'jiuli/tools/types.csv').open(encoding='utf-8-sig') as stream:
    types = list(csv.DictReader(stream))
assert Counter(t['status'] for t in types) == {'added':10, 'changed':53, 'same':188}
assert len({t['type_id'] for t in types}) == 251
for name, expected in [(b'GameObject',0x942fff2d),(b'CY_SLOT_STATE',0x62dcb099),(b'CYCHAT_LINES',0x1223387f)]:
    assert fasthash(name,len(name)) == expected
payload = (root/'third_party/ual/winmm.dll').read_bytes()
assert hashlib.sha256(payload).hexdigest() == 'f8a9852c0a26e356b095661f6b85079f6f95098558f5c3453d9a96fc8cceb28e'
assert 'ThirteenAG' in (root/'third_party/ual/LICENSE').read_text()
assert 'Version 3, 29 June 2007' in (root/'LICENSE').read_text()
for path in [root/'README.md',root/'README.zh.md',*(root/'docs').glob('*.md')]:
    twin = path.name.replace('.zh.md','.md') if path.name.endswith('.zh.md') else path.name.replace('.md','.zh.md')
    assert path.with_name(twin).is_file(), twin
    for ref in re.findall(r'\]\(([^)]+)\)',path.read_text(encoding='utf8')):
        if not ref.startswith(('https://','#')):
            assert (path.parent/ref.split('#')[0]).exists(), (path,ref)
print('PASS Python syntax, 251 type rows, hashes, loader identity, licensing and documentation links')
