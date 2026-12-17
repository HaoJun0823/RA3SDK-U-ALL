// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
namespace cy {
// Present may run on the rendering thread. Only the game thread writes logs.
struct PresentCounter {
    volatile LONG calls=0,accepted=0,errors=0,lastError=0;
    using Present=HRESULT (WINAPI*)(void*,const RECT*,const RECT*,HWND,const void*);
    HRESULT submit(void* device){
        auto table=*static_cast<Present**>(device);
        HRESULT hr=table[17](device,nullptr,nullptr,nullptr,nullptr);
        if(SUCCEEDED(hr))InterlockedIncrement(&accepted);
        else{
            InterlockedExchange(&lastError,hr);
            InterlockedIncrement(&errors);
        }
        InterlockedIncrement(&calls);
        return hr;
    }
};
struct PaceBudget {
    // Reserve enough time for the final sample and the rest of the client tick.
    static bool canDraw(int64_t elapsed,int64_t cost,int64_t frequency,unsigned rate,unsigned index){
        return elapsed<frequency*(2*index+1)/(2*rate)&&
            elapsed+cost+frequency/1000<frequency/30;
    }
};
}
