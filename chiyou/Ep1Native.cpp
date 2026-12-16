// SPDX-License-Identifier: GPL-3.0-only
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "Ep1Writer.hpp"
extern "C" int __cdecl CYEmitIPs(chiyou::AptWriter*);
static bool verifiedHost(){
    wchar_t file[MAX_PATH]={};
    DWORD n=GetModuleFileNameW(nullptr,file,MAX_PATH);
    if(!n||n>=MAX_PATH||!wcsrchr(file,L'\\')||_wcsicmp(wcsrchr(file,L'\\')+1,L"ra3ep1_1.0.game"))return false;
    HANDLE h=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    BCRYPT_ALG_HANDLE alg=nullptr;
    BCRYPT_HASH_HANDLE hash=nullptr;
    unsigned char buffer[16384],digest[32]={};
    const unsigned char expected[]={0xab,0xa6,0xa8,0x82,0x5a,0x74,0x4a,0x78,0x48,0x78,0x37,0xd7,0x8a,0xd5,0x99,0x29,0x62,0x25,0x7c,0xe6,0x84,0x04,0xf6,0x39,0xd6,0x00,0xf1,0x1d,0xee,0xa2,0x58,0x0b};
    const unsigned char a[]={0x13,0x25,0x18,0xf8,0xdf,0xae,0xce,0x9f,0x60,0x21,0xe6,0x6e,0x29,0x40,0x19,0xa6,0xd7,0x8f,0x33,0x4e,0x77,0xc9,0x16,0x66,0xa4,0xb2,0xf6,0xfb,0xe2,0x42,0x71,0xd1};
    const unsigned char b[]={0x96,0x67,0xab,0xdb,0xf3,0x4c,0xe0,0x8,0x9e,0x53,0x52,0x3a,0x58,0x95,0x3d,0x82,0xc9,0xee,0x31,0x16,0x64,0xe4,0x9a,0xd6,0x3,0xa6,0xd8,0x94,0x14,0x86,0xa8,0xaf};
    const unsigned char c[]={0x8b,0x06,0x9c,0x0d,0x8a,0x50,0x78,0x4f,0xa9,0x78,0xcf,0x4a,0xde,0x6f,0x25,0xc0,0xed,0x5f,0xef,0xdd,0x64,0xfc,0x0d,0x17,0xfe,0x93,0x74,0xbf,0xe6,0xab,0x7b,0xf3};
    wchar_t slot[4]={};
    DWORD countSlot=GetEnvironmentVariableW(L"CY_EP1_PAIR",slot,4);
    const unsigned char* match=countSlot==1 && slot[0]=='A'?a:countSlot==1 && slot[0]=='B'?b:countSlot==1 && slot[0]=='C'?c:expected;
    bool ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0 &&
        BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0;
    while(ok){
        DWORD count=0;
        if(!ReadFile(h,buffer,sizeof(buffer),&count,nullptr)){ok=false;break;}
        if(!count)break;
        ok=BCryptHashData(hash,buffer,count,0)>=0;
    }
    ok=ok&&BCryptFinishHash(hash,digest,sizeof(digest),0)>=0&&!memcmp(digest,match,32);
    if(hash)BCryptDestroyHash(hash);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    CloseHandle(h);
    return ok;
}
// The caller supplies the live APT result after normal query initialization.
extern "C" int __cdecl CYWriteEP1IPs(void* result){
    static_assert(sizeof(void*)==4,"EP1 x86");
    if(!result)return -1;
    static const bool verified=verifiedHost();
    if(!verified)return -10;
    auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    using W=chiyou::AptWriter;
    W writer{result,reinterpret_cast<W::Field>(base+0x64c610),
        reinterpret_cast<W::Put>(base+0x648130),reinterpret_cast<W::Put>(base+0x628700)};
    return CYEmitIPs(&writer);
}

extern "C" bool CYCheckVersion(){static const bool ok=verifiedHost();return ok;}
