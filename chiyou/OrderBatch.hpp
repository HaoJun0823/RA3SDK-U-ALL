// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
#include <cstring>
namespace cy {
// Compact representation of value arguments in a game logic message.
// Exclude engine pointers and object ownership links from the wire format.
struct OrderBatch {
    static constexpr unsigned Limit=300,MaxArgs=144;
    uint32_t words[Limit]{};
    unsigned length=0;
    static bool eligible(uint32_t op){
        return op>0x1f4&&op<0x513&&op!=0x221&&op!=0x237;
    }
    static unsigned width(uint32_t tag){
        switch(tag){
        case 0: case 1: case 2: case 4: case 5: case 8:return 1;
        case 3:return 2;
        case 7:return 3;
        default:return 0;
        }
    }
    bool write(uint32_t n){
        if(length>=Limit)return false;
        words[length++]=n;return true;
    }
    template<class Visitor>
    static bool visit(const uint32_t* packet,unsigned count,Visitor&& visitOrder){
        if(count>Limit||(!packet&&count))return false;
        unsigned i=0;
        while(i<count){
            uint32_t head=packet[i++];
            uint32_t op=head&0xffffu,n=head>>16;
            if(!eligible(op)||n>MaxArgs)return false;
            unsigned start=i;
            for(uint32_t j=0;j<n;j++){
                if(i>=count)return false;
                uint32_t tag=packet[i++];
                unsigned w=width(tag);
                if(!w||w>count-i)return false;
                if(tag==2&&packet[i]>1)return false;
                if(tag==1||tag==7)for(unsigned f=0;f<w;f++)
                    if((packet[i+f]&0x7f800000)==0x7f800000)return false;
                i+=w;
            }
            if(!visitOrder(op,n,packet+start))return false;
        }
        return true;
    }
};
}
