// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "OrderBatch.hpp"
namespace cy {
struct GameArg {uint32_t kind,xyz[3];};
struct GameOrder {
    GameOrder *next,*prev;
    void* owner;
    uint32_t op,player,count,capacity;
    GameArg* args;
    GameArg inlineArgs[5];
    uint32_t flags;
};
static_assert(sizeof(GameOrder)==0x74&&sizeof(GameArg)==16,"EP1 1.0 x86");
struct OrderList { GameOrder* head;GameOrder* tail; };
struct Codec {
    static bool collect(OrderBatch& batch,GameOrder* first,uint32_t self,unsigned& issued,
                        void (*log)(const char*,unsigned)){
        unsigned scanned=0;
        for(auto p=first;p;p=p->next){
            if(++scanned>2048)return false;
            if(!OrderBatch::eligible(p->op)||p->player!=self)continue;
            if(p->count>OrderBatch::MaxArgs||p->count>p->capacity||(p->count&&!p->args)){
                log("ORDER_ARG_COUNT",p->count);return false;
            }
            if(!batch.write((p->count<<16)|p->op))return false;
            for(unsigned i=0;i<p->count;i++){
                auto& a=p->args[i];
                unsigned w=OrderBatch::width(a.kind);
                if(!w){log("ORDER_UNSUPPORTED_OP",p->op);log("ORDER_ARG_UNSUPPORTED",a.kind);return false;}
                if(!batch.write(a.kind))return false;
                for(unsigned k=0;k<w;k++)
                    if(!batch.write(a.kind==2?uint32_t(a.xyz[0]&255):a.xyz[k]))return false;
            }
            log("ORDER_COLLECTED",p->op);issued++;
        }
        return true;
    }
    template<class Factory>
    static bool merge(OrderList& list,bool guest,const uint32_t* data,unsigned words,uint32_t sender,
                      Factory& game,unsigned& received,void (*log)(const char*,unsigned)){
        // Validate the whole wire batch before allocating any native node.
        if(!OrderBatch::visit(data,words,[](unsigned,unsigned,const uint32_t*){return true;}))return false;
        auto oldHead=list.head,oldTail=list.tail;
        if(bool(oldHead)!=bool(oldTail)||(oldTail&&oldTail->next)||(oldHead&&oldHead->prev))return false;
        bool ok=OrderBatch::visit(data,words,[&](unsigned op,unsigned n,const uint32_t* args){
            auto p=game.create(op);
            if(!p)return false;
            p->player=sender;
            for(unsigned j=0;j<n;++j){
                auto a=game.appendArg(p);
                if(!a)return false;
                *a={};a->kind=*args++;
                for(unsigned k=0;k<OrderBatch::width(a->kind);++k)a->xyz[k]=*args++;
            }
            game.enqueue(p);
            log("ORDER_RECEIVED",op);received++;
            return true;
        });
        if(ok&&guest&&oldHead&&oldTail!=list.tail){
            auto firstAdded=oldTail->next;
            if(!firstAdded||!list.tail)return false;
            oldTail->next=nullptr;firstAdded->prev=nullptr;
            list.tail->next=oldHead;oldHead->prev=list.tail;
            list.head=firstAdded;list.tail=oldTail;
        }
        return ok;
    }
    template<class Inputs,class Factory>
    static bool mergePeers(OrderList& list,unsigned role,const Inputs& row,const uint32_t* ids,
            unsigned header,Factory& game,unsigned& count,void (*log)(const char*,unsigned),unsigned seats=3){
        if(seats<2||seats>3||role>=seats)return false;
        for(unsigned i=0;i<seats;++i){
            const auto& side=row.players[i];
            if(side.count<header||side.count>OrderBatch::Limit||
               !OrderBatch::visit(side.words+header,side.count-header,[](unsigned,unsigned,const uint32_t*){return true;}))return false;
        }
        // Earlier slots are prepended in reverse, later slots appended in order.
        for(int i=int(role)-1;i>=0;--i){
            const auto& side=row.players[i];
            if(!merge(list,true,side.words+header,side.count-header,ids[i],game,count,log))return false;
        }
        for(unsigned i=role+1;i<seats;++i){
            const auto& side=row.players[i];
            if(!merge(list,false,side.words+header,side.count-header,ids[i],game,count,log))return false;
        }
        return true;
    }
};
}
