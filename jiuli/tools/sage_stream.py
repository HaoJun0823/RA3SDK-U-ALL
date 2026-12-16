#!/usr/bin/env python3
"""Read-only SAGE linked-stream investigation, plus explicit prefix-only conversion
to a NEW output directory. Supports the observed LE linked RA3 v6 and EP1 v7
formats; does not claim to support arbitrary SAGE variants or convert asset layouts.
Python 3.9+, standard library.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import struct

V6 = b"\x00\x01\x06\x00"
V7 = bytes.fromhex("0000000007000001")
FIELDS = {"bin":"instance_size", "imp":"import_size", "relo":"relocation_size"}
V7_MAGIC = {"bin":bytes.fromhex("0000bbba"), "imp":bytes.fromhex("0000b1ba"),
            "relo":bytes.fromhex("0000beba")}
HEADER = ("checksum","all_types_hash","asset_count","total_instance_size",
          "max_instance_size","max_relocation_size","max_import_size",
          "asset_reference_size","referenced_manifest_size","asset_name_size","source_name_size")
ENTRY = ("type_id","instance_id","type_hash","instance_hash","reference_offset",
         "reference_count","name_offset","source_offset","instance_size",
         "relocation_size","import_size","tokenized")
def need(test, text):
    if not test: raise ValueError(text)
def sha(b): return hashlib.sha256(b).hexdigest()
def hex32(n): return f"{n:08X}"
def cstr(buf, pos):
    need(0 <= pos < len(buf), "name offset outside table")
    end = buf.find(b"\0", pos)
    need(end >= 0, "unterminated name")
    return buf[pos:end].decode("utf-8", errors="replace")
def parse(data):
    if data.startswith(V7): version,prefix_len = 7,8
    elif data.startswith(V6): version,prefix_len = 6,4
    else: raise ValueError("Not an observed little-endian linked v6/v7 manifest")
    header_len = prefix_len+44
    need(len(data)>=header_len,"short header")
    h = dict(zip(HEADER,struct.unpack_from("<11I",data,prefix_len)))
    n = h["asset_count"]
    need(n>0,"empty manifest")
    pos=header_len+48*n
    need(pos<=len(data),"entry table outside file")
    sections={"entries":[header_len,pos]}
    buffers={}
    for key in ("asset_reference","referenced_manifest","asset_name","source_name"):
        end=pos+h[key+"_size"]
        need(end<=len(data),"section outside file: "+key)
        sections[key]=[pos,end]
        buffers[key]=data[pos:end]
        pos=end
    need(pos==len(data),f"unparsed bytes: {len(data)-pos}")
    rows=[]
    seen=set()
    offsets={ext:prefix_len for ext in FIELDS}
    for i in range(n):
        entry_off=header_len+48*i
        r=dict(zip(ENTRY,struct.unpack_from("<12I",data,entry_off)))
        r["entry_offset"]=entry_off
        k=r["type_id"],r["instance_id"]
        need(k not in seen,"duplicate asset key")
        seen.add(k)
        r["name"]=cstr(buffers["asset_name"],r["name_offset"])
        r["source"]=cstr(buffers["source_name"],r["source_offset"]) if buffers["source_name"] else None
        p,c=r["reference_offset"],r["reference_count"]
        need(p+c*8<=len(buffers["asset_reference"]),"reference outside table")
        r["references"]=[list(struct.unpack_from("<II",buffers["asset_reference"],p+j*8)) for j in range(c)]
        r["chunks"]={}
        for ext,field in FIELDS.items():
            size=r[field]
            r["chunks"][ext]={"offset":offsets[ext],"size":size}
            offsets[ext]+=size
        rows.append(r)
    # Patch streams with zero-length inherited assets can have different totals.
    # This tool validates only the observed full linked streams.
    need(h["total_instance_size"]==offsets["bin"]-prefix_len,
         "total instance size mismatch (patch stream or unsupported variant)")
    return {"version":version,"header_len":header_len,"stream_header_len":prefix_len,
            "manifest_size":len(data),"end":pos,"tail":len(data)-pos,
            "header":h,"sections":sections,"expected_stream_sizes":offsets,
            "referenced_manifest_hex":buffers["referenced_manifest"].hex(),"rows":rows}
def stream_prefix(parsed, ext):
    c=struct.pack("<I",parsed["header"]["checksum"])
    return V7_MAGIC[ext]+c if parsed["version"]==7 else c
def validate_stream(parsed,ext,path):
    path=Path(path)
    with path.open("rb") as f:
        need(f.read(parsed["stream_header_len"])==stream_prefix(parsed,ext),f"{ext}: bad stream header")
    need(path.stat().st_size==parsed["expected_stream_sizes"][ext],f"{ext}: wrong length")
def get_chunk(parsed,r,ext,path):
    validate_stream(parsed,ext,path)
    c=r["chunks"][ext]
    with Path(path).open("rb") as f:
        f.seek(c["offset"])
        b=f.read(c["size"])
    need(len(b)==c["size"],"short chunk")
    return b
def find_row(parsed,name):
    rows=[r for r in parsed["rows"] if r["name"]==name or
          f"{r['type_id']:08X}.{r['instance_id']:08X}".lower()==name.lower()]
    need(len(rows)==1,"expected exactly one asset: "+name)
    return rows[0]
def header_report(parsed):
    return {k:v for k,v in parsed.items() if k!="rows"}
def slice_assets(manifest,names,out,extensions):
    manifest=Path(manifest)
    data=manifest.read_bytes()
    p=parse(data)
    selected=[find_row(p,n) for n in names]
    need(len({(r["type_id"],r["instance_id"]) for r in selected})==len(selected),"duplicate requested asset")
    for ext in extensions: validate_stream(p,ext,manifest.with_suffix("."+ext))
    out=Path(out);out.mkdir(parents=True,exist_ok=False)
    records=[]
    for r in selected:
        folder=out/f"{r['type_id']:08X}.{r['instance_id']:08X}"
        folder.mkdir()
        record=dict(r)
        record["manifest_sha256"]=sha(data)
        record["version"]=p["version"]
        record["raw_entry_hex"]=data[r["entry_offset"]:r["entry_offset"]+48].hex()
        record["chunks"]={}
        for ext in extensions:
            b=get_chunk(p,r,ext,manifest.with_suffix("."+ext))
            (folder/("chunk."+ext)).write_bytes(b)
            record["chunks"][ext]=dict(r["chunks"][ext],sha256=sha(b))
        (folder/"entry.json").write_text(json.dumps(record,indent=2,ensure_ascii=False),encoding="utf-8")
        records.append(record)
    (out/"manifest.json").write_text(json.dumps(records,indent=2,ensure_ascii=False),encoding="utf-8")
def convert(manifest,target,out):
    """Change only the observed prefixes. Preserve all hashes and payload bytes.
    This is a container experiment, not a serializer or a runtime compatibility fix.
    The caller must separately handle reference names/dependencies and verify game behavior.
    """
    manifest=Path(manifest)
    data=manifest.read_bytes();p=parse(data)
    need(p["version"]!=target,"already target version")
    for ext in FIELDS:validate_stream(p,ext,manifest.with_suffix("."+ext))
    prefix=V7 if target==7 else V6
    new=prefix+data[p["stream_header_len"]:]
    q=parse(new)
    need(q["header"]==p["header"],"header values changed")
    need([(r["type_id"],r["instance_id"],r["type_hash"],r["instance_hash"]) for r in q["rows"]]==
         [(r["type_id"],r["instance_id"],r["type_hash"],r["instance_hash"]) for r in p["rows"]],"asset metadata changed")
    out=Path(out);out.mkdir(parents=True,exist_ok=False)
    dest=out/manifest.name
    dest.write_bytes(new)
    for ext in FIELDS:
        with manifest.with_suffix("."+ext).open("rb") as src,dest.with_suffix("."+ext).open("xb") as dst:
            src.seek(p["stream_header_len"])
            dst.write(stream_prefix(q,ext))
            shutil.copyfileobj(src,dst,1024*1024)
        validate_stream(q,ext,dest.with_suffix("."+ext))
    print("PREFIX-ONLY conversion complete; no asset layout or hash changed.")
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    sub=ap.add_subparsers(dest="cmd",required=True)
    i=sub.add_parser("inspect");i.add_argument("manifest",type=Path);i.add_argument("--validate-streams",action="store_true")
    s=sub.add_parser("slice");s.add_argument("manifest",type=Path);s.add_argument("--name",action="append",required=True)
    s.add_argument("--out",type=Path,required=True);s.add_argument("--ext",action="append",choices=list(FIELDS))
    c=sub.add_parser("convert-prefix-only");c.add_argument("manifest",type=Path);c.add_argument("--to",type=int,choices=[6,7],required=True)
    c.add_argument("--out",type=Path,required=True)
    a=ap.parse_args()
    if a.cmd=="inspect":
        p=parse(a.manifest.read_bytes())
        if a.validate_streams:
            for e in FIELDS:validate_stream(p,e,a.manifest.with_suffix("."+e))
        print(json.dumps(header_report(p),indent=2))
    elif a.cmd=="slice":slice_assets(a.manifest,a.name,a.out,a.ext or list(FIELDS))
    else:convert(a.manifest,a.to,a.out)
if __name__=="__main__":main()
