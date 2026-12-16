// SPDX-License-Identifier: GPL-3.0-only
#define CY_HOST_TEST
#include "Ep1Lobby.cpp"
#include <cassert>
#undef assert
#define assert(ex) do { if(!(ex)){fprintf(stderr,"FAIL line %d %s\n",__LINE__,#ex);exit(1);} } while(false)
extern "C" bool CYCheckVersion(){return true;}
struct Queue {
    cy::OrderList list{};
    cy::GameOrder nodes[4]{};
    unsigned used=0;
    cy::GameOrder* create(unsigned op){
        assert(used<4);auto& p=nodes[used++];p.op=op;p.capacity=5;p.args=p.inlineArgs;return &p;
    }
    cy::GameArg* appendArg(cy::GameOrder* p){assert(p->count<5);return &p->args[p->count++];}
    void enqueue(cy::GameOrder* p){
        p->owner=this;p->prev=list.tail;if(list.tail)list.tail->next=p;else list.head=p;list.tail=p;
    }
};
static cy::Lobby endpoints[3];
static void testFinalReadback(){
    auto& l=endpoints[0];
    l.ids[0]=0x58cfe135u;l.ids[1]=0xfa8b2d55u;l.ids[2]=0x6946918du;l.version=11;
    cy::Setup requested{};
    requested.rules={9,0xc9b1a53du,6,100,40000,0,1,0,0};
    requested.player[0]={3,-1,-1,3};
    requested.player[1]={5,-1,-1,0};
    requested.player[2]={9,-1,-1,6};
    assert(requested.valid());
    cy::Setup legacy{};legacy.rules=requested.rules;
    legacy.player[0]=requested.player[0];legacy.player[1]=requested.player[1];
    const unsigned seed=0x87D908CDu;
    auto expected=l.digest(requested,seed);
    assert(expected==0xf4d27a33u && l.digest(requested,0x7598ffafu)==0x759cd35fu);
    assert(l.digest(legacy,seed)!=expected);
    cy::Setup current{};current.rules=requested.rules;
    unsigned seen=0;
    assert(cy::readAllSeats(current,requested,77,[&](unsigned slot,cy::Choice& out){
        seen|=1u<<slot;out=requested.player[slot];return true;
    }));
    assert(seen==7&&l.digest(current,seed)==expected);
    current.player[2].team=2;
    assert(l.digest(current,seed)!=expected);
    assert(!cy::readAllSeats(current,requested,77,[](unsigned slot,cy::Choice&){return slot!=2;}));
    l.close();
    puts("PASS captured A/B/C setup, legacy omission reproduced, full readback matched and changed/missing C rejected");
}
int main(){
    testFinalReadback();
    setvbuf(stdout,nullptr,_IONBF,0);
    auto& a=endpoints[0];auto& b=endpoints[1];auto& c=endpoints[2];
    auto spin=[](int loops=15){
        for(int j=0;j<loops;j++){for(auto& e:endpoints)e.poll();Sleep(3);}
    };
    for(unsigned i=0;i<3;i++)assert(endpoints[i].open(cy::Lobby::address(i),41875,0,101+i));
    assert(a.create()&&!c.create()&&!b.create());spin();
    assert(c.names(true).size()==1&&c.join(0));spin();
    assert(c.joined&&a.member(2)==103&&!a.member(1));
    a.applied=true;a.toggleReady();assert(!a.localReady);
    assert(b.join(0));spin();
    for(auto& e:endpoints){
        assert(e.full()&&e.member(0)==101&&e.member(1)==102&&e.member(2)==103);e.applied=true;
        e.toggleReady();assert(!e.localReady);
    }
    cy::Setup st=a.setup;
    st.rules={9,255,4,30,20000,1,0,1,0};
    st.player[0]={3,0,1,2};
    assert(a.publish(st)&&!c.publish(st));spin();
    assert(!b.edit(0,{4,1,0,3})&&!c.edit(2,{4,1,1,4}));
    assert(b.edit(1,{4,1,0,3})&&c.edit(2,{5,2,2,4}));
    for(int i=0;i<12&&(!a.setup.player[1].faction||b.accepted[1]!=b.request||c.accepted[2]!=c.request);++i)spin();
    spin(80);
    assert(a.setup==b.setup&&a.setup==c.setup&&a.setup.player[1].faction==4&&a.setup.player[2].faction==5);
    assert(!c.edit(2,{5,2,2,3}));
    assert(b.chat.submit(b,L"Hello C")&&c.chat.submit(c,L"\u4e09\u4eba"));spin();
    for(auto& e:endpoints)assert(e.chat.history.size()==2&&e.chat.pending.empty());
    puts("PASS A host, C then B, 3 independent seats, map capacity, slots, collisions and chat");
    b.toggleReady();c.toggleReady();spin();a.toggleReady();spin(90);
    assert(a.deadline&&a.deadline==b.deadline&&a.deadline==c.deadline);
    c.toggleReady();spin(90);
    assert(!a.deadline&&!b.deadline&&!c.deadline);
    c.toggleReady();spin(90);
    assert(a.deadline&&a.deadline==b.deadline&&a.deadline==c.deadline);
    for(int i=0;i<600&&!(a.finished&&b.finished&&c.finished);i++)spin(4);
    NativeStart check[3];LoadGate gate[3];MatchLink match[3];LevelBarrier level[3];
    for(auto& e:endpoints){
        assert(e.finished&&e.round.seed==a.round.seed&&e.round.check==a.round.check);
        assert(check[e.role].submit(e,e.role,3,0,0,3,e.round.seed,e.round.check));
    }
    bool go[3]{};
    for(int j=0;j<250&&! (go[0]&&go[1]&&go[2]);j++){
        spin(1);
        for(auto& e:endpoints){
            unsigned i=e.role;
            check[i].consume(e);
            if(!go[i])go[i]=gate[i].pump(e,check[i],e.round.start+2600);
        }
    }
    for(auto& e:endpoints){
        auto i=e.role;
        cy::Setup recheck{};recheck.rules=e.setup.rules;
        assert(cy::readAllSeats(recheck,e.setup,77,[&](unsigned slot,cy::Choice& out){
            out=e.setup.player[slot];return e.member(slot)!=0;
        }));
        assert(e.digest(recheck,e.round.seed)==e.round.check);
        assert(go[i]&&gate[i].issued&&match[i].begin(e,GetTickCount64()));
        assert(match[i].publish(e,e.round.seed));
    }
    bool done[3]{};
    for(int j=0;j<300&&!(done[0]&&done[1]&&done[2]);j++){
        spin(1);
        for(auto& e:endpoints){
            auto i=e.role;match[i].poll(e,GetTickCount64());
            if(i==2&&j<15)continue;
            done[i]=level[i].step(e,match[i],GetTickCount64())==LevelBarrier::Ready;
        }
        if(j<15)assert(!done[0]&&!done[1]);
    }
    assert(done[0]&&done[1]&&done[2]);
    puts("PASS 3-way cancel, countdown, setup readback, launch, and delayed C map load");
    cy::FrameAudit audit[3];const uint32_t ids[]={2,3,4};
    for(unsigned f=1;f<=650;f++){
        Queue queues[3]{};cy::TurnQueue::Pair frames[3]{};
        for(auto& e:endpoints){
            auto i=e.role;auto& q=queues[i];
            if(f==1||f%10==0||f%7==i){
                auto p=q.create(0x200+i);p->player=ids[i];
                *q.appendArg(p)={4,{100+f,0,0}};q.enqueue(p);
            }
            cy::OrderBatch w{};w.write(f);w.write(ids[i]);w.write(audit[i].transcript);w.write(123);
            unsigned sent=0;assert(cy::Codec::collect(w,q.list.head,ids[i],sent,logEvent));
            assert(e.queueInput(f+3,f,w.words,w.length));
        }
        if(f==10){
            a.sendTurns(GetTickCount64());
            uint32_t discard[312];
            while(recv(c.sock,(char*)discard,sizeof(discard),0)>0){}
        }
        unsigned complete=0;
        for(int j=0;j<200&&complete!=7;j++){
            for(auto& e:endpoints){
                auto i=e.role;e.poll();if(complete&(1u<<i))continue;
                if(e.takeTurn(frames[i]))complete|=1u<<i;
            }
            if(complete!=7)Sleep(1);
        }
        assert(complete==7);
        for(auto& e:endpoints){
            unsigned i=e.role,n=0;auto& q=queues[i];
            assert(cy::Codec::mergePeers(q.list,i,frames[i],ids,4,q,n,logEvent));
            assert(audit[i].readback(q.list.head,ids,f));
            unsigned prev=0;
            for(auto p=q.list.head;p;p=p->next){assert(p->player>prev);prev=p->player;}
            assert(audit[i].transcript==audit[0].transcript);
        }
    }
    puts("PASS 650 frames, passive audit, lost datagram, and deterministic A-B-C order on all three queues");
    c.close();spin();assert(!a.inMatch&&!b.inMatch);
    for(auto& e:endpoints)e.close();
    for(unsigned i=0;i<3;i++)assert(endpoints[i].open(cy::Lobby::address(i),41875,0,201+i));
    assert(a.create());spin();assert(b.join(0));spin();assert(c.join(0));spin();
    b.close();spin(95);
    assert(a.hosting&&c.joined&&!c.member(1)&&c.member(2)==203);
    assert(b.open(cy::Lobby::address(1),41875,0,212));spin(80);assert(b.join(0));spin();
    assert(c.member(1)==212&&a.full()&&b.full());
    a.close();spin();assert(!b.joined&&!c.joined);
    b.close();c.close();puts("PASS B then C, B leaves and rejoins, host close reaches both clients");
}
