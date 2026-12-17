// SPDX-License-Identifier: GPL-3.0-only
// Draw additional samples inside a normal EP1 client tick. Never call GameLogic here.
struct FramePace : cy::SampleClock {
    unsigned fps=30,draws=0,ticks=0,skips=0,firstFrame=0;
    int64_t report=0;
    unsigned char* engine=nullptr;
    bool enabled=false,drawing=false;
    void record(unsigned frame){
        auto at=now();
        if(!report||frame<firstFrame){
            report=at;firstFrame=frame;draws=ticks=skips=0;return;
        }
        if(at-report<frequency*3)return;
        char line[112];
        sprintf_s(line,"PACE target=%u ms=%u draws=%u ticks=%u logic=%u skipped=%u",fps,
            unsigned((at-report)*1000/frequency),draws,ticks,frame-firstFrame,skips);
        logEvent(line);
        report=at;firstFrame=frame;draws=ticks=skips=0;
    }
} framePace;

void __fastcall updateDisplayEngine(unsigned char* engine,void*){
    auto prior=framePace.engine;
    framePace.engine=engine;
    displayAddr<Component>(0x64e020)(engine);
    framePace.engine=prior;
}

bool __fastcall drawSamples(void* display,void*,unsigned time,unsigned flags){
    using Draw=bool(__thiscall*)(void*,unsigned,unsigned);
    auto draw=displayAddr<Draw>(0x6485e0);
    auto& p=framePace;
    auto engine=p.engine;
    if(!p.enabled||p.drawing||!engine||!windowPan.ready||!WindowPan::active(windowPan.hwnd)||
        !windowPan.playing()||*reinterpret_cast<void**>(engine)!=displayAddr<void*>(0xbfea30)||
        *displayAddr<void**>(0xcf3264)!=display||flags){
        p.report=0;
        return draw(display,time,flags);
    }
    auto logic=*displayAddr<unsigned char**>(0xcf0808);
    auto stage=*reinterpret_cast<unsigned*>(engine+0x58);
    auto& phase=*reinterpret_cast<float*>(engine+0x60);
    float end=phase;
    if((stage!=3&&stage!=6)||end!=float(stage)/6||logic[0x170]||
       *reinterpret_cast<unsigned*>(logic+0x15c)){
        p.report=0;
        return draw(display,time,flags);
    }
    p.drawing=true;
    unsigned frame=*reinterpret_cast<unsigned*>(logic+0x50);
    p.record(frame);
    ++p.ticks;
    const LONG errors=presentCounter.errors;
    bool result=p.run(p.fps,phase,p.draws,p.skips,
        [&](unsigned offset){return draw(display,time+offset,flags);},
        [&](){
            return errors==presentCounter.errors&&WindowPan::active(windowPan.hwnd)&&
                *displayAddr<void**>(0xcf3264)==display&&*displayAddr<void**>(0xcf0808)==logic&&
                *reinterpret_cast<unsigned*>(logic+0x50)==frame;
        },
        [](){
            if(*displayAddr<unsigned char*>(0xcf8eec)){
                using Wait=void(__cdecl*)();
                displayAddr<Wait>(0x4df0a0)();
            }
        });
    p.drawing=false;
    return result;
}
void startFramePace(){
    unsigned fps=displayOption(L"CY_FPS",L"120")?120:displayOption(L"CY_FPS",L"60")?60:30;
    if(fps==30)return;
    framePace.open();
    const DisplayCall update{0x546994,"\xe8\x87\x76\x10\x00",5,uintptr_t(updateDisplayEngine)};
    const DisplayCall draw{0x64a5a9,"\xe8\x32\xe0\xff\xff",5,uintptr_t(drawSamples)};
    if(displayStats.installed&&
        !memcmp(displayAddr<void*>(0x670ce5),"\xe8\xb6\xe3\xe6\xff",5)&&
        framePace.frequency>0&&update.matches()&&draw.matches()&&
        *displayAddr<unsigned*>(0xcc7160)==15&&*displayAddr<unsigned*>(0xcc7164)==30&&
        update.install()&&draw.install()){
        framePace.fps=fps;
        framePace.enabled=true;
    }
    if(!framePace.enabled)framePace.close();
    logEvent("PACE_TARGET",framePace.fps);
}
