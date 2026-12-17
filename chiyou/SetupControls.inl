// SPDX-License-Identifier: GPL-3.0-only
// EP1 1.0 GameSetup callbacks. Only borrow GameInfo during a live query or command.
namespace {
using Byte=unsigned char;
template<class T> T fn(uintptr_t va){return reinterpret_cast<T>(uintptr_t(GetModuleHandleW(nullptr))+va-0x400000);}
template<class T> T& at(void* p,unsigned offset){return *reinterpret_cast<T*>(static_cast<Byte*>(p)+offset);}
int& val(void* p,unsigned offset){return at<int>(p,offset);}
void* ptr(void* p,unsigned offset){return at<void*>(p,offset);}
#include "SkirmishProfile.inl"
bool updating=false;
struct Busy{Busy(){updating=true;}~Busy(){updating=false;}};
bool room(){return !matchLink.active&&owner&&!closing&&lobby.paired()&&(lobby.hosting||lobby.joined);}
bool mine(int n){return n>=0&&n<3&&lobby.member(n)==lobby.id;}
int argNum(void* args,unsigned key){
    if(!args||!api.has(args,key))return INT_MIN;
    return fn<int(__thiscall*)(void*,uint32_t,int)>(0xa3ce40)(args,key,0);
}
void* slotData(void* data,int i){return ptr(data,4+i*4);}
void* factions(){return *fn<void**>(0xd009c8);}
int palette(){
    auto db=*fn<void**>(0xcfab58);
    return db?(std::min)(16,(std::max)(0,val(db,0xb8))):0;
}
bool permitted(const cy::Choice& c){
    auto db=factions();
    if(!db||c.color>=palette())return false;
    if(c.faction==-1||c.faction==val(db,0x90))return true;
    auto end=static_cast<Byte*>(db)+0x78;
    auto node=ptr(db,0x7c);
    for(int i=0;node&&node!=end&&i<64;i++){
        if(val(node,0x10)==c.faction)return true;
        node=fn<void*(__cdecl*)(void*)>(0xb12290)(node);
    }
    return false;
}
uint32_t mapKey(void* name){return fn<uint32_t(__cdecl*)(void*)>(0x575330)(name);}
uint32_t mapIdentity(void* name){
    const char* s=at<const char*>(name,0);
    if(!s||!*s)return 0;
    uint32_t h=2166136261u;
    for(size_t i=0;i<1024;i++){
        unsigned char c=s[i];if(!c)return h;
        if(c>='A'&&c<='Z')c+=32;
        h=(h^c)*16777619u;
    }
    return 0;
}
void* lookup(uint32_t key){
    auto db=*fn<void**>(0xcf32d8);
    return db?fn<void*(__thiscall*)(void*,uint32_t)>(0x575300)(db,key):nullptr;
}
cy::Rules readRules(Byte* data){
    auto name=data+0x34;
    auto code=mapKey(name);
    auto map=lookup(code);
    return {code,mapIdentity(name),map?val(map,0x30):0,val(data,0x60),val(data,0x64),
            val(data,0x74),val(data,0x78),val(data,0x6c),val(data,0x7c)};
}
bool syncMap(Byte* data,const cy::Rules& r){
    auto map=static_cast<Byte*>(lookup(mapIdentity(data+0x34)==r.identity?mapKey(data+0x34):r.map));
    if(!r.identity)return false;
    if(!map||mapIdentity(map+0x84)!=r.identity){
        // A map name can be interned under a different local index.
        struct MapList{Byte** first;Byte** last;Byte** capacity;} maps{};
        fn<void(__cdecl*)(int,MapList*)>(0x6c1580)(val(data,0x5c),&maps);
        map=nullptr;
        for(auto p=maps.first;p!=maps.last;p++){
            if(*p&&mapIdentity(*p+0x84)==r.identity){map=*p;break;}
        }
        if(maps.first)fn<void(__cdecl*)(void*)>(0x416980)(maps.first);
    }
    if(!map||val(map,0x30)!=r.places)return false;
    if(mapIdentity(data+0x34)!=r.identity){
        // Same by-value Utf8String lifetime and update calls as EP1 SetMap.
        void* copy=nullptr;
        fn<void(__thiscall*)(void*,void*)>(0x4d1650)(&copy,map+0x84);
        fn<void(__thiscall*)(void*,void*)>(0x68d710)(data,copy);
        for(unsigned off:{0x3cu,0x38u})at<Component>(ptr(data,0),off)(data);
    }
    if(mapIdentity(data+0x34)!=r.identity)return false;
    val(data,0x60)=r.speed;val(data,0x64)=r.cash;val(data,0x74)=r.crates;
    val(data,0x78)=r.voip;val(data,0x6c)=r.commentary;val(data,0x7c)=r.campaign;
    return true;
}
uint32_t lastLogged=0,lastOwner=0,lastPeer=0,lastThird=0;
using LocalIndex=int(__thiscall*)(void*);
// EP1 GameInfo::GetLocalSlot compares its address to every human slot.
bool prepareIndex(Byte* data){
    if(ptr(data,0)!=fn<void*>(0xbfcf70)||*fn<void**>(0xcfb5e0)!=data||
       ptr(ptr(data,0),0x30)!=fn<void*>(0x67c070)||!at<unsigned char>(data,0x2c))return false;
    if(!lobby.paired()||!lobby.localAddress)return false;
    projectedSetup=data;
    at<uint32_t>(data,0x30)=lobby.localAddress;
    return true;
}
// SetPlayerStatus receives a game-owned UTF-16 string by value and releases
// its reference before returning. No pointer or name comes from a datagram.
bool setNativeSlot(void* slot,int i,int status){
    wchar_t* text=nullptr;
    if(status==6){
        wchar_t label[48]={};
        int n=swprintf_s(label,L"%s %08X",i==2?L"Player C":i?L"Player B":L"Host A",lobby.member(i));
        if(n<=0)return false;
        auto buf=fn<wchar_t*(__thiscall*)(void*,int)>(0x4d1b30)(&text,n);
        if(!buf||buf!=text)return false;
        memcpy(buf,label,(n+1)*sizeof(wchar_t));
    }
    struct Endpoint{uint32_t address;uint16_t port,pad;} endpoint{};
    if(status==6){
        endpoint.address=cy::Lobby::address(i);
        endpoint.port=ntohs(lobby.target.sin_port);
    }
    fn<void(__thiscall*)(void*,int,wchar_t*,const Endpoint*)>(0x686420)(slot,status,text,&endpoint);
    return val(slot,4)==status;
}
bool readNativeSetup(Byte* data,cy::Setup& snapshot){
    if(!data||!factions())return false;
    snapshot.rules=readRules(data);
    return cy::readAllSeats(snapshot,lobby.setup,val(factions(),0x90),[&](unsigned i,cy::Choice& out){
        if(i>=lobby.seats){out={};return true;}
        auto slot=slotData(data,int(i));
        if(!slot||val(slot,4)!=6){logEvent("START_MISSING_HUMAN",i);return false;}
        out={val(slot,0x18),val(slot,0x1c),val(slot,0x10),val(slot,0xc)};
        return true;
    });
}
void verifyNativeStart(Byte* data){
    if(!lobby.finished||nativeStart.failed||nativeStart.submitted||!lobby.round.nonce)return;
    int humans=0,observers=0,ai=0,ready=0;
    fn<void(__thiscall*)(void*,int*,int*,int*,int*)>(0x67be20)(data,&humans,&observers,&ai,&ready);
    int local=at<LocalIndex>(ptr(data,0),0x30)(data);
    cy::Setup snapshot{};
    if(!readNativeSetup(data,snapshot)){logEvent("ENGINE_READBACK_FAILED");return;}
    at<uint32_t>(data,0x4c)=lobby.round.seed;
    uint32_t seed=at<uint32_t>(data,0x4c);
    auto digest=lobby.digest(snapshot,seed);
    logEvent("ENGINE_HUMANS",humans);logEvent("ENGINE_OBSERVERS",observers);
    logEvent("ENGINE_AI",ai);logEvent("ENGINE_READY",ready);logEvent("ENGINE_LOCAL_SLOT",local);
    logEvent("ENGINE_SEED",seed);
    bool sent=nativeStart.submit(lobby,local,humans,observers,ai,ready,seed,digest);
    logEvent(sent?"ENGINE_SETUP_SENT":"ENGINE_SETUP_REJECTED",digest);
}
bool syncRoster(Byte* data){
    if(!lobby.member(0)||!prepareIndex(data)){
        logEvent("INDEX_BIND_FAILED");return false;
    }
    for(int i=0;i<6;i++){
        auto slot=slotData(data,i);
        if(!slot)return false;
        const bool occupied=lobby.member(i)!=0;
        // EP1 IsHuman compares the status at +4 against 6. The setting at
        // +4c is the AI personality and must never be used as the status.
        int status=occupied?6:0;
        bool refresh=occupied&&(lastOwner!=lobby.id||(i==1&&lastPeer!=lobby.member(1))||(i==2&&lastThird!=lobby.member(2)));
        uint32_t expected=cy::Lobby::address(i);
        if(val(slot,4)!=status||refresh||(occupied&&at<uint32_t>(slot,0x38)!=expected)){
            logEvent("NATIVE_SLOT_CHANGE",unsigned(i));
            if(!setNativeSlot(slot,i,status)){logEvent("SLOT_INIT_FAILED",i);return false;}
        }

        at<unsigned char>(slot,8)=occupied&&lobby.isReady(i)?1:0;
        bool human=fn<bool(__thiscall*)(void*)>(0x676b20)(slot);
        if(human&&at<uint32_t>(slot,0x38)!=expected){logEvent("SLOT_ADDRESS_MISMATCH",i);return false;}
        if(human!=occupied){logEvent("NATIVE_SLOT_MISMATCH",i);return false;}
        if(!occupied){
            val(slot,0xc)=-1;val(slot,0x10)=-1;val(slot,0x1c)=-1;
        }
    }
    const int local=at<LocalIndex>(ptr(data,0),0x30)(data);
    if(local!=int(lobby.role)){logEvent("NATIVE_INDEX_MISMATCH",local);return false;}
    return true;
}
bool project(Byte* data){
    if(!data||!factions()||!slotData(data,0)||!slotData(data,1)||!slotData(data,2))return false;
    if(lobby.hosting){
        auto r=readRules(data);
        if(!r.identity||!r.valid())return false;
        auto next=lobby.setup;
        if(next.rules.identity!=r.identity)for(auto& p:next.player)p.spot=-1;
        next.rules=r;
        if(!lobby.publish(next))return false;
    }else if(!lobby.version||!syncMap(data,lobby.setup.rules))return false;
    if(!syncRoster(data))return false;
    for(int i=0;i<3;i++){
        auto& c=lobby.setup.player[i];
        if(!lobby.member(i))continue;
        if(!permitted(c))return false;
        auto slot=slotData(data,i);
        int choice=c.faction==-1?val(factions(),0x90):c.faction;
        if(val(slot,0x18)!=choice)fn<void(__thiscall*)(void*,int)>(0x676a20)(slot,choice);
        val(slot,0x1c)=c.team;val(slot,0x10)=c.spot;val(slot,0xc)=c.color;
    }
    verifyNativeStart(data);
    if(lastLogged!=lobby.version||lastOwner!=lobby.id||lastPeer!=lobby.member(1)||lastThird!=lobby.member(2)){
        lastOwner=lobby.id;lastPeer=lobby.member(1);lastThird=lobby.member(2);
        logEvent("NATIVE_HOST_STATUS",val(slotData(data,0),4));
        logEvent("NATIVE_CLIENT_STATUS",val(slotData(data,1),4));
        logEvent("NATIVE_C_STATUS",val(slotData(data,2),4));
        logEvent("NATIVE_LOCAL_INDEX",at<int(__thiscall*)(void*)>(ptr(data,0),0x30)(data));
        lastLogged=lobby.version;
        logEvent("SETUP_APPLIED",lastLogged);logEvent("map_identity",lobby.setup.rules.identity);
        logEvent("resources",lobby.setup.rules.cash);logEvent("crates",lobby.setup.rules.crates);
        for(int i=0;i<3;i++){
            auto& c=lobby.setup.player[i];
            logEvent("player",i);logEvent("template",c.faction);logEvent("team",c.team);
            logEvent("position",c.spot);logEvent("color",c.color);
        }
    }
    return true;
}
#include "NativeLaunch.inl"
#include "NativeOrders.inl"
#include "NativeLoad.inl"
struct Binding {uint32_t table,original;bool query;};
constexpr Binding entries[]={
    {0xc97118,0xacb5a0,true},{0xc96fc0,0xaca610,true},{0xc97570,0xacd2e0,true},
    {0xc97268,0xacc270,true},{0xc971b0,0xacbca0,true},{0xc97440,0xaccc70,true},
    {0xc97490,0xaccce0,true},{0xc974e0,0xaccf40,true},{0xc9737c,0xacc5e0,true},
    {0xc97168,0xacb5d0,false},{0xc97010,0xaca740,false},{0xc975b4,0xacd4d0,false},
    {0xc972c8,0xacde30,false},{0xc976dc,0xacde30,false},{0xc97220,0xacbdf0,false},
    {0xc96cb0,0xac9ad0,false},{0xc96e50,0xac9ad0,false},{0xc97528,0xacd140,false},
    {0xc973c4,0xacc770,false},{0xc96f5c,0xaca1c0,false},{0xc970b8,0xacaeb0,false}
};
template<class T>T original(void* self){
    for(auto& e:entries)if(ptr(self,0)==fn<void*>(e.table))return fn<T>(e.original);
    return nullptr;
}
void __fastcall gameQuery(void* self,void*,uint32_t id,const char* name,void* args,void* result){
    auto call=original<Query>(self);if(!call)return;
    auto data=static_cast<Byte*>(ptr(self,8));
    if(!room()||updating||!result||!name||!data){
        if(id==0x09315f33&&!room()&&!updating&&data){
            static void* last=nullptr;
            if(last!=data){last=data;logEvent("NATIVE_SETUP_QUERY",id);}
        }
        call(self,id,name,args,result);return;
    }
    Busy busy;
    bool was=lobby.applied;
    lobby.applied=project(data);
    if(id==0x09315f33&&nativeStart.submitted&&!nativeStart.failed)captureGame(self,data);
    if(!lobby.applied&&was){lobby.invalidate();logEvent("MAP_OR_SETUP_UNAVAILABLE");}
    if(!lobby.applied&&lobby.joined&&!was&&id==0x09315f33)logEvent("MAP_PENDING",lobby.setup.rules.map);
    W w=api.writer;w.result=result;
    if(id==0x9a7ec041||id==0xcd52862||id==0x86ea0339){
        int n=argNum(args,0x56ed00b3);
        if(n<0||n>2||!lobby.member(n)||!lobby.applied){call(self,id,name,args,result);return;}
        bool local=mine(n);
        auto slot=slotData(data,n);
        api.name(result,name);
        auto v=w.field("VALUES");
        if(id==0x9a7ec041){
            auto images=w.field("IMAGES");auto names=w.field("NAMES");
            fn<void(__thiscall*)(void*,void*,void*,void*,void*)>(local?0xacafd0:0xacb0c0)(self,slot,v,images,names);
            return;
        }
        int current=val(slot,id==0xcd52862?0x1c:0xc);
        if(!local)w.number(v,current);
        else if(id==0xcd52862){for(int i=-1;i<3;i++)w.number(v,i);}
        else{
            w.number(v,UINT32_MAX);
            for(int i=0;i<palette();i++)if(lobby.colorFree(n,i))w.number(v,i);
        }
        w.select(v,current);w.number(w.field("ENABLE"),local);return;
    }
    if(lobby.joined){
        if(id==0x09315f33){
            api.name(result,name);
            fn<void(__thiscall*)(void*,void*)>(0xacbb20)(self,result);return;
        }
        if(id==0x34e7efb4){
            api.name(result,name);auto values=w.field("VALUES");auto strings=w.field("STRINGS");
            fn<void(__thiscall*)(void*,void*,void*)>(0xaccbc0)(self,strings,values);return;
        }
        if(id==0xd6223037||id==0x8d99993c||id==0xf4f1a6c4||id==0x9f80d2b9){
            api.name(result,name);
            int off=id==0xd6223037?0x74:id==0x8d99993c?0x78:id==0xf4f1a6c4?0x6c:0x7c;
            w.number(w.field("VALUE"),val(data,off));w.number(w.field("ENABLE"),0);return;
        }
        if(id==0xa1caef78){
            api.name(result,name);
            w.number(w.field("ENABLE"),0);
            for(auto key:{"MIN","MAX","CURRENT"})w.number(w.field(key),val(data,0x60));
            return;
        }
    }
    call(self,id,name,args,result);
}
bool selectOwn(int slot,unsigned id,int value){
    if(!mine(slot)||!lobby.applied||value==INT_MIN)return false;
    auto c=lobby.joined?lobby.desired:lobby.setup.player[slot];
    if(id==0xaa52cb8f)c.faction=value;
    else if(id==0xcfbe6a7c)c.team=value;
    else if(id==0x2f8cea81)c.color=value;
    else if(id==0x7c09bf37&&value>=0)c.spot=c.spot==value?-1:value;
    else return false;
    return lobby.edit(slot,c);
}
void __fastcall gameAction(void* self,void*,unsigned id,void* args){
    auto call=original<Action>(self);if(!call)return;
    if(!room()){call(self,id,args);return;}
    if(updating)return;
    const bool spot=id==0x7c09bf37;
    if(spot||id==0xaa52cb8f||id==0xcfbe6a7c||id==0x2f8cea81){
        int slot=spot?int(lobby.role):argNum(args,0x56ed00b3);
        unsigned key=spot?0xdff3976d:id==0xaa52cb8f?0x625e9d2b:id==0xcfbe6a7c?0xb8a96906:0x9e3e975b;
        bool ok=selectOwn(slot,id,argNum(args,key));
        logEvent(ok?"SLOT_CHANGE":"SLOT_DENIED",id);
        if(ok)lobby.transmit();
        lobby.dirty|=cy::Lobby::Settings;
        return;
    }
    if(!lobby.hosting||id==0x649ea84c||id==0xde6a15e6){
        logEvent("RULE_DENIED",id);lobby.dirty|=cy::Lobby::Settings;return;
    }
    logEvent("HOST_RULE",id);
    call(self,id,args);
    lobby.dirty|=cy::Lobby::Settings;
}
bool bindSetup(){
    for(auto& e:entries)if(*fn<uintptr_t*>(e.table)!=uintptr_t(fn<void*>(e.original))){
        logEvent("setup_version_mismatch",e.table);return false;
    }
    if(*fn<uintptr_t*>(0xc97324)!=uintptr_t(fn<void*>(0xacc4c0))||
       *fn<uintptr_t*>(0xc96cc0)!=uintptr_t(fn<void*>(0xac7f20)))return false;
    if(!bindSkirmishProfile()||!bindStartPredicate()||!bindMapWait()||!bindOrders())return false;
    auto start=fn<void*>(0xc96cb0);
    constexpr size_t span=0xc976e0-0xc96cb0;
    DWORD prev=0,tmp=0;
    if(!VirtualProtect(start,span,PAGE_READWRITE,&prev))return false;
    for(auto& e:entries)*fn<uintptr_t*>(e.table)=e.query?uintptr_t(gameQuery):uintptr_t(gameAction);
    *fn<uintptr_t*>(0xc96cc0)=uintptr_t(releaseSetup);
    if(!VirtualProtect(start,span,prev,&tmp))logEvent("setup_restore_error",GetLastError());
    lobby.allowed=permitted;
    logEvent("setup_bound",unsigned(sizeof(entries)/sizeof(Binding)));
    return true;
}
}
