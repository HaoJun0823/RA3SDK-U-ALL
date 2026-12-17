// SPDX-License-Identifier: GPL-3.0-only
// A completed setup is owned by the match until the session ends. Do not
// treat unloading the APT page as leaving the game.
struct MatchLink {
    uint32_t nonce=0,stamp=0;
    bool active=false,localPublished=false,peerPublished=false;
    ULONGLONG startedAt=0;
    bool begin(cy::Lobby& link,ULONGLONG now){
        if(active||!link.finished||link.round.phase!=cy::Round::Agreed||!link.paired()||
           !link.serverId||link.turns.next!=2||link.turns.ack<2||!link.round.nonce)return false;
        active=true;startedAt=now;nonce=link.round.nonce;stamp=link.round.check;
        link.inMatch=true;
        return true;
    }
    bool publish(cy::Lobby& link,uint32_t engineSeed){
        if(!active||!link.finished||link.round.nonce!=nonce||link.round.seed!=engineSeed)return false;
        if(localPublished)return true;
        uint32_t record[]={0x4550314c,nonce,engineSeed,stamp,link.role};
        localPublished=link.queueInput(2,stamp,record,5);
        return localPublished;
    }
    enum Status{Waiting,Published,Alive,Lost,Invalid};
    Status poll(cy::Lobby& link,ULONGLONG now){
        if(!active||!link.finished||!link.serverId||link.round.nonce!=nonce||link.round.check!=stamp)return Lost;
        if(link.turns.stopped)return Invalid;
        if(peerPublished)return Alive;
        if(now-startedAt>120000)return Lost;
        if(!localPublished)return Waiting;
        cy::TurnQueue::Pair pair{};
        if(!link.takeTurn(pair))return link.turns.stopped?Invalid:Waiting;
        for(unsigned i=0;i<link.seats;++i){
            const auto& input=pair.players[i];
            uint32_t expected[]={0x4550314c,nonce,link.round.seed,stamp,i};
            if(input.frame!=2||input.previous!=stamp||input.count!=5||
               memcmp(input.words,expected,sizeof(expected)))return Invalid;
        }
        peerPublished=true;
        return Published;
    }
};
MatchLink matchLink{};
