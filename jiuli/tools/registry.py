# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import csv,subprocess,os
def register(home,tools):
    original=(home/'jiuli/Probe.cs').read_text(encoding='utf-8-sig')
    cases=[]
    for row in csv.DictReader(Path(__file__).with_name('types.csv').open(encoding='utf-8-sig')):
        if row['status']=='added':
            name,h=row['EP1 game'].split(':')
            cases.append('case 0x%su: hash=0x%su; label="%s"; break;'%(row['type_id'],h,name))
    assert len(cases)==10
    marker='ExtendedTypeInformation info = inner.GetExtendedTypeInformation(typeId);'
    code=marker+"""
            uint hash=0;
            string label=null;
            switch(typeId){"""+'\n'.join(cases)+"""}
            if(label!=null && originalType.Contains("XmlCompiler")){
                if(info==null)info=(ExtendedTypeInformation)Activator.CreateInstance(typeof(ExtendedTypeInformation),true);
                SetValue(info,"TypeId",typeId);
                SetValue(info,"TypeHash",hash);
                SetValue(info,"TypeName",label);
                SetValue(info,"ProcessingHash",hash);
                SetValue(info,"HasSchema",true);
                Log("EP1 "+label+" "+Hex(info.TypeHash));
                return info;
            }
"""
    helper="""
        private static void SetValue(object obj,string key,object value){
            Type t=obj.GetType();
            var p=t.GetProperty(key);
            if(p!=null && p.CanWrite){p.SetValue(obj,value,null);return;}
            var f=t.GetField(key);
            if(f!=null)f.SetValue(obj,value);
        }
"""
    source=original.replace(marker,code).replace('        private string mode',helper+'        private string mode')
    source=source.replace('result = inner.ProcessInstance(instance);', '''if (h.TypeId == 0x13364A0Bu) {
                    byte[] payload = new byte[24];
                    string[] keys={"MaximumObjects","MaximumContacts","MaximumContactPairs","MaximumJoints","CreateGlobalIsland"};
                    int[] defaults={1024,2048,1024,256,0};
                    for(int j=0;j<keys.Length;j++){
                        var attr=instance.Node.Attributes[keys[j]];
                        int value=defaults[j];
                        if(attr!=null) value=j==4?(System.Xml.XmlConvert.ToBoolean(attr.Value.ToLowerInvariant())?1:0):System.Xml.XmlConvert.ToInt32(attr.Value);
                        BitConverter.GetBytes(value).CopyTo(payload,4+j*4);
                    }
                    result=new AssetBuffer();
                    result.InstanceData=payload; result.ImportsData=new byte[0]; result.RelocationData=new byte[0];
                 } else if(h.TypeName=="MusicScriptConditionNugget_LocalPlayerHitRedAlertButton" || h.TypeName=="MusicScriptConditionNugget_ObjectTypesInProximity"){
                    bool proximity=h.TypeName.EndsWith("ObjectTypesInProximity");
                    var attrs=instance.Node.Attributes;
                    var duration=attrs[proximity?"TimeBetweenConditionChecks":"DurationToReturnTrueAfterButtonHit"];
                    string seconds=duration==null?"5s":duration.Value.Trim();
                    bool ms=seconds.EndsWith("ms");
                    float time=System.Xml.XmlConvert.ToSingle(seconds.TrimEnd('s','m'))/(ms?1000f:1f);
                    byte[] data=new byte[proximity?28:8];
                    BitConverter.GetBytes(time).CopyTo(data,4);
                    if(proximity){
                        for(int i=0;i<2;i++){
                            var count=attrs[i==0?"TypeACount":"TypeBCount"];
                            BitConverter.GetBytes(i+1).CopyTo(data,8+i*8);
                            BitConverter.GetBytes(count==null?1:System.Xml.XmlConvert.ToInt32(count.Value)).CopyTo(data,12+i*8);
                        }
                        BitConverter.GetBytes(System.Xml.XmlConvert.ToSingle(attrs["Distance"].Value)).CopyTo(data,24);
                    }
                    result=new AssetBuffer();
                    result.InstanceData=data;
                    result.ImportsData=proximity?new byte[]{8,0,0,0,16,0,0,0,255,255,255,255}:new byte[0];
                    result.RelocationData=new byte[0];
                 } else if(h.TypeName=="MainMenuPersonalityGroup"){
                    int count=0;
                    foreach(System.Xml.XmlNode child in instance.Node.ChildNodes)
                        if(child.LocalName=="MainMenuPersonality")count++;
                    if(count<1)throw new InvalidDataException("Missing menu personalities");
                    bool hasDefault=instance.Node.Attributes["DefaultPersonality"]!=null;
                    int next=hasDefault?1:0;
                    byte[] payload=new byte[16+4*count];
                    byte[] imports=new byte[4*(count+next+1)];
                    BitConverter.GetBytes(next).CopyTo(payload,4);
                    BitConverter.GetBytes(count).CopyTo(payload,8);
                    BitConverter.GetBytes(16).CopyTo(payload,12);
                    if(hasDefault)BitConverter.GetBytes(4).CopyTo(imports,0);
                    for(int j=0;j<count;j++){
                        int offset=16+4*j;
                        BitConverter.GetBytes(offset).CopyTo(imports,4*next);
                        BitConverter.GetBytes(++next).CopyTo(payload,offset);
                    }
                    BitConverter.GetBytes(-1).CopyTo(imports,4*next);
                    result=new AssetBuffer();
                    result.InstanceData=payload;
                    result.ImportsData=imports;
                    result.RelocationData=new byte[]{12,0,0,0,255,255,255,255};
                 } else if(h.TypeName=="UIScenarioMapPreview"){
                    var list=new System.Collections.Generic.List<int>();
                    foreach(System.Xml.XmlNode child in instance.Node.ChildNodes){
                        if(child.LocalName!="FactionSettings")continue;
                        string faction=child.Attributes["Faction"].Value;
                        int code=Array.IndexOf(new string[]{"Allies","Soviet","Japan"},faction);
                        if(code<0 || child.Attributes["PlayerImage"]==null)throw new InvalidDataException(faction);
                        list.Add(code);
                    }
                    if(list.Count==0)throw new InvalidDataException("No factions");
                    byte[] bytes=new byte[12+8*list.Count];
                    byte[] imports=new byte[4*(list.Count+1)];
                    BitConverter.GetBytes(list.Count).CopyTo(bytes,4);
                    BitConverter.GetBytes(12).CopyTo(bytes,8);
                    for(int j=0;j<list.Count;j++){
                        BitConverter.GetBytes(list[j]).CopyTo(bytes,12+j*8);
                        BitConverter.GetBytes(j+1).CopyTo(bytes,16+j*8);
                        BitConverter.GetBytes(16+j*8).CopyTo(imports,j*4);
                    }
                    BitConverter.GetBytes(-1).CopyTo(imports,4*list.Count);
                    result=new AssetBuffer();
                    result.InstanceData=bytes;
                    result.ImportsData=imports;
                    result.RelocationData=new byte[]{8,0,0,0,255,255,255,255};
                } else if(h.TypeName=="UIMouseTacticalRedAlertButton"){
                    var help=instance.Node.SelectSingleNode("*[local-name()='MouseOverHelp']");
                    if(help==null)throw new InvalidDataException("MouseOverHelp is required");
                    var fields=new string[]{"Title","Description"};
                    using(var ms=new MemoryStream()){
                        ms.SetLength(36);
                        foreach(string field in fields){
                            var bytes=System.Text.Encoding.UTF8.GetBytes(help.Attributes[field].Value);
                            int offset=(int)ms.Length;
                            ms.Position=field=="Title"?4:12;
                            var writer=new BinaryWriter(ms);
                            writer.Write(bytes.Length);
                            writer.Write(offset);
                            ms.Position=offset;
                            writer.Write(bytes);
                            writer.Write((byte)0);
                            while(ms.Position%4!=0)writer.Write((byte)0);
                        }
                        result=new AssetBuffer();
                        result.InstanceData=ms.ToArray();
                        result.ImportsData=new byte[0];
                        result.RelocationData=new byte[]{8,0,0,0,16,0,0,0,255,255,255,255};
                    }
                 } else if(h.TypeName=="MainMenuPersonalityTemplate"){
                    string image=instance.Node.SelectSingleNode("*[local-name()='MainMenuPersonalityImage']").InnerText.Trim();
                    string music=instance.Node.SelectSingleNode("*[local-name()='MainMenuPersonalityMusic']").InnerText;
                    byte[] track=System.Text.Encoding.UTF8.GetBytes(music);
                    byte[] data=new byte[16+((track.Length+4)&~3)];
                    string path=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"images.tsv");
                    uint? imageId=null;
                    foreach(string line in File.ReadAllLines(path)){
                        string[] pair=line.Split((char)9);
                        if(!String.Equals(pair[0],image,StringComparison.OrdinalIgnoreCase))continue;
                        uint id=UInt32.Parse(pair[1],CultureInfo.InvariantCulture);
                        if(imageId.HasValue && imageId.Value!=id)throw new InvalidDataException("Ambiguous image "+image);
                        imageId=id;
                    }
                    if(!imageId.HasValue)throw new InvalidDataException("Unknown image "+image);
                    BitConverter.GetBytes(imageId.Value).CopyTo(data,4);
                    BitConverter.GetBytes(track.Length).CopyTo(data,8);
                    BitConverter.GetBytes(16).CopyTo(data,12);
                    track.CopyTo(data,16);
                    result=new AssetBuffer();
                    result.InstanceData=data;
                    result.RelocationData=new byte[]{12,0,0,0,255,255,255,255};
                    result.ImportsData=new byte[0];
                 } else if(h.TypeName=="YurikoHotKeys"){
                    var keys=instance.Node.SelectNodes("*[local-name()='Map']/*[local-name()='HotKey']");
                    int n=keys.Count;
                    if(n==0)throw new InvalidDataException("Empty hotkey map");
                    byte[] data=new byte[12+n*12];
                    byte[] imports=new byte[8*n+4];
                    BitConverter.GetBytes(n).CopyTo(data,4);
                    BitConverter.GetBytes(12).CopyTo(data,8);
                    for(int j=0;j<n;j++){
                        int offset=12+j*12;
                        for(int k=0;k<2;k++){
                            BitConverter.GetBytes(j*2+k+1).CopyTo(data,offset+k*4);
                            BitConverter.GetBytes(offset+k*4).CopyTo(imports,j*8+k*4);
                        }
                        var attr=keys[j].Attributes["Modifiers"];
                        int flags=0;
                        if(attr!=null)foreach(string token in attr.Value.Split(new char[]{' ',(char)9},StringSplitOptions.RemoveEmptyEntries)){
                            switch(token){
                                case "CTRL":flags|=1;break;
                                case "SHIFT":flags|=4;break;
                                case "ALT":flags|=2;break;
                                default:throw new InvalidDataException(token);
                            }
                        }
                        BitConverter.GetBytes(flags).CopyTo(data,offset+8);
                    }
                    BitConverter.GetBytes(-1).CopyTo(imports,8*n);
                    result=new AssetBuffer();
                    result.InstanceData=data;
                    result.ImportsData=imports;
                    result.RelocationData=new byte[]{8,0,0,0,255,255,255,255};
                 } else if(h.TypeName=="ScenarioManagerData"){
                    string scenarioPath=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"scenario.");
                    result=new AssetBuffer();
                    result.InstanceData=File.ReadAllBytes(scenarioPath+"bin");
                    result.RelocationData=File.ReadAllBytes(scenarioPath+"relo");
                    result.ImportsData=File.ReadAllBytes(scenarioPath+"imp");
                } else result = inner.ProcessInstance(instance);''')
    from ep1_hash import game,listing,index,unpack
    images=set()
    for f in game.glob('*.big'):
        for key,offset,size in listing(f):
            if key not in (b'data\\static.manifest',b'data\\global.manifest'):continue
            with f.open('rb') as stream:
                stream.seek(offset)
                buf=stream.read(size)
            if buf[:2]==bytes.fromhex('10fb'):buf=bytes(unpack(buf))
            for t,i,h,name,*_ in index(buf):
                typ,_,asset=name.partition(':')
                if typ=='OnDemandTextureImage':images.add(asset+'\t'+str(i))
    (tools/'images.tsv').write_text('\n'.join(sorted(images)),encoding='utf8')
    src=tools/'Register.cs'
    src.write_text(source,encoding='utf-8-sig')
    csc=Path(os.environ['WINDIR'])/'Microsoft.NET/Framework/v3.5/csc.exe'
    refs=['/r:'+str(f) for f in tools.glob('BinaryAssetBuilder*.dll') if f.name in ('BinaryAssetBuilder.Core.dll','BinaryAssetBuilder.Utility.dll')]
    subprocess.run([str(csc),'/nologo','/target:library','/platform:x86','/out:Jiuli.dll',*refs,str(src)],cwd=tools,check=True)
    import re
    match=re.search(r'class\s+(\w+)\s*:\s*ProbeBase[^{]*\{[^}]*BinaryAssetBuilder.XmlCompiler',source)
    assert match
    cfg=tools/'BinaryAssetBuilder.exe.config'
    old=cfg.read_bytes()
    cfg.write_bytes(old.replace(b'BinaryAssetBuilder.XmlCompiler.Plugin, BinaryAssetBuilder.XmlCompiler',('Uprising.BabProbe.'+match.group(1)+', Jiuli').encode()))
