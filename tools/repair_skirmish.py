# SPDX-License-Identifier: GPL-3.0-only
"""Back up only EP1 skirmish settings containing a Chiyou room slot."""
import os
import re
import sys
from pathlib import Path

ROOM=re.compile(rb'(?:;S=|:)H(?:Host A|Player [BC]) [0-9A-F]{8},7F00000[123],41872,',re.I)

def contaminated(content):
    return any(line.startswith(b'Rts:GameInfo = ') and ROOM.search(line) for line in content.splitlines())

def backup(root):
    changed=0
    for p in root.glob('*/Skirmish.ini'):
        if p.is_symlink() or p.parent.is_symlink() or p.resolve().parent.parent!=root.resolve():
            continue
        if not p.is_file() or p.stat().st_size>65536:continue
        content=p.read_bytes()
        if not contaminated(content):continue
        for i in range(1000):
            dst=p.with_name(p.name+'.alpha19-lan'+('' if i==0 else '-'+str(i))+'.bak')
            if dst.exists():continue
            if p.read_bytes()!=content:raise RuntimeError('Settings changed. Close EP1 and retry.')
            p.rename(dst)
            print('Preserved LAN settings as',dst.name)
            changed+=1
            break
        else:raise RuntimeError('No backup name available')
    return changed

if __name__=='__main__':
    if sys.platform!='win32':sys.exit('Windows only')
    import subprocess
    tasks=subprocess.check_output(['tasklist.exe','/FI','IMAGENAME eq ra3ep1_1.0.game','/NH'])
    if b'ra3ep1_1.0.game' in tasks.lower():sys.exit('Close all Uprising instances first.')
    root=Path(os.environ['APPDATA'])/'Red Alert 3 Uprising'/'Profiles'
    print('Profiles repaired:',backup(root))
