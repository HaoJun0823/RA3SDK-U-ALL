// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <windows.h>
#include "EdgePan.hpp"
namespace cy {
// Use physical monitor coordinates locally. Do not change how the engine
// interprets input messages, or change the process DPI policy after startup.
struct PhysicalPixels {
    using SetContext=HANDLE (WINAPI*)(HANDLE);
    SetContext set=nullptr;
    HANDLE previous=nullptr;
    PhysicalPixels(){
        auto user=GetModuleHandleW(L"user32.dll");
        if(!user)return;
        auto fn=GetProcAddress(user,"SetThreadDpiAwarenessContext");
        if(!fn)return;
        static_assert(sizeof(fn)==sizeof(set),"DPI function pointer");
        memcpy(&set,&fn,sizeof(set));
        previous=set(reinterpret_cast<HANDLE>(INT_PTR(-4)));
        if(!previous)previous=set(reinterpret_cast<HANDLE>(INT_PTR(-3)));
    }
    ~PhysicalPixels(){if(previous)set(previous);}
    PhysicalPixels(const PhysicalPixels&)=delete;
    PhysicalPixels& operator=(const PhysicalPixels&)=delete;
};
struct Viewport {
    static bool client(HWND hwnd,RECT& box){
        POINT p{};
        if(!GetClientRect(hwnd,&box)||!ClientToScreen(hwnd,&p))return false;
        OffsetRect(&box,p.x,p.y);
        return box.right-box.left>=640&&box.bottom-box.top>=480;
    }
    static RECT centered(const RECT& screen,int width,int height){
        auto fit=EdgePan::center(screen.left,screen.top,screen.right-screen.left,
                                screen.bottom-screen.top,width,height);
        return {fit.x,fit.y,fit.x+fit.w,fit.y+fit.h};
    }
    static bool needsUpdate(HWND hwnd,const RECT& box,const RECT& target){
        return !EqualRect(&box,&target)||
            (GetWindowLongPtrW(hwnd,GWL_STYLE)&(WS_CAPTION|WS_THICKFRAME))||
            (GetWindowLongPtrW(hwnd,GWL_EXSTYLE)&(WS_EX_CLIENTEDGE|WS_EX_WINDOWEDGE|WS_EX_STATICEDGE|WS_EX_DLGMODALFRAME));
    }
    static bool place(HWND hwnd,const RECT& target,RECT& box){
        auto style=GetWindowLongPtrW(hwnd,GWL_STYLE),ex=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
        auto plain=(style&~LONG_PTR(WS_CAPTION|WS_THICKFRAME))|LONG_PTR(WS_POPUP);
        auto flat=ex&~LONG_PTR(WS_EX_CLIENTEDGE|WS_EX_WINDOWEDGE|WS_EX_STATICEDGE|WS_EX_DLGMODALFRAME);
        if(style!=plain)SetWindowLongPtrW(hwnd,GWL_STYLE,plain);
        if(ex!=flat)SetWindowLongPtrW(hwnd,GWL_EXSTYLE,flat);
        RECT want=target;
        if(style==plain&&ex==flat){
            RECT outer{};
            if(!GetWindowRect(hwnd,&outer))return false;
            want.left+=outer.left-box.left;want.top+=outer.top-box.top;
            want.right+=outer.right-box.right;want.bottom+=outer.bottom-box.bottom;
        }
        return SetWindowPos(hwnd,nullptr,want.left,want.top,want.right-want.left,want.bottom-want.top,
            SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED)&&client(hwnd,box);
    }
};
}
