# SPDX-License-Identifier: GPL-3.0-only
from ep1_hash import *
def streams():
 f=game/'StaticStream.big'
 for k,o,n in listing(f):
  if k not in (b'data\\static.bin',b'data\\static.manifest',b'data\\static.imp',b'data\\static.relo'):continue
  with f.open('rb') as h:
   h.seek(o)
   x=h.read(n)
  if x[:2]==bytes.fromhex('90fb'):
   # large stream
   from ep1_hash import unpack_large
   x=unpack_large(x)
  elif x[:2]==bytes.fromhex('10fb'):x=unpack(x)
  yield k.split(b'.')[-1],bytes(x)
def samples():
 files=dict(streams())
 x=files[b'manifest']
 pos=[8]*3
 for t,i,th,name,off,refs in index(x):
  sizes=struct.unpack_from('<III',x,off+32)
  if name.startswith(('MainMenuPersonality','UIScenarioMapPreview:','UIMouseTacticalRedAlertButton:','ScenarioManagerData:')):
   yield name,[files[e][p:p+n] for e,p,n in zip([b'bin',b'relo',b'imp'],pos,sizes)],[x[r:r+8] for r in refs]
  pos=[p+n for p,n in zip(pos,sizes)]
if __name__=='__main__':
 for name,chunks,refs in samples():
  print(name,[x[:80].hex() for x in chunks],[v.hex() for v in refs[:8]])
