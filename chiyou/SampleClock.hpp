// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "PresentCounter.hpp"
#include "EdgePan.hpp"
namespace cy {
struct SampleClock {
    int64_t frequency=0;
    HANDLE wake=nullptr;
    static int64_t now(){LARGE_INTEGER t{};QueryPerformanceCounter(&t);return t.QuadPart;}
    void open(){
        LARGE_INTEGER f{};
        if(QueryPerformanceFrequency(&f))frequency=f.QuadPart;
        // A per-thread high-resolution timer avoids changing the desktop timer resolution.
        using CreateTimer=HANDLE(WINAPI*)(LPSECURITY_ATTRIBUTES,LPCWSTR,DWORD,DWORD);
        auto fn=GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"CreateWaitableTimerExW");
        CreateTimer create=nullptr;
        if(fn)memcpy(&create,&fn,sizeof(fn));
        if(create)wake=create(nullptr,nullptr,2,TIMER_MODIFY_STATE|SYNCHRONIZE);
    }
    void close(){if(wake)CloseHandle(wake);wake=nullptr;}
    int64_t until(int64_t deadline)const{
        auto t=now();
        auto left=deadline-t;
        if(wake&&left>frequency/1000){
            LARGE_INTEGER due{};
            due.QuadPart=-((left-frequency/2000)*10000000/frequency);
            if(SetWaitableTimer(wake,&due,0,nullptr,nullptr,FALSE))
                WaitForSingleObject(wake,DWORD(left*1000/frequency)+1);
            t=now();
        }
        while(t<deadline){
            if(!wake&&deadline-t>frequency/60)Sleep(1);
            else SwitchToThread();
            t=now();
        }
        return t;
    }
    template<class Draw,class Valid,class Sync>
    bool run(unsigned rate,float& phase,unsigned& drawn,unsigned& skipped,
             Draw draw,Valid valid,Sync sync)const{
        const float end=phase;
        const unsigned count=rate/30;
        const auto start=now();
        int64_t cost=0;
        bool result=false;
        for(unsigned i=0;i<count;i++){
            if(i){
                auto due=frequency*i/rate;
                if(!valid()||!PaceBudget::canDraw(due,cost,frequency,rate,i)||
                   !PaceBudget::canDraw(until(start+due)-start,cost,frequency,rate,i)||!valid()){
                    skipped+=count-i;break;
                }
            }
            auto before=now();
            phase=EdgePan::phase(end,count,i);
            bool ok=draw((1000*i)/rate);
            // Restore only after the worker has consumed the intermediate sample.
            if(i+1<count)sync();
            phase=end;
            int64_t spent=now()-before;
            if(spent>cost)cost=spent;
            ++drawn;
            if(!i)result=ok;
            if(!ok){skipped+=count-i-1;break;}
        }
        return result;
    }
};
}
