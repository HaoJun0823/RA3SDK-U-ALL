// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <d3d9.h>
namespace cy {
// Called only on the thread about to present, after EndScene. Never retain
// a surface across Present or Reset. Only aggregate statistics leave the GPU.
struct BackBufferProbe {
    struct Sample {
        unsigned width=0,height=0,bright=0,peak=0;
    };
    static HRESULT measure(IDirect3DDevice9* gpu,Sample& s){
        s={};
        IDirect3DSurface9 *back=nullptr,*tiny=nullptr,*ram=nullptr;
        D3DSURFACE_DESC desc{};
        D3DLOCKED_RECT lock{};
        constexpr unsigned w=32,h=18;
        HRESULT hr=gpu->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&back);
        if(SUCCEEDED(hr))hr=back->GetDesc(&desc);
        if(SUCCEEDED(hr)){
            s.width=desc.Width;s.height=desc.Height;
            if(desc.MultiSampleType!=D3DMULTISAMPLE_NONE||
               (desc.Format!=D3DFMT_X8R8G8B8&&desc.Format!=D3DFMT_A8R8G8B8))hr=D3DERR_NOTAVAILABLE;
        }
        if(SUCCEEDED(hr))hr=gpu->CreateRenderTarget(w,h,desc.Format,D3DMULTISAMPLE_NONE,0,FALSE,&tiny,nullptr);
        if(SUCCEEDED(hr))hr=gpu->StretchRect(back,nullptr,tiny,nullptr,D3DTEXF_POINT);
        if(SUCCEEDED(hr))hr=gpu->CreateOffscreenPlainSurface(w,h,desc.Format,D3DPOOL_SYSTEMMEM,&ram,nullptr);
        if(SUCCEEDED(hr))hr=gpu->GetRenderTargetData(tiny,ram);
        if(SUCCEEDED(hr))hr=ram->LockRect(&lock,nullptr,D3DLOCK_READONLY);
        if(SUCCEEDED(hr)){
            for(unsigned y=0;y<h;++y){
                auto row=static_cast<const unsigned char*>(lock.pBits)+y*lock.Pitch;
                for(unsigned x=0;x<w;++x){
                    auto p=row+4*x;
                    unsigned light=(p[0]*19+p[1]*183+p[2]*54)>>8;
                    if(light>8)++s.bright;
                    if(light>s.peak)s.peak=light;
                }
            }
            hr=ram->UnlockRect();
        }
        if(ram)ram->Release();
        if(tiny)tiny->Release();
        if(back)back->Release();
        return hr;
    }
};
}
