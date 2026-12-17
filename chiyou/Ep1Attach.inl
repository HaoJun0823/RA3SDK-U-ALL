// SPDX-License-Identifier: GPL-3.0-only
// EP1 1.0 UI General component. Register on original object to reuse game cleanup.
namespace {
bool optIn(){
    wchar_t exe[MAX_PATH]={},enable[32]={};
    DWORD n=GetModuleFileNameW(nullptr,exe,MAX_PATH);
    if(!n||n>=MAX_PATH||!wcsrchr(exe,L'\\')||_wcsicmp(wcsrchr(exe,L'\\')+1,L"ra3ep1_1.0.game"))return false;
    DWORD k=GetEnvironmentVariableW(L"CY_EP1_LAN_TEST",enable,32);
    if(k!=7||wcscmp(enable,L"alpha19"))return false;
    DWORD a=GetEnvironmentVariableW(L"CY_EP1_LOG",logName,MAX_PATH);
    DWORD b=GetEnvironmentVariableW(L"CY_EP1_PROFILE",settingsPath,MAX_PATH);
    return a&&a<MAX_PATH&&b&&b<MAX_PATH;
}
bool attachUI(){
    static_assert(sizeof(void*)==4,"x86");
    auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto pe=reinterpret_cast<const IMAGE_NT_HEADERS32*>(base+dos->e_lfanew);
    if(pe->Signature!=IMAGE_NT_SIGNATURE||pe->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386||pe->OptionalHeader.SizeOfImage<0x894000)return false;
    auto slots=reinterpret_cast<uintptr_t*>(base+0x893ee4);
    if(slots[0]!=base+0x6a3fb0||slots[1]!=base+0x6a3f00||
       slots[6]!=base+0x6a3520||slots[8]!=base+0x6a41c0)return false;
    if(memcmp(reinterpret_cast<void*>(base+0x6a3520),"\x53\x56\x8b\xd9\x8b\x73\x04\x85\xf6",9)||
       memcmp(reinterpret_cast<void*>(base+0x88cf4c),"VALUES\0\0LABELS\0",15))return false;
#ifndef CY_HOST_TEST
    if(!bindSetup())return false;
#endif
    api.init=reinterpret_cast<Component>(slots[6]);
    api.stop=reinterpret_cast<Component>(slots[8]);
    api.otherQuery=reinterpret_cast<Query>(slots[1]);
    api.otherAction=reinterpret_cast<Action>(slots[0]);
    api.addQuery=reinterpret_cast<Register>(base+0x628780);
    api.addAction=reinterpret_cast<Register>(base+0x628640);
    api.name=reinterpret_cast<Name>(base+0x626260);
    api.has=reinterpret_cast<Find>(base+0x63cf90);
    api.arg=reinterpret_cast<Arg>(base+0x63cf00);
    api.writer=W{nullptr,reinterpret_cast<W::Field>(base+0x64c610),
        reinterpret_cast<W::Put>(base+0x648130),reinterpret_cast<W::Put>(base+0x628700)};
    api.messageTable=reinterpret_cast<void*>(base+0x88ac40);
    DWORD before=0,unused=0;
    if(!VirtualProtect(slots,9*sizeof(uintptr_t),PAGE_READWRITE,&before))return false;
    slots[0]=reinterpret_cast<uintptr_t>(&onAction);
    slots[1]=reinterpret_cast<uintptr_t>(&onQuery);
    slots[8]=reinterpret_cast<uintptr_t>(&onStop);
    slots[6]=reinterpret_cast<uintptr_t>(&onInit);
    if(!VirtualProtect(slots,9*sizeof(uintptr_t),before,&unused))logEvent("page_restore_error",GetLastError());
    return true;
}
}
#ifndef CY_HOST_TEST
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH&&optIn()){
        HMODULE keep=nullptr;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCWSTR>(module),&keep))return TRUE;
        logEvent(attachUI()?"ui_attached":"ui_version_or_slot_mismatch");
    }
    return TRUE;
}
#endif
