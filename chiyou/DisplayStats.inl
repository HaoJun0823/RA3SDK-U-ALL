// SPDX-License-Identifier: GPL-3.0-only
// EP1's wrapper at 004F9680 calls IDirect3DDevice9::Present with four nulls.
// It returns a bool and ignores its one stack argument. Preserve that ABI.
cy::PresentCounter presentCounter;
// 0 idle, 1 requested, 2 measuring, 3 ready. Never wait on the device thread.
struct ProbeMailbox {
    volatile LONG state=0;
    cy::BackBufferProbe::Sample pixels{};
    HRESULT status=S_OK;
    bool enabled=false;
    DWORD requestTime=0;
    unsigned attempts=0;
    void present(void* device){
        if(state!=1||InterlockedCompareExchange(&state,2,1)!=1)return;
        status=cy::BackBufferProbe::measure(static_cast<IDirect3DDevice9*>(device),pixels);
        InterlockedExchange(&state,3);
    }
    void poll(){
        if(!enabled)return;
        DWORD now=GetTickCount();
        if(InterlockedCompareExchange(&state,3,3)==3){
            if(FAILED(status)){
                logEvent("BACKBUFFER_UNAVAILABLE",unsigned(status));
                enabled=false;
            }else{
                char line[96];
                sprintf_s(line,"BACKBUFFER size=%ux%u lit=%u/576 peak=%u sample",
                    pixels.width,pixels.height,pixels.bright,pixels.peak);
                logEvent(line,attempts);
            }
            InterlockedExchange(&state,0);
        }
        if(enabled&&attempts<12&&(!attempts||DWORD(now-requestTime)>=2500)&&
           InterlockedCompareExchange(&state,1,0)==0){
            ++attempts;requestTime=now;
        }
    }
} probeMailbox;
bool __fastcall submitDisplay(void* wrapper,void*,unsigned){
    auto device=*reinterpret_cast<void**>(static_cast<unsigned char*>(wrapper)+12);
    probeMailbox.present(device);
    return SUCCEEDED(presentCounter.submit(device));
}
struct DisplayStats {
    DWORD start=0;
    unsigned frame=0,submitted=0,failed=0;
    int mode=-1;
    bool installed=false;
    void attach(){
        probeMailbox.enabled=displayOption(L"CY_PRESENT");
        auto slot=displayAddr<uintptr_t*>(0xbf699c);
        auto original=displayAddr<void*>(0x4f9680);
        const unsigned char code[]={0x8b,0x41,0x0c,0x8b,0x08,0x8b,0x51,0x44,
            0x6a,0,0x6a,0,0x6a,0,0x6a,0,0x50,0xff,0xd2,0x85,0xc0,0x0f,0x9d,0xc0,0xc2,4,0};
        if(*slot!=uintptr_t(original)||memcmp(original,code,sizeof(code)))return;
        DWORD old=0,temp=0;
        if(!VirtualProtect(slot,4,PAGE_READWRITE,&old))return;
        installed=InterlockedCompareExchangePointer(reinterpret_cast<PVOID volatile*>(slot),
            reinterpret_cast<void*>(&submitDisplay),original)==original;
        if(!VirtualProtect(slot,4,old,&temp))logEvent("DISPLAY_PROTECT_ERROR",GetLastError());
    }
    void sample(){
        if(installed)probeMailbox.poll();
        auto logic=*displayAddr<unsigned char**>(0xcf0808);
        if(!installed||!logic)return;
        int nextMode=*reinterpret_cast<int*>(logic+0x148);
        unsigned current=*reinterpret_cast<unsigned*>(logic+0x50);
        DWORD now=GetTickCount(),elapsed=now-start;
        unsigned ok=unsigned(presentCounter.accepted),bad=unsigned(presentCounter.errors);
        if(bad!=failed)logEvent("PRESENT_ERROR",unsigned(presentCounter.lastError));
        if(start&&mode==nextMode&&current>=frame&&elapsed<3000&&bad==failed)return;
        if(start&&mode==nextMode&&current>=frame&&elapsed>=500){
            char buf[100];
            sprintf_s(buf,"PRESENT mode=%d ms=%lu ok=%u errors=%u logic=%u active",
                mode,elapsed,ok-submitted,bad-failed,current-frame);
            logEvent(buf,windowPan.active(windowPan.hwnd));
        }
        start=now;submitted=ok;failed=bad;frame=current;mode=nextMode;
    }
} displayStats;
