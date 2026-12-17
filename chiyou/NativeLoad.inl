// SPDX-License-Identifier: GPL-3.0-only
// Called after EP1's final map setup pass, before its loading UI is released.
bool __cdecl waitForBothMaps(){
    bool original=fn<bool(__cdecl*)()>(0x64b6a0)();
    if(!matchLink.active||!lobby.inMatch||!matchLink.localPublished||!lobby.paired()){
        logEvent("NATIVE_LOAD_PASS",original);return original;
    }
    if(GetCurrentThreadId()!=matchThread){
        logEvent("LOAD_THREAD_DIFFERENT",GetCurrentThreadId());
        return original;
    }
    if(*fn<void**>(0xcfb5dc)!=*fn<void**>(0xcfb5e0)||!*fn<void**>(0xcfb5dc)){
        logEvent("LOAD_OTHER_GAME");return original;
    }
    logEvent("LOAD_NATIVE_END",lobby.setup.rules.identity);
    LevelBarrier::State state=LevelBarrier::Pending;
    bool shown=false;
    while(state==LevelBarrier::Pending){
        lobby.poll();
        auto now=GetTickCount64();
        auto setup=matchLink.poll(lobby,now);
        if(setup==MatchLink::Published)logEvent("MATCH_BOTH_PUBLISHED",matchLink.stamp);
        if(setup==MatchLink::Lost||setup==MatchLink::Invalid){state=LevelBarrier::Disconnected;break;}
        state=levelBarrier.step(lobby,matchLink,now);
        if(levelBarrier.remote&&!shown&&state!=LevelBarrier::Invalid){
            shown=true;
            for(int slot=0;slot<int(lobby.seats);++slot)if(slot!=int(lobby.role)){
            fn<void(__cdecl*)(int,int)>(0x65ef40)(slot,100);
            logEvent("LOAD_PEER_END",slot);
            }
        }
        if(state==LevelBarrier::Pending)Sleep(4);
    }
    if(state==LevelBarrier::Ready){
        for(unsigned i=0;i<3;i++){lobby.lastTurn=0;lobby.sendTurns(GetTickCount64());}
        orderStream.arm();
        logEvent("LOAD_BOTH_CONFIRMED",matchLink.stamp);
    }else{
        logEvent("LOAD_SYNC_ABORT",unsigned(state));
        stopLobby();
    }
    return original;
}
bool bindMapWait(){
    auto site=fn<unsigned char*>(0x66e563);
    if(site[0]!=0xe8||uintptr_t(site+5)+*reinterpret_cast<int32_t*>(site+1)!=uintptr_t(fn<void*>(0x64b6a0)))return false;
    DWORD before=0,tmp=0;
    if(!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&before))return false;
    int32_t delta=int32_t(uintptr_t(waitForBothMaps)-uintptr_t(site+5));
    memcpy(site+1,&delta,sizeof(delta));
    FlushInstructionCache(GetCurrentProcess(),site,5);
    if(!VirtualProtect(site,5,before,&tmp))logEvent("LOAD_PAGE_RESTORE_ERROR",GetLastError());
    return true;
}
