// SPDX-License-Identifier: GPL-3.0-only
// EP1 GameSetup owns both query and start objects. Collect the live action
// during the map query and invalidate the reference when its destructor runs.
struct LiveSetup {
    void* action=nullptr;
    Byte* data=nullptr;
    uint32_t ownerId=0,version=0,nonce=0;
    DWORD thread=0;
} liveSetup;
void captureGame(void* query,Byte* data){
    if(!room()||!lobby.finished||!lobby.applied||!lobby.round.nonce||!data)return;
    auto action=static_cast<Byte*>(query)+0x5c;
    auto page=static_cast<Byte*>(query)-0x84;
    if(*fn<void**>(0xcfb5e0)!=data||ptr(page,0)!=fn<void*>(0xc96cc0)||ptr(page,0xc)!=data||
       ptr(query,0)!=fn<void*>(0xc971b0)||ptr(action,0)!=fn<void*>(0xc97324)||
       ptr(action,4)!=ptr(query,4)||ptr(action,8)!=data||ptr(action,0xc)!=fn<void*>(0xc97314)||
       ptr(action,0x10)!=data){logEvent("START_OBJECT_INVALID");return;}
    liveSetup={action,data,lobby.id,lobby.version,lobby.round.nonce,GetCurrentThreadId()};
    logEvent("START_OBJECT_READY",lobby.round.nonce);
}
using DestroySetup=void*(__thiscall*)(void*,unsigned);
void* __fastcall releaseSetup(void* action,void*,unsigned flags){
    if(liveSetup.action==static_cast<Byte*>(action)+0xe0){
        logEvent("START_CONTEXT_RELEASED",liveSetup.nonce);
        liveSetup={};
    }
    return fn<DestroySetup>(0xac7f20)(action,flags);
}
// The skirmish StartGame entry requires slot zero. Authorize that one
// dispatch only after both LAN peers have acknowledged identical settings.
// The local index, participant table and LAN rule ownership remain unchanged.
using HostPredicate=bool(__thiscall*)(void*);
thread_local void* authorizedStart=nullptr;
bool __fastcall startAuthority(void* data,void*){
    if(authorizedStart==data&&data&&matchLink.active&&lobby.joined&&loadGate.issued){
        authorizedStart=nullptr;
        logEvent("CLIENT_START_AUTHORIZED",lobby.round.nonce);
        return true;
    }
    return fn<HostPredicate>(0x67c0b0)(data);
}
bool bindStartPredicate(){
    auto field=fn<uintptr_t*>(0xbfcf9c);
    if(*field!=uintptr_t(fn<void*>(0x67c0b0)))return false;
    DWORD old=0,tmp=0;
    if(!VirtualProtect(field,sizeof(*field),PAGE_READWRITE,&old))return false;
    *field=uintptr_t(startAuthority);
    if(!VirtualProtect(field,sizeof(*field),old,&tmp))logEvent("HOST_PAGE_RESTORE_FAILED",GetLastError());
    return true;
}
bool launchNative(){
    auto live=liveSetup;
    liveSetup={};
    if(!room()||!live.action||live.thread!=GetCurrentThreadId()||live.ownerId!=lobby.id||
       live.version!=lobby.version||live.nonce!=lobby.round.nonce||!lobby.finished||
       !nativeStart.accepted||!loadGate.issued||updating||!lobby.applied||lobby.setup.rules.campaign){
        logEvent("START_CONTEXT_LOST",live.nonce);return false;
    }
    auto data=live.data;
    if(*fn<void**>(0xcfb5e0)!=data||ptr(static_cast<Byte*>(live.action)-0xe0,0)!=fn<void*>(0xc96cc0)||
       ptr(live.action,0)!=fn<void*>(0xc97324)||ptr(live.action,8)!=data||
       ptr(live.action,0x10)!=data||val(live.action,0x14)>1)return false;
    int humans=0,spectators=0,ai=0,ready=0;
    fn<void(__thiscall*)(void*,int*,int*,int*,int*)>(0x67be20)(data,&humans,&spectators,&ai,&ready);
    int local=at<LocalIndex>(ptr(data,0),0x30)(data);
    cy::Setup actual{};
    if(!readNativeSetup(data,actual)){logEvent("START_READBACK_FAILED");return false;}
    auto seed=at<uint32_t>(data,0x4c);
    const auto finalDigest=lobby.digest(actual,seed);
    logEvent("START_RECHECK_DIGEST",finalDigest);
    if(local!=int(lobby.role)||humans!=int(lobby.seats)||ready!=int(lobby.seats)||ai||spectators||seed!=lobby.round.seed||
       finalDigest!=lobby.round.check){
        logEvent("START_EXPECTED_DIGEST",lobby.round.check);
        logEvent("START_RECHECK_HUMANS",humans);
        logEvent("START_RECHECK_READY",ready);
        logEvent("START_RECHECK_SEED",seed);
        logEvent("START_RECHECK_FAILED",local);return false;
    }
    if(!matchLink.begin(lobby,GetTickCount64())){logEvent("MATCH_HANDOFF_FAILED");return false;}
    matchThread=GetCurrentThreadId();
    levelBarrier={};
    logEvent("MATCH_HANDOFF",matchLink.nonce);
    if(lobby.joined)authorizedStart=data;
    logEvent("START_NATIVE_CALL",local);
    fn<Action>(0xacc4c0)(live.action,0xe5a295f6u,nullptr);
    authorizedStart=nullptr;
    bool published=*fn<void**>(0xcfb5dc)==data;
    logEvent(published?"START_GAME_INFO_PUBLISHED":"START_GAME_INFO_MISSING",seed);
    auto readback=*fn<uint32_t*>(0xcfab5c);
    logEvent("START_RNG_READBACK",readback);
    if(!published||!matchLink.publish(lobby,readback))return false;
    lobby.sendTurns(GetTickCount64());
    logEvent("MATCH_LOCAL_PUBLISHED",matchLink.stamp);
    return true;
}
