# SPDX-License-Identifier: GPL-3.0-only
from ep1_hash import sdk,home,index,struct,csv,defaultdict
from pathlib import Path
def source_catalog():
    result={}
    for stream in ('static','global','audio'):
        b=(sdk/'builtmods'/(stream+'.manifest')).read_bytes()
        source_start=len(b)-struct.unpack_from('<I',b,44)[0]
        for t,i,_,name,pos,refs in index(b):
            p=source_start+struct.unpack_from('<I',b,pos+28)[0]
            source=b[p:].split(b'\0',1)[0].decode('utf8','replace')
            result[t,i]=(name,source,[struct.unpack_from('<II',b,r) for r in refs])
    return result
def missing(assets,ids,local,todo):
    seen=set()
    while todo:
        parent,key=todo.pop()
        if key in seen:continue
        seen.add(key)
        t,i=key
        choices=ids.get(i,set())|local.get(i,set())
        if t in choices or len(choices)==1 or (t==0xb22f87c9 and choices=={0x61d7ea40,0xf0f08712}):continue
        name,source,children=assets.get(key,('unknown','',[]))
        yield parent,hex(t),hex(i),name,source,'ambiguous' if choices else 'missing'
        todo.extend((name,c) for c in children)
def explain(data,ids,out):
    local=defaultdict(set)
    todo=[]
    for t,i,_,name,pos,refs in index(data):
        local[i].add(t)
        todo.extend((name,struct.unpack_from('<II',data,r)) for r in refs)
    rows=list(missing(source_catalog(),ids,local,todo))
    if rows:
        with (out/'dependencies.csv').open('w',encoding='utf-8-sig',newline='') as f:
            w=csv.writer(f)
            w.writerow(['parent','type','instance','asset','source','reason'])
            w.writerows(rows)
    return rows
