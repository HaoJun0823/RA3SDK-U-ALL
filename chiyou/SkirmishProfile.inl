// SPDX-License-Identifier: GPL-3.0-only
// EP1 creates the profile store before the menu exists. Redirect only the
// per-process UTF-16 literal, preserving the native 13-character length.
bool isolateSkirmishProfile(){
    wchar_t seat[3]{};
    if(GetEnvironmentVariableW(L"CY_EP1_PAIR",seat,3)!=1||seat[0]<'A'||seat[0]>'C')return false;
    auto suffix=fn<wchar_t*>(0xc24fd4);
    constexpr wchar_t stock[]=L"\\Skirmish.ini";
    wchar_t local[]=L"\\CYRoom_A.ini";
    static_assert(sizeof(stock)==sizeof(local),"EP1 appends 13 characters");
    local[8]=seat[0];
    if(memcmp(suffix,stock,sizeof(stock))||
       memcmp(fn<void*>(0x66bee0),"\x6a\x0d\x68\xd4\x4f\xc2\x00",7))return false;
    DWORD old=0,tmp=0;
    if(!VirtualProtect(suffix,sizeof(stock),PAGE_READWRITE,&old))return false;
    memcpy(suffix,local,sizeof(local));
    if(!VirtualProtect(suffix,sizeof(stock),old,&tmp))logEvent("PROFILE_PROTECTION_ERROR",GetLastError());
    logEvent("PROFILE_ISOLATED",seat[0]-'A');
    return true;
}
// Both leaving setup and starting a match serialize the native player list.
// Retain the last solo setup instead of serializing projected LAN seats.
void* projectedSetup=nullptr;
bool __fastcall readSkirmish(void* prefs,void*){
    projectedSetup=nullptr;
    if(lobby.hosting||lobby.joined||lobby.pending){
        logEvent("LAN_SKIP_PROFILE_READ");
        return false;
    }
    bool loaded=fn<bool(__thiscall*)(void*)>(0x655390)(prefs);
    logEvent("SOLO_PROFILE_READ",loaded);
    return loaded;
}
void __fastcall writeSkirmish(void* prefs,void*){
    auto data=*fn<void**>(0xcfb5e0);
    if((data&&data==projectedSetup)||lobby.hosting||lobby.joined||matchLink.active){
        logEvent("LAN_SKIP_PROFILE_WRITE");
        return;
    }
    fn<void(__thiscall*)(void*)>(0x6697c0)(prefs);
    logEvent("SOLO_PROFILE_WRITE");
}
bool bindSkirmishProfile(){
    const DisplayCall sites[]={
        {0xac8bac,"\xe8\xdf\xc7\xb8\xff",5,uintptr_t(readSkirmish)},
        {0xac7f91,"\xe8\x2a\x18\xba\xff",5,uintptr_t(writeSkirmish)},
        {0xacc4e3,"\xe8\xd8\xd2\xb9\xff",5,uintptr_t(writeSkirmish)}
    };
    for(auto& s:sites)if(!s.matches())return false;
    if(!isolateSkirmishProfile())return false;
    for(auto& s:sites)if(!s.install())return false;
    return true;
}
