// SPDX-License-Identifier: GPL-3.0-only
// Frame 0 contains EP1 readback. Frame 1 confirms all peers accepted it.
// This transition is distinct from an in-game simulation turn.
struct LoadGate {
    uint32_t nonce=0;
    bool queued=false,paired=false,issued=false,failed=false;
    ULONGLONG fireAt=0;
    bool pump(cy::Lobby& peer,const NativeStart& check,ULONGLONG now){
        if(!peer.finished||!peer.paired()||!peer.serverId||!peer.localReady||!peer.remoteReady||
           !peer.applied||check.failed||!check.accepted||check.nonce!=peer.round.nonce||
           !peer.round.nonce||peer.round.phase!=cy::Round::Agreed||peer.turns.stopped){
            return false;
        }
        if(nonce!=peer.round.nonce){*this=LoadGate{};nonce=peer.round.nonce;fireAt=peer.round.start+2500;}
        if(issued||failed)return false;
        if(now>fireAt+1500){failed=true;return false;}
        uint32_t words[]={0x4C4F4144,nonce,peer.version,peer.round.check,peer.round.seed};
        if(!queued)queued=peer.queueInput(1,peer.round.check,words,5);
        if(queued&&!paired){
            cy::TurnQueue::Pair pair{};
            if(!peer.takeTurn(pair))return false;
            for(unsigned i=0;i<peer.seats;++i){
                auto& side=pair.players[i];
                if(side.frame!=1||side.previous!=peer.round.check||side.count!=5||
                    memcmp(side.words,words,sizeof(words))){failed=true;return false;}
            }
            paired=true;
            peer.sendTurns(now);
        }
        if(!paired||peer.turns.ack<2||now<fireAt)return false;
        issued=true;return true;
    }
};
LoadGate loadGate{};
