# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import struct,xml.etree.ElementTree as ET
from ep1_hash import index
def prepare(xml,out):
    root=ET.parse(xml)
    ns='{uri:ea.com:eala:asset}'
    nodes=root.findall(ns+'AudioEventOverridable')
    if not nodes:return xml,set()
    names={node.attrib['id'].lower() for node in nodes}
    if names.intersection(node.attrib['id'].lower() for node in root.findall(ns+'AudioEvent')):
        raise ValueError('AudioEvent id collision')
    for node in nodes:node.tag=ns+'AudioEvent'
    for node in root.findall('.//'+ns+'Include'):
        source=node.get('source','')
        if source and ':' not in source:node.set('source',str((xml.parent/source).resolve()))
    ET.register_namespace('',ns[1:-1])
    folder=out/'audio_input'
    folder.mkdir()
    root.write(folder/'mod.xml',encoding='utf-8',xml_declaration=True)
    return folder/'mod.xml',names
def restore(x,names):
    if not names:return x
    b=bytearray(x)
    rows=list(index(x))
    size=struct.unpack_from('<I',x,44)[0]
    start=len(x)-size-struct.unpack_from('<I',x,48)[0]
    table=bytearray()
    ids=set()
    found=set()
    for t,i,h,name,pos,refs in rows:
        if name.startswith('AudioEvent:') and name.split(':',1)[1].lower() in names:
            found.add(name.split(':',1)[1].lower())
            ids.add(i)
            name=name.replace('AudioEvent:','AudioEventOverridable:',1)
            struct.pack_into('<I',b,pos,0x10845383)
        struct.pack_into('<I',b,pos+24,len(table))
        table.extend(name.encode()+bytes(1))
    if found!=names:raise ValueError(names-found)
    for *_,refs in rows:
        for off in refs:
            t,i=struct.unpack_from('<II',x,off)
            if t==0x844d7b9f and i in ids:struct.pack_into('<I',b,off,0x10845383)
    b[start:start+size]=table
    struct.pack_into('<I',b,44,len(table))
    return bytes(b)
