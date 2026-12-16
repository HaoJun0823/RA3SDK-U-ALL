# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild distribution-excluded UI streams from the two local installations."""
from settings import *
from merge_apt import build
import os
dest=Path(os.environ["CY_BUILD_ASSETS"])
menu=b'data\\aptui\\feg_m_mainmenu3d'
target=b'FEM_LAN_LOBBY'
old=b'FES_SKIRMISH_SETUP'
assert len(target)<=len(old)
files={}
for suffix in (b'',b'_l',b'_m'):
    stem=menu+suffix
    for ext in (b'.bin',b'.imp',b'.manifest',b'.relo'):
        key=stem+ext
        x=read(game/'Apt.big',key)
        if ext==b'.bin':
            assert x.count(old+b'\0')==1
            x=x.replace(old+b'\0',target.ljust(len(old),b'\0')+b'\0')
        files[key]=x

pack(files,dest/'CYLan.big')
def csf(f):
    for k,o,n in listing(f):
        if not k.endswith(b'.csf'):continue
        with f.open('rb') as h:
            h.seek(o)
            x=h.read(n)
        if x[:2]==bytes.fromhex('10fb'):x=decode(x)
        if x[:4]!=b' FSC':continue
        pos=24
        records={}
        for _ in range(struct.unpack_from('<I',x,8)[0]):
            begin=pos
            assert x[pos:pos+4]==b' LBL'
            count,length=struct.unpack_from('<II',x,pos+4)
            name=x[pos+12:pos+12+length].upper()
            pos+=12+length
            for j in range(count):
                tag=x[pos:pos+4]
                assert tag in (b' RTS',b'WRTS')
                pos+=8+2*struct.unpack_from('<I',x,pos+4)[0]
                if tag==b'WRTS':pos+=4+struct.unpack_from('<I',x,pos)[0]
            records[name]=(count,x[begin:pos])
        assert pos==len(x)
        yield k,x,records
sources={}
for file in [ra/'English.big']+[ra/('Lang-English%d.big'%v) for v in range(1,13)]:
    if not file.exists():continue
    for k,x,records in csf(file):
        sources.update(records)
current=list(csf(game/'English.big'))
known=set().union(*(r.keys() for k,x,r in current))
keys=sorted(k for k in sources.keys()-known if re.match(rb'^(LAN:|APT:(LAN|NETWORK|CREATEGAME|JOINGAME|HOSTGAME)|GUI:(LAN|NETWORK|JOINFAILED|CREATEGAME|JOINGAME)|MENU:NETWORK)',k))
print('English',len(sources),len(known),'missing LAN',len(keys),keys[:10])
if not keys:sys.exit('No missing keys')

files={}
for key,x,records in current:
    if key!=b'data\\gamestrings.csf':continue
    b=bytearray(x)
    n,m=struct.unpack_from('<II',b,8)
    struct.pack_into('<II',b,8,n+len(keys),m+sum(sources[k][0] for k in keys))
    for k in keys:b.extend(sources[k][1])
    files[key]=bytes(b)
assert len(files)==1
key,x=next(iter(files.items()))
size=16+8+len(key)+1+8
offset=(size+63)&~63
blob=b'BIG4'+struct.pack('<I',offset+len(x))+struct.pack('>IIII',1,size,offset,len(x))+key+b'\0'+bytes.fromhex('4c32383015050001')+bytes(offset-size)+x
big=dest/'CYEnglish.big'
big.write_bytes(blob)
_,_,out=next(csf(big))
assert all(out[k]==sources[k] for k in keys)
assert all(out[k]==v for key,x,records in current if key==b'data\\gamestrings.csf' for k,v in records.items())

def edit(b,old,new):
    p=b.find(old+b'\0')
    assert p>=0 and b.count(old+b'\0')==1,(old,p)
    n=max(len(old),len(new))+1
    assert b[p+len(old):p+n]==bytes(n-len(old)),(old,b[p:p+n])
    return b[:p]+new.ljust(n,b'\0')+b[p+n:]

for tag,name in [('CYLobby112','fem_m_lanlobby'),('CYSetup112','fem_m_langamesetup'),('CYSettings112','feg_m_optionssettings')]:
    streams=build(name)
    if tag=='CYSetup112':
        for k,b in list(streams.items()):
            if not k.endswith(b'.bin'):continue
            b=edit(b,b'%SetGameSetupMode?Mode=Network',b'%SetGameSetupMode?Mode=Skirmish')
            b=edit(b,b'%StartGame',b'%CYReady')
            b=edit(b,b'%ToggleReadyStatus',b'%CYReadyToggle')
            b=b.replace(b'QueryGameEngine?PLAYER_STATUS?Slot=',b'QueryGameEngine?CY_SLOT_STATE?Slot=')
            b=b.replace(b'\0PLAYER_STATUS\0',b'\0CY_SLOT_STATE\0')
            b=b.replace(b'IsPcGameHost',b'CYIsRoomHost')
            assert len(b)==len(streams[k]) and b'CY_SLOT_STATE' in b
            streams[k]=b
    pack(streams,dest/(tag+'.big'))
stem=b'data\\aptui\\main_mouse'
ref=read(ra/'Apt.big',stem+b'.bin')
pairs=[(b'FES_SKIRMISH_SETUP',b'FEM_LAN_LOBBY'),(b'screens/fes_m_skirmishGameSetup',b'screens/fem_m_lanLobby'),(b'FES_SCENARIO_GAME_SETUP',b'FEM_LAN_SETUP'),(b'screens/fes_m_scenarioGameSetup',b'screens/fem_m_lanGameSetup')]
files={}
for suffix in (b'',b'_l',b'_m'):
    for ext in (b'.bin',b'.manifest',b'.imp',b'.relo'):
        k=stem+suffix+ext
        x=read(game/'Apt.big',k)
        if ext==b'.bin':
            original=x
            for old,new in pairs:
                assert new+b'\0' in ref and len(new)<=len(old)
                assert x.count(old+b'\0')==1,(k,old,x.count(old+b'\0'))
                x=x.replace(old+b'\0',new.ljust(len(old),b'\0')+b'\0')
            assert len(original)==len(x)
        files[k]=x

pack(files,dest/'router.tmp')
def ints(x,i,n=1):return struct.unpack_from('<'+'I'*n,x,i)
def val(x,i):return ints(x,i)[0]
def stream(f,k=b'data\\aptui\\main_mouse.bin'):
 b=read(f,k)
 base=b.index(b'Apt Data:74')
 length=val(b,base-4)
 ap=b[base:base+length]
 start=b.index(b'Apt constant file')
 const=b[start:start+val(b,start-4)]
 return ap,const

def word(v):return struct.pack('<I',v)
def set32(buf,i,v):struct.pack_into('<I',buf,i,v)
def pad(buf):buf.extend(b'\0'*(-len(buf)%4))
def add(buf,part):
 pad(buf);n=len(buf);buf.extend(part);return n
def string(c,i):
 assert val(c,32+i*8)==1
 v=val(c,36+i*8)
 return c[v:c.index(0,v)]
def resource(template,x):
 out=bytearray(template[:8]+word(len(x))+bytes(x));pad(out);return out
donor,dc=stream(ra/'Apt.big')
assert val(dc,20)==2792 and ints(donor,4648,3)==(8,30,46908) and val(donor,4668)==48324
assert donor[10899]==0xa3 and donor[10925]==0x26
assert donor[114916:114924]==b'message\0'
old=dest/'router.tmp'
out=dest/'CYRouter.big'
files={k:read(old,k) for k,o,n in listing(old)}
def graft(k):
 ap,c=stream(old,k)
 a=bytearray(ap)
 main=val(c,20);fr=val(a,main+12);it=val(a,fr+4)
 total=val(a,main+20);tab=val(a,main+24);count=val(a,fr)
 assert ints(a,main,3)==(9,0x9876543,1) and total==55 and count==56
 assert val(a,main+48)==54 and val(a,main+52)==16
 assert b'FEM_LAN_LOBBY\0' in c and b'FEM_LAN_SETUP\0' in c
 # Append the init sprite without changing any EP1 symbol id.
 label=add(a,b'__Packages.ChatComponent\0')
 sprite=add(a,donor[3432:3452])
 newtab=add(a,ap[tab:tab+4*total]+word(sprite))
 exports=add(a,ap[16:16+(total-1)*8]+word(label)+word(total))
 set32(a,main+20,total+1);set32(a,main+24,newtab)
 set32(a,main+48,total);set32(a,main+52,exports)
 # Keep old string indices. Rebuild only the offset directory.
 nc=val(c,24);cut=32+nc*8
 selected=list(range(1856,1947))+[127,278,281,331,332,333]
 addbytes=len(selected)*8
 newc=bytearray(c[:cut]+bytes(addbytes)+c[cut:])
 set32(newc,24,nc+len(selected))
 for i in range(nc):
  assert val(c,32+8*i)==1
  set32(newc,36+8*i,val(c,36+8*i)+addbytes)
 mapped={}
 for j,i in enumerate(selected):
  v=string(dc,i)
  v=v.replace(b'CHAT_HISTORY',b'CYCHAT_LINES').replace(b'%SendChatMessage?',b'%CYChatSend?').replace(b'%StartChatSession?',b'%CYChatEnter?').replace(b'%ClearChatHistory?',b'%CYChatClear?')
  pos=add(newc,v+b'\0');mapped[i]=nc+j
  set32(newc,32+8*(nc+j),1);set32(newc,36+8*(nc+j),pos)
 assert all(string(newc,i)==string(c,i) for i in range(nc))
 # ActionConstantPool, function argument record, separate text constants.
 aux=bytearray(donor[101456:101916])
 for j in range(91):
  assert val(aux,j*4)==1856+j
  set32(aux,j*4,nc+j)
 assert aux.count(b'%EndChatSession')==1
 aux=aux.replace(b'%EndChatSession',b'%CYChatLeave'.ljust(15,b'\0'))
 param=add(a,b'message\0')
 set32(aux,101832-101456,param)
 auxpos=add(a,aux)
 block=bytearray(donor[46908:48324])
 changes=0
 for j in range(0,len(block),4):
  v=val(block,j)
  if 101456<=v<=101912:
   set32(block,j,auxpos+v-101456);changes+=1
 assert changes==23,changes
 code=add(a,block);init=add(a,word(8)+word(total)+word(code))
 # The original 27-byte registerClass operation uses the donor pool indices.
 register=[0]*334
 for i in selected[-6:]:register[i]=mapped[i]
 regpool=add(a,b''.join(map(word,register)))
 reg=add(a,word(0x88)+word(len(register))+word(regpool)+donor[10899:10926]+b'\0')
 action=add(a,word(1)+word(reg))
 items=add(a,ap[it:it+count*4]+word(init)+word(action))
 set32(a,fr,count+2);set32(a,fr+4,items)
 assert ints(a,val(a,items+4*count),3)==(8,total,code)
 assert string(newc,val(a,val(a,code+8)+4))==b'ChatComponent'
 assert string(newc,val(a,regpool+332*4))==b'chatComponentSymbol'
 raw=files[k];mk=k[:-4]+b'.manifest';m=bytearray(files[mk])
 rows=list(index(m));p0=rows[0][4];p1=rows[1][4]
 first=val(m,p0+32);second=val(m,p1+32)
 assert raw[20:20+len(ap)]==ap and raw[20+first:20+first+len(c)]==c
 x=resource(raw[8:],a);y=resource(raw[8+first:],newc)
 set32(m,p0+32,len(x));set32(m,p1+32,len(y))
 set32(m,20,val(m,20)+len(x)+len(y)-first-second)
 set32(m,24,max(len(x),len(y),60))
 files[mk]=bytes(m)
 files[k]=raw[:8]+bytes(x)+bytes(y)+raw[8+first+second:]
 assert val(m,20)==len(files[k])-8 and val(m,16)==3
 print('grafted',k,len(a),len(newc),changes)
for k in list(files):
 if k.endswith(b'.bin'):graft(k)
assert len(files)==12
pack(files,out)
for k in files:
 if k.endswith(b'.bin'):
  a,c=stream(out,k)
  assert b'__Packages.ChatComponent\0' in a and b'%CYChatSend?ChatText=' in c
  assert b'CYCHAT_LINES_COUNT' in c and b'CYCHAT_LINES_COLORS' in c
  assert b'FEM_LAN_SETUP\0' in c
print('PASS EP1 root and LAN routing retained in three quality variants')
