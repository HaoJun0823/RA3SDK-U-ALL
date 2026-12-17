// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "RoomState.hpp"
namespace cy {
struct Round {
    enum Phase {Idle,Agreed};
    uint32_t nonce=0,seed=0,check=0;
    ULONGLONG start=0;
    Phase phase=Idle;
};
struct TurnQueue {
    static constexpr unsigned depth=32,capacity=300;
    struct Input {uint32_t frame=0,count=0,previous=0,words[capacity]{};bool valid=false;};
    struct Pair {Input players[3];};
    Pair ring[depth]{};
    uint32_t next=0,ack=0,round=0;
    bool stopped=false;
    unsigned seats=3;
    void reset(uint32_t session,unsigned count=3){
        seats=count;
        for(auto& row:ring)row=Pair{};
        next=ack=0;round=session;stopped=false;
    }
    bool add(unsigned role,uint32_t frame,uint32_t checksum,const uint32_t* data,unsigned n){
        if(!round||stopped||role>=seats||frame<next||frame-next>=depth||n>capacity||(n&&!data))return false;
        auto& input=ring[frame%depth].players[role];
        if(input.valid){
            if(input.frame!=frame||input.previous!=checksum||input.count!=n||(n&&memcmp(input.words,data,n*4)))stopped=true;
            return !stopped;
        }
        input.frame=frame;input.previous=checksum;input.count=n;
        if(n)memcpy(input.words,data,n*4);
        input.valid=true;return true;
    }
    bool pop(Pair& out){
        if(stopped||!round)return false;
        const auto& row=ring[next%depth];
        for(unsigned i=0;i<seats;i++){
            auto& p=row.players[i];
            if(!p.valid||p.frame!=next)return false;
            if(p.previous!=row.players[0].previous){stopped=true;return false;}
        }
        out=row;++next;return true;
    }
    void trim(unsigned local){
        for(auto& row:ring)for(unsigned i=0;i<3;i++){
            auto& p=row.players[i];
            if(p.valid&&p.frame<next&&(i!=local||p.frame<ack))p={};
        }
    }
};
}
