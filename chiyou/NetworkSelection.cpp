// SPDX-License-Identifier: GPL-3.0-only
#include "NetworkReply.cpp"
namespace chiyou {
bool applyIpValue(NetworkProfile& profile, uint32_t value){
    if(value==0)return profile.action(NetworkEvent::SetNetworkSetting,"IP","");
    NetworkReply options;
    if(!querySettings(profile,NetworkEvent::NETWORK_SETTING_IPS,options))return false;
    for(size_t i=1;i<options.ipValues.size();++i){
        if(options.ipValues[i]==value)
            return profile.action(NetworkEvent::SetNetworkSetting,"IP",options.labels.at(i));
    }
    return false;
}
}
#ifdef ROUNDTRIP_TEST
int main(){
    using namespace chiyou;
    using N=NetworkEvent;
    wchar_t temp[MAX_PATH],filename[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,temp)>0);
    assert(GetTempFileNameW(temp,L"CYT",0,filename));
    NetworkProfile profile(filename);
    profile.state.ips={"192.0.2.11","10.1.2.3"};
    NetworkReply reply;
    assert(querySettings(profile,N::NETWORK_SETTING_IPS,reply));
    assert(applyIpValue(profile,reply.ipValues.at(2)));
    assert(profile.state.edit.ip=="10.1.2.3");
    assert(profile.action(N::SaveNetworkSettings));
    NetworkProfile reload(filename);
    reload.state.ips={"10.1.2.3","192.0.2.11"};
    assert(reload.load()&&reload.selected()==1);
    assert(querySettings(reload,N::NETWORK_SETTING_IPS,reply));
    assert(reply.currentIP==0x0A010203u);
    assert(!applyIpValue(reload,0x0302010Au));
    assert(reload.state.edit.ip=="10.1.2.3");
    assert(applyIpValue(reload,0)&&reload.selected()==0);
    assert(reload.action(N::CancelNetworkSettings)&&reload.selected()==1);
    assert(DeleteFileW(filename));
    puts("PASS numeric IP selection, save, reload, reorder, unknown value, clear and cancel");
}
#endif
