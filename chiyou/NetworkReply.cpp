// SPDX-License-Identifier: GPL-3.0-only
#include "NetworkProfile.cpp"
#include <cassert>
#include <cstdio>
namespace chiyou {
struct NetworkReply {
    std::vector<std::string> labels;
    std::vector<std::string> values;
    std::vector<uint32_t> ipValues;
    uint32_t currentIP=0;
    size_t selected=0;
    bool enabled=true;
};
bool querySettings(const NetworkProfile& profile,NetworkEvent id,NetworkReply& out) {
    out=NetworkReply{};
    auto fields=profile.state.query(id);
    if(fields.empty())return false;
    if(id==NetworkEvent::NETWORK_SETTING_IPS){
        out.labels=fields;
        out.ipValues.push_back(0);
        for(size_t i=1;i<fields.size();++i){
            IN_ADDR addr={};
            if(InetPtonA(AF_INET,fields[i].c_str(),&addr)!=1){
                out=NetworkReply{};
                return false;
            }
            out.ipValues.push_back(ntohl(addr.S_un.S_addr));
        }
        out.selected=profile.selected();
        if(out.selected>=out.ipValues.size())return false;
        out.currentIP=out.ipValues[out.selected];
        return true;
    }
    out.values=fields;
    return true;
}
}
#ifdef QUERY_TEST
int main(){
 using namespace chiyou;
 using E=NetworkEvent;
 NetworkProfile p(L"");
 NetworkReply reply;
 assert(querySettings(p,E::NETWORK_SETTING_IPS,reply));
 assert(reply.labels.size()==1&&reply.labels[0]=="$NoNetworkIP"&&reply.ipValues.at(0)==0&&reply.currentIP==0);
 p.state.ips={"192.0.2.3","192.0.2.10"};
 assert(p.action(E::SetNetworkSetting,"IP","192.0.2.10"));
 assert(querySettings(p,E::NETWORK_SETTING_IPS,reply));
 assert(reply.selected==2&&reply.labels.at(2)=="192.0.2.10"&&reply.ipValues.at(2)==0xC000020Au&&reply.currentIP==0xC000020Au);
 p.state.ips.erase(p.state.ips.begin());
 assert(querySettings(p,E::NETWORK_SETTING_IPS,reply)&&reply.selected==1&&reply.currentIP==0xC000020Au);
 p.state.ips.clear();
 assert(querySettings(p,E::NETWORK_SETTING_IPS,reply)&&reply.selected==0&&reply.currentIP==0);
 assert(p.action(E::SetNetworkSetting,"Port","2345"));
 assert(querySettings(p,E::NETWORK_SETTING_PORT,reply)&&reply.values.at(0)=="2345"&&reply.labels.empty());
 assert(!querySettings(p,E::LanCreateGame,reply)&&reply.values.empty());
 assert(!querySettings(p,E::LAN_PLAYERLIST,reply));
 puts("PASS settings reply: fallback, selection, adapter changes, port, unrelated events");
}
#endif
