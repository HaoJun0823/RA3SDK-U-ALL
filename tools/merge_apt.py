# SPDX-License-Identifier: GPL-3.0-only
from settings import *
from apt_chain import lookup
from functools import lru_cache
import csv
exts=(b'bin',b'relo',b'imp')
@lru_cache(None)
def merge(k):
    x=read(lookup[k],k)
    h=list(struct.unpack_from('<11I',x,4))
    pos=48+h[2]*48+h[7]
    refs=x[pos:pos+h[8]].split(b'\0')
    parent={}
    remaining=b''
    for ref in refs:
        if ref.startswith(b'\x02'):
            target=next(key for key in (ref[1:].lower(),b'data\\'+ref[1:].lower(),b'data\\aptui\\'+ref[1:].lower()) if key in lookup)
            parent=merge(target)[1]
        elif ref:remaining+=ref+b'\0'
    streams=[read(lookup[k[:-8]+e],k[:-8]+e) for e in exts]
    offsets=[4]*3
    rows={}
    updated=bytearray(x[:pos])
    for t,i,th,name,p,rr in index(x):
        sizes=struct.unpack_from('<III',x,p+32)
        if sizes[0]:
            chunks=[v[o:o+n] for v,o,n in zip(streams,offsets,sizes)]
            assert tuple(map(len,chunks))==sizes
            offsets=[o+n for o,n in zip(offsets,sizes)]
        else:
            chunks=parent[t,i]
            struct.pack_into('<III',updated,p+32,*map(len,chunks))
        rows[t,i]=chunks
    assert offsets==list(map(len,streams)),(k,offsets,list(map(len,streams)))
    h[3]=sum(len(v[0]) for v in rows.values())
    h[4:7]=[max(len(v[j]) for v in rows.values()) for j in range(3)]
    old=h[8]
    h[8]=len(remaining)
    struct.pack_into('<11I',updated,4,*h)
    return bytes(updated)+remaining+x[pos+old:],rows
def build(stem):
    prefix=b'data\\aptui\\'+stem.encode()
    version=prefix+b'.version'
    suffix=read(lookup[version],version).strip(b'\0\r\n ') if version in lookup else b''
    k=prefix+suffix+b'.manifest'
    x,rows=merge(k)
    template=read(game/'Apt.big',b'data\\aptui\\feg_m_optionssettings.manifest')
    known={t:th for t,i,th,*_ in index(template)}
    for t,i,th,*_ in index(x):assert known[t]==th
    out={b'manifest':template[:8]+x[4:8]+template[12:16]+x[12:]}
    for j,e in enumerate(exts):
        out[e]=read(game/'Apt.big',b'data\\aptui\\feg_m_optionssettings.'+e)[:4]+x[4:8]+b''.join(v[j] for v in rows.values())
    assert len(list(index(out[b'manifest'])))==len(rows)
    print(stem,len(rows),len(out[b'bin']))
    return {prefix+s+b'.'+e:v for s in (b'',b'_l',b'_m') for e,v in out.items()}
