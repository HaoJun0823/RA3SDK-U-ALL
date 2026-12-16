// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
struct CYIpEntry {
    uint32_t value;
    char label[32];
};
struct CYIpList {
    uint32_t count;
    uint32_t selected;
    uint32_t currentIP;
};
typedef int (__cdecl *CYReadIPsFn)(CYIpList*, CYIpEntry*, uint32_t);
