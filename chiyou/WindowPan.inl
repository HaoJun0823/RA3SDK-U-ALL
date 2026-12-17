// SPDX-License-Identifier: GPL-3.0-only
// EP1 1.0 only. Installed by the UI owner after CYCheckVersion().
template<class T> T displayAddr(uintptr_t va){
    return reinterpret_cast<T>(uintptr_t(GetModuleHandleW(nullptr))+va-0x400000);
}
bool displayOption(const wchar_t* name,const wchar_t* wanted=L"1"){
    wchar_t value[16]{};
    DWORD n=GetEnvironmentVariableW(name,value,16);
    return n&&n<16&&!wcscmp(value,wanted);
}
struct DisplayCall {
    uintptr_t address;
    const char* signature;
    size_t length;
    uintptr_t replacement;
    bool matches()const{return !memcmp(displayAddr<void*>(address),signature,length);}
    bool install()const{
        if(!matches())return false;
        auto site=displayAddr<unsigned char*>(address);
        DWORD old=0,unused=0;
        const bool delta=address==0xa6bd3b;
        size_t size=delta?12:5;
        if(!VirtualProtect(site,size,PAGE_EXECUTE_READWRITE,&old))return false;
        auto start=site;
        if(delta){
            // Original lea edx,[esp+18h] and push edx, then our thiscall adapter.
            memcpy(site,signature+5,5);
            site[10]=site[11]=0x90;
            site+=5;
        }
        uint32_t distance=uint32_t(replacement-uintptr_t(site+5));
        site[0]=0xe8;
        memcpy(site+1,&distance,4);
        FlushInstructionCache(GetCurrentProcess(),start,size);
        if(!VirtualProtect(start,size,old,&unused))logEvent("DISPLAY_PROTECT_ERROR",GetLastError());
        return true;
    }
};
struct WindowPan {
    HWND hwnd=nullptr;
    UINT_PTR timer=0;
    bool enabled=true,desktop=false,latch=false,installed=false,busy=false;
    bool ready=false,probeOnly=false;
    RECT last{};
    unsigned direction=0,applied=0;
    DWORD retry=0;
    int renderW=0,renderH=0;
    static bool active(HWND w){
        return w&&GetForegroundWindow()==w&&IsWindowVisible(w)&&!IsIconic(w);
    }
    bool playing()const{
        auto logic=*displayAddr<unsigned char**>(0xcf0808);
        return logic&&!*displayAddr<unsigned char*>(0xcf96ca)&&!logic[0xa8]&&
            *reinterpret_cast<int*>(logic+0x148)!=0&&*reinterpret_cast<unsigned*>(logic+0x50)>1;
    }
    bool edge()const{
        return installed&&ready&&enabled&&active(hwnd)&&!(GetAsyncKeyState(VK_MENU)&0x8000);
    }
    void poll();
} windowPan;
#include "DisplayStats.inl"
void WindowPan::poll(){
    if(busy)return;
    struct Guard{bool& flag;~Guard(){flag=false;}} guard{busy};
    busy=true;
    displayStats.sample();
    HWND current=*displayAddr<HWND*>(0xce8590);
    DWORD pid=0;
    if(!current||GetWindowThreadProcessId(current,&pid)!=GetCurrentThreadId()||pid!=GetCurrentProcessId()){
        ready=false;return;
    }
    if(probeOnly){hwnd=current;return;}
    if(hwnd!=current){
        hwnd=current;last={};ready=false;retry=0;
    }
    cy::PhysicalPixels context;
    RECT box{};
    if(!IsWindowVisible(hwnd)||IsIconic(hwnd)||!cy::Viewport::client(hwnd,box)){ready=false;return;}
    auto display=*displayAddr<unsigned char**>(0xcf3264);
    if(!display||*reinterpret_cast<void**>(display)!=displayAddr<void*>(0xc1fef8)){ready=false;return;}
    int w=*reinterpret_cast<int*>(display+0x4c),h=*reinterpret_cast<int*>(display+0x50);
    if(w<640||h<480||w>32768||h>32768){ready=false;return;}
    if(!ready&&!retry){retry=GetTickCount();return;}
    if(!ready&&DWORD(GetTickCount()-retry)<500)return;
    bool changed=w!=renderW||h!=renderH;
    renderW=w;renderH=h;
    RECT target=box;
    if(desktop){
        MONITORINFO info{};info.cbSize=sizeof(info);
        if(!GetMonitorInfoW(MonitorFromPoint(POINT{0,0},MONITOR_DEFAULTTOPRIMARY),&info))return;
        target=cy::Viewport::centered(info.rcMonitor,w,h);
    }
    DWORD now=GetTickCount();
    if(cy::Viewport::needsUpdate(hwnd,box,target)&&(!retry||DWORD(now-retry)>=500)){
        retry=now;
        if(!cy::Viewport::place(hwnd,target,box)){
            ready=false;
            logEvent("WINDOW_POSITION_ERROR",GetLastError());return;
        }
    }
    if(changed||!EqualRect(&box,&last)){
        last=box;
        char line[112];
        sprintf_s(line,"CLIENT xy=%ld,%ld size=%ldx%ld engine=%dx%d aligned",box.left,box.top,
            box.right-box.left,box.bottom-box.top,w,h);
        logEvent(line,EqualRect(&target,&box));
    }
    ready=EqualRect(&box,&target)&&box.right-box.left==renderW&&box.bottom-box.top==renderH;
    bool toggle=active(hwnd)&&(GetAsyncKeyState(VK_F10)&0x8000);
    if(toggle&&!latch){enabled=!enabled;logEvent("EDGE_ENABLED",enabled);}
    latch=toggle;
    bool allow=edge()&&playing();
    POINT pt{};
    unsigned mask=0;
    if(allow&&GetCursorPos(&pt))mask=cy::EdgePan::sample(pt.x-box.left,pt.y-box.top,
        box.right-box.left,box.bottom-box.top,5,true,true,false);
    if(!mask)applied=0;
    if(direction!=mask)logEvent("EDGE_DIRECTION",direction=mask);
}
bool __fastcall edgeWindowed(void* display,void*){
    if(windowPan.edge()&&windowPan.playing())return false;
    using Fn=bool(__thiscall*)(void*);
    return (*reinterpret_cast<Fn**>(display))[0x5c/4](display);
}
void* __fastcall beginEdge(void* self,void*,void* translator,POINT* pos){
    using Fn=void*(__thiscall*)(void*,void*,POINT*);
    auto result=displayAddr<Fn>(0xa638a0)(self,translator,pos);
    logEvent("EDGE_NATIVE_BEGIN",cy::EdgePan::sample(pos->x,pos->y,windowPan.renderW,windowPan.renderH,3,true,true,false));
    return result;
}
// Snap only the motion message consumed by the engine. Leave desktop input alone.
void __fastcall mouseMotion(void* self,void*,int x,int y,unsigned flags){
    using Fn=void(__thiscall*)(void*,int,int,unsigned);
    if(windowPan.edge()&&windowPan.playing()&&!(flags&(MK_LBUTTON|MK_RBUTTON|MK_MBUTTON))){
        x=cy::EdgePan::snap(x,windowPan.renderW,5);
        y=cy::EdgePan::snap(y,windowPan.renderH,5);
    }
    displayAddr<Fn>(0x8bfc70)(self,x,y,flags);
}
// The native edge state invokes the in-game UI with a two-float delta.
// Record only changes in direction. Preserve the original dispatch.
void __fastcall scrollDelta(void* ui,void*,float* delta){
    using Move=void(__thiscall*)(void*,float*);
    auto apply=(*reinterpret_cast<Move**>(ui))[0x50/4];
    if(!windowPan.installed){apply(ui,delta);return;}
    if(!windowPan.edge()||!windowPan.playing())return;
    unsigned mask=(delta[0]<0?1u:delta[0]>0?2u:0u)|(delta[1]<0?4u:delta[1]>0?8u:0u);
    if(mask!=windowPan.applied){
        windowPan.applied=mask;
        logEvent("EDGE_NATIVE_DELTA",mask);
    }
    apply(ui,delta);
}
void CALLBACK pollWindow(HWND,UINT,UINT_PTR key,DWORD){
    if(key==windowPan.timer)windowPan.poll();
}
#include "FramePace.inl"
void startWindowPan(){
    if(windowPan.timer)return;
    if(!displayOption(L"CY_BORDERLESS")){
        if(displayOption(L"CY_PRESENT")){
            windowPan.probeOnly=true;
            displayStats.attach();
            logEvent("PRESENT_INSTALLED",displayStats.installed);
            if(displayStats.installed)windowPan.timer=SetTimer(nullptr,0,250,pollWindow);
        }
        return;
    }
    windowPan.desktop=displayOption(L"CY_DESKTOP");
    windowPan.timer=SetTimer(nullptr,0,16,pollWindow);
    logEvent("BORDERLESS_TIMER",windowPan.timer!=0);
    if(!windowPan.timer)return;
    const DisplayCall gates[]={
        {0xa683fc,"\x8b\x50\x5c\xff\xd2\x84\xc0\x0f\x85\x8b\0\0\0",13,uintptr_t(edgeWindowed)},
        {0x97e449,"\x8b\x50\x5c\xff\xd2\x84\xc0\x75\x3a",9,uintptr_t(edgeWindowed)},
        {0x5498c8,"\xe8\xa3\x63\x37\x00",5,uintptr_t(mouseMotion)},
        {0xa6bd3b,"\x8b\x01\x8b\x40\x50\x8d\x54\x24\x18\x52\xff\xd0",12,uintptr_t(scrollDelta)},
        {0xa68467,"\xe8\x34\xb4\xff\xff",5,uintptr_t(beginEdge)}
    };
    bool ok=true;
    for(auto& gate:gates)ok=ok&&gate.matches();
    for(auto& gate:gates)ok=ok&&gate.install();
    windowPan.installed=ok;
    logEvent("EDGE_INSTALLED",ok);
    displayStats.attach();
    logEvent("PRESENT_INSTALLED",displayStats.installed);
    startFramePace();
}
