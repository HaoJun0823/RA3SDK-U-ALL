# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import sys,struct,re
dest=Path(__file__).resolve().parent
sys.path.insert(0,str(dest.parent/'jiuli/tools'))
from ep1_hash import game,listing,index
import os
ra=Path(os.environ['CY_RA3_DIR']).resolve()/'Data'
def decode(x):
    if x[:2] not in (b'\x10\xfb',b'\x90\xfb'):return x
    i=6 if x[0]==144 else 5
    expected=int.from_bytes(x[2:i],'big')
    out=bytearray()
    while i<len(x):
        c=x[i];i+=1
        if c>=224:
            n=c&3 if c>=252 else ((c&31)+1)*4
            out+=x[i:i+n];i+=n
            if c>=252:break
            continue
        a=x[i];i+=1
        if c<128:n=c&3;size=((c>>2)&7)+3;dist=((c&96)<<3)+a+1
        elif c<192:
            n=a>>6;size=(c&63)+4;dist=((a&63)<<8)+x[i]+1;i+=1
        else:
            n=c&3;size=((c&12)<<6)+x[i+1]+5;dist=((c&16)<<12)+(a<<8)+x[i]+1;i+=2
        out+=x[i:i+n];i+=n
        if dist>len(out):raise ValueError('invalid back reference')
        while size:
            count=min(dist,size)
            start=len(out)-dist
            out+=out[start:start+count]
            size-=count
    if len(out)!=expected:raise ValueError((len(out),expected))
    return bytes(out)
def read(f,k):
    _,off,n=next(v for v in listing(f) if v[0]==k)
    with f.open('rb') as h:
        h.seek(off)
        return decode(h.read(n))
def pack(files,f):
    size=24+sum(len(k)+9 for k in files)
    b=bytearray(size)
    idx=bytearray()
    for k,x in sorted(files.items()):
        b.extend(bytes(-len(b)%64))
        idx+=struct.pack('>II',len(b),len(x))+k+b'\0'
        b+=x
    b[:size]=b'BIG4'+struct.pack('<I',len(b))+struct.pack('>II',len(files),size)+idx+bytes.fromhex('4c32383015050001')
    f.write_bytes(b)
    assert len(list(listing(f)))==len(files)
    for k,v in files.items():assert read(f,k)==v
