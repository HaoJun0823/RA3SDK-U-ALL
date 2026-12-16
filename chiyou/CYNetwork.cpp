// SPDX-License-Identifier: GPL-3.0-only
#include "NetworkDispatch.cpp"
#include <memory>
#include <mutex>
namespace {
std::mutex guard;
std::unique_ptr<chiyou::NetworkProfile> current;
}
extern "C" int __cdecl CYOpen(const wchar_t* path) try {
    if(!path||!*path)return -1;
    std::lock_guard<std::mutex> lock(guard);
    std::unique_ptr<chiyou::NetworkProfile> next(new chiyou::NetworkProfile(path));
    if(!next->action(chiyou::NetworkEvent::InitNetworkSettings))return -2;
    current=std::move(next);
    return 0;
} catch(...){return -3;}
extern "C" int __cdecl CYAction(uint32_t event,const char* key,const char* value) try {
    std::lock_guard<std::mutex> lock(guard);
    if(!current)return -1;
    return chiyou::dispatchSetting(*current,static_cast<chiyou::NetworkEvent>(event),key?key:"",value?value:"")?0:-2;
} catch(...){return -3;}
extern "C" int __cdecl CYRead(uint32_t event,unsigned index,char* text,unsigned capacity,uint32_t* value,uint32_t* selected) try {
    if(!text||!capacity||!value||!selected)return -1;
    *text=0; *value=0; *selected=0;
    std::lock_guard<std::mutex> lock(guard);
    if(!current)return -1;
    chiyou::NetworkReply reply;
    if(!chiyou::querySettings(*current,static_cast<chiyou::NetworkEvent>(event),reply))return -2;
    const auto& rows=reply.labels.empty()?reply.values:reply.labels;
    if(index>=rows.size()||rows[index].size()>=capacity)return -4;
    if(!reply.ipValues.empty())*value=reply.ipValues.at(index);
    *selected=reply.currentIP;
    memcpy(text,rows[index].c_str(),rows[index].size()+1);
    return static_cast<int>(rows.size());
} catch(...){return -3;}
#include "CYIpList.hpp"
static_assert(sizeof(CYIpList)==12 && sizeof(CYIpEntry)==36,"unexpected ABI");
extern "C" int __cdecl CYReadIPs(CYIpList* meta,CYIpEntry* rows,uint32_t capacity) try {
    if(!meta)return -1;
    *meta={};
    std::lock_guard<std::mutex> lock(guard);
    if(!current)return -1;
    chiyou::NetworkReply r;
    if(!chiyou::querySettings(*current,chiyou::NetworkEvent::NETWORK_SETTING_IPS,r))return -2;
    if(r.labels.size()!=r.ipValues.size()||r.selected>=r.labels.size())return -2;
    for(const auto& label:r.labels)if(label.size()>=sizeof(CYIpEntry::label))return -2;
    meta->count=uint32_t(r.labels.size());
    if(!rows||capacity<meta->count)return -4;
    for(uint32_t i=0;i<meta->count;++i){
        rows[i]={};
        rows[i].value=r.ipValues[i];
        memcpy(rows[i].label,r.labels[i].c_str(),r.labels[i].size()+1);
    }
    meta->selected=uint32_t(r.selected);
    meta->currentIP=r.currentIP;
    return 0;
} catch(...){return -3;}
#include "CYListWriter.hpp"
extern "C" int __cdecl CYVisitIPs(const CYListWriter* sink) try {
    if(!sink||sink->size!=sizeof(CYListWriter)||!sink->begin||!sink->append||!sink->finish||!sink->cancel)return -1;
    const auto writer=*sink;
    chiyou::NetworkReply snapshot;
    {
        std::lock_guard<std::mutex> lock(guard);
        if(!current)return -1;
        if(!chiyou::querySettings(*current,chiyou::NetworkEvent::NETWORK_SETTING_IPS,snapshot))return -2;
    }
    if(snapshot.labels.empty()||snapshot.labels.size()!=snapshot.ipValues.size()||snapshot.selected>=snapshot.labels.size())return -2;
    if(!writer.begin(writer.context,uint32_t(snapshot.labels.size())))return -5;
    try {
        for(size_t i=0;i<snapshot.labels.size();++i){
            if(!writer.append(writer.context,snapshot.labels[i].c_str(),snapshot.ipValues[i])){
                writer.cancel(writer.context);
                return -6;
            }
        }
        if(!writer.finish(writer.context,snapshot.currentIP)){
            writer.cancel(writer.context);
            return -7;
        }
    } catch(...){writer.cancel(writer.context);return -3;}
    return 0;
} catch(...){return -3;}
#include "Ep1Writer.hpp"
extern "C" int __cdecl CYEmitIPs(chiyou::AptWriter* writer) try {
    if(!writer)return -1;
    chiyou::IPFields fields;
    int status=fields.capture(CYVisitIPs);
    if(status)return status;
    return writer->write(fields)?0:-5;
} catch(...){return -3;}
