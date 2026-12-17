# SPDX-License-Identifier: GPL-3.0-only
"""Build the base UI, the optional Versus overlay and isolated runtime directories."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

root = Path(__file__).resolve().parents[1]
out = root / 'out'
assets = out / 'Assets'
loader = 'f8a9852c0a26e356b095661f6b85079f6f95098558f5c3453d9a96fc8cceb28e'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def directory(value, var, prompt):
    path = value or os.environ.get(var) or input(prompt)
    return Path(path.strip().strip('"')).resolve()


def probe():
    for order in ('ABC', 'CBA'):
        jobs = []
        try:
            for role in order:
                jobs.append(subprocess.Popen([str(out / f'EP1-{role}.exe'), '--pair-check'],
                                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT))
                time.sleep(.24)
            for job in jobs:
                data = job.communicate(timeout=45)[0]
                print(data.decode('ascii', 'replace'))
                if job.returncode or b'PASS three endpoints' not in data:
                    raise RuntimeError('Endpoint test failed. Close all three game instances.')
        finally:
            for job in jobs:
                if job.poll() is None:
                    job.terminate()
                    job.wait()


def main():
    if not __debug__:
        sys.exit('Run Python without -O for asset validation.')
    parser = argparse.ArgumentParser()
    parser.add_argument('--ra3')
    parser.add_argument('--ep1')
    args = parser.parse_args()
    ra = directory(args.ra3, 'CY_RA3_DIR', 'Red Alert 3 installation folder: ')
    ep = directory(args.ep1, 'CY_EP1_DIR', 'Uprising installation folder: ')
    if not (ra/'RA3_english_1.12.SkuDef').is_file() or not (ep/'RA3EP1_english_1.0.SkuDef').is_file():
        sys.exit('Select the English game roots containing the .SkuDef files, one level above Data.')
    if not str(ep).isascii() or not str(out).isascii():
        sys.exit('Use short ASCII paths for Uprising and the extracted preview.')
    if not (assets/'CYPair.asi').is_file():
        sys.exit('Run build.cmd or use the binary preview ZIP.')
    if digest(assets/'winmm.dll') != loader:
        sys.exit('The included loader does not match the preview.')
    os.environ.update(CY_EP1_DIR=str(ep), CY_RA3_DIR=str(ra))
    subprocess.run([sys.executable, '-B', str(root/'chiyou/VerifyEp1.py'), str(ep)], check=True)
    sums = {}
    for line in (root/'tools/alpha16.sha256').read_text().splitlines():
        value, name = line.split()
        sums[name] = value.upper()
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        env = dict(os.environ, CY_BUILD_ASSETS=tmp)
        subprocess.run([sys.executable,'-B',str(root/'tools/generate_ui.py')],env=env,check=True)
        for name, value in sums.items():
            if digest(Path(tmp)/name).upper() != value:
                sys.exit('UI hash mismatch for '+name+'. Check both game versions and languages.')
        subprocess.run([sys.executable,'-B',str(root/'tools/versus.py'),tmp],env=env,check=True)
        sums['CYVersus.big']=digest(Path(tmp)/'CYVersus.big').upper()
        if sums['CYVersus.big']!='9EC7DB030077BBA4BC5FD96D62919ACF741270E7A7321BB8F2BE07D941962B2E':
            sys.exit('Unexpected Versus menu. Check the installed EP1 data.')
        for name in sums:
            (Path(tmp)/name).replace(assets/name)
    for name in ('CYPair.asi','winmm.dll'):
        sums[name] = digest(assets/name).upper()
    (out/'bundle.sha256').write_text(''.join(f'{v}  {n}\n' for n,v in sorted(sums.items())), encoding='ascii')
    (out/'ep1.path').write_text(str(ep),encoding='ascii')
    solo=subprocess.run([str(out/'EP1-A.exe'),'--solo','--check'],capture_output=True,timeout=40)
    if solo.returncode or b'SOLO stock EP1' not in solo.stdout:
        raise RuntimeError('Solo check failed: '+repr(solo.stderr))
    actual=(out/'Solo/Solo.SkuDef').read_text('ascii').splitlines()
    stock=(ep/'RA3EP1_english_1.0.SkuDef').read_text().splitlines()
    expected=[l[:8]+str(ep/l[8:]) for l in stock[2:] if l.strip()]
    assert actual==stock[:2]+expected
    assert digest(out/'Solo/Data/ra3ep1_1.0.game')==digest(ep/'Data/ra3ep1_1.0.game')
    assert not list((out/'Solo/Data').glob('*.asi')) and not (out/'Solo/Data/winmm.dll').exists()
    print('PASS stock solo game, original mount order and no ASI loader')
    probe()
    for slot in 'AB':
        check=subprocess.run([str(out/f'EP1-{slot}.exe'),'--duo','--check'],capture_output=True,timeout=40)
        assert check.returncode==0 and b'Seats 2 transport loopback' in check.stdout
    for slot in 'ABC':
        data=out/('Pair'+slot)/'Data'
        if digest(data/'winmm.dll') != loader or digest(data/'CYPair.asi')!=digest(assets/'CYPair.asi'):
            raise RuntimeError('Staged plugin or loader differs')
    for slot in 'AB':
        check=subprocess.run([str(out/f'EP1-{slot}.exe'),'--duo','--versus','--check'],capture_output=True,timeout=40)
        assert check.returncode==0 and b'Mode Versus' in check.stdout,check.stderr
        keys=[Path(l[8:]).name for l in (out/('Pair'+slot)/'CYPair.SkuDef').read_text('ascii').splitlines() if l.startswith('add-big ')]
        assert keys[:5]==['CYVersus.big','CYSettings112.big','CYEnglish.big','CYSetup112.big','CYLobby112.big']
        assert not set(keys)&{'CYRouter.big','CYLan.big','ClassicUI.big'}
    print('PASS isolated Versus menu without legacy redirects')
    print('PASS Alpha19.1 local UI, solo and two/three-seat launchers')


if __name__ == '__main__':
    main()
