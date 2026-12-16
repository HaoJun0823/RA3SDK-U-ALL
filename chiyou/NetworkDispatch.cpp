// SPDX-License-Identifier: GPL-3.0-only
#include "NetworkSelection.cpp"
#include <limits>
namespace chiyou {
bool dispatchSetting(NetworkProfile& profile,NetworkEvent event,const std::string& key,const std::string& value){
    if(event!=NetworkEvent::SetNetworkSetting)
        return key.empty()&&value.empty()&&profile.action(event);
    if(key!="IP")return profile.action(event,key,value);
    if(value.empty())return false;
    bool negative=value[0]=='-';
    size_t start=negative?1:0;
    if(start==value.size()||value.size()-start>10)return false;
    uint64_t number=0;
    for(size_t j=start;j<value.size();j++){
        if(value[j]<'0'||value[j]>'9')return false;
        number=number*10+value[j]-'0';
    }
    if(number>(negative?2147483648ULL:4294967295ULL))return false;
    uint32_t ip=static_cast<uint32_t>(number);
    return applyIpValue(profile,negative?0u-ip:ip);
}
}
#ifdef DISPATCH_TEST
int main(){
 using namespace chiyou;
 using E=NetworkEvent;
 wchar_t dir[MAX_PATH],file[MAX_PATH];
 assert(GetTempPathW(MAX_PATH,dir)>0 && GetTempFileNameW(dir,L"CYT",0,file));
 NetworkProfile p(file);
 p.state.ips={"192.0.2.11","10.1.2.3"};
 for(auto value:{"3221225995","-1073741301"}){
    assert(dispatchSetting(p,E::SetNetworkSetting,"IP",value));
    assert(p.state.edit.ip=="192.0.2.11");
    NetworkReply r;
    assert(querySettings(p,E::NETWORK_SETTING_IPS,r)&&r.currentIP==0xc000020bu);
 }
 assert(dispatchSetting(p,E::SaveNetworkSettings,"",""));
 for(auto bad:{"","-","4294967296","-2147483649","1.5","0x0","1e2"," 0","1a"}){
    assert(!dispatchSetting(p,E::SetNetworkSetting,"IP",bad));
    assert(p.state.edit.ip=="192.0.2.11");
 }
 assert(dispatchSetting(p,E::SetNetworkSetting,"IP","0")&&p.state.edit.ip.empty());
 assert(dispatchSetting(p,E::CancelNetworkSettings,"","")&&p.state.edit.ip=="192.0.2.11");
 assert(!dispatchSetting(p,E::LanCreateGame,"",""));
 assert(DeleteFileW(file));
 puts("PASS signed/unsigned IPv4, invalid values, reset, cancel and event isolation");
}
#endif
