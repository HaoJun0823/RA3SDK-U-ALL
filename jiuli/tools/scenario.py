# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import xml.etree.ElementTree as ET
import struct
def u(b,p):return struct.unpack_from('<I',b,p)[0]
def nodes(node,key):return node.findall('{*}'+key)
def table(root,buf):
    # Derive verified weak identifiers from the original source and installed data.
    ids={}
    def add(key,val):
        if ids.setdefault(key,val)!=val:raise ValueError(key)
    for i,x in enumerate(nodes(root,'ScenarioTemplate')):
        p=u(buf,36)+96*i
        add(x.get('id'),u(buf,p))
        add(x.get('PlayerColor','ColorGold'),u(buf,p+52))
        add(x.get('UnitUnlock'),u(buf,p+72))
        for j,e in enumerate(nodes(x,'Enemy')):
            q=u(buf,p+80)+28*j
            add(e.get('Color'),u(buf,q+24))
            add(e.get('Difficulty'),u(buf,q+12))
    for i,x in enumerate(nodes(root,'UnlockableUnit')):
        add(x.get('Name'),u(buf,u(buf,44)+8*i+4))
    return ids
def encode(root,ids):
    b=bytearray(48)
    rel=[];imp=[]
    def write(p,v):struct.pack_into('<I',b,p,v)
    def reserve(p,n,size):
        write(p,n)
        if not n:return 0
        pos=len(b);write(p+4,pos);rel.append(p+4)
        b.extend(bytes(n*size))
        return pos
    def text(p,s):
        if not s:return
        v=s.encode()
        write(p,len(v));write(p+4,len(b));rel.append(p+4)
        b.extend(v+b'\0');b.extend(bytes(-len(b)%4))
    def ref(p):
        imp.append(p);write(p,len(imp))
    for i,k in enumerate(('IntroMovie','CriticalPathCompletionMovie','FullCompletionMovie')):text(4+i*8,root.get(k))
    write(28,int(root.get('MaxRedAlertDeposit','50000')))
    items=nodes(root,'ScenarioTemplate')
    start=reserve(32,len(items),96)
    for i,x in enumerate(items):
        p=start+i*96
        write(p,ids[x.get('id')])
        for j,k in enumerate(('UiName','Title','ShortTitle','Description','MapName')):text(p+4+j*8,x.get(k))
        write(p+44,int(x.get('PlayerStartPosition','0')))
        write(p+48,int(x.get('PlayerTeam','1')))
        write(p+52,ids[x.get('PlayerColor','ColorGold')])
        time=x.get('ParTime','0s')
        seconds=float(time.rstrip('ms'))/(1000 if time.endswith('ms') else 1)
        struct.pack_into('<fIIfI',b,p+56,seconds,int(x.get('ParTimeScoreBonus','0')),int(x.get('DifficultyScoreBonus','0')),float(x.get('MaxEfficiencyScoreMultiplier','3')),ids[x.get('UnitUnlock')])
        enemies=nodes(x,'Enemy')
        q=reserve(p+76,len(enemies),28)
        for e in enemies:
            for j,key in enumerate(('Faction','Personality','Portrait')):
                if e.get(key):ref(q+j*4)
            struct.pack_into('<4I',b,q+12,ids[e.get('Difficulty')],int(e.get('Team','0')),int(e.get('StartPosition','0')),ids[e.get('Color')])
            q+=28
        unlock=nodes(x,'ScenarioUnlock')
        q=reserve(p+84,len(unlock),4)
        for j,e in enumerate(unlock):write(q+j*4,ids[e.text.strip()])
        for j,k in enumerate(('IsStartingScenario','IsCriticalPath','UseRandomCrates')):b[p+92+j]=int(x.get(k,'false').lower() in ('true','1'))
    items=nodes(root,'UnlockableUnit')
    start=reserve(40,len(items),8)
    for i,x in enumerate(items):
        ref(start+8*i);write(start+8*i+4,ids[x.get('Name')])
    def words(v):return struct.pack('<%dI'%(len(v)+1),*v,0xffffffff) if v else b''
    return bytes(b),words(sorted(rel)),words(imp)
def prepare(xml,tools):
    root=ET.parse(xml).getroot()
    items=nodes(root,'ScenarioManagerData')
    if not items:return
    from ep1_hash import sdk
    from official_static import samples
    paths=list((sdk/'SageXml_EP1').rglob('ScenarioTemplates.xml'))
    if len(paths)!=1:raise ValueError('Expected one ScenarioTemplates.xml in SageXml_EP1')
    original=ET.parse(paths[0]).getroot().find('.//{*}ScenarioManagerData')
    if original is None:raise ValueError('Missing ScenarioManagerData')
    data=next(chunks for name,chunks,_ in samples() if name=='ScenarioManagerData:ScenarioManagerData')
    ids=table(original,data[0])
    if encode(original,ids)!=tuple(data):raise ValueError('Scenario reference mismatch with local SDK')
    if len(items)!=1:raise ValueError('Expected one scenario manager')
    for ext,data in zip(('bin','relo','imp'),encode(items[0],ids)):
        (tools/('scenario.'+ext)).write_bytes(data)
