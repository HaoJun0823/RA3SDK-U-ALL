# SPDX-License-Identifier: GPL-3.0-only
from compile_ep1 import *
from registry import register
import argparse,re,uuid
def build(xml,name):
    if not re.fullmatch('[A-Za-z][A-Za-z0-9]{0,14}',name):
        raise ValueError('Use 1-15 ASCII letters or digits, starting with a letter')
    if xml.name.lower()!='mod.xml' or not xml.is_file():raise ValueError('Pass an existing mod.xml')
    if not (sdk/'tools/BinaryAssetBuilder.exe').is_file():raise FileNotFoundError('Set RA3_SDK to your MODSDK-X root')
    target=home/'jiuli/builds'/(name+'_'+uuid.uuid4().hex[:8])
    target.mkdir(parents=True)
    with tempfile.TemporaryDirectory(dir=target) as tmp:
        tools=Path(tmp)/'tools'
        shutil.copytree(sdk/'tools',tools)
        shutil.copytree(sdk/'Schemas_EP1',Path(tmp)/'Schemas')
        register(home,tools)
        names=compile_xml(xml.resolve(),target,tools)
    data=target/'data'
    x=(data/'mod.manifest').read_bytes()
    parsed=sage.parse(x)
    for ext in sage.FIELDS:sage.validate_stream(parsed,ext,data/('mod.'+ext))
    if not names or len(names)!=len(set(names)):raise ValueError('Empty or duplicate asset')
    for t,i,h,label,p,refs in index(x):
        if (label.split(':')[0],h) not in new[t]:raise ValueError(label)
    files={('data\\mod'+suffix+'.'+ext).encode():(data/('mod.'+ext)).read_bytes() for suffix in ('','_l','_m') for ext in ('bin','manifest','imp','relo')}
    size=24+sum(9+len(k) for k in files)
    b=bytearray(size)
    table=bytearray()
    for k,v in sorted(files.items()):
        b.extend(bytes(-len(b)%64))
        table+=struct.pack('>II',len(b),len(v))+k+b'\0'
        b.extend(v)
    b[:size]=b'BIG4'+struct.pack('<I',len(b))+struct.pack('>II',len(files),size)+table+bytes.fromhex('4c32383015050001')
    f=target/(name+'.big')
    f.write_bytes(b)
    disk=f.read_bytes()
    if {k:disk[o:o+l] for k,o,l in listing(f)}!=files:raise ValueError('BIG readback')
    cfg=target/(name+'_1.0.skudef')
    cfg.write_bytes(('mod-game 1.0\r\nadd-big '+f.name+'\r\n').encode())
    (target/'Play.cmd').write_text((home/'jiuli/play.cmd.in').read_text().replace('@MOD@',name),encoding='ascii')
    (target/'assets.txt').write_text('\n'.join(names),encoding='utf8')
    print(cfg,len(names),[len(v) for v in list(files.values())[:4]])
    return cfg
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('xml',type=Path)
    parser.add_argument('name')
    args=parser.parse_args()
    build(args.xml,args.name)
