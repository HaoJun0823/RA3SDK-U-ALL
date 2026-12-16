// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "CYListWriter.hpp"
#include <vector>
#include <string>
#include <utility>
namespace chiyou {
// Own all labels until the last write. No engine calls while capturing.
struct IPFields {
    std::vector<std::pair<std::string,uint32_t>> rows;
    uint32_t expected=0,selected=0;
    bool complete=false;
    static int __cdecl start(void* ctx,uint32_t count){
        auto& f=*static_cast<IPFields*>(ctx);
        f.rows.clear();f.expected=count;f.complete=false;
        return count>0;
    }
    static int __cdecl append(void* ctx,const char* name,uint32_t id){
        auto& f=*static_cast<IPFields*>(ctx);
        if(!name||!*name||f.rows.size()>=f.expected)return 0;
        f.rows.emplace_back(name,id);return 1;
    }
    static int __cdecl finish(void* ctx,uint32_t id){
        auto& f=*static_cast<IPFields*>(ctx);
        if(f.rows.size()!=f.expected||f.rows.empty()||f.rows.front().second!=0)return 0;
        for(auto& r:f.rows)if(r.second==id){f.selected=id;f.complete=true;return 1;}
        return 0;
    }
    static void __cdecl cancel(void* ctx){*static_cast<IPFields*>(ctx)=IPFields{};}
    int capture(CYVisitIPsFn visit){
        cancel(this);
        CYListWriter sink={sizeof(CYListWriter),this,start,append,finish,cancel};
        if(!visit)return -1;
        int status=visit(&sink);
        if(status||!complete){cancel(this);return status?status:-2;}
        return 0;
    }
    template<class Writer> bool emit(Writer& target)const{
        if(!complete)return false;
        auto labels=target.field("LABELS");
        auto values=target.field("VALUES");
        if(!labels||!values||labels==values)return false;
        for(auto& r:rows){
            target.text(labels,r.first.c_str());
            target.number(values,r.second);
        }
        target.select(values,selected);
        return true;
    }
};
}
