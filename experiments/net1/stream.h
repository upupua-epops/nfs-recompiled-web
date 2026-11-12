#pragma once
// NET-1 virtual TCP contract. No game memory, VM locks or browser calls here.
#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace net1 {
constexpr uint32_t Magic=0x3154454e, Window=65536, Chunk=16384;
enum Op:uint32_t {Hello=1,Listen=2,Connect=3,Data=4,Credit=5,Fin=6,Close=7,
                  Ready=8,Listening=9,Connected=10,Accepted=11,Failure=12,Reset=13,
                  Role=14,RoleReady=15}; // NET-3 transport control, never EA payloads.
struct Message {
    uint32_t op=0,id=0,a=0,b=0;std::vector<uint8_t> bytes;
    std::vector<uint8_t> encode()const {
        std::vector<uint8_t> out(24+bytes.size());
        const uint32_t words[]={Magic,op,id,a,b,uint32_t(bytes.size())};
        for(unsigned i=0;i<6;++i)for(unsigned j=0;j<4;++j)out[i*4+j]=uint8_t(words[i]>>(8*j));
        std::copy(bytes.begin(),bytes.end(),out.begin()+24);return out;
    }
    static bool decode(const uint8_t* p,size_t n,Message& m){
        if(n<24 || n>24+Chunk)return false;
        uint32_t w[6]{};for(unsigned i=0;i<6;++i)for(unsigned j=0;j<4;++j)w[i]|=uint32_t(p[i*4+j])<<(8*j);
        if(w[0]!=Magic || w[5]!=n-24 || w[1]<Hello || w[1]>RoleReady)return false;
        m={w[1],w[2],w[3],w[4],{p+24,p+n}};return true;
    }
};
enum State {Fresh,Bound,WaitingListen,Listener,Connecting,Established,Closed};
struct Stream {
    uint32_t id=0,address=0,peer=0;uint16_t port=0,peerPort=0;
    State state=Fresh;int error=0;bool nonblocking=false,peerFin=false,writeFin=false,readFin=false;
    uint32_t outstanding=0;std::deque<uint8_t> received;std::deque<std::shared_ptr<Stream>> accepted;
    // Passive NET-1 reception witnesses, all protected by Transport::mutex.
    uint64_t rxBytes=0,txBytes=0,consumedBytes=0,peekCalls=0,recvCalls=0,readChecks=0,readReady=0;
    uint32_t rxHash=2166136261u,txHash=2166136261u;
};
inline uint32_t byteHash(uint32_t hash,const uint8_t* p,size_t n){for(size_t i=0;i<n;++i)hash=(hash^p[i])*16777619u;return hash;}
class Transport {
public:
    std::mutex mutex;std::condition_variable changed;uint64_t revision=0;
    bool ready=false,dead=false;uint32_t address=0;unsigned next=1,nextPort=49152;
    std::map<uint32_t,std::shared_ptr<Stream>> streams;
    std::function<void(const Message&)> wire;
    std::shared_ptr<Stream> create(){
        std::lock_guard<std::mutex> lock(mutex);if(streams.size()>=64)return {};
        auto s=std::make_shared<Stream>();s->id=next++;s->address=address;
        streams[s->id]=s;return s;
    }
    void emit(const Message& m){wire(m);} // Never called with mutex held.
    int bind(const std::shared_ptr<Stream>& s,uint32_t ip,uint16_t port){
        std::lock_guard<std::mutex> lock(mutex);return bindLocked(s,ip,port);
    }
    int beginConnect(const std::shared_ptr<Stream>& s,uint32_t ip,uint16_t port,Message& request,bool& nonblocking){
        std::lock_guard<std::mutex> lock(mutex);
        if(s->error)return -s->error;
        if(s->state==Connecting)return -10037;if(s->state==Established)return -10056;
        if(s->state!=Fresh&&s->state!=Bound)return s->state==Closed?-10038:-10022;
        if(!port)return -10049;
        if(s->state==Fresh){const int result=bindLocked(s,0,0);if(result)return result;}
        s->peer=ip;s->peerPort=port;s->state=Connecting;nonblocking=s->nonblocking;
        request={Connect,s->id,port,ip,{uint8_t(s->port),uint8_t(s->port>>8)}};
        return 0;
    }
    void receive(const Message& m){
        std::lock_guard<std::mutex> lock(mutex);
        if(m.op==Ready){ready=true;address=m.a;}
        else {
            auto found=streams.find(m.id);if(found==streams.end())return;
            auto& s=*found->second;
            switch(m.op){
            case Listening: if(s.state!=WaitingListen){abortLocked();return;}s.state=Listener;break;
            case Connected: if(s.state!=Connecting || !m.a || m.a>65535 || (s.port&&s.port!=m.a)){abortLocked();return;}s.port=uint16_t(m.a);s.state=Established;break;
            case Accepted:{
                if(s.state!=Listener || s.accepted.size()>=8 || streams.size()>=64 || streams.count(m.a)){abortLocked();return;}
                auto child=std::make_shared<Stream>();child->id=m.a;child->address=address;child->port=s.port;
                if(m.bytes.size()!=2){abortLocked();return;}
                child->peer=m.b;child->peerPort=uint16_t(m.bytes[0]|uint16_t(m.bytes[1])<<8);child->state=Established;
                streams[child->id]=child;s.accepted.push_back(child);break;}
            case Data:
                if(s.state!=Established || s.peerFin || s.readFin || s.received.size()+m.bytes.size()>Window){abortLocked();return;}
                s.received.insert(s.received.end(),m.bytes.begin(),m.bytes.end());
                s.rxBytes+=m.bytes.size();s.rxHash=byteHash(s.rxHash,m.bytes.data(),m.bytes.size());break;
            case Credit:if(m.a>s.outstanding){abortLocked();return;}s.outstanding-=m.a;break;
            case Fin:s.peerFin=true;break;
            case Close:s.peerFin=true;s.writeFin=true;break;
            case Reset:case Failure:s.error=int(m.a?m.a:10054);break;
            default:abortLocked();return;
            }
        }
        ++revision;changed.notify_all();
    }
    void disconnected(){std::lock_guard<std::mutex> lock(mutex);abortLocked();}
    int send(const std::shared_ptr<Stream>& s,const uint8_t* p,size_t n){
        Message m;{
            std::lock_guard<std::mutex> lock(mutex);
            if(s->error)return -s->error;if(s->state!=Established)return -10057;
            if(s->writeFin)return -10058;if(!n)return 0;
            const size_t count=std::min({n,size_t(Chunk),size_t(Window-s->outstanding)});if(!count)return -10035;
            m={Data,s->id,0,0,{p,p+count}};s->outstanding+=count;
            s->txBytes+=count;s->txHash=byteHash(s->txHash,p,count);
        }emit(m);return int(m.bytes.size());
    }
    int recv(const std::shared_ptr<Stream>& s,std::vector<uint8_t>& out,size_t n,bool peek){
        size_t got=0;{
            std::lock_guard<std::mutex> lock(mutex);
            ++s->recvCalls;if(peek)++s->peekCalls;
            if(s->error)return -s->error;if(s->state!=Established)return -10057;
            if(s->readFin)return -10058;if(!n)return 0;
            got=std::min(n,s->received.size());
            if(!got)return s->peerFin?0:-10035;
            auto end=s->received.begin()+got;out.assign(s->received.begin(),end);
            if(!peek){s->received.erase(s->received.begin(),end);s->consumedBytes+=got;}
        }if(!peek)emit({Credit,s->id,uint32_t(got),0,{}});return int(got);
    }
    void close(const std::shared_ptr<Stream>& s){
        std::deque<std::shared_ptr<Stream>> pending;
        {std::lock_guard<std::mutex> lock(mutex);pending.swap(s->accepted);s->state=Closed;s->error=10004;streams.erase(s->id);++revision;changed.notify_all();}
        for(auto& child:pending)close(child);
        emit({Close,s->id,0,0,{}});
    }
private:
    // All endpoints in this Transport belong to its single virtual IPv4 host.
    // No SO_REUSEADDR/TIME_WAIT emulation is claimed. Closing releases a bind.
    int bindLocked(const std::shared_ptr<Stream>& s,uint32_t ip,uint16_t port){
        if(s->state!=Fresh)return -10022;if(ip&&ip!=address)return -10049;
        auto used=[&](uint16_t p){for(const auto& pair:streams)if(pair.second!=s&&pair.second->state!=Closed&&pair.second->port==p)return true;return false;};
        if(!port){
            for(unsigned i=0;i<16384;++i){const auto candidate=uint16_t(nextPort);nextPort=nextPort==65535?49152:nextPort+1;if(!used(candidate)){port=candidate;break;}}
            if(!port)return -10055;
        }else if(used(port))return -10048;
        s->port=port;s->state=Bound;return 0;
    }
    void abortLocked(){dead=true;ready=false;for(auto& p:streams)p.second->error=10054;++revision;changed.notify_all();}
};
}
