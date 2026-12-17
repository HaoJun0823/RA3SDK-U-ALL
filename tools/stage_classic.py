# SPDX-License-Identifier: GPL-3.0-only
"""Stage and check an existing local classic build without starting a game."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import time

def digest(f):
    return hashlib.sha256(f.read_bytes()).hexdigest()

def main():
    if not __debug__:raise RuntimeError("Run with assertions enabled")
    a=argparse.ArgumentParser()
    a.add_argument('--out',type=Path,required=True)
    home=a.parse_args().out.resolve()
    root=Path(__file__).resolve().parents[1]
    assets=home/'Assets'
    cfg=home/'Classic_1.0.skudef'
    mounts=[Path(p) for p in (home/'classic.mounts').read_text('ascii').splitlines()]
    assert mounts[0]==assets/'ClassicUI.big' and len(mounts)==7
    assert all(p.is_file() for p in mounts)
    assert cfg.is_file() and Path(cfg.read_text('ascii').splitlines()[1][8:]).is_file()
    base=root/'out'
    for role in 'ABC':
        shutil.copyfile(base/f'EP1-{role}.exe',home/f'EP1-{role}.exe')
    # Refresh only previously staged copies matching this bundle's existing ASI.
    previous=assets/'CYPair.asi'
    for role in 'ABC':
        plugin=home/('Pair'+role)/'Data/CYPair.asi'
        if plugin.is_file() and digest(plugin)!=digest(base/'Assets/CYPair.asi'):
            if not previous.exists() or digest(plugin)!=digest(previous):
                raise RuntimeError('Unexpected local plugin '+str(plugin))
            shutil.copyfile(base/'Assets/CYPair.asi',plugin)
    for n in ('winmm.dll','CYPair.asi'):
        shutil.copyfile(base/'Assets'/n,assets/n)
    shutil.copyfile(base/'ep1.path',home/'ep1.path')
    for line in (root/'tools/alpha16.sha256').read_text().splitlines():
        expected,name=line.split()
        assert digest(assets/name)==expected.lower(),name
    with (home/'bundle.sha256').open('w',encoding='ascii') as f:
        for p in sorted(assets.iterdir()):
            if p.suffix in ('.big','.asi','.dll'):print(digest(p).upper()+'  '+p.name,file=f)
    def command(name,roles,args):
        text='@echo off\nsetlocal\ncd /d "%~dp0"\n'
        for slot in roles:text+='start "" "%~dp0EP1-'+slot+'.exe" '+args+'\n'
        (home/name).write_text(text,encoding='ascii')
    command('Classic-Desktop.cmd','A','--classic --desktop')
    command('Classic-Window.cmd','A','--classic --borderless')
    command('Classic-ABC.cmd','ABC','--classic --borderless')
    command('Uprising-Window.cmd','A','-win')
    command('Uprising-Desktop.cmd','A','--desktop')
    command('Uprising-ABC.cmd','ABC','--local')
    for menu,mode in [('Classic','--classic '),('Uprising','')]:
        command(menu+'-FitUI.cmd','A',mode+'--desktop --fit-ui')
        command(menu+'-FitUI60.cmd','A',mode+'--desktop --fit-ui --fps=60')
        command(menu+'-Probe.cmd','A',mode+'--present')
        command(menu+'-ProbeBorderless.cmd','A',mode+'--borderless --present')
        command(menu+'-Probe60.cmd','A',mode+'--borderless --fps=60 --present')
        command(menu+'-Window60.cmd','A',mode+'--borderless --fps=60')
        command(menu+'-Window120.cmd','A',mode+'--borderless --fps=120')
        for rate in ('60','120'):
            command(menu+'-'+rate+'.cmd','A',mode+'--desktop --fps='+rate)
        command(menu+'-UI1080-60.cmd','A',mode+'--desktop --ui1080 --fps=60')
        command(menu+'-Centered1080.cmd','A',mode+'--desktop --ui1080')
    for options in [[],['--classic','--borderless']]:
        jobs=[]
        try:
            for slot in 'ABC':
                jobs.append(subprocess.Popen([str(home/f'EP1-{slot}.exe'),'--pair-check',*options],
                                             stdout=subprocess.PIPE,stderr=subprocess.STDOUT))
                time.sleep(.28)
            for role,job in zip('ABC',jobs):
                msg=job.communicate(timeout=42)[0]
                print(role,msg.decode('ascii','replace')[-220:])
                assert job.returncode==0 and b'PASS three endpoints' in msg
                cfgfile=home/('Pair'+role)/('Classic.SkuDef' if options else 'CYPair.SkuDef')
                paths=[Path(s[8:]) for s in cfgfile.read_text('ascii').splitlines() if s.startswith('add-big ')]
                assert all(f.is_file() for f in paths)
                assert len(paths)==(25 if options else 20)
                if options:
                    assert not {"CYRouter.big","CYLan.big"} & {p.name for p in paths}
                    assert paths[:7]==mounts and b'-modconfig' in msg and b'Classic_1.0.skudef' in msg
                else:
                    assert mounts[0] not in paths and b'-modconfig' not in msg
                assert digest(home/('Pair'+role)/'Data/CYPair.asi')==digest(assets/'CYPair.asi')
        finally:
            for job in jobs:
                if job.poll() is None:job.terminate();job.wait()
    proc=subprocess.run([str(home/'EP1-A.exe'),'--classic','--desktop','--check'],capture_output=True,timeout=40)
    assert proc.returncode==0 and b'-xpos 0 -ypos 0' in proc.stdout,proc.stdout
    for flags in [['--fit-ui'],['--fit-ui','--fps=60'],['--ui1080']]:
        proc=subprocess.run([str(home/'EP1-A.exe'),'--check','--desktop',*flags],capture_output=True,timeout=40)
        import re
        m=re.search(rb'Monitor (\d+)x(\d+) render (\d+)x(\d+)',proc.stdout)
        assert proc.returncode==0 and m,proc.stdout
        sw,sh,w,h=map(int,m.groups())
        assert (f'-xres {w} -yres {h} -xpos {(sw-w)//2} -ypos {(sh-h)//2}').encode() in proc.stdout
        if '--fit-ui' in flags:
            assert abs(w*9-h*16)<=16 and w<=sw and h<=sh and (sw-w<16 or sh-h<9)
    for flags in [['--present'],['--present','--borderless'],['--present','--borderless','--fps=60'],['--borderless','--fps=60'],['--borderless','--fps=120']]:
        proc=subprocess.run([str(home/'EP1-A.exe'),'--check',*flags],capture_output=True,timeout=40)
        assert proc.returncode==0 and b'-win -xres 800 -yres 600' in proc.stdout,proc.stdout
    for profile in ['--fps=60','--fps=120','--ui1080 --fps=60','--fps=90','--fps=60 --fps=120']:
        proc=subprocess.run([str(home/'EP1-A.exe'),'--desktop','--check',*profile.split()],capture_output=True,timeout=40)
        if '90' in profile or profile.count('--fps')>1:
            assert proc.returncode!=0 and b'Choose one' in proc.stderr
        else:
            assert proc.returncode==0 and ('fps='+profile.split('=')[-1]).encode() in proc.stdout and b'Display desktop=True' in proc.stdout,proc.stdout
    print('PASS A/B/C for EP1 and Classic, desktop arguments, 25 classic and 20 standard mounts')
if __name__=='__main__':main()
