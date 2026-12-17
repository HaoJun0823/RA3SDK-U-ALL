# SPDX-License-Identifier: GPL-3.0-only
"""Create a distribution from Git-tracked source and explicit build products."""
import hashlib
from pathlib import Path
import subprocess
import zipfile

root = Path(__file__).resolve().parents[1]
subprocess.run(['git','rev-parse','--verify','HEAD'],cwd=root,check=True)
files = subprocess.check_output(['git','ls-files','-z'],cwd=root).decode('utf8').split('\0')[:-1]
allowed = {'out/EP1-A.exe','out/EP1-B.exe','out/EP1-C.exe','out/Start-ABC.cmd',
           'out/Assets/CYPair.asi','out/Assets/winmm.dll'}
for script in ['Start-Versus.cmd','Versus-AB.cmd','Start-Solo.cmd','Start-AB.cmd','Start-ABC.cmd','LAN-A.cmd','LAN-B.cmd','LAN-C.cmd','LAN.example.txt']:
    if (root/'launcher'/script).read_bytes()!=(root/'out'/script).read_bytes():
        raise RuntimeError('Staged launcher differs: '+script)
    allowed.add('out/'+script)
loader = 'third_party/ual/winmm.dll'
for name in files:
    path=Path(name)
    if name==loader:
        continue
    if path.suffix.lower() in {'.exe','.dll','.asi','.skudef','.big','.game','.log','.dmp','.obj','.pdb','.zip','.pfx','.pem','.key'} or set(path.parts)&{'out','builds','build','local','dist','obj','bin'}:
        raise SystemExit('Unexpected distribution member '+name)
if (root/loader).read_bytes() != (root/'out/Assets/winmm.dll').read_bytes():
    raise SystemExit('Staged loader differs')
dist = root/'dist'
dist.mkdir(exist_ok=True)
archive = dist/'RA3SDK-U-ALL-Alpha19.1.zip'
members=sorted(set(files)|allowed)
with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=7) as z:
    for name in members:
        z.write(root/name,'Alpha19.1/'+name)
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None and len(z.namelist())==len(members)
    for name in members:
        assert z.read('Alpha19.1/'+name)==(root/name).read_bytes()
digest=hashlib.sha256(archive.read_bytes()).hexdigest()
archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n',encoding='ascii')
print('PASS ZIP contents',len(members),digest)
