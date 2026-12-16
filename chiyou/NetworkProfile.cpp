// SPDX-License-Identifier: GPL-3.0-only
#include "NetworkSettings.cpp"
#include <cassert>
#include <cstdio>
namespace chiyou {
struct NetworkProfile {
    Settings state;
    std::wstring path;
    explicit NetworkProfile(std::wstring file):path(file){}
    bool load(){
        char buf[128]={};
        HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if(file==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
        DWORD n=0;
        BOOL ok=ReadFile(file,buf,sizeof(buf),&n,nullptr);
        CloseHandle(file);
        if(!ok||n>=sizeof(buf)||n==0)return false;
        std::string data(buf,n);
        if(data.find('\0')!=std::string::npos)return false;
        Settings check;
        check.ips=state.ips;
        size_t pos=0;
        for(auto key:{"IP","Port","SendDelay","Telemetry"}){
            size_t end=data.find('\n',pos);
            if(end==std::string::npos)return false;
            std::string field=data.substr(pos,end-pos),prefix=std::string(key)+"=";
            if(field.compare(0,prefix.size(),prefix)!=0)return false;
            auto value=field.substr(prefix.size());
            if(prefix=="IP="&&!check.valid(value)){
                IN_ADDR address={};
                if(InetPtonA(AF_INET,value.c_str(),&address)!=1)return false;
                value.clear();
            }
            if(!check.action(NetworkEvent::SetNetworkSetting,key,value))return false;
            pos=end+1;
        }
        if(pos!=n)return false;
        state.saved=state.edit=check.edit;
        return true;
    }
    bool save(){
        if(!state.valid(state.edit.ip))return false;
        auto &v=state.edit;
        std::string data="IP="+v.ip+"\nPort="+std::to_string(v.port)+"\nSendDelay="+(v.delay?"1":"0")+"\nTelemetry="+(v.telemetry?"1":"0")+"\n";
        std::wstring tmp=path+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        DWORD wrote=0;
        bool ok=WriteFile(file,data.data(),DWORD(data.size()),&wrote,nullptr)&&wrote==data.size()&&FlushFileBuffers(file);
        CloseHandle(file);
        if(!ok||!MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
            DeleteFileW(tmp.c_str());return false;
        }
        state.saved=v;
        return true;
    }
    bool action(NetworkEvent event,const std::string& key="",const std::string& value=""){
        if(event==NetworkEvent::SaveNetworkSettings)return save();
        if(event==NetworkEvent::InitNetworkSettings)return state.refresh()==ERROR_SUCCESS&&load();
        return state.action(event,key,value);
    }
    size_t selected()const{
        auto it=std::find(state.ips.begin(),state.ips.end(),state.edit.ip);
        return it==state.ips.end()?0:1+size_t(it-state.ips.begin());
    }
};
}
#ifdef PROFILE_TEST
int main(){
    using namespace chiyou;
    using E=NetworkEvent;
    wchar_t dir[MAX_PATH],file[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,dir)>0);
    assert(GetTempFileNameW(dir,L"CYT",0,file));
    NetworkProfile a(file),b(file),c(file);
    a.state.ips={"192.0.2.1","192.0.2.2"};
    assert(a.action(E::SetNetworkSetting,"IP","192.0.2.2"));
    assert(a.action(E::SetNetworkSetting,"Port","12345"));
    assert(a.action(E::SetNetworkSetting,"SendDelay","1"));
    assert(a.action(E::SaveNetworkSettings));
    b.state.ips={"192.0.2.2","192.0.2.1"};
    assert(b.load()&&b.selected()==1&&b.state.edit.port==12345&&b.state.edit.delay);
    assert(b.state.query(E::NETWORK_SETTING_IPS).at(b.selected())=="192.0.2.2");
    assert(b.action(E::DefaultNetworkSettings)&&b.selected()==0);
    assert(b.action(E::CancelNetworkSettings)&&b.selected()==1);
    assert(c.load()&&c.selected()==0&&c.state.edit.ip.empty()&&c.state.edit.port==12345);
    FILE* fp=nullptr;
    assert(!_wfopen_s(&fp,file,L"wb"));
    fputs("IP=\nPort=99999\nSendDelay=0\nTelemetry=0\n",fp);
    fclose(fp);
    assert(!b.load()&&b.selected()==1&&b.state.saved.port==12345);
    assert(DeleteFileW(file));
    puts("PASS profile roundtrip, adapter reorder/removal, cancel, corrupt config");
}
#endif
