// SPDX-License-Identifier: GPL-3.0-only
// Reserve turn 3 for the end of the engine's level-loading pass.
// The previous turn only confirmed that both skirmish requests were received.
struct LevelBarrier {
    enum State {Pending,Ready,Invalid,Timeout,Disconnected};
    bool local=false,remote=false;
    uint32_t nonce=0;
    ULONGLONG start=0;
    State step(cy::Lobby& link,const MatchLink& match,ULONGLONG now){
        if(!match.active||!link.inMatch||!link.finished||!link.serverId||
           !link.paired()||match.nonce!=link.round.nonce||match.stamp!=link.round.check)return Disconnected;
        if(!nonce){nonce=match.nonce;start=now;}
        if(nonce!=match.nonce||link.turns.stopped)return Invalid;
        if(!match.localPublished||!match.peerPublished)return now-start>30000?Timeout:Pending;
        if(!local){
            uint32_t request[]={0x4d415031,nonce,link.setup.rules.identity,match.stamp,link.round.seed,link.role};
            if(!link.queueInput(3,match.stamp,request,6))return Invalid;
            local=true;
        }
        if(!remote){
            cy::TurnQueue::Pair row{};
            if(link.takeTurn(row)){
                for(unsigned i=0;i<link.seats;i++){
                    const auto& input=row.players[i];
                    uint32_t expected[]={0x4d415031,nonce,link.setup.rules.identity,match.stamp,link.round.seed,i};
                    if(input.frame!=3||input.previous!=match.stamp||input.count!=6||
                       memcmp(input.words,expected,sizeof(expected)))return Invalid;
                }
                remote=true;
                link.sendTurns(now);
            }
        }
        if(link.turns.stopped)return Invalid;
        if(remote&&link.turns.ack>=4)return Ready;
        return now-start>30000?Timeout:Pending;
    }
};
LevelBarrier levelBarrier{};
