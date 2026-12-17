# SPDX-License-Identifier: GPL-3.0-only
"""Generate an optional Uprising Versus dropdown from the installed APT streams."""
from pathlib import Path
import struct
from settings import game, read, pack, listing, index
from classic import add, block, u, setu, extend_router

MENU=b'data\\aptui\\feg_m_mainmenu3d'
ROOT=b'data\\aptui\\main_mouse'
LABEL=b'$Versus_MenuButton,$Skirmish_MenuButton,$Network_MenuButton'
SOLO=b'FES_SKIRMISH_SETUP'
LAN=b'FEM_LAN_LOBBY'

def string(c,i):
    assert i<u(c,24) and u(c,32+8*i)==1
    p=u(c,36+8*i)
    return bytes(c[p:c.index(0,p)])

def parts(raw):
    start=raw.index(b'Apt constant file')
    return bytearray(raw[20:20+u(raw,16)]),bytearray(raw[start:start+u(raw,start-4)])

def edit_menu(files,k):
    raw=files[k]
    mk=k[:-4]+b'.manifest'
    m=bytearray(files[mk])
    rows=list(index(m))
    p,q=rows[0][4],rows[1][4]
    x,y=u(m,p+32),u(m,q+32)
    a,c=parts(raw)
    assert raw[20+x:20+x+len(c)]==c and u(a,1692)==3968
    assert string(c,30)==b'$Skirmish_MenuButton' and string(c,201)==SOLO
    setu(c,36+30*8,add(c,LABEL+b'\0'))
    # Borrow a trace-only pool entry. No symbol IDs or asset references move.
    assert u(a,11104+120*4)==210 and a[5652:5655]==bytes.fromhex('a27826')
    assert string(c,210).endswith(b':: Management')
    setu(c,36+210*8,add(c,LAN+b'\0'))
    # Use the one-argument dispatch form of the adjacent Profiles button.
    assert a[5124:5132]==bytes.fromhex('59b901b268990000')
    a[5124:5132]=bytes.fromhex('b9025ab901b26899')
    # Copy EP1's two-way Options handler and keep the original jump targets.
    # First item dispatches Skirmish. Second item dispatches the LAN lobby.
    assert a[5224]==0x8e and u(a,5244)==11 and u(a,5748)==80
    assert a[5267:5276]==bytes.fromhex('4fb902a2678e000000')
    assert a[5256:5267]==bytes.fromhex('b902af6caf6f5ab901b26e')
    assert a[10619]==0 and a[10620:10627]==b'credits'
    func=bytearray(a[5224:5232]+a[5736:5840])
    assert len(func)==112 and u(func,8)==1 and u(func,20)==80
    func[32+39:32+50]=a[5256:5267]
    func[32+56:32+72]=bytes.fromhex('b902af6caf785ab901b26e9908000000')
    # Shift the following aligned argument record by exactly 68 bytes.
    code=a[3968:5224]+func+a[5267:5275]+a[5276:10620]
    assert len(code)==10620-3968+68
    setu(a,1692,add(a,code))
    first=block(raw[8:],a)
    second=block(raw[8+x:],c)
    setu(m,p+32,len(first))
    setu(m,q+32,len(second))
    setu(m,20,u(m,20)+len(first)+len(second)-x-y)
    setu(m,24,max(u(m,row[4]+32) for row in rows))
    files[k]=raw[:8]+first+second+raw[8+x+y:]
    files[mk]=bytes(m)
    assert len(files[k])==8+u(m,20)

def verify(files,suffix):
    a,c=parts(files[MENU+suffix+b'.bin'])
    start=u(a,1692)
    pool=u(a,start+8)
    item=u(a,13384)
    assert string(c,u(a,item+14*4))==LABEL
    assert a[start+1156:start+1164]==bytes.fromhex('b9025ab901b26899')
    f=start+5224-3968
    assert u(a,f+8)==1 and u(a,f+20)==80
    body=a[f+32:f+112]
    assert body[0:12]==bytes.fromhex('b9038700000000005a669d00')
    assert 16+u(body,12)==36 and 28+u(body,24)==56
    assert 56+u(body,52)==80 and 72+u(body,68)==80
    actions=[]
    for pos in (39,56):
        op=body[pos:pos+11]
        assert op[:5]==bytes.fromhex('b902af6caf') and op[6:]==bytes.fromhex('5ab901b26e')
        actions.append(string(c,u(a,pool+op[5]*4)))
    assert actions==[SOLO,LAN]
    a,c=parts(files[ROOT+suffix+b'.bin'])
    root=u(c,20)
    frame=u(a,root+12)
    start=u(a,u(a,u(a,frame+4)+4)+4)
    pool=u(a,start+8)
    routes={}
    for i in range(3):
        p=start+9612-4656+10*i
        assert a[p:p+4]==bytes.fromhex('71af22a3') and a[p+6]==0xa3 and a[p+9]==0x4f
        key,value=(string(c,u(a,pool+4*struct.unpack_from('<H',a,p+j)[0])) for j in (4,7))
        routes[key]=value
    assert routes=={SOLO:b'screens/fes_m_skirmishGameSetup',LAN:b'screens/fem_m_lanLobby',
                    b'FEM_LAN_SETUP':b'screens/fem_m_lanGameSetup'}
    assert string(c,106)==b'FES_SCENARIO_GAME_SETUP' and string(c,359)==b'screens/fes_m_scenarioGameSetup'
    print('PASS EP1 Versus choices and native scenario route',suffix)

def build_versus(assets):
    router=assets/'CYRouter.big'
    files={k:read(router,k) for k,_,_ in listing(router)}
    for suffix in (b'',b'_l',b'_m'):
        for ext in (b'.bin',b'.relo',b'.imp',b'.manifest'):
            k=MENU+suffix+ext
            files[k]=read(game/'Apt.big',k)
        edit_menu(files,MENU+suffix+b'.bin')
        extend_router(files,ROOT+suffix+b'.bin',network_only=True)
        verify(files,suffix)
    assert len(files)==24
    pack(files,assets/'CYVersus.big')

if __name__=='__main__':
    import sys
    if not __debug__:raise RuntimeError('Enable validation')
    build_versus(Path(sys.argv[1]))
