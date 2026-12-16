# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
from collections import defaultdict,Counter
import struct,sys,csv
import os
home=Path(__file__).resolve().parents[2]
sdk=Path(os.environ.get('RA3_SDK',home/'local/RA3 MODSDK-X')).resolve()
game=Path(os.environ.get('CY_EP1_DIR',home/'local/Uprising')).resolve()/'Data'
def listing(f):
    with f.open('rb') as h:
        header=h.read(16)
        if header[:4] not in (b'BIG4',b'BIGF'):return
        n,size=struct.unpack_from('>II',header,8)
        buf=h.read(size-16)
        pos=0
        for i in range(n):
            off,length=struct.unpack_from('>II',buf,pos)
            end=buf.index(0,pos+8)
            yield buf[pos+8:end].lower(),off,length
            pos=end+1
def unpack(x):
    assert x[:2] in (bytes.fromhex('10fb'),bytes.fromhex('90fb'))
    header=6 if x[0]==144 else 5
    i=header
    out=bytearray()
    while i<len(x):
        c=x[i];i+=1
        if c>=224:
            n=c&3 if c>=252 else ((c&31)+1)*4
            out+=x[i:i+n];i+=n
            if c>=252:break
            continue
        a=x[i];i+=1
        if c<128:
            n=c&3;size=((c>>2)&7)+3;dist=((c&96)<<3)+a+1
        elif c<192:
            n=a>>6;size=(c&63)+4;dist=((a&63)<<8)+x[i]+1;i+=1
        else:
            n=c&3;size=((c&12)<<6)+x[i+1]+5;dist=((c&16)<<12)+(a<<8)+x[i]+1;i+=2
        out+=x[i:i+n];i+=n
        assert dist<=len(out)
        while size:
            ncopy=min(size,dist)
            begin=len(out)-dist
            out.extend(out[begin:begin+ncopy])
            size-=ncopy
    assert len(out)==int.from_bytes(x[2:header],'big')
    return out
unpack_large=unpack
def index(x):
    h=8 if x[4:6]==b'\x07\0' else 4
    if h==4 and x[2:4]!=b'\x06\0':raise ValueError(x[:8])
    fields=struct.unpack_from('<11I',x,h)
    pos=h+44+48*fields[2]
    names=pos+fields[7]+fields[8]
    if names+fields[9]+fields[10]!=len(x):raise ValueError('bad size')
    for off in range(h+44,pos,48):
        t,i,th,ih,ro,n,no=struct.unpack_from('<7I',x,off)
        name=x[names+no:x.index(0,names+no)].decode('utf8','replace')
        if ro+8*n>fields[7]:raise ValueError(name)
        yield t,i,th,name,off,range(pos+ro,pos+ro+8*n,8)
def catalog():
    byid=defaultdict(set)
    old,new={},{}
    hashes=set()
    for stem in ['static','audio','global']:
        data=(sdk/'builtmods'/(stem+'.manifest')).read_bytes()
        for t,i,th,name,*_ in index(data):old.setdefault(t,set()).add((name.split(':')[0],th))
    wanted={b'data\\static.manifest',b'data\\audio.manifest',b'data\\global.manifest'}
    for f in game.glob('*.big'):
        for key,off,n in listing(f):
            if key not in wanted:continue
            with f.open('rb') as stream:
                stream.seek(off)
                x=stream.read(n)
            if x[:2]==b'\x10\xfb':x=bytes(unpack(x))
            hashes.add(x[12:16])
            for t,i,th,name,*_ in index(x):
                new.setdefault(t,set()).add((name.split(':')[0],th))
                byid[i].add(t)
            wanted.remove(key)
    if wanted or len(hashes)!=1:raise ValueError(wanted)
    return old,new,byid,hashes.pop()
from functools import lru_cache
@lru_cache(maxsize=1)
def official_targets():
    result=defaultdict(set)
    for f in game.glob('*.big'):
        for key,o,n in listing(f):
            if key not in (b'data\\static.manifest',b'data\\audio.manifest',b'data\\global.manifest'):continue
            with f.open('rb') as stream:
                stream.seek(o)
                x=stream.read(n)
            if x[:2]==bytes.fromhex('10fb'):x=bytes(unpack(x))
            for t,i,_,name,off,refs in index(x):
                for r in refs:
                    rt,ri=struct.unpack_from('<II',x,r)
                    result[t,i,ri].add(rt)
    return result
@lru_cache(maxsize=1)
def positional_targets():
    targets=defaultdict(list)
    for f in game.glob('*.big'):
        for key,o,n in listing(f):
            if key!=b'data\\static.manifest':continue
            with f.open('rb') as stream:
                stream.seek(o)
                x=stream.read(n)
            if x[:2]==bytes.fromhex('10fb'):x=bytes(unpack(x))
            for t,i,_,_,_,refs in index(x):
                targets[t,i].append([struct.unpack_from('<II',x,r) for r in refs])
    x=(sdk/'builtmods/Static.manifest').read_bytes()
    for t,i,_,_,_,refs in index(x):
        targets[t,i].append([struct.unpack_from('<II',x,r) for r in refs])
    return targets
def positional_choice(key,refs,idx,choices):
    # Compare repeated occurrences by ordinal only if the complete sequence
    # for this instance id is unchanged between both reference streams.
    ri=refs[idx][1]
    ordinals=[j for j,k in enumerate(refs) if k[1]==ri]
    streams=positional_targets().get(key,[])
    if len(streams)!=2:return None
    candidates=[]
    for stream in streams:
        aligned=[k[0] for k in stream if k[1]==ri]
        if len(aligned)!=len(ordinals):return None
        candidates.append(aligned)
    if candidates[0]!=candidates[1]:return None
    result=candidates[0][ordinals.index(idx)]
    return result if result in choices else None
def patch(x,new,byid,global_hash):
    if x[:8]!=bytes.fromhex('0000000007000001'):raise ValueError('expected linked v7')
    local=defaultdict(set)
    for t,i,*_ in index(x):local[i].add(t)
    b=bytearray(x)
    b[12:16]=global_hash
    count=0
    for t,i,th,name,off,refs in index(x):
        candidates={v for k,v in new.get(t,()) if k.lower()==name.split(':')[0].lower()}
        if len(candidates)!=1:raise ValueError((name,candidates))
        struct.pack_into('<I',b,off+8,candidates.pop())
        for ordinal,pos in enumerate(refs):
            rt,ri=struct.unpack_from('<II',x,pos)
            choices=byid.get(ri,set())|local.get(ri,set())
            if rt in choices:continue
            if len(choices)>1:
                direct=official_targets().get((t,i,ri),set()) & choices
                if len(direct)==1:choices=direct
            if len(choices)>1 and rt==0xb22f87c9:
                aligned=positional_choice((t,i),[struct.unpack_from('<II',x,r) for r in refs],ordinal,choices)
                if aligned is not None:choices={aligned}
            if rt==0xb22f87c9 and choices=={0x61d7ea40,0xf0f08712}:
                choices={0xf0f08712}
            if len(choices)!=1:raise ValueError((name,hex(rt),hex(ri),choices))
            struct.pack_into('<I',b,pos,choices.pop())
            count+=1
    size=struct.unpack_from('<I',b,40)[0]
    refs=b'\x01static.manifest\0\x01global.manifest\0\x01audio.manifest\0'
    pos=52+48*len(list(index(x)))+struct.unpack_from('<I',b,36)[0]
    if not size:
        b[pos:pos]=refs
        struct.pack_into('<I',b,40,len(refs))
    list(index(bytes(b)))
    return bytes(b),count
if __name__=='__main__':
    old,new,byid,g=catalog()
    result=[]
    for t in sorted(set(old)|set(new)):
        a=old.get(t,set())
        b=new.get(t,set())
        status='added' if not a else 'absent' if not b else 'same' if a==b else 'changed'
        label=lambda s:'|'.join(sorted(f'{k}:{v:08X}' for k,v in s))
        result.append((status,f'{t:08X}',label(a),label(b)))
    (home/'out').mkdir(exist_ok=True)
    with (home/'out/types.csv').open('w',newline='',encoding='utf-8-sig') as f:
        w=csv.writer(f)
        w.writerow(['status','type_id','RA3 SDK','EP1 game'])
        w.writerows(result)
    print(Counter(r[0] for r in result))
    print([r[3] for r in result if r[0]=='added'])
    if len(sys.argv)==3:
        out,n=patch(Path(sys.argv[1]).read_bytes(),new,byid,g)
        with open(sys.argv[2],'xb') as f:f.write(out)
