// SPDX-License-Identifier: GPL-3.0-only
// First transport record carries what EP1 read back from the live setup.
// Both ends must see the configured human participants, with complementary local slots.
struct NativeStart {
    uint32_t nonce=0;
    bool submitted=false,accepted=false,failed=false;
    bool submit(cy::Lobby& peer,unsigned local,unsigned humans,unsigned observers,
                unsigned computers,unsigned ready,uint32_t seed,uint32_t digest){
        if(!peer.finished||peer.round.phase!=cy::Round::Agreed||!peer.round.nonce)return false;
        if(nonce!=peer.round.nonce){*this=NativeStart{};nonce=peer.round.nonce;}
        if(failed)return false;
        if(local!=peer.role||humans!=peer.seats||observers||computers||ready!=peer.seats||
           digest!=peer.round.check||seed!=peer.round.seed){
            failed=true;return false;
        }
        if(submitted)return true;
        uint32_t words[]={0x45503137,local,humans,ready,seed,digest};
        submitted=peer.queueInput(0,digest,words,6);
        return submitted;
    }
    bool consume(cy::Lobby& peer){
        if(!peer.finished||!submitted||failed||accepted||nonce!=peer.round.nonce)return false;
        cy::TurnQueue::Pair row{};
        if(!peer.takeTurn(row)){
            if(peer.turns.stopped)failed=true;
            return false;
        }
        for(unsigned role=0;role<peer.seats;++role){
            const auto& side=row.players[role];
            uint32_t expected[]={0x45503137,role,peer.seats,peer.seats,peer.round.seed,peer.round.check};
            if(side.frame!=0||side.count!=6||side.previous!=peer.round.check||memcmp(side.words,expected,sizeof(expected))){
                failed=true;return false;
            }
        }
        accepted=true;return true;
    }
};
NativeStart nativeStart{};
