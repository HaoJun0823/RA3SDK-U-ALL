// SPDX-License-Identifier: GPL-3.0-only
// Offline smoke test. No EP1 executable, visible windows or input devices.
#include <windows.h>
#include <d3d9.h>
#include <cstdio>
#include <initializer_list>
#include "SampleClock.hpp"
#include "BackBufferProbe.hpp"
#include "Viewport.hpp"
#pragma comment(lib,"d3d9.lib")
#pragma comment(lib,"user32.lib")
static HRESULT WINAPI lost(void*,const RECT*,const RECT*,HWND,const void*){return D3DERR_DEVICELOST;}
static bool testViewport(){
    cy::PhysicalPixels context;
    HWND hwnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_CLIENTEDGE,L"STATIC",L"Layout check",
        WS_OVERLAPPEDWINDOW,91,47,960,720,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!hwnd)return false;
    RECT actual{};
    struct Layout {RECT screen;int w,h,x,y;};
    const Layout cases[]={
        {{0,0,2560,1440},2560,1440,0,0},
        {{0,0,2560,1440},1920,1080,320,180},
        {{-3440,0,0,1440},2560,1440,-3000,0},
        {{0,0,1280,1024},1280,720,0,152},
        {{0,0,1366,768},1366,768,0,0},
        {{0,0,3840,2160},3840,2160,0,0},
        {{0,0,2560,1440},800,600,880,420}
    };
    bool valid=cy::Viewport::client(hwnd,actual);
    for(const auto& c:cases){
        auto aim=cy::Viewport::centered(c.screen,c.w,c.h);
        if(!valid||!cy::Viewport::place(hwnd,aim,actual)||IsWindowVisible(hwnd)||
           cy::Viewport::needsUpdate(hwnd,actual,aim)||actual.left!=c.x||actual.top!=c.y||
           actual.right!=c.x+c.w||actual.bottom!=c.y+c.h){valid=false;break;}
        POINT last{c.x+c.w-1,c.y+c.h-1};
        if(!ScreenToClient(hwnd,&last)||last.x!=c.w-1||last.y!=c.h-1||
           cy::EdgePan::sample(last.x,last.y,c.w,c.h,5,true,true,false)!=10){valid=false;break;}
    }
    DestroyWindow(hwnd);
    return valid;
}
static bool cadence(IDirect3DDevice9* gpu,unsigned rate){
    cy::SampleClock clock;
    clock.open();
    if(!clock.frequency)return false;
    unsigned draws=0,missed=0,syncs=0;
    cy::PresentCounter count;
    bool valid=true;
    const auto start=clock.now();
    for(unsigned tick=0;tick<60;tick++){
        clock.until(start+clock.frequency*tick/30);
        const float end=tick%2?1.f:.5f;
        float phase=end,prev=end-.5f;
        unsigned index=0;
        bool ok=clock.run(rate,phase,draws,missed,[&](unsigned ms){
            if(phase-prev!=15.f/rate||ms!=index*1000/rate)valid=false;
            prev=phase;
            ++index;
            return SUCCEEDED(gpu->Clear(0,nullptr,D3DCLEAR_TARGET,
                    D3DCOLOR_XRGB(unsigned(phase*240),tick,0),1.f,0))&&SUCCEEDED(count.submit(gpu));
        },[&](){return valid;},[&](){
            if(phase!=prev||phase>=end)valid=false;
            ++syncs;
        });
        if(!ok||phase!=end||!valid){clock.close();return false;}
    }
    auto elapsed=clock.until(start+2*clock.frequency)-start;
    printf("D3D9 target=%u in %.3fs: accepted=%ld skipped=%u worker waits=%u timer=%s\n",
           rate,double(elapsed)/double(clock.frequency),count.accepted,missed,syncs,
           clock.wake?"high-resolution":"fallback");
    clock.close();
    return draws+missed==rate*2&&unsigned(count.accepted)==draws&&!count.errors&&
           draws>=rate*19/10&&elapsed<=clock.frequency*21/10;
}
int main(){
    if(!testViewport()){puts("FAIL real HWND alignment");return 9;}
    puts("PASS hidden HWND styles, seven layouts, physical client bounds and last input pixel");
    cy::PresentCounter counter;
    cy::PresentCounter::Present slots[18]{};
    slots[17]=lost;
    auto device=slots;
    if(counter.submit(&device)!=D3DERR_DEVICELOST||counter.errors!=1||counter.accepted||
       counter.lastError!=D3DERR_DEVICELOST||counter.calls!=1)return 1;
    for(unsigned rate:{60u,120u}){
        for(unsigned n=1;n<rate/30;n++){
            const int64_t due=120000*n/rate;
            if(!cy::PaceBudget::canDraw(due,400,120000,rate,n)||
                cy::PaceBudget::canDraw(due,4000,120000,rate,n)||
                cy::PaceBudget::canDraw(due+120000/rate,100,120000,rate,n))return 2;
        }
    }
    puts("PASS simulated device loss, deadline and expensive-draw rejection");
    HWND w=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"Display check",WS_POPUP,0,0,320,180,
                            nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!w||IsWindowVisible(w))return 3;
    auto d3d=Direct3DCreate9(D3D_SDK_VERSION);
    if(!d3d)return 4;
    D3DPRESENT_PARAMETERS params{};
    params.Windowed=TRUE;
    params.BackBufferWidth=320;params.BackBufferHeight=180;
    params.SwapEffect=D3DSWAPEFFECT_DISCARD;
    params.hDeviceWindow=w;
    params.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;
    IDirect3DDevice9* gpu=nullptr;
    HRESULT hr=d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,w,
        D3DCREATE_SOFTWARE_VERTEXPROCESSING,&params,&gpu);
    if(FAILED(hr)){printf("CreateDevice failed %08lX\n",hr);return 5;}
    for(unsigned i=0;i<6;i++){
        hr=gpu->Clear(0,nullptr,D3DCLEAR_TARGET,D3DCOLOR_XRGB(i*32,i*32,i*32),1.f,0);
        if(FAILED(hr))break;
        cy::BackBufferProbe::Sample pixels;
        hr=cy::BackBufferProbe::measure(gpu,pixels);
        if(FAILED(hr)||pixels.width!=320||pixels.height!=180||
           pixels.peak!=i*32||pixels.bright!=(i?576u:0u)){
            printf("Invalid back buffer sample %u hr=%08lX lit=%u peak=%u\n",i,hr,pixels.bright,pixels.peak);
            return 7;
        }
        hr=counter.submit(gpu);
        if(FAILED(hr))break;
    }
    if(SUCCEEDED(hr)){
        params.BackBufferWidth=800;params.BackBufferHeight=600;
        hr=gpu->Reset(&params);
        if(SUCCEEDED(hr))hr=gpu->Clear(0,nullptr,D3DCLEAR_TARGET,0,1.f,0);
        D3DRECT left{0,0,400,600};
        if(SUCCEEDED(hr))hr=gpu->Clear(1,&left,D3DCLEAR_TARGET,0xffffffff,1.f,0);
        cy::BackBufferProbe::Sample split;
        if(SUCCEEDED(hr))hr=cy::BackBufferProbe::measure(gpu,split);
        if(FAILED(hr)||split.width!=800||split.height!=600||split.peak!=255||split.bright!=288){
            printf("Reset or split screen check failed %08lX lit=%u\n",hr,split.bright);
            return 8;
        }
        puts("PASS black, five gray levels, device reset and 800x600 split image");
    }
    bool timed=cadence(gpu,60)&&cadence(gpu,120);
    gpu->Release();d3d->Release();
    bool hidden=!IsWindowVisible(w);
    DestroyWindow(w);
    printf("Hidden D3D9 window, accepted=%ld errors=%ld HRESULT=%08lX\n",
           counter.accepted,counter.errors,hr);
    return timed&&hidden&&counter.accepted==6&&counter.errors==1&&counter.calls==7?0:6;
}
