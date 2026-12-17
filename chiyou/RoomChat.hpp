// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <deque>
#include <string>
#include <cstdint>
namespace cy {
struct RoomChat {
    struct Line {uint32_t author;std::wstring text;unsigned slot;};
    std::deque<Line> history;
    std::deque<std::wstring> pending;
    uint32_t sent=0,received=0;
    uint64_t retry=0;
    unsigned revision=0;
    static constexpr unsigned limit=160;
    static bool valid(const std::wstring& s){
        if(s.empty()||s.size()>limit)return false;
        bool printable=false;
        for(size_t i=0;i<s.size();i++){
            unsigned c=s[i];
            if(c<32||c==127||c==0xfffe||c==0xffff)return false;
            if(c>=0xd800&&c<0xdc00){
                if(++i>=s.size()||s[i]<0xdc00||s[i]>=0xe000)return false;
            }else if(c>=0xdc00&&c<0xe000)return false;
            printable|=c!=32;
        }
        return printable;
    }
    void add(uint32_t author,const std::wstring& text,unsigned slot=3){
        if(history.size()>=24)history.pop_front();
        history.push_back({author,text,slot});++revision;
    }
    void clear(){history.clear();++revision;}
    void reset(){pending.clear();sent=received=0;retry=0;clear();}
    template<class L>bool submit(L& l,const std::wstring& text){
        if(!l.paired()||!l.haveAudience()||l.inMatch||!valid(text)||pending.size()>=8)return false;
        add(l.id,text,l.role);pending.push_back(text);
        if(pending.size()==1)retry=0;
        return true;
    }
    template<class L>void pump(L& l,uint64_t now){l.chatPump(now);}
};
}
