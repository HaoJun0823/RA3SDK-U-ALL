// SPDX-License-Identifier: GPL-3.0-only
// APT:CHAT_TEXT_LOCAL%d is the label lookup used by ChatComponent.
// Use the same synchronous text publication message as the EP1 player list.
unsigned chatRevision=0;
bool chatActive=false;
void chatNotice(const wchar_t* line){
    if(!matchLink.active&&lobby.paired())lobby.chat.add(0,line);
}
void publishChat(unsigned index,const std::wstring& line){
#ifdef CY_HOST_TEST
    (void)index;(void)line;
#else
    if(!shell||closing||line.empty()||line.size()>210)return;
    auto base=uintptr_t(GetModuleHandleW(nullptr));
    using MakeKey=void(__thiscall*)(void*,const char*);
    using MakeText=wchar_t*(__thiscall*)(void*,int);
    using Drop=void(__thiscall*)(void*);
    char label[64]{};
    sprintf_s(label,"APT:CHAT_TEXT_LOCAL%u",index);
    char* key=nullptr;
    wchar_t* text=nullptr;
    reinterpret_cast<MakeKey>(base+0xd2d30)(&key,label);
    auto buffer=reinterpret_cast<MakeText>(base+0xd1b30)(&text,int(line.size()));
    if(key&&buffer&&text==buffer){
        memcpy(buffer,line.c_str(),(line.size()+1)*sizeof(wchar_t));
        Message message{api.messageTable,0,{uint32_t(&key),uint32_t(&text),0},0xd5874139};
        auto send=reinterpret_cast<Notify>((*reinterpret_cast<void***>(shell))[2]);
        send(shell,&message);
    }
    reinterpret_cast<Drop>(base+0xd1af0)(&text);
    reinterpret_cast<Drop>(base+0xd1690)(&key);
#endif
}
void chatRead(W& w){
    auto colors=w.field("COLORS"),count=w.field("COUNT");
    if(!colors||!count)return;
    unsigned n=0;
    const auto rows=lobby.chat.history;
    for(const auto& item:rows){
        bool host=item.author&&item.slot==0;
        std::wstring line=item.author?(host?L"A: ":item.slot==1?L"B: ":L"C: "):L"";
        line+=item.text;
        publishChat(n++,line);
        w.text(colors,!item.author?"0xFFDA80":host?"0x94DFFF":"0xFFFFFF");
    }
    w.number(count,n);
    logEvent("CHAT_ROWS",n);
}
void chatAction(unsigned id,void* args){
    if(id==0xe1657341u){chatActive=true;chatRevision=~lobby.chat.revision;logEvent("CHAT_ENTER");return;}
    if(id==0x0fafaaabu){chatActive=false;logEvent("CHAT_LEAVE");return;}
    if(id==0x22f2c969u){lobby.chat.clear();return;}
    if(id!=0xf83b412du||!args||!api.has(args,0x3c3ec2b5))return;
    std::wstring line;
#ifdef CY_HOST_TEST
    line=static_cast<const wchar_t*>(args);
#else
    auto base=uintptr_t(GetModuleHandleW(nullptr));
    using WideArg=void*(__thiscall*)(void*,wchar_t**,unsigned);
    wchar_t* text=nullptr;
    reinterpret_cast<WideArg>(base+0x643d00)(args,&text,0x3c3ec2b5);
    if(text&&wcsnlen_s(text,161)<=160)line=text;
    reinterpret_cast<void(__thiscall*)(void*)>(base+0xd1af0)(&text);
#endif
    bool ok=lobby.chat.submit(lobby,line);
    if(ok)lobby.chat.pump(lobby,GetTickCount64());
    else if(!lobby.haveAudience())chatNotice(L"No other player is here yet.");
    logEvent(ok?"CHAT_SENT":"CHAT_REJECTED",unsigned(line.size()));
}
