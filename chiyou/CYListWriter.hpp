// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "CYIpList.hpp"
// Caller owns the context. All callbacks are synchronous. Strings are borrowed.
struct CYListWriter {
    uint32_t size;
    void* context;
    int (__cdecl *begin)(void*,uint32_t);
    int (__cdecl *append)(void*,const char*,uint32_t);
    int (__cdecl *finish)(void*,uint32_t);
    void (__cdecl *cancel)(void*);
};
typedef int (__cdecl *CYVisitIPsFn)(const CYListWriter*);
