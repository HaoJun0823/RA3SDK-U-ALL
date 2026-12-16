// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "AptIPFields.hpp"
#include <cstring>
namespace chiyou {
struct AptValue {
    uint32_t type;
    union { uint32_t number; char text[1024]; };
};
static_assert(sizeof(AptValue)==0x404,"EP1 list stride");
struct AptWriter {
    using Field=void* (__thiscall*)(void*,const char*);
    using Put=void (__thiscall*)(void*,const AptValue*);
    void* result;
    Field create;
    Put append;
    Put choose;
    void* field(const char* name){return create(result,name);}
    void text(void* dst,const char* label){
        AptValue v={};
        v.type=3;
        memcpy(v.text,label,strlen(label)+1);
        append(dst,&v);
    }
    void number(void* dst,uint32_t n){
        AptValue v={};v.type=1;v.number=n;append(dst,&v);
    }
    void select(void* dst,uint32_t n){
        AptValue v={};v.type=1;v.number=n;choose(dst,&v);
    }
    bool write(const IPFields& snapshot){
        if(!result||!create||!append||!choose||!snapshot.complete)return false;
        for(const auto& row:snapshot.rows)
            if(row.first.size()>=1024||row.first.find('\0')!=std::string::npos)return false;
        return snapshot.emit(*this);
    }
};
}
