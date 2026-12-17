# SPDX-License-Identifier: GPL-3.0-only
"""Build a local classic-menu overlay from installed 1.12 streams and Alpha16."""
import argparse
import hashlib
import os
import struct
from pathlib import Path
from merge_apt import build, merge, read, listing, index, pack, ra

def u(b, off):
    return struct.unpack_from('<I',b,off)[0]

def setu(b, off, v):
    struct.pack_into('<I',b,off,v)

def word(v):
    return struct.pack('<I',v)

def add(buf, part):
    buf.extend(bytes(-len(buf)%4))
    start=len(buf)
    buf.extend(part)
    return start

def block(raw, payload):
    result=bytearray(raw[:8]+word(len(payload))+payload)
    result.extend(bytes(-len(result)%4))
    return result

ROUTES = {
    'FEM_LAN_LOBBY':'fem_m_lanLobby',
    'FEM_LAN_SETUP':'fem_m_lanGameSetup',
    'FEG_PROFILE_STATS':'feg_m_profileStats',
    'FEM_MP_ONLINE_MULTIPLAYER':'fem_m_onlineLobby',
    'FES_COOP_MISSION_BRIEFING':'fes_m_missionBriefing',
    'FEG_NEWLOADCONTINUE':'feg_m_mainMenu3D',
}
SCREENS = ['fe_shared_mainmenulib','feg_m_mainmenu3d','fes_m_factionmenu','fes_m_chapterselect',
           'feg_m_filmarchivetheatre','feg_m_profilestats','fem_m_onlinelobby',
           'fes_m_missionbriefing','fem_m_postgameroundup','fes_m_postgameroundup',
           'feg_m_tutorialmenu','careerstatscomponent','mouse_chapterselectcomponent']

def career_stats(a,c,root):
    # RA3 1.12 uses one extra exported initialization sprite for the profile page.
    b=read(ra/'Apt.big',b'data\\aptui\\main_mouse.bin')
    da=b[b.index(b'Apt Data:74'):]
    dc=b[b.index(b'Apt constant file'):]
    assert u(dc,20)==2792 and u(da,4412)==10 and u(da,4416)==20384
    assert u(da,20388)==104 and u(da,20392)==95604
    assert u(da,95604)==917 and u(da,96016)==1020
    idx=list(range(917,1021))+[127,278,281,334,335,336]
    count=u(c,24)
    end=32+8*count
    c[end:end]=bytes(len(idx)*8)
    setu(c,24,count+len(idx))
    for i in range(count):
        setu(c,36+i*8,u(c,36+i*8)+8*len(idx))
    mapped={}
    for j,i in enumerate(idx):
        src=u(dc,36+i*8)
        assert u(dc,32+i*8)==1
        addr=add(c,dc[src:dc.index(0,src)+1])
        mapped[i]=count+j
        setu(c,end+8*j,1)
        setu(c,end+8*j+4,addr)
    # Keep the EP1 root's old symbol table and extension ids stable.
    total=u(a,root+20)
    tab=u(a,root+24)
    exports=u(a,root+52)
    assert total==56 and u(a,root+48)==55
    sprite=add(a,da[3032:3052])
    name=add(a,b'__Packages.careerStatsComponent\0')
    setu(a,root+24,add(a,a[tab:tab+4*total]+word(sprite)))
    setu(a,root+20,total+1)
    setu(a,root+52,add(a,a[exports:exports+8*(total-1)]+word(name)+word(total)))
    setu(a,root+48,total)
    auxiliary=bytearray(da[95604:96160])
    for j in range(104):
        assert u(auxiliary,4*j)==917+j
        setu(auxiliary,4*j,count+j)
    for off,label in [(96108,b'summaryFlags'),(96128,b'tabId')]:
        pos=u(da,off)
        assert da[pos:da.index(0,pos)]==label
        setu(auxiliary,off-95604,add(a,label+b'\0'))
    ap=add(a,auxiliary)
    init=bytearray(da[20384:24692])
    countrefs=0
    for off in range(0,len(init),4):
        value=u(init,off)
        if 95604<=value<=96156:
            setu(init,off,ap+value-95604)
            countrefs+=1
    assert countrefs==33,countrefs
    code=add(a,init)
    init_item=add(a,word(8)+word(total)+word(code))
    pool=add(a,b''.join(word(mapped.get(i,0)) for i in range(337)))
    reg=add(a,word(0x88)+word(337)+word(pool)+da[10926:10953]+b'\0')
    reg_item=add(a,word(1)+word(reg))
    return word(init_item)+word(reg_item)

def extend_router(files,k,network_only=False):
    raw=files[k]
    mk=k[:-4]+b'.manifest'
    m=bytearray(files[mk])
    p,q,_=[row[4] for row in index(m)]
    x,y=u(m,p+32),u(m,q+32)
    a=bytearray(raw[20:20+u(raw,16)])
    c=bytearray(raw[20+x:20+x+u(raw,16+x)])
    assert a.startswith(b'Apt Data:74') and c.startswith(b'Apt constant file')
    root=u(c,20)
    extra=b"" if network_only else career_stats(a,c,root)
    frame=u(a,root+12)
    items=u(a,frame+4)
    n=u(a,frame)
    # Reuse EP1's SCREEN assignments verbatim, changing only local constant indices.
    example=bytes.fromhex('71af22a35f01a360014f')
    assert a.count(example)==1 and b'FEM_LAN_LOBBY\0' in c and b'FEM_LAN_SETUP\0' in c
    routes={k:v for k,v in ROUTES.items() if not network_only or k.startswith('FEM_LAN_')}
    strings=[s.encode('ascii') for name,path in routes.items() for s in (name,'screens/'+path)]
    count=u(c,24)
    end=32+count*8
    c[end:end]=bytes(8*len(strings))
    for i in range(count):
        assert u(c,32+8*i)==1
        setu(c,36+8*i,u(c,36+8*i)+8*len(strings))
    for j,s in enumerate(strings):
        pos=add(c,s+b'\0')
        setu(c,end+j*8,1)
        setu(c,end+j*8+4,pos)
    setu(c,24,count+len(strings))
    # CYRouter supplies the chat graft, but its two stock page replacements
    # are exclusive to Alpha16. Restore the original EP1 constant slots.
    from settings import game
    stock=read(game/'Apt.big',k)
    sc=stock[stock.index(b'Apt constant file'):]
    for i in (106,351,352,359):
        offset=u(sc,36+8*i)
        value=sc[offset:sc.index(0,offset)+1]
        setu(c,36+8*i,add(c,value))
    # Register all additional screens during EP1's own SCREEN initialization.
    # Clone the root action so other embedded pointers retain their offsets.
    action=u(a,items+4)
    start=u(a,action+4)
    end=u(a,u(a,items+8)+8)
    assert (start,end)==(4656,11556) and u(a,start)==0x88
    oldcount=u(a,start+4)
    oldpool=u(a,start+8)
    assert oldcount==522 and all(u(a,oldpool+4*i)==i for i in range(oldcount))
    pool=add(a,a[oldpool:oldpool+4*oldcount]+b''.join(word(count+i) for i in range(len(strings))))
    ops=bytearray(a[start:end])
    setu(ops,4,oldcount+len(strings))
    setu(ops,8,pool)
    at=ops.index(example)+len(example)
    addition=bytearray()
    for j in range(0,len(strings),2):
        addition.extend(example[:4]+struct.pack('<H',oldcount+j)+example[6:7]+struct.pack('<H',oldcount+j+1)+example[-1:])
    assert len(addition)==(20 if network_only else 60) and not len(addition)%4
    ops[at:at]=addition
    setu(a,action+4,add(a,ops))
    newitems=add(a,a[items:items+n*4]+extra)
    setu(a,frame,n+len(extra)//4)
    setu(a,frame+4,newitems)
    b1=block(raw[8:],a)
    b2=block(raw[8+x:],c)
    setu(m,p+32,len(b1))
    setu(m,q+32,len(b2))
    setu(m,20,u(m,20)+len(b1)+len(b2)-x-y)
    setu(m,24,max(len(b1),len(b2)))
    files[k]=raw[:8]+b1+b2+raw[8+x+y:]
    files[mk]=bytes(m)
    assert u(m,20)==len(files[k])-8

def replace_command(buf, key, target):
    assert buf.count(key+b'\0')==1 and len(key)>=len(target),key
    return buf.replace(key+b'\0',target.ljust(len(key),b'\0')+b'\0')

def screen(stem):
    group=build(stem)
    for k,b in list(group.items()):
        if not k.endswith(b'.bin'):continue
        if stem=='feg_m_mainmenu3d':
            # The original online and LAN buttons have the same one-argument
            # navigation signature. Use startOuttro directly for the UI preview.
            op=bytes.fromhex('b902af6aaf6d5ab901b26e')
            assert b.count(op)==1
            b=b.replace(op,op[:-1]+bytes([0x6c]))
            b=replace_command(b,b'%OnlinePatchCheckFromMainMenu',b'%CYPreviewNoOp')
            for t in [b'FEM_LAN_LOBBY',b'FEG_PROFILE_STATS',b'FEG_FILMARCHIVE',b'FES_SKIRMISH_SETUP',b'FEM_MP_ONLINE_MULTIPLAYER']:
                assert t+b'\0' in b
        if stem=='fem_m_onlinelobby':
            for cmd in (b'%JoinOnlineGameListLobby',b'%CreateOnlineGame',b'%CreateOnlineCoop',b'%JoinOnlineGame?GameId='):
                b=replace_command(b,cmd,b'%CYPreview')
            b=replace_command(b,b'QueryGameEngine?ONLINE_GAME_LIST',b'QueryGameEngine?CY_EMPTY_GAMES')
            b=replace_command(b,b'ONLINE_GAME_LIST',b'CY_EMPTY_GAMES')
            for label in (b'FEG_NEWLOADCONTINUE',b'FEM_MP_SETUP',b'FEM_MP_AUTOMATCH_SETUP'):
                b=replace_command(b,label,b'FEG_MAIN_MENU' if len(label)>=13 else b'FEG_MAIN')
        if stem=='fes_m_factionmenu':
            assert b'CAMPAIGN_TYPE_YURIKO' not in b and b'CAMPAIGN_TYPE_RISINGSUN' in b
        assert len(b)==len(group[k])
        group[k]=b
    return group

def check_routes(files):
    for suffix in (b'',b'_m',b'_l'):
        def parse(stem):
            raw=files[b'data\\aptui\\'+stem+suffix+b'.bin']
            a=raw[raw.index(b'Apt Data:74'):]
            c=raw[raw.index(b'Apt constant file'):]
            def resolve(pool,i):
                ref=u(a,pool+4*i)
                offset=u(c,36+8*ref)
                return c[offset:c.index(0,offset)]
            return a,u(c,20),resolve
        a,root,resolve=parse(b'main_mouse')
        items=u(a,u(a,root+12)+4)
        start=u(a,u(a,items+4)+4)
        pool=u(a,start+8)
        assert resolve(pool,34)==b'SCREEN'
        at=start+9612-4656
        routes={}
        for j in range(1+len(ROUTES)):
            op=a[at:at+10]
            assert op[:4]==bytes.fromhex('71af22a3') and op[6]==0xa3 and op[9]==0x4f
            key=resolve(pool,int.from_bytes(op[4:6],'little'))
            value=resolve(pool,int.from_bytes(op[7:9],'little'))
            assert key not in routes
            routes[key]=value
            at+=10
        assert routes[b'FES_SKIRMISH_SETUP']==b'screens/fes_m_skirmishGameSetup'
        assert routes[b'FEM_LAN_LOBBY']==b'screens/fem_m_lanLobby'
        assert routes[b'FEM_LAN_SETUP']==b'screens/fem_m_lanGameSetup'
        assert resolve(pool,106)==b'FES_SCENARIO_GAME_SETUP'
        assert resolve(pool,359)==b'screens/fes_m_scenarioGameSetup'
        menu,_,resolve=parse(b'feg_m_mainmenu3d')
        menu_pool=u(menu,11388+8)
        for slot,name in [(107,b'FES_SKIRMISH_SETUP'),(112,b'FEM_LAN_LOBBY')]:
            click=bytes.fromhex('b902af6aaf')+bytes([slot])+bytes.fromhex('5ab901b26c')
            assert menu.count(click)==1 and resolve(menu_pool,slot)==name
            print('PASS Versus',suffix,name,routes[name])

def check_menu(files,assets):
    """Check the actual APT imports and character table before packing any variant."""
    from functools import lru_cache
    from settings import game
    sources=[game/'Apt.big']+[assets/(t+'.big') for t in ('CYLan','CYLobby112','CYSetup112','CYRouter','CYEnglish','CYSettings112')]
    available={k:f for f in sources for k,_,_ in listing(f) if k.endswith(b'.bin')}
    @lru_cache(None)
    def links(stem):
        key=b'data\\aptui\\'+stem+b'.bin'
        raw=files[key] if key in files else read(available[key],key)
        a=raw[raw.index(b'Apt Data:74'):]
        c=raw[raw.index(b'Apt constant file'):]
        root=u(c,20)
        def string(off):
            pos=u(a,off)
            return a[pos:a.index(0,pos)]
        imp=u(a,root+44)
        exp=u(a,root+52)
        imports=[(string(i),string(i+4),u(a,i+8)) for i in range(imp,imp+16*u(a,root+40),16)]
        exports={string(i):u(a,i+4) for i in range(exp,exp+8*u(a,root+48),8)}
        def character(slot):
            assert 0<slot<u(a,root+20),(stem,slot)
            return u(a,u(a,root+24)+4*slot)
        return imports,exports,character
    for suffix in (b'',b'_m',b'_l'):
        imports,_,slot=links(b'feg_m_mainmenu3d'+suffix)
        _,exports,character=links(b'fe_shared_mainmenulib'+suffix)
        used=set()
        for path,symbol,idx in imports:
            if path.lower().replace(b'\\',b'/').split(b'/')[-1]==b'fe_shared_mainmenulib':
                assert not slot(idx) and symbol in exports and character(exports[symbol]),(suffix,symbol)
                used.add(symbol)
        assert b'libertySymbol' in used and len(used)==4,(suffix,used)
        assert b'bombFactorySymbol' in exports
        print("PASS classic shell imports",suffix,len(used),"libertySymbol",exports[b'libertySymbol'])
        verified=0
        for tag in ['main_mouse',*SCREENS]:
            imports,_,_=links(tag.encode()+suffix)
            for path,symbol,_ in imports:
                dep=path.replace(b'\\',b'/').split(b'/')[-1].split(b'.')[0].lower()
                key=b'data\\aptui\\'+dep+suffix+b'.bin'
                variant=dep+suffix if key in files or key in available else dep
                _,names,_=links(variant)
                assert symbol in names,(tag,path,symbol,variant)
                verified+=1
        print("PASS classic APT imports",suffix,verified)

def main():
    if not __debug__:raise RuntimeError('Enable validation')
    parser=argparse.ArgumentParser()
    parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--story',type=Path,required=True)
    args=parser.parse_args()
    home=args.out.resolve()
    assets=home/'Assets'
    cfg=args.story.resolve()
    story=[Path(l[8:]).resolve() for l in cfg.read_text().splitlines() if l.startswith('add-big ')]
    assert [f.name for f in story]==['CYClassic.big','CYMaps.big','Films00.big','Films01.big','CYNames.big','CYText.big']
    assert all(f.is_file() and str(f).isascii() for f in story)
    manifest=read(story[0],b'data\\mod.manifest')
    rows=list(index(manifest))
    missions={(t,i) for t,i,h,label,p,r in rows if label.startswith('MissionTemplate:CYRA3_')}
    campaigns=[r for t,i,h,label,p,r in rows if label.startswith('CampaignTemplate:')]
    refs=[{struct.unpack_from('<II',manifest,o) for o in r}&missions for r in campaigns]
    assert len(missions)==27 and len(refs)==3 and all(len(r)==9 for r in refs) and set.union(*refs)==missions
    print('campaigns',len(campaigns),'missions',len(missions))
    import xml.etree.ElementTree as ET
    xml=ET.parse(cfg.with_name('mod.xml'))
    maps={e.get('MapName').lower().encode() for e in xml.iter() if e.get('MapName')}
    briefings={b'data\\aptui\\'+e.get('BriefingFLA').lower().encode()+b'.manifest' for e in xml.iter() if e.get('BriefingFLA')}
    movie_names={e.get('FileName').lower().encode() for e in xml.iter() if e.tag.rsplit('}',1)[-1] in ('IntroMovie','FinalMovie')}
    movies={k.split(b'\\')[-1] for f in story[2:4] for k,_,_ in listing(f)}
    assert len(maps)==27 and maps.issubset({k for k,_,_ in listing(story[1])})
    assert len(briefings)==27 and briefings.issubset({k for k,_,_ in listing(story[4])})
    assert len(movie_names)==30 and all(v+ext in movies for v in movie_names for ext in (b'.snd',b'.vp6'))
    print('PASS 27 campaign maps, 27 briefing screens, 30 primary film and audio pairs')
    for f in story[1:]:
        keys=[k for k,_,_ in listing(f)]
        print(f.name,len(keys),[k for k in keys if k.endswith((b'.map',b'.vp6',b'.snd'))][:1])
    router=assets/'CYRouter.big'
    files={k:read(router,k) for k,o,n in listing(router)}
    for k in list(files):
        if k.endswith(b'.bin'):extend_router(files,k)
    for tag in SCREENS:files.update(screen(tag))
    assert len(files)==12*(1+len(SCREENS))
    for k,m in files.items():
        if not k.endswith(b'.manifest'):continue
        for off,ext in [(32,b'bin'),(36,b'relo'),(40,b'imp')]:
            stream=files[k[:-8]+ext]
            assert stream[4:8]==m[8:12] and len(stream)==8+sum(u(m,r[4]+off) for r in index(m)),k
    check_menu(files,assets)
    check_routes(files)
    dst=assets/'ClassicUI.big'
    pack(files,dst)
    assert len(list(listing(dst)))==len(files)
    with (home/'classic.mounts').open('w',encoding='ascii') as f:
        for path in [dst,*story[1:],ra/'MapsTutorial.big']:
            assert path.is_file()
            print(path,file=f)
    (home/'Classic_1.0.skudef').write_text('mod-game 1.0\nadd-big '+str(story[0])+'\n',encoding='ascii')
    print('PASS classic native routes, all quality variants',len(files),dst.stat().st_size,hashlib.sha256(dst.read_bytes()).hexdigest())

if __name__=='__main__':main()
