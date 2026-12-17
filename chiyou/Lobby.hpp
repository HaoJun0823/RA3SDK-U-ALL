// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <algorithm>
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include "Match.hpp"
#include "RoomChat.hpp"
#pragma comment(lib,"ws2_32.lib")
namespace cy {
// Fixed roster for two or three endpoints. A controls the snapshot. B and C own their
// respective slots. In-game input and acks go directly to both other peers.
struct Lobby {
    enum {Games=1,Players=2,Connected=4,Lost=8,Changed=16,Left=32,HostLeft=64,Countdown=128,Cancelled=256,Complete=512,Settings=1024,Agreed=2048,Dropped=4096,Diverged=8192};
    static constexpr uint32_t magic=0x43594c50;
    SOCKET sock=INVALID_SOCKET;
    bool started=false,hosting=false,joined=false,pending=false,applied=false,inMatch=false,finished=false;
    unsigned seats=3;
    uint32_t endpoints[3]{};
    unsigned mask()const{return (1u<<seats)-1;}
    bool enoughPlaces()const{return setup.rules.places>=int(seats);}
    unsigned role=0,dirty=0,seconds=0;
    uint32_t id=0,ids[3]{},seen[3]{},localAddress=0,version=0,serial=0,tx=0,rx[3]{},accepted[3]{},request=0;
    uint32_t serverId=0,readyBits=0,peerAck[3]{},chatAck[3]{},chatRx[3]{};
    ULONGLONG heard[3]{},lastSend=0,joinTime=0,lastTurn=0,deadline=0;
    bool localReady=false,remoteReady=false,advertised=false;
    sockaddr_in target{};
    std::vector<unsigned> peers;
    Round round{};
    Setup setup{};
    Choice desired{};
    RoomChat chat{};
    uint32_t lobbyMembers[3]{},lobbyRx[3]{},lobbyAck[3]{};
    bool haveAudience()const{
        if(ready()){
            for(unsigned i=0;i<seats;i++)if(i!=role&&lobbyMembers[i])return true;
            return false;
        }
        return (hosting||joined)&&serverId;
    }
    uint32_t chatTarget(unsigned i)const{
        return ready()?lobbyMembers[i]:ids[i];
    }
    void enterRoomChat(){
        chat.reset();
        for(auto& x:chatRx)x=0;
        for(auto& x:chatAck)x=0;
    }
    TurnQueue turns{};
    bool (*allowed)(const Choice&)=nullptr;
    static uint32_t address(unsigned slot){return 0x7f000001u+slot;}
    bool paired()const{return sock!=INVALID_SOCKET;}
    uint32_t member(int i)const{return unsigned(i)<3?ids[i]:0;}
    bool isReady(int i)const{return member(i)&&(readyBits&(1u<<i));}
    bool full()const{return ids[0]&&ids[1]&&(seats==2||ids[2]);}
    bool ready()const{return paired()&&!hosting&&!joined&&!pending;}
    void flags(){
        serverId=hosting?(ids[1]?ids[1]:ids[2]):ids[0];
        localReady=isReady(role);
        remoteReady=full()&&((readyBits|(1u<<role))==mask());
    }
    bool colorFree(int n,int color)const{
        for(int i=0;i<3;++i)if(i!=n&&member(i)&&setup.player[i].color==color)return false;
        return true;
    }
    uint32_t digest(const Setup& data,uint32_t seed)const{
        uint32_t v[26]={ids[0],ids[1],ids[2],version,seed};
        data.rules.encode(v+5);v[5]=0;
        for(unsigned i=0;i<3;i++)data.player[i].encode(v+14+4*i);
        uint32_t h=2166136261u;
        for(auto x:v)for(int n=0;n<4;n++)h=(h^((x>>(8*n))&255u))*16777619u;
        return h;
    }
    void resetRound(){
        if(deadline)dirty|=Cancelled;
        deadline=seconds=0;finished=inMatch=false;round={};lastTurn=0;
        for(auto& a:peerAck)a=0;
        turns.reset(0);
    }
    void invalidate(){
        readyBits=0;flags();resetRound();dirty|=Players|Settings;lastSend=0;
    }
    void changedRoster(unsigned i,uint32_t token){
        ids[i]=token;setup.player[i]={};accepted[i]=rx[i]=chatRx[i]=0;
        chatAck[i]=chat.sent;chat.retry=0;
        ++version;invalidate();dirty|=Changed|Games;
    }
    bool publish(const Setup& next){
        if(!hosting||inMatch||!next.valid())return false;
        for(auto& c:next.player)if(allowed&&!allowed(c))return false;
        if(!(next==setup)){setup=next;++version;invalidate();}
        return true;
    }
    bool edit(int i,const Choice& value){
        if(i!=int(role)||member(i)!=id||!version||inMatch||!value.valid(setup.rules.places)||(allowed&&!allowed(value)))return false;
        auto next=setup;next.player[i]=value;
        if(!next.valid())return false;
        if(hosting)return publish(next);
        if(!joined)return false;
        desired=value;++request;readyBits&=~(1u<<role);flags();lastSend=0;return true;
    }
    void toggleReady(){
        if(!applied||!full()||inMatch||!enoughPlaces()||!version||request!=accepted[role])return;
        readyBits^=1u<<role;flags();lastSend=0;
        if(!localReady)resetRound();
        dirty|=Players;transmit();
    }
    bool open(uint32_t ip,unsigned port,uint32_t,uint32_t token,unsigned count=3,const uint32_t* hosts=nullptr){
        close();
        if(ip<address(0)||ip>address(2)||!token||port==0||port>65535)return false;
        if((count!=2&&count!=3)||ip-address(0)>=count)return false;
        seats=count;
        for(unsigned i=0;i<seats;i++){
            endpoints[i]=hosts?hosts[i]:address(i);
            if(!endpoints[i])return false;
            for(unsigned j=0;j<i;j++)if(endpoints[j]==endpoints[i])return false;
        }
        WSADATA ws{};if(WSAStartup(MAKEWORD(2,2),&ws))return false;
        started=true;role=ip-address(0);localAddress=ip;id=token;
        sock=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
        target.sin_family=AF_INET;target.sin_port=htons(u_short(port));target.sin_addr.s_addr=htonl(endpoints[role]);
        u_long nb=1;
        if(sock==INVALID_SOCKET||ioctlsocket(sock,FIONBIO,&nb)||bind(sock,(sockaddr*)&target,sizeof(target))){close();return false;}
        return true;
    }
    void sendTo(unsigned to,const uint32_t* words,unsigned n){
        if(sock==INVALID_SOCKET||to>=seats||to==role||n>310)return;
        uint32_t wire[310];for(unsigned i=0;i<n;++i)wire[i]=htonl(i?words[i]:magic+seats);
        sockaddr_in dst=target;dst.sin_addr.s_addr=htonl(endpoints[to]);
        sendto(sock,(char*)wire,int(n*4),0,(sockaddr*)&dst,sizeof(dst));
    }
    void simple(unsigned to,unsigned op,uint32_t dest){
        uint32_t m[]={magic,op,id,dest};sendTo(to,m,4);
    }
    void close(){
        if(sock!=INVALID_SOCKET){
            for(unsigned i=0;i<seats;i++)if(i!=role&&ids[i])for(int j=0;j<3;j++)simple(i,'X',ids[i]);
            closesocket(sock);
        }
        if(started)WSACleanup();
        auto cb=allowed;*this=Lobby{};allowed=cb;
    }
    bool create(){
        if(!ready()||role)return false;
        enterRoomChat();hosting=true;version=1;ids[0]=id;lastSend=0;transmit();return true;
    }
    std::vector<std::string> names(bool rooms){
        std::vector<std::string> out;
        if(rooms){if(role&&advertised&&seen[0])out.emplace_back("EP1 LAN - A");return out;}
        for(unsigned i=0;i<3;i++)if(role==i||seen[i])out.emplace_back(i==0?"Host A":i==1?"Player B":"Player C");
        return out;
    }
    bool join(unsigned i){
        if(i||!ready()||!role||!advertised||!seen[0])return false;
        enterRoomChat();ids[0]=seen[0];pending=true;joinTime=GetTickCount64();lastSend=0;simple(0,'J',ids[0]);return true;
    }
    // Monotonic clock epochs differ on separate PCs. Only send a duration.
    uint32_t remaining(ULONGLONG now)const{
        return deadline>now?uint32_t(deadline-now):0;
    }
    void transmit(){
        if(!paired()||inMatch)return;
        if(hosting){
            for(unsigned i=1;i<seats;i++){
                if(!ids[i]){simple(i,'H',0);continue;}
                uint32_t m[40]={magic,'S',id,ids[i],++tx,version,ids[1],ids[2],readyBits,
                    accepted[i],round.nonce,round.seed,round.check,0,remaining(GetTickCount64())};
                setup.rules.encode(m+15);
                for(unsigned j=0;j<3;j++)setup.player[j].encode(m+24+j*4);
                sendTo(i,m,36);
            }
        }else if(joined){
            uint32_t m[12]={magic,'C',id,ids[0],++tx,version,request,localReady?1u:0u};
            desired.encode(m+8);sendTo(0,m,12);
        }else if(pending)simple(0,'J',ids[0]);
    }
    void chatPump(ULONGLONG now){
        if(chat.pending.empty()||inMatch||pending||chat.retry>now)return;
        auto ack=ready()?lobbyAck:chatAck;
        bool all=true;
        for(unsigned i=0;i<seats;i++)if(i!=role&&chatTarget(i)&&ack[i]<chat.sent+1){
            all=false;auto& s=chat.pending.front();
            uint32_t w[166]={magic,ready()?uint32_t('L'):uint32_t('M'),id,chatTarget(i),chat.sent+1,uint32_t(s.size())};
            for(unsigned j=0;j<s.size();j++)w[6+j]=s[j];
            sendTo(i,w,6+w[5]);
        }
        if(all){chat.pending.pop_front();++chat.sent;chat.retry=0;}
        else chat.retry=now+350;
    }
    void chatPacket(unsigned i,uint32_t* m,unsigned n){
        if(pending||inMatch||!chatTarget(i)||chatTarget(i)!=m[2])return;
        auto rxChannel=ready()?lobbyRx:chatRx;
        auto ackChannel=ready()?lobbyAck:chatAck;
        const unsigned ackOp=ready()?'Z':'Y';
        if(n==5&&m[1]==ackOp&&m[4]==chat.sent+1&&!chat.pending.empty()){ackChannel[i]=m[4];chat.retry=0;return;}
        if(n<7||m[1]!=unsigned(ready()?'L':'M')||!m[4]||m[5]>160||n!=6+m[5])return;
        std::wstring s;
        for(unsigned k=6;k<n;k++){if(m[k]>65535)return;s.push_back(wchar_t(m[k]));}
        if(!RoomChat::valid(s))return;
        uint32_t a[]={magic,ackOp,id,chatTarget(i),m[4]};sendTo(i,a,5);
        if(m[4]<=rxChannel[i])return;
        rxChannel[i]=m[4];chat.add(chatTarget(i),s,i);++chat.received;
    }
    void snapshot(uint32_t* m,ULONGLONG now){
        if((!joined&&!pending)||m[2]!=ids[0]||m[4]<=rx[0]||!m[5]||m[5]<version||
           m[5+role]!=id||m[8]>mask()||(seats==2&&m[7])||m[9]>request||m[9]<accepted[role])return;
        Setup next{Rules::read(m+15),{Choice::read(m+24),Choice::read(m+28),Choice::read(m+32)}};
        if(!next.valid())return;
        for(auto& c:next.player)if(allowed&&!allowed(c))return;
        bool first=!joined,change=version!=m[5],map=setup.rules.identity!=next.rules.identity;
        if(!change&&!(next==setup))return;
        rx[0]=m[4];heard[0]=now;
        if(first){joined=true;pending=false;dirty|=Connected|Changed|Players;}
        if(change){
            resetRound();readyBits=0;version=m[5];setup=next;dirty|=Players|Settings;
            for(unsigned i=1;i<3;i++)if(ids[i]!=m[5+i]){
                ids[i]=m[5+i];chatRx[i]=0;chatAck[i]=chat.sent;heard[i]=now;
            }
        }
        if(change||accepted[role]!=m[9]){
            accepted[role]=m[9];if(request==m[9])desired=setup.player[role];
            else if(map)desired.spot=-1;
            dirty|=Settings;lastSend=0;
        }
        uint32_t nextReady=(m[8]&~(1u<<role))|(readyBits&(1u<<role));
        if(nextReady!=readyBits)dirty|=Players;
        readyBits=nextReady;flags();
        if(!m[10]){if(round.nonce&&!inMatch)resetRound();return;}
        if(!full()||readyBits!=mask()||m[8]!=mask()||!applied||m[12]!=digest(setup,m[11]))return;
        if(m[13]||!m[14]||m[14]>5000)return;
        ULONGLONG end=now+m[14];
        if(m[10]>serial&&end>now&&end-now<=5100){
            resetRound();serial=m[10];deadline=end;round={serial,m[11],m[12],end,Round::Agreed};dirty|=Agreed;
        }
    }
    void client(unsigned i,uint32_t* m,ULONGLONG now){
        if(!hosting||m[4]<=rx[i]||m[7]>1||m[5]!=version||m[6]<accepted[i])return;
        rx[i]=m[4];heard[i]=now;
        if(m[6]>accepted[i]){
            accepted[i]=m[6];auto next=setup;next.player[i]=Choice::read(m+8);
            publish(next);lastSend=0;return;
        }
        unsigned bit=1u<<i;
        if(isReady(i)!=bool(m[7])){
            readyBits=m[7]?(readyBits|bit):(readyBits&~bit);
            flags();dirty|=Players;lastSend=0;
            if(!m[7])resetRound();
        }
    }
    // Room traffic carries a destination and a session ID. Presence in the
    // public lobby must never renew a room after its exit datagram was lost.
    void expire(ULONGLONG now){
        for(unsigned i=0;i<seats;i++)if(i!=role){
            if(ids[i]&&(hosting||!i||inMatch)&&!pending&&heard[i]&&now>=heard[i]&&
               now-heard[i]>(inMatch?120000u:6500u))leave(i);
            if(seen[i]&&now>=heard[i]&&now-heard[i]>6000&&!ids[i]){
                seen[i]=lobbyMembers[i]=0;
                if(!i)advertised=false;
                dirty|=Players|Games;
            }
        }
        if(pending&&now>=joinTime&&now-joinTime>6000)leave(0);
    }
    void leave(unsigned i){
        if(!ids[i])return;
        bool terminal=inMatch||i==0;
        if(terminal){
            if(!i)dirty|=HostLeft;
            joined=hosting=pending=false;
            for(auto& v:ids)v=0;
            version=0;setup={};applied=false;advertised=false;chat.reset();
            for(auto& x:lobbyAck)x=0;
            for(auto& x:lobbyRx)x=0;
            request=0;for(auto& v:accepted)v=0;
            for(auto& v:rx)v=0;
            serial=0;invalidate();dirty|=Lost|Left|Changed|Games;
        }else if(hosting){changedRoster(i,0);dirty|=Lost|Left;}
        seen[i]=lobbyMembers[i]=0;
    }
    void advance(ULONGLONG now){
        if(inMatch||finished||!full()||!applied||readyBits!=mask()||!enoughPlaces())return;
        if(hosting&&!round.nonce){
            deadline=now+5000;uint32_t seed=digest(setup,uint32_t(now)^++serial)|1u;
            round={serial,seed,digest(setup,seed),deadline,Round::Agreed};dirty|=Agreed;transmit();
        }
        if(!deadline)return;
        if(now>=deadline){seconds=0;finished=true;turns.reset(round.nonce,seats);dirty|=Complete;return;}
        unsigned sec=unsigned((deadline-now+999)/1000);
        if(sec!=seconds){seconds=sec;dirty|=Countdown;}
    }
    bool queueInput(uint32_t frame,uint32_t prev,const uint32_t* w,unsigned n){
        if(!finished||!full()||turns.stopped||frame<turns.ack||frame-turns.ack>=32)return false;
        bool ok=turns.add(role,frame,prev,w,n);if(ok)lastTurn=0;return ok;
    }
    void sendTurns(ULONGLONG now){
        if(!finished||!full()||turns.stopped||(lastTurn&&now-lastTurn<20))return;
        lastTurn=now;
        for(unsigned i=0;i<seats;i++)if(i!=role){
            uint32_t w[310]={magic,'F',id,ids[i],round.nonce,round.check,turns.next};
            bool any=false;
            for(unsigned j=0;j<4;j++){
                auto number=peerAck[i]+j;
                auto& p=turns.ring[number%32].players[role];
                if(!p.valid||p.frame!=number)continue;
                w[7]=number;w[8]=p.previous;w[9]=p.count;
                if(p.count)memcpy(w+10,p.words,p.count*4);
                sendTo(i,w,10+p.count);any=true;
            }
            if(!any)sendTo(i,w,7);
        }
    }
    void incoming(unsigned i,uint32_t* w,unsigned n,ULONGLONG now){
        if(!finished||n<7||w[4]!=round.nonce||w[5]!=round.check||
           (n!=7&&(n<10||w[9]>300||n!=10+w[9])))return;
        heard[i]=now;
        if(w[6]>peerAck[i]&&w[6]<=turns.next+1){
            bool ok=true;
            for(uint32_t j=peerAck[i];j<w[6];++j){
                auto& p=turns.ring[j%32].players[role];
                if(!p.valid||p.frame!=j){ok=false;break;}
            }
            if(ok)peerAck[i]=w[6];
        }
        turns.ack=peerAck[(role+1)%seats];
        for(unsigned k=0;k<seats;++k)if(k!=role)turns.ack=(std::min)(turns.ack,peerAck[k]);
        turns.trim(role);
        if(n!=7)turns.add(i,w[7],w[8],w+10,w[9]);
    }
    bool takeTurn(TurnQueue::Pair& row){
        if(!finished||!turns.pop(row))return false;
        turns.trim(role);lastTurn=0;return true;
    }
    unsigned poll(){
        if(!paired())return 0;
        auto now=GetTickCount64();
        if(!lastSend||now-lastSend>=(inMatch?500u:200u)){
            lastSend=now;
            for(unsigned i=0;i<seats;i++)if(i!=role){
                if(inMatch)simple(i,'K',ids[i]);else simple(i,ready()?'P':'R',0);
            }
            transmit();
        }
        chatPump(now);
        for(int j=0;j<96;j++){
            uint32_t m[311]{};sockaddr_in from{};int size=sizeof(from);
            int bytes=recvfrom(sock,(char*)m,sizeof(m),0,(sockaddr*)&from,&size);
            if(bytes<0){if(WSAGetLastError()==WSAECONNRESET)continue;break;}
            if(bytes<16||bytes%4||from.sin_port!=target.sin_port)continue;
            unsigned i=0,n=unsigned(bytes)/4;
            while(i<seats&&endpoints[i]!=ntohl(from.sin_addr.s_addr))++i;
            if(i>=seats||i==role)continue;
            for(unsigned k=0;k<n;k++)m[k]=ntohl(m[k]);
            if(m[0]!=magic+seats||!m[2]||m[2]==id)continue;
            unsigned op=m[1];
            if(!inMatch&&n==4&&!m[3]&&(op=='P'||op=='R'||op=='H')){
                uint32_t audience=op=='P'?m[2]:0;
                if(lobbyMembers[i]!=audience){
                    lobbyMembers[i]=audience;lobbyRx[i]=0;lobbyAck[i]=chat.sent;chat.retry=0;
                }
                if(seen[i]!=m[2]){seen[i]=m[2];dirty|=Players|Games;}
                if(!ids[i])heard[i]=now;
                if(!i&&op=='P'&&advertised){advertised=false;dirty|=Games;}
                if(!i&&op=='H'&&!advertised){advertised=true;dirty|=Games;}
                continue;
            }
            if(m[3]!=id)continue;
            if(!inMatch&&op=='J'&&n==4&&hosting&&i&&!finished&&(!ids[i]||ids[i]==m[2])){
                if(!ids[i]){changedRoster(i,m[2]);dirty|=Connected;}
                heard[i]=now;transmit();continue;
            }
            if(ready()&&(op=='L'||op=='Z')){chatPacket(i,m,n);continue;}
            if(!ids[i]||ids[i]!=m[2])continue;
            if(op=='X'&&n==4){leave(i);continue;}
            if(op=='F'){incoming(i,m,n,now);continue;}
            if(inMatch){if(op=='K'&&n==4)heard[i]=now;continue;}
            if(!i&&op=='S'&&n==36)snapshot(m,now);
            if(i&&op=='C'&&n==12)client(i,m,now);
            if(op=='M'||op=='Y')chatPacket(i,m,n);
        }
        expire(now);
        peers.clear();
        for(unsigned i=0;i<seats;i++)if(i!=role&&seen[i])peers.push_back(i);
        advance(now);sendTurns(now);
        unsigned result=dirty;dirty=0;return result;
    }
};
}
