# SPDX-License-Identifier: GPL-3.0-only
from ep1_hash import *
import subprocess,shutil,tempfile
old,new,byid,g=catalog()
import sage_stream as sage
def compile_xml(xml,out,tools):
    out.mkdir(parents=True,exist_ok=True)
    import scenario
    scenario.prepare(xml,tools)
    from audio_ep1 import prepare,restore
    xml,audio=prepare(xml,out)
    log=out/'bab.log'
    with log.open('wb') as stream:
        proc=subprocess.run([str(tools/'BinaryAssetBuilder.exe'),str(xml),'/od:'+str(out),'/iod:'+str(out),'/csc:false','/ls:true','/osh:false','/pc:true','/res:true','/slowclean:true','/ss:true','/data:.;'+str(sdk/'SageXml_EP1'),'/art:.;'+str(sdk/'Art'),'/audio:.;'+str(sdk/'Art')],cwd=tools,stdout=stream,stderr=subprocess.STDOUT)
    for trace in tools.glob('Uprising.BabProbe.*.log'):
        trace.replace(out/trace.name)
    if proc.returncode:
        lines=log.read_bytes().decode('utf-8','replace').splitlines()
        raise ValueError(next((l for l in lines if 'critical' in l.lower() or 'error' in l.lower() or 'exception' in l.lower()),str(proc.returncode))[:240])
    dst=out/'data'
    sage.convert(out/'mod.manifest',7,dst)
    path=dst/'mod.manifest'
    restored=restore(path.read_bytes(),audio)
    try:
        data,n=patch(restored,new,byid,g)
    except ValueError as error:
        from dependency_report import explain
        rows=explain(restored,byid,out)
        if rows:
            raise ValueError(f"{len(rows)} dependency issues: {out/'dependencies.csv'}") from error
        raise
    path.write_bytes(data)
    return [row[3] for row in index(data)]
