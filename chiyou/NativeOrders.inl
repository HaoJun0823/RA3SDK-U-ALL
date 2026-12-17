// SPDX-License-Identifier: GPL-3.0-only
// EA GameLogic::update consumes the post-translation list at 0x541b27.
// The engine owns both linked lists and all appended arguments.
using Orders=cy::OrderBatch;
using GameOrder=cy::GameOrder;
using GameArg=cy::GameArg;
struct NativeQueue {
    void* queue;
    GameOrder* create(unsigned op){
        GameOrder* p=nullptr;
        fn<void*(__thiscall*)(void*,GameOrder**,unsigned)>(0x657d10)(queue,&p,op);
        return p;
    }
    GameArg* appendArg(GameOrder* p){return fn<GameArg*(__thiscall*)(void*)>(0x64b990)(p);}
    void enqueue(GameOrder* p){fn<void(__thiscall*)(void*,GameOrder*)>(0x64bae0)(queue,p);}
};
struct OrderStream {
    uint32_t nonce=0,frame=0,roleId[3]={},received=0,issued=0;
    bool active=false;
    cy::FrameAudit audit{};
    unsigned seenDiff=0;
    uint32_t audited=0;
    void report(uint32_t number,const uint32_t* a,const uint32_t* b,bool sampled){
        auto diff=cy::FrameAudit::differences(a,b);
        bool fresh=(diff&~seenDiff)!=0;
        if(sampled||fresh){
            logEvent("AUDIT_FRAME",number);
            logEvent("AUDIT_QUEUE",a[2]);logEvent("AUDIT_RNG",a[3]);

            logEvent("AUDIT_DIFF",diff);
            if(diff){
                logEvent("AUDIT_PEER_QUEUE",b[2]);logEvent("AUDIT_PEER_RNG",b[3]);

            }
        }
        if(sampled)++audited;
        if(fresh)logEvent("FIRST_DIFFERENCE_FRAME",number);
        seenDiff|=diff;
    }
    void arm(){
        *this={};nonce=lobby.round.nonce;active=true;
    }
    void halt(const char* reason,uint32_t detail){
        logEvent("AUDIT_SAMPLES",audited);logEvent("AUDIT_SEEN_DIFF",seenDiff);
        logEvent(reason,detail);active=false;stopLobby();
    }
    void update(void* logic,void* queue){
        if(!active||!queue||!logic||!matchLink.active||!lobby.inMatch||!lobby.finished||
           nonce!=lobby.round.nonce||GetCurrentThreadId()!=matchThread)return;
        if(*fn<void**>(0xcf0808)!=logic||!*fn<void**>(0xcfb5dc)||
           *fn<void**>(0xcfb5dc)!=*fn<void**>(0xcfb5e0)||val(logic,0x148)!=2){
            halt("ORDER_GAME_EXIT",frame);return;
        }
        auto players=*fn<void**>(0xd009c4);
        auto local=players?ptr(players,0x28):nullptr;
        if(!local){halt("ORDER_PLAYER_MISSING",frame);return;}
        auto index=at<uint32_t>(local,0x20);
        auto number=at<uint32_t>(logic,0x50);
        unsigned role=lobby.role;
        if(!frame){logEvent("LOGIC_FIRST_FRAME",number);logEvent("LOGIC_PLAYER_ID",index);}
        Orders batch;
        bool sample=frame%cy::FrameAudit::samplePeriod==0;
        // Never invoke the native serializer from inside GameLogic::update.
        if(!frame)logEvent("PASSIVE_FRAME_AUDIT",role);
        uint32_t random=cy::FrameAudit::randomState(fn<const uint32_t*>(0xcc7990));
        batch.write(number);batch.write(index);
        batch.write(audit.transcript);batch.write(random);
        if(!cy::Codec::collect(batch,at<GameOrder*>(queue,0x24),index,issued,logEvent)){
            halt("ORDER_ENCODE_FAILED",number);return;
        }
        auto seq=frame+4;
        if(!lobby.queueInput(seq,matchLink.stamp^number,batch.words,batch.length)){
            halt("ORDER_QUEUE_FAILED",number);return;
        }
        cy::TurnQueue::Pair combined{};
        auto started=GetTickCount64();
        for(;;){
            lobby.poll();
            if(!lobby.inMatch||!lobby.serverId){halt("ORDER_PEER_GONE",number);return;}
            if(lobby.takeTurn(combined))break;
            if(lobby.turns.stopped){halt("ORDER_FRAME_MISMATCH",number);return;}
            if(GetTickCount64()-started>6000){halt("ORDER_WAIT_TIMEOUT",number);return;}
            Sleep(1);
        }
        lobby.sendTurns(GetTickCount64());
        unsigned playerCount=at<unsigned>(players,0x2c);
        for(unsigned i=0;i<lobby.seats;i++){
            const auto& p=combined.players[i];
            if(p.count<cy::FrameAudit::header||p.words[0]!=number||p.words[1]>=16||
               p.words[1]>=playerCount||!fn<void*(__thiscall*)(void*,unsigned)>(0x8869b0)(players,p.words[1])){
                halt("ORDER_BAD_IDENTITY",i);return;
            }
            if(!frame){roleId[i]=p.words[1];logEvent("LOGIC_SLOT_ID",roleId[i]);}
            if(roleId[i]!=p.words[1]){halt("ORDER_PLAYER_CHANGED",i);return;}
            for(unsigned j=0;j<i;j++)if(roleId[i]==roleId[j]){halt("ORDER_DUPLICATE_ID",i);return;}
            if(i!=role)report(number,batch.words,p.words,sample&&i==(role+1)%lobby.seats);
        }
        if(seenDiff&cy::FrameAudit::Orders){halt("ORDER_HISTORY_MISMATCH",number);return;}
        NativeQueue game{queue};
        if(!cy::Codec::mergePeers(at<cy::OrderList>(queue,0x24),role,combined,roleId,
                                   cy::FrameAudit::header,game,received,logEvent,lobby.seats)){
            halt("ORDER_DECODE_FAILED",number);return;
        }
        if(!audit.readback(at<GameOrder*>(queue,0x24),roleId,number,lobby.seats)){
            halt("ORDER_READBACK_FAILED",number);return;
        }
        if(!(frame++%150)){
            logEvent("LOGIC_PAIRED_FRAME",number);
            logEvent("LOGIC_LOCAL_ORDERS",issued);logEvent("LOGIC_REMOTE_ORDERS",received);
        }
    }
} orderStream;
void** gameQueue=nullptr;
void __cdecl beforeOrders(void* logic){
    orderStream.update(logic,*gameQueue);
}
__declspec(naked) void fetchOrderQueue(){
    __asm {
        pushfd
        pushad
        push edi
        call beforeOrders
        add esp,4
        popad
        popfd
        mov ecx,gameQueue
        mov ecx,[ecx]
        ret
    }
}
bool bindOrders(){
    auto site=fn<unsigned char*>(0x541b27);
    gameQueue=fn<void**>(0xcfab4c);
    if(site[0]!=0x8b||site[1]!=0x0d||memcmp(site+2,&gameQueue,4)||site[6]!=0x8b||site[7]!=0x71||site[8]!=0x24)return false;
    DWORD old=0,tmp=0;
    if(!VirtualProtect(site,6,PAGE_EXECUTE_READWRITE,&old))return false;
    int32_t offset=int32_t(uintptr_t(fetchOrderQueue)-uintptr_t(site+5));
    site[0]=0xe8;memcpy(site+1,&offset,4);site[5]=0x90;
    FlushInstructionCache(GetCurrentProcess(),site,6);
    if(!VirtualProtect(site,6,old,&tmp))logEvent("LOGIC_PROTECT_ERROR",GetLastError());
    return true;
}
