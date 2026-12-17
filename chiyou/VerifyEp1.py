from pathlib import Path
import struct,hashlib
import sys,os
os.chdir(Path(__file__).resolve().parent)
f=Path(sys.argv[1])/'Data/ra3ep1_1.0.game'
b=f.read_bytes()
assert hashlib.sha256(b).hexdigest()=='aba6a8825a744a78487837d78ad5992962257ce68404f639d600f11deea2580b'
pe=struct.unpack_from('<I',b,60)[0]
assert struct.unpack_from('<I',b,pe+52)[0]==0x400000
def target(site):
 p=site-0x400000
 assert b[p]==232
 return site+5+struct.unpack_from('<i',b,p+1)[0]
assert [target(s) for s in (0xaa3555,0xaa51e9,0xaa51f7,0xaa5222,0xaa526a)]==[0xa28780,0xa4c610,0xa4c610,0xa48130,0xa28700]
assert b[0x88cf54:0x88cf5b]==b'LABELS\0' and b[0x88cf4c:0x88cf53]==b'VALUES\0'
for addr in (0xa28780,0xa4c610,0xa48130,0xa28700):
 print(hex(addr),b[addr-0x400000:addr-0x400000+12].hex())

import re
s=Path('SetupControls.inl').read_text(encoding='utf-8-sig')
entries=re.findall(r'\{(0x[\da-f]+),(0x[\da-f]+),(?:true|false)\}',s)
assert len(entries)==21
for slot,func in entries:
 assert struct.unpack_from('<I',b,int(slot,16)-0x400000)[0]==int(func,16),slot
print('PASS 21 EP1 setup dispatch targets')
assert b[0x276b20:0x276b2a]==bytes.fromhex('33c0837904060f94c0c3')
assert struct.unpack_from('<I',b,0x6cade5)[0]==0xde6a15e6
assert struct.unpack_from('<I',b,0x6ca245)[0]==0x649ea84c
print('PASS EP1 human predicate and status vs AI commands')

assert target(0xacaf15)==0x686420 and target(0xace1d6)==0x67be20
assert target(0xacc533)==0x64c1f0 and target(0xac89e0)==0xacc3a0
assert b[0x286420:0x28642c]==bytes.fromhex('53568bf18b4c240c83f90274')
assert b[0x27be20:0x27be2c]==bytes.fromhex('8b54240c538b5c240c558b6c')
print('PASS native slot transition, game counts and seed source')
assert target(0xac8b0c)==0x686420 and target(0xac8b1f)==0x676a20
assert b[0x0d1b30:0x0d1b3c]==bytes.fromhex('56578b7c240c85ff8bf17f07')
assert b[0x2864db:0x2864de]==bytes.fromhex('c20c00')

assert b[0x897324:0x89732c]==bytes.fromhex('c0c4ac0060c4ac00')
assert b[0x6cc4c0:0x6cc4d0]==bytes.fromhex('51568bf18d4e0ce8341e000084c00f84')
assert target(0xac899d)==0xacb750 and target(0xac89e0)==0xacc3a0
assert b[0x6c8997:0x6c899d]==bytes.fromhex('8d8e84000000')
assert b[0x6c89da:0x6c89e0]==bytes.fromhex('8d8ee0000000')
assert b[0x6cc555:0x6cc55b]==bytes.fromhex('8915dcb5cf00')
assert target(0xacc55b)==0x657d70
print("PASS map query, live StartGame, game info publication and message dispatch")
assert target(0xac7f23)==0xac7e00 and target(0xac7e79)==0xacc410
assert struct.unpack_from('<I',b,0x896cc0)[0]==0xac7f20
assert struct.unpack_from('<I',b,0x1264e3)[0]==0xbfcf70
assert target(0xaa1b92)==0xac8910 and target(0xaa1bf2)==0x676600
print('PASS EP1 GameSetup lifetime and skirmish game instance')

assert struct.unpack_from('<I',b,0x7fcfa0)[0]==0x67c070
assert b[0x27c08b:0x27c099]==bytes.fromhex('837a040675088b52383b5130740e')
assert b[0x6c8a98:0x6c8a9b]==bytes.fromhex('894130')
assert b[0x2864c7:0x2864ca]==bytes.fromhex('895638')
print('PASS native local slot selection by address')

assert struct.unpack_from('<I',b,0x7fcf9c)[0]==0x67c0b0
assert target(0xacc4c7)==0xace300 and target(0xace306)==0xace180
assert b[0x6ce199:0x6ce1a5]==bytes.fromhex('8b4e048b018b502cffd284c0')
assert b[0x27c0b0:0x27c0b6]==bytes.fromhex('80792c007503')
print("PASS EP1 skirmish start checks host predicate before local slot")

assert target(0x66e55b)==0x662900
assert target(0x66e563)==target(0x66e593)==0x64b6a0
assert target(0x66e59c)==0x65b370
assert target(0x675ae9)==0x65ef40 and target(0x65ef4c)==0x65b3d0
assert b[0x25ef54:0x25ef60]==bytes.fromhex('83ff647507c686d096cf0001')
print('PASS map setup, native wait, per-slot progress and loading UI release')

assert b[0x141b27:0x141b37]==bytes.fromhex('8b0d4cabcf008b712485f674166a0056')
assert target(0x541b39)==0x53b8e0 and target(0x541b65)==0x53b8e0
assert b[0x257d10:0x257d20]==bytes.fromhex('6a74e8d9ebdbff33d283c4043bc27444')
assert b[0x24bae0:0x24baf0]==bytes.fromhex('8b44240485c0742ec700000000008b51')
assert b[0x24b990:0x24b9a0]==bytes.fromhex('568bf18b46183946147c4903c033c989')
assert b[0x4869b0:0x4869ba]==bytes.fromhex('8b4424048b448130c204')
print("PASS native simulation list owner, dispatch loop, allocation, argument size and player lookup")

native=Path("NativeOrders.inl").read_text(encoding="utf-8-sig")
assert '0x520530' not in native and 'PASSIVE_FRAME_AUDIT' in native
assert 'AUDIT_GAME' not in native and '0xcc7990' in native
print('PASS no native serializer in frame dispatch')
assert b[0x24c1fa:0x24c1ff]==bytes.fromhex('a39079cc00')
assert b[0x24c22c:0x24c231]==bytes.fromhex('a3a479cc00')
print('PASS EP1 passive six-word random state range')

assert target(0xaa23c9)==0xa43d00
assert target(0xaca96b)==0x4d29e0
assert struct.unpack_from('<I',b,0x6ca992)[0]==0xd5874139
assert b[0xd2d30:0xd2d38]==bytes.fromhex('8b442404568bf150')
print("PASS EP1 UTF16 extraction and APT label dispatch")

ctrl=Path("SetupControls.inl").read_text(encoding="utf-8-sig")
launch=Path("NativeLaunch.inl").read_text(encoding="utf-8-sig")
assert "readNativeSetup(data,snapshot)" in ctrl and "readNativeSetup(data,actual)" in launch
assert "cy::readAllSeats(" in ctrl and "finalDigest!=lobby.round.check" in launch
print("PASS preflight and final start use shared readback")

assert b[0x204fe3:0x204fe9]==bytes.fromhex('8b0d9085ce00')
assert b[0x24b660:0x24b666]==bytes.fromhex('a0ca96cf00c3')
assert b[0x24b670:0x24b676]==bytes.fromhex('a0c896cf00c3')
print("PASS EP1 window handle, loading and active-level fields")

assert b[0x6683fc:0x668409]==bytes.fromhex("8b505cffd284c00f858b000000")
assert b[0x57e449:0x57e452]==bytes.fromhex("8b505cffd284c0753a")
assert target(0x5498c8)==0x8bfc70
assert target(0xa68467)==0xa638a0 and target(0x546994)==0x64e020
assert target(0x64a5a9)==0x6485e0
assert struct.unpack_from('<II',b,0x8c7160)==(15,30)
assert struct.unpack_from('<I',b,0x81fef8+0x30)[0]==0x64a2b0
assert struct.unpack_from('<I',b,0x7fea30+0x14)[0]==0x546990
assert b[0x3fa5e0:0x3fa5e4]==bytes.fromhex('8b414cc3')
assert b[0x16eee0:0x16eee4]==bytes.fromhex('8b4150c3')
print('PASS EP1 edge gates, native scroll constructor, viewport dimensions and render calls')

assert struct.unpack_from('<I',b,0x7f699c)[0]==0x4f9680
assert b[0xf9680:0xf969b]==bytes.fromhex('8b410c8b088b51446a006a006a006a0050ffd285c00f9dc0c20400')
assert target(0x6485ed)==0x4e31d0
print('PASS EP1 Direct3D device check, Present wrapper and dispatch slot')

assert target(0x670ce5)==target(0x648681)==0x4df0a0
assert b[0x248678:0x248681]==bytes.fromhex('803dec8ecf00007505')
assert b[0x66bd3b:0x66bd47]==bytes.fromhex('8b018b40508d54241852ffd0')
print('PASS threaded render wait and native edge delta dispatch')

assert target(0x70e15a)==0x66bea0
assert b[0x26bee0:0x26bee7]==bytes.fromhex('6a0d68d44fc200')
assert b[0x824fd4:0x824ff0]=='\\Skirmish.ini\0'.encode('utf-16le')
assert target(0xac8bac)==0x655390
assert target(0xac7f91)==target(0xacc4e3)==0x6697c0
assert b[0x2697f5:0x2697fa]==bytes.fromhex('e926bcfeff')
print('PASS EP1 profile suffix, load, leave and start settings paths')
