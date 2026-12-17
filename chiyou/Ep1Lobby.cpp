// SPDX-License-Identifier: GPL-3.0-only
// EP1 1.0, x86. The General component owns the registrations and their teardown.
#include "Lobby.hpp"
#include "EdgePan.hpp"
#include "Viewport.hpp"
#include "SampleClock.hpp"
#include "BackBufferProbe.hpp"
#include "OrderCodec.hpp"
#include "FrameAudit.hpp"
static_assert(cy::TurnQueue::capacity==cy::OrderBatch::Limit,"matching batch sizes");

#include "NetworkEvents.hpp"
#include "Ep1Writer.hpp"
#include <bcrypt.h>
#include <iphlpapi.h>
#include <cstdio>
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"user32.lib")
extern "C" bool CYCheckVersion();
extern "C" int __cdecl CYOpen(const wchar_t*);
extern "C" int __cdecl CYAction(uint32_t,const char*,const char*);
extern "C" int __cdecl CYRead(uint32_t,unsigned,char*,unsigned,uint32_t*,uint32_t*);
extern "C" int __cdecl CYEmitIPs(chiyou::AptWriter*);
extern "C" int __cdecl CYReadIPs(CYIpList*,CYIpEntry*,uint32_t);
namespace {
using E=chiyou::NetworkEvent;
using W=chiyou::AptWriter;
using Component=void (__thiscall*)(void*);
using Register=void (__thiscall*)(void*,void*,uint32_t);
using Query=void (__thiscall*)(void*,uint32_t,const char*,void*,void*);
using Action=void (__thiscall*)(void*,uint32_t,void*);
using Name=void (__thiscall*)(void*,const char*);
using Find=int (__thiscall*)(void*,uint32_t);
using Arg=const char* (__thiscall*)(void*,uint32_t,int);
using Notify=void (__thiscall*)(void*,void*);
struct Engine {
    Component init,stop;
    Register addQuery,addAction;
    Query otherQuery;
    Action otherAction;
    Name name;
    Find has;
    Arg arg;
    W writer;
    void* messageTable;
};
Engine api{};
cy::Lobby lobby;
#include "NativeStart.inl"
#include "LoadGate.inl"
#include "MatchLink.inl"
#include "LevelBarrier.inl"
DWORD matchThread=0;
#ifndef CY_HOST_TEST
bool launchNative();
#endif

wchar_t logName[MAX_PATH]={},settingsPath[MAX_PATH]={};
void* owner=nullptr;
void* shell=nullptr;
UINT_PTR timer=0;
bool configured=false;
bool closing=false;
unsigned pendingNotice=0;
ULONGLONG hostClosedUntil=0;
bool leftFromHost=false;
bool writePlayer(void* result, W& writer,int slot,uint32_t member);

void logEvent(const char* stage,unsigned value=0){
    if(!logName[0])return;
    char line[144];
    int n=sprintf_s(line,"%llu tid=%lu %s %08X\r\n",GetTickCount64(),GetCurrentThreadId(),stage,value);
    HANDLE file=CreateFileW(logName,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file!=INVALID_HANDLE_VALUE){
        DWORD written;
        if(n>0)WriteFile(file,line,n,&written,nullptr);
        CloseHandle(file);
    }
}
struct Message {void* table;uint32_t number,pad[3],kind;};
static_assert(sizeof(Message)==24,"win32 only");
void signal(unsigned code){
    if(!shell||closing)return;
    Message msg={api.messageTable,code,{0,0,0},0x4E7E6119};
    auto send=reinterpret_cast<Notify>((*reinterpret_cast<void***>(shell))[2]);
    logEvent("UI_notify",code);
    send(shell,&msg);
}
#include "ChatControls.inl"
#ifndef CY_HOST_TEST
#include "WindowPan.inl"
#endif
void stopLobby(){
    if(lobby.hosting||lobby.joined||lobby.pending)logEvent("ROOM_EXIT_LOCAL",lobby.id);
    if(timer)KillTimer(nullptr,timer);
    timer=0;pendingNotice=0;nativeStart={};loadGate={};matchLink={};levelBarrier={};matchThread=0;

    lobby.close();
}
void CALLBACK tick(HWND,UINT,UINT_PTR key,DWORD) try {
    if(!timer||timer!=key)return;
    if(matchLink.active){
        // Loading may destroy the General component. This branch has no UI
        // dependency, and all socket access stays on the original timer thread.
        lobby.poll();
        auto status=matchLink.poll(lobby,GetTickCount64());
        if(status==MatchLink::Published)logEvent("MATCH_BOTH_PUBLISHED",matchLink.stamp);
        if(status==MatchLink::Lost||status==MatchLink::Invalid){
            logEvent(status==MatchLink::Lost?"MATCH_PEER_LEFT":"MATCH_PUBLISH_MISMATCH",matchLink.nonce);
            stopLobby();
        }
        return;
    }
    if(!shell)return;

    if(hostClosedUntil && GetTickCount64()>=hostClosedUntil)hostClosedUntil=0;
    uint32_t oldMember[3]={lobby.member(0),lobby.member(1),lobby.member(2)};
    const unsigned beforeChat=lobby.chat.received;
    const uint32_t previousReady=lobby.readyBits;
    unsigned changed=lobby.poll();
    if(lobby.hosting||lobby.joined){
        for(unsigned i=0;i<3;i++){
            if(i==lobby.role||lobby.member(i)==oldMember[i])continue;
            const bool entered=lobby.member(i)!=0;
            logEvent(entered?"ROOM_ENTER_PEER":"ROOM_LEFT_PEER",entered?lobby.member(i):oldMember[i]);
            logEvent("ROOM_CHANGED_SLOT",i);
            wchar_t message[64]{};
            swprintf_s(message,L"Player %c %s the game.",int('A'+i),entered?L"joined":L"left");
            if(lobby.hosting||oldMember[0])chatNotice(message);
        }
    }
    if(lobby.chat.received>beforeChat)logEvent("CHAT_RECEIVED",lobby.chat.received);
    for(unsigned i=0;i<3;i++)if(i!=lobby.role&&lobby.member(i)&&((previousReady^lobby.readyBits)&(1u<<i))){
        wchar_t label[48]{};
        swprintf_s(label,L"Player %c %s",int('A'+i),lobby.isReady(i)?L"ready.":L"not ready.");
        chatNotice(label);
    }
    if(!lobby.finished||nativeStart.nonce!=lobby.round.nonce){nativeStart={};loadGate={};}
    if(lobby.finished){
        bool failed=nativeStart.failed;
        if(nativeStart.consume(lobby)){
            logEvent("ENGINE_PAIR_CONFIRMED",lobby.round.check);
            signal(0x52d0);
            if(!timer||key!=timer||!shell)return;
        }
        if(!failed&&nativeStart.failed)logEvent("ENGINE_PAIR_MISMATCH",lobby.round.check);
#ifndef CY_HOST_TEST
        if(loadGate.pump(lobby,nativeStart,GetTickCount64())){
            logEvent("START_BOTH_ACK",lobby.round.nonce);
            if(!launchNative()){
                logEvent("START_NATIVE_REFUSED");
                chatNotice(L"Game setup changed. Check the map and player slots, then ready again.");
                if(matchLink.active)stopLobby();
                else if(timer==key&&lobby.finished)lobby.invalidate();
            }
            return;
        }
        if(loadGate.failed){
            logEvent("START_ACK_TIMEOUT",lobby.round.nonce);
            lobby.invalidate();loadGate={};nativeStart={};return;
        }
#endif
        if(!nativeStart.accepted&&GetTickCount64()>lobby.round.start+6000){
            logEvent("ENGINE_PAIR_TIMEOUT",lobby.round.nonce);
            lobby.invalidate();nativeStart={};changed|=cy::Lobby::Cancelled;
        }
    }
    if(changed&cy::Lobby::Connected){
        logEvent(lobby.joined?"CLIENT_ACK_RECEIVED":"HOST_JOIN_CONFIRMED");
        if(lobby.joined){logEvent("ROOM_ENTER_CLIENT",lobby.id);pendingNotice=0x55f3;}
    }
    if(changed&cy::Lobby::Connected){
        if(lobby.joined)chatNotice(L"Joined the game.");
        if(lobby.hosting)signal(0x52d0);
    }
    if(changed&cy::Lobby::Lost){
        pendingNotice=0;
        logEvent((changed&cy::Lobby::Left)?"ROOM_EXIT_PEER":"ROOM_TIMEOUT");
        if(changed&cy::Lobby::HostLeft)chatNotice(L"Host closed the game.");
        if(changed&cy::Lobby::HostLeft){
            hostClosedUntil=GetTickCount64()+9000;
            leftFromHost=true;
            logEvent("HOST_CLOSED");
            signal(0x55f4);
            if(timer!=key||!shell)return;
        }
        else if(lobby.hosting)signal(0x52d0);
    }
    if(changed&cy::Lobby::Cancelled){
        logEvent("COUNTDOWN_CANCEL");
        chatNotice(L"Countdown cancelled.");
    }
    if(changed&cy::Lobby::Countdown){
        logEvent("COUNTDOWN",lobby.seconds);
        wchar_t line[56]{};
        swprintf_s(line,L"Game starts in %u...",lobby.seconds);
        chatNotice(line);
    }
    if(changed&cy::Lobby::Agreed){
        logEvent("MATCH_SEED",lobby.round.seed);
        logEvent("MATCH_CHECK",lobby.round.check);
    }
    if(changed&cy::Lobby::Dropped)logEvent("MATCH_TIMEOUT");
    if(changed&cy::Lobby::Diverged)logEvent("MATCH_DIVERGED");
    if(changed&cy::Lobby::Complete){
        logEvent("COUNTDOWN_ZERO");
    }
    if(!timer||timer!=key||!shell)return;
    if(chatActive&&chatRevision!=lobby.chat.revision){
        chatRevision=lobby.chat.revision;
        signal(0x5342);
        if(timer!=key||!shell)return;
    }
    unsigned notice=pendingNotice;
    pendingNotice=0;
    if(changed&cy::Lobby::Settings){
        logEvent("SETUP_REVISION",lobby.version);
        if(lobby.full()&&!lobby.enoughPlaces())chatNotice(L"Select a map for 3 or more players.");
    }
    if(changed&(cy::Lobby::Players|cy::Lobby::Settings|cy::Lobby::Countdown|cy::Lobby::Cancelled|cy::Lobby::Complete)){
        logEvent("peer_count",unsigned(lobby.peers.size()));
        logEvent("remote_ready",lobby.remoteReady);
        if(lobby.hosting||lobby.joined)signal(0x52d0);
        if(!lobby.hosting&&!lobby.joined)signal(0x55f1);
    }
    if(changed&cy::Lobby::Games){logEvent("room_list_changed");if(!lobby.hosting&&!lobby.joined)signal(0x55f0);}
    if(changed&cy::Lobby::Changed||notice)signal(0x55f5);
    if(notice&&timer&&((notice==0x55f2&&lobby.hosting)||(notice==0x55f3&&lobby.joined)))signal(notice);
} catch(...){logEvent("tick_error");}
bool startLobby(){
    stopLobby();
    wchar_t role[8]={};
    if(GetEnvironmentVariableW(L"CY_EP1_PAIR",role,8)!=1||role[0]<'A'||role[0]>'C')return false;
    uint32_t token=0;
    if(BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(&token),4,BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0||!token)return false;
    wchar_t requested[4]{};
    unsigned seats=GetEnvironmentVariableW(L"CY_SEATS",requested,4)==1&&requested[0]=='2'?2:3;
    uint32_t host[3]{};
    for(unsigned i=0;i<seats;i++){
        wchar_t key[]=L"CY_IPV4_A",value[24]{};
        key[8]=wchar_t('A'+i);
        DWORD len=GetEnvironmentVariableW(key,value,24);
        if(!len){host[i]=cy::Lobby::address(i);continue;}
        if(len>=24)return false;
        wchar_t* end=nullptr;
        host[i]=wcstoul(value,&end,10);
        if(!end||*end||!host[i])return false;
    }
    if(!lobby.open(cy::Lobby::address(role[0]-'A'),41872,0,token,seats,host)){
        logEvent("LAN_BIND_FAILED",seats);return false;
    }
    logEvent("LAN_SEATS",seats);
    timer=SetTimer(nullptr,0,100,tick);
    if(!timer){stopLobby();return false;}
    logEvent("LOCAL_SLOT",lobby.role);
    return true;
}
constexpr E queries[]={E(0x99c67986u),E(0x1223387fu),E(0xb91d9152u),E(0x62dcb099u),E(0x744a34c8u),E::NETWORK_SETTING_IPS,E::NETWORK_SETTING_PORT,E::NETWORK_SETTING_SENDDELAY,E::NETWORK_SETTING_TELEMETRY,E::LAN_CAN_HOST_OR_JOIN,E::LAN_GAMELIST,E::LAN_PLAYERLIST};
constexpr E actions[]={E(0x26a3b40au),E(0xea278a64u),E(0xf83b412du),E(0xe1657341u),E(0x22f2c969u),E(0x0fafaaabu),E(0x4c089954u),E(0xd47545edu),E::InitNetworkSettings,E::DefaultNetworkSettings,E::CancelNetworkSettings,E::SaveNetworkSettings,E::SetNetworkSetting,E::LanInit,E::LanShutdown,E::LanCreateGame,E::LanJoinGame};
template<size_t N>bool known(const E(&arr)[N],E e){return std::find(arr,arr+N,e)!=arr+N;}
void __fastcall onInit(void* self,void*){
    api.init(self);
    if(!CYCheckVersion()){logEvent("version_denied");return;}
    wchar_t cwd[MAX_PATH]={};
    DWORD len=GetCurrentDirectoryW(MAX_PATH,cwd);
    logEvent("cursor_directory",len&&len<MAX_PATH&&GetFileAttributesW(L"Data\\Cursors")!=INVALID_FILE_ATTRIBUTES);
    if(!configured)configured=CYOpen(settingsPath)==0;
    if(!configured){logEvent("settings_open_failed");return;}
    auto top=static_cast<unsigned char*>(self);
    for(int i=0;i<32;i++){
        auto parent=*reinterpret_cast<unsigned char**>(top+4);
        if(!parent)break;
        top=parent;
    }
    if(top==self||*reinterpret_cast<void**>(top+4)){logEvent("invalid_ui_root");return;}
    if(owner==self && shell==top)return;
    if(owner&&owner!=self&&!matchLink.active)stopLobby();
    owner=self;shell=top;closing=false;
#ifndef CY_HOST_TEST
    startWindowPan();
#endif
    auto obj=static_cast<unsigned char*>(self);
    for(auto id:queries)api.addQuery(obj+32,top,uint32_t(id));
    for(auto id:actions)api.addAction(obj+36,top,uint32_t(id));
    logEvent("registered",unsigned(sizeof(queries)/sizeof(E)+sizeof(actions)/sizeof(E)));
}
void __fastcall onStop(void* self,void*){
    if(owner==self){
        closing=true;
        if(matchLink.active)logEvent("MATCH_UI_DETACHED",matchLink.nonce);
        else stopLobby();
        owner=nullptr;shell=nullptr;
        logEvent("unregister");
    }
    api.stop(self);
}
void __fastcall onQuery(void* self,void*,uint32_t id,const char* label,void* args,void* result) try {
    E e=E(id);
    if(!known(queries,e)){api.otherQuery(self,id,label,args,result);return;}
    if(!owner||self!=static_cast<char*>(owner)+32||!label||!result||strnlen_s(label,128)>=128)return;
    logEvent("query",id);
    api.name(result,label);
    W w=api.writer;w.result=result;
    if(id==0x99c67986u){
        logEvent("ONLINE_PREVIEW_QUERY");
        return;
    }
    if(id==0x1223387fu){chatRead(w);return;}
    if(id==0xb91d9152u){w.number(result,lobby.hosting);return;}
    if(id==0x744a34c8u||id==0x62dcb099u){
        const char* value=args&&api.has(args,0x56ed00b3)?api.arg(args,0x56ed00b3,0):nullptr;
        int slot=value&&value[0]>='0'&&value[0]<='5'&&!value[1]?value[0]-'0':-1;
        uint32_t occupant=lobby.member(slot);
        if(id==0x62dcb099u){
            if(slot<0||slot>5){logEvent("bad_slot");return;}
            bool ok=writePlayer(result,w,slot,occupant);
            logEvent(!ok?"slot_failed":occupant?"slot_member":"slot_empty",unsigned(slot));
            return;
        }
        bool local=occupant&&occupant==lobby.id;
        
        auto enabled=w.field("ENABLED");auto state=w.field("VALUE");
        if(enabled&&state){
            w.number(enabled,local&&lobby.applied&&lobby.full()&&lobby.enoughPlaces()?1:0);
            w.number(state,lobby.isReady(slot));
        }
        return;
    }
    if(e==E::NETWORK_SETTING_IPS){logEvent("ip_result",CYEmitIPs(&w));return;}
    if(e==E::LAN_CAN_HOST_OR_JOIN){w.number(result,lobby.ready()?1u:0u);return;}
    if(e==E::LAN_GAMELIST||e==E::LAN_PLAYERLIST){
        auto names=lobby.names(e==E::LAN_GAMELIST);
        if(!names.empty()){
            auto list=w.field("NAMES");
            if(list)for(auto& name:names)w.text(list,name.c_str());
        }
        return;
    }
    char text[48]={};uint32_t val=0,sel=0;
    if(CYRead(id,0,text,sizeof(text),&val,&sel)<1)return;
    if(e==E::NETWORK_SETTING_PORT)w.text(result,text);
    else if(e==E::NETWORK_SETTING_SENDDELAY)w.number(result,*text=='1');
    else {
        auto v=w.field("VALUE");auto enabled=w.field("ENABLE");
        if(v&&enabled){w.number(v,0);w.number(enabled,0);}
    }
} catch(...){logEvent("query_exception",id);}
void __fastcall onAction(void* self,void*,uint32_t id,void* args) try {
    E e=E(id);
    if(!known(actions,e)){api.otherAction(self,id,args);return;}
    if(!owner||self!=static_cast<char*>(owner)+36)return;
    logEvent("action",id);
    if(id==0x26a3b40au||id==0xea278a64u){logEvent("ONLINE_PREVIEW_OFFLINE",id);return;}
    if(id==0xf83b412du||id==0xe1657341u||id==0x22f2c969u||id==0x0fafaaabu){
        if(!matchLink.active)chatAction(id,args);
        return;
    }
    if(matchLink.active&&e!=E::LanInit&&e!=E::LanShutdown)return;
    if(id==0x4c089954u||id==0xd47545edu){
        if(lobby.hosting||lobby.joined){
            if(!lobby.full()){chatNotice(L"Waiting for the other players.");return;}
            if(!lobby.enoughPlaces()){chatNotice(L"Select a map with at least 3 starting positions.");return;}
            bool was=lobby.localReady;
            lobby.toggleReady();
            if(was!=lobby.localReady)chatNotice(lobby.localReady?L"You are ready.":L"You are not ready.");
            logEvent(id==0x4c089954u?"BEGIN_CLICK":"READY_CLICK");
            logEvent("local_ready",lobby.localReady);
            signal(0x52d0);
        }
        return;
    }
    if(e==E::LanInit){
        bool ok=startLobby();
        if(leftFromHost&&hostClosedUntil>GetTickCount64())chatNotice(L"Host closed the game.");
        leftFromHost=false;
        logEvent(ok?"lan_ready":"lan_open_failed");
        signal(0x55f5);return;
    }
    if(e==E::LanShutdown){
        if(matchLink.active)logEvent("MATCH_LAN_UI_CLOSED",matchLink.nonce);
        else {stopLobby();logEvent("lan_closed");}
        return;
    }
    if(e==E::LanCreateGame){
        hostClosedUntil=0;leftFromHost=false;
        if(lobby.role){chatNotice(L"Join the game created by A.");return;}
        if(lobby.create()){chatNotice(L"Game created. Waiting for players.");logEvent("ROOM_ENTER_HOST",lobby.id);pendingNotice=0x55f2;logEvent("host_advertised");}
        else logEvent("host_failed");
        return;
    }
    if(e==E::LanJoinGame){
        if(!args||!api.has(args,0x892ee146)){logEvent("missing_room");return;}
        auto value=api.arg(args,0x892ee146,0);
        if(!value||!*value||strspn(value,"0123456789")!=strlen(value)||strlen(value)>3||!lobby.join(unsigned(atoi(value))))logEvent("join_failed");
        else {hostClosedUntil=0;leftFromHost=false;logEvent("join_requested");}
        return;
    }
    int status=-1;
    if(e==E::SetNetworkSetting){
        if(!args)return;
        struct Param {uint32_t key;const char* name;};
        const Param fields[]={{0x336a8532,"IP"},{0x71fced25,"Port"},{0xdfbd8413,"SendDelay"}};
        for(auto p:fields)if(api.has(args,p.key)){
            auto value=api.arg(args,p.key,0);
            status=CYAction(id,p.name,value?value:"");
            logEvent(p.name,status);
        }
    }else status=CYAction(id,nullptr,nullptr);
    logEvent("setting_result",status);
    if(!status&&(e==E::DefaultNetworkSettings||e==E::SetNetworkSetting))signal(0x61ac);
} catch(...){logEvent("action_exception",id);}
}


#include "RoomSlots.inl"
// CY_LOCAL_ASI
#ifndef CY_HOST_TEST
#include "SetupControls.inl"
#endif
#include "Ep1Attach.inl"
