// SPDX-License-Identifier: GPL-3.0-only
// Produce the same single-entry status response as EP1's native local player.
// The original game's string allocator owns the temporary UTF-16 string.
namespace {
#ifdef CY_HOST_TEST
int lastSlot=-1;
uint32_t lastMember=0;
#endif
bool writePlayer(void* result,W& writer,int slot,uint32_t member){
    if(!result||slot<0||slot>=6)return false;
    wchar_t label[48]={};
    if(member)swprintf_s(label,L"%s %08X",slot==0?L"Host A":slot==1?L"Player B":L"Player C",member);
    else wcscpy_s(label,slot<int(lobby.seats)?L"Open":L"Closed");
    const uint32_t status=member?6u:0u;
#ifdef CY_HOST_TEST
    lastSlot=slot;lastMember=member;
    writer.number(result,status);
#else
    if(!shell)return false;
    struct Context {void* reserved;void* dispatcher;} context={nullptr,shell};
    using Alloc=wchar_t* (__thiscall*)(void*,int);
    using Release=void (__thiscall*)(void*);
    using Row=void (__thiscall*)(void*,int,int,uint32_t,void*,void*);
    auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto alloc=reinterpret_cast<Alloc>(base+0xd1b30);
    auto drop=reinterpret_cast<Release>(base+0xd1af0);
    auto publish=reinterpret_cast<Row>(base+0x6ca940);
    wchar_t* text=nullptr;
    int count=int(wcslen(label));
    wchar_t* buffer=alloc(&text,count);
    if(!buffer||text!=buffer)return false;
    memcpy(buffer,label,(count+1)*sizeof(wchar_t));
    publish(&context,slot,0,status,&text,result);
    drop(&text);
#endif
    writer.select(result,status);
    return true;
}
}
