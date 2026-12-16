// SPDX-License-Identifier: GPL-3.0-only
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <algorithm>
#include <string>
#include <vector>
#include <stdint.h>
#include "NetworkEvents.hpp"
#pragma comment(lib,"iphlpapi.lib")
#pragma comment(lib,"ws2_32.lib")
namespace chiyou {
struct Options {std::string ip; unsigned port=0; bool delay=false, telemetry=false;};
struct Settings {
    Options saved, edit;
    std::vector<std::string> ips;
    DWORD refresh(){
        ULONG len=16384;
        std::vector<unsigned char> buf(len);
        DWORD code=ERROR_BUFFER_OVERFLOW;
        ips.clear();
        for(int attempt=0;attempt<4 && code==ERROR_BUFFER_OVERFLOW;attempt++){
            buf.resize(len);
            auto first=reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data());
            code=GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_DNS_SERVER,nullptr,first,&len);
            if(code==ERROR_NO_DATA)return ERROR_SUCCESS;
            if(code!=ERROR_SUCCESS)continue;
            for(auto p=first;p;p=p->Next){
                if(p->OperStatus!=IfOperStatusUp||p->IfType==IF_TYPE_SOFTWARE_LOOPBACK)continue;
                for(auto q=p->FirstUnicastAddress;q;q=q->Next){
                    if(!q->Address.lpSockaddr||q->Address.lpSockaddr->sa_family!=AF_INET)continue;
                    auto addr=&reinterpret_cast<sockaddr_in*>(q->Address.lpSockaddr)->sin_addr;
                    char ip[INET_ADDRSTRLEN]={};
                    if(!InetNtopA(AF_INET,addr,ip,sizeof(ip)))continue;
                    if(std::find(ips.begin(),ips.end(),ip)==ips.end())ips.emplace_back(ip);
                }
            }
        }
        return code;
    }
    bool valid(const std::string& ip)const{
        return ip.empty()||std::find(ips.begin(),ips.end(),ip)!=ips.end();
    }
    bool action(NetworkEvent e,std::string key="",std::string value=""){
        switch(e){
        case NetworkEvent::InitNetworkSettings:
        case NetworkEvent::CancelNetworkSettings:edit=saved;return true;
        case NetworkEvent::DefaultNetworkSettings:edit=Options{};return true;
        case NetworkEvent::SaveNetworkSettings:
            if(!valid(edit.ip))return false;
            saved=edit;return true;
        case NetworkEvent::SetNetworkSetting:break;
        default:return false;
        }
        if(key=="IP"&&valid(value)){edit.ip=value;return true;}
        if(key=="Port"){
            if(value.size()>5)return false;
            unsigned v=0;
            for(char c:value){if(c<'0'||c>'9')return false;v=v*10+c-'0';}
            if(v>65535)return false;
            edit.port=v;return true;
        }
        if(value!="0"&&value!="1"&&value!="true"&&value!="false")return false;
        bool flag=value=="1"||value=="true";
        if(key=="Telemetry")edit.telemetry=flag;
        else if(key=="SendDelay")edit.delay=flag;
        else return false;
        return true;
    }
    std::vector<std::string> query(NetworkEvent e)const{
        switch(e){
        case NetworkEvent::NETWORK_SETTING_IPS:{
            std::vector<std::string> result{"$NoNetworkIP"};
            result.insert(result.end(),ips.begin(),ips.end());
            return result;}
        case NetworkEvent::NETWORK_SETTING_PORT:return {edit.port?std::to_string(edit.port):""};
        case NetworkEvent::NETWORK_SETTING_SENDDELAY:return {edit.delay?"1":"0"};
        case NetworkEvent::NETWORK_SETTING_TELEMETRY:return {edit.telemetry?"1":"0"};
        default:return {};
        }
    }
};
}
#ifdef CY_TEST
#include <cassert>
#include <cstdio>
int main(){
    using namespace chiyou;
    using E=NetworkEvent;
    Settings s;
    assert(s.query(E::NETWORK_SETTING_IPS).at(0)=="$NoNetworkIP");
    s.ips={"192.0.2.1","192.0.2.2"};
    assert(s.action(E::InitNetworkSettings));
    assert(!s.action(E::SetNetworkSetting,"IP","192.0.2.3"));
    assert(s.action(E::SetNetworkSetting,"IP","192.0.2.2"));
    assert(s.action(E::SetNetworkSetting,"Port","65535"));
    assert(!s.action(E::SetNetworkSetting,"Port","65536"));
    assert(!s.action(E::SetNetworkSetting,"Port","-1"));
    assert(s.action(E::SetNetworkSetting,"SendDelay","true"));
    assert(s.action(E::SaveNetworkSettings));
    assert(s.action(E::DefaultNetworkSettings));
    assert(s.query(E::NETWORK_SETTING_PORT).at(0).empty());
    assert(s.action(E::CancelNetworkSettings));
    assert(s.edit.ip=="192.0.2.2"&&s.edit.port==65535&&s.edit.delay);
    s.ips.clear();
    assert(!s.action(E::SaveNetworkSettings));
    assert(!s.action(E::LanCreateGame));
    assert(s.refresh()==ERROR_SUCCESS);
    printf("PASS x86 settings; active IPv4 count=%zu; no address logged\n",s.ips.size());
}
#endif
