#pragma once
#include "net4e12p/observe.h"

namespace net4g6d5 {
using net4e12p::U;
using net4e12p::Q;
constexpr unsigned Capacity=48;
struct History {
    std::array<net4e12p::Cell,Capacity> records;
    std::atomic<Q> count{0};
};
inline std::array<History,12> history;
inline std::atomic<U> race{0};
inline std::atomic<bool> capture{true};
inline thread_local Q broadcast=0;
inline thread_local bool readingAction=false;
inline thread_local U remotePeer=~0u,receiveSocket=~0u;
inline thread_local Q remote=0;

inline Q event(win32::WinApplication* app,U pc,Q operation=0,U a=0,U b=0,U c=0,U d=0,U e=0) {
    if(!capture.load(std::memory_order_relaxed)||!net4e12p::enabled.load()||app!=net4e12p::application.load())return 0;
    const int slot=net4e12p::threadSlot();
    if(slot<0)return 0;
    auto& h=history[slot];
    const auto index=h.count.load(std::memory_order_relaxed);
    const auto seq=++net4e12p::sequence;
    h.records[index%Capacity].put({index+1,seq,net4e12p::now(),race.load(),
        net4d3::epoch.load(),uint16_t(app->getMemory<uint16_t>(0x7a2278)),
        uint16_t(app->getMemory<uint16_t>(0x7a22da)),win32::pauseaudit::entry(),
        pc,operation,broadcast,a,b,c,d,e,net4e12p::objects[1].generation.load(),0,0,0});
    h.count.store(index+1,std::memory_order_release);
    return seq;
}
inline void markRemote(win32::WinApplication* app,U pc,U target,U pending){
    remote=event(app,pc,0,target,pending,receiveSocket,remotePeer);
}
class Broadcast {
    Q saved;
    win32::WinApplication* app;
    U pc;
public:
    Broadcast(win32::WinApplication* a,U p):saved(broadcast),app(a),pc(p) {
        broadcast=event(app,pc,0,U(app->getMemory<U>(0x7d36c8)),
                        U(app->getMemory<U>(0x7d36c0)),remotePeer);
    }
    ~Broadcast(){if(broadcast)event(app,pc,broadcast);broadcast=saved;}
};
struct Send {
    U provider=0,socket=0,requested=0,cursor=0;
    Q id=0;
};
inline thread_local Send send;
inline void beforeSend(win32::WinApplication* app,U provider,U socket,U requested,U cursor,U pc){
    if(!capture.load(std::memory_order_relaxed))return;
    send={provider,socket,requested,cursor,0};
    if(broadcast||pc==0x4f67e9)
        send.id=event(app,pc,0,provider,socket,requested,cursor);
}
inline void sendResult(win32::WinApplication* app,U pc,int32_t accepted){
    if(send.id||accepted<0||(accepted>0&&U(accepted)<send.requested)){
        const auto id=event(app,pc,send.id,send.provider,send.socket,send.requested,
                            U(accepted),send.cursor);
        if(!send.id)send.id=id;
    }
}
inline void pending(win32::WinApplication* app,U pc,U provider){
    if(send.id)
        event(app,pc,send.id,provider,send.socket,
              uint16_t(app->getMemory<uint16_t>(provider+6)),U(app->getMemory<U>(provider+8)));
}
inline void error(win32::WinApplication* app,U pc,U nativeError){
    if(send.id)event(app,pc,send.id,send.provider,send.socket,nativeError);
}
inline std::string snapshot(){
    std::ostringstream out;
    out<<"{\"schema\":1,\"sampleUs\":"<<net4e12p::now()<<",\"capacity\":"<<Capacity
       <<",\"fields\":\"ordinal,seq,atUs,race,session,machine,host,guestEntry,pc,op,broadcast,a,b,c,d,e,tcpGeneration,reserved3\",\"threads\":[";
    bool first=true;
    for(unsigned i=0;i<history.size();++i){
        const auto& h=history[i];
        const Q end=h.count.load(std::memory_order_acquire);
        if(!end)continue;
        const Q begin=end>Capacity?end-Capacity:0;
        if(!first)out<<',';
        first=false;
        out<<"{\"hostThread\":"<<net4e12p::threads[i].host.load()-1<<",\"writes\":"<<end
           <<",\"overwritten\":"<<begin<<",\"rows\":[";
        bool firstRow=true;
        unsigned incoherent=0;
        for(Q index=begin;index<end;++index){
            std::array<Q,20> row{};
            if(!h.records[index%Capacity].read(row)||row[0]!=index+1){++incoherent;continue;}
            if(!firstRow)out<<',';
            firstRow=false;
            out<<'[';
            for(unsigned j=0;j<row.size();++j){if(j)out<<',';out<<row[j];}
            out<<']';
        }
        out<<"],\"incoherent\":"<<incoherent<<'}';
    }
    out<<"]}";
    return out.str();
}
}
