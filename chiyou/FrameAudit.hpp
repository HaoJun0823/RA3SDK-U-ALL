// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "OrderCodec.hpp"
namespace cy {
struct FrameAudit {
    // Preserve wire capacity while reserving two words for evidence from the last completed turn.
    enum { header=4, samplePeriod=150 };
    uint32_t transcript=2166136261u;
    static uint32_t add(uint32_t h,uint32_t v){
        for(unsigned i=0;i<4;i++){h^=uint8_t(v>>(8*i));h*=16777619u;}
        return h;
    }
    bool readback(GameOrder* node,const uint32_t* ids,uint32_t number,unsigned seats=3){
        unsigned visited=0;
        uint32_t h=add(transcript,number);
        for(;node;node=node->next){
            if(++visited>2048)return false;
            if(!OrderBatch::eligible(node->op)||(node->player!=ids[0]&&node->player!=ids[1]&&(seats==2||node->player!=ids[2])))continue;
            if(node->count>node->capacity||node->count>OrderBatch::MaxArgs||(node->count&&!node->args))return false;
            h=add(add(add(h,node->player),node->op),node->count);
            for(unsigned i=0;i<node->count;i++){
                auto& a=node->args[i];
                unsigned w=OrderBatch::width(a.kind);
                if(!w)return false;
                h=add(h,a.kind);
                for(unsigned k=0;k<w;k++)h=add(h,a.kind==2?(a.xyz[0]&255u):a.xyz[k]);
            }
        }
        transcript=h;
        return true;
    }
    static uint32_t randomState(const uint32_t* state){
        uint32_t h=2166136261u;
        for(int i=0;i<6;i++)h=add(h,state[i]);
        return h;
    }
    enum Difference {Orders=1,Random=2};
    static unsigned differences(const uint32_t* a,const uint32_t* b){
        return (a[2]!=b[2]?unsigned(Orders):0u)|(a[3]!=b[3]?unsigned(Random):0u);
    }
};
}
