#include <lib/nativewaitaudit.h>
#include <lib/pauseaudit.h>
#include <lib/webperformance.h>
#include <SDL3/SDL.h>
#include <algorithm>
#include <atomic>
#include <array>
#include <sstream>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

namespace win32::pauseaudit {
static std::atomic<bool> enabled{false};
static std::atomic<bool> driving{false};
static std::atomic<unsigned> reason{1};
static thread_local uint32_t threadEntry=0;
static std::atomic<uint64_t> ownerHost{0};
static std::atomic<uint32_t> ownerEntry{0};
static std::atomic<uint64_t> zeroSleep{0},positiveSleep{0},dropped{0};
struct OwnerStats { std::atomic<uint64_t> host{0},calls{0},us{0},maxUs{0};std::atomic<uint32_t> entry{0}; };
static std::array<OwnerStats,8> owners{};
struct Event { double at; uint64_t host; uint32_t entry,stage; uint64_t a,b,c; };
static std::array<Event,96> ring{};
static uint64_t sequence=0;
static std::atomic_flag gate=ATOMIC_FLAG_INIT;
void enable(){enabled=true;}
bool active(){return enabled.load(std::memory_order_relaxed) && reason.load(std::memory_order_relaxed)==3;}
uint32_t entry(){return threadEntry;}
ThreadScope::ThreadScope(uint32_t value):previous(threadEntry){threadEntry=value;}
ThreadScope::~ThreadScope(){threadEntry=previous;}
void event(unsigned stage,uint64_t a,uint64_t b,uint64_t c){
    if(!enabled.load(std::memory_order_relaxed))return;
    if(gate.test_and_set(std::memory_order_acquire)){++dropped;return;}
    ring[sequence++%ring.size()]={webperf::now(),SDL_GetCurrentThreadID(),threadEntry,stage,a,b,c};
    gate.clear(std::memory_order_release);
}
void phase(unsigned value){
    if(!enabled.load(std::memory_order_relaxed))return;
    const auto old=reason.exchange(value,std::memory_order_relaxed);
    if(old!=value)event(1,old,value);
}
bool drivingInput(){return driving.load(std::memory_order_relaxed);}
void ipxInputSample(unsigned stage, unsigned slot, uint32_t frame, uint32_t input, uint32_t consumer){
    // Native IPX witnesses record changes in axes only. The full word is evidence.
#ifdef NFS_NETIPX16B
    constexpr unsigned slots = 9;
#else
    constexpr unsigned slots = 8;
#endif
    static std::atomic<uint32_t> last[5][slots]{};
    const unsigned index = stage == 37 ? 4 : stage - 31;
    if(slot<slots && index<5 && (stage<=34 || stage==37) &&
       last[index][slot].exchange(input&0xffffff,std::memory_order_relaxed)!=(input&0xffffff))
        event(stage,slot,frame,(uint64_t(consumer)<<32)|input);
}
void key(unsigned stage,unsigned message,unsigned value,uint64_t queueAgeNs){
    nativewaitaudit::key(stage,message,value);
    if(message!=256 && message!=257)return;
    const bool drivingKey=stage>=11 && value>=0x25 && value<=0x28 && drivingInput();
    if(drivingKey || (active() && (value==0x26 || value==0x28 || value==13 || value==27)))
        event(stage,message,value,queueAgeNs);
}
void sleep(unsigned ms){if(active()){if(ms)++positiveSleep;else ++zeroSleep;}}
void owner(uint64_t host,uint32_t entry){
    if(enabled.load(std::memory_order_relaxed)){ownerEntry.store(entry,std::memory_order_relaxed);ownerHost.store(host,std::memory_order_release);}
}
void acquired(double elapsed,uint64_t priorHost,uint32_t priorEntry){
    if(active() && elapsed>=50)event(2,priorHost,priorEntry,uint64_t(elapsed*1000));
}
void hold(uint64_t host,uint32_t entry,double elapsed){
    if(!active())return;
    for(auto& s:owners){
        uint64_t empty=0;
        if(s.host.load()==host){if(s.entry.load()!=entry)continue;}
        else {if(!s.host.compare_exchange_strong(empty,host))continue;s.entry.store(entry);}
        ++s.calls;
        const uint64_t us=uint64_t(std::max(0.,elapsed)*1000);s.us+=us;
        auto old=s.maxUs.load();while(old<us && !s.maxUs.compare_exchange_weak(old,us)){}
        return;
    }
    ++dropped;
}
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_pause_active(){return win32::pauseaudit::active();}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_pause_browser_key(unsigned message,unsigned key){win32::pauseaudit::key(10,message,key);}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_driving_input_audit(unsigned enabled){win32::pauseaudit::driving.store(enabled!=0,std::memory_order_relaxed);}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_driving_input_browser(unsigned message,unsigned key,unsigned flags,double ageMs){
    using namespace win32::pauseaudit;
    if(drivingInput() && (message==256 || message==257) && key>=0x25 && key<=0x28)
        event(21,message,key,(uint64_t(flags)<<32)|uint64_t(std::min(std::max(0.,ageMs),1000000.)*1000));
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_pause_snapshot(){
    using namespace win32::pauseaudit;
    // Never wait for the guest/VM or for an in-progress diagnostic writer.
    static std::string result;
    if(gate.test_and_set(std::memory_order_acquire))return "{\"busy\":true,\"priorEvidenceRetained\":true}";
    const auto end=sequence;const auto copy=ring;
    gate.clear(std::memory_order_release);
    std::ostringstream o;o.precision(15);
    o<<"{\"nowMs\":"<<win32::webperf::now()<<",\"phase\":"<<reason.load()<<",\"ownerHost\":"<<ownerHost.load()<<",\"ownerEntry\":"<<ownerEntry.load()
     <<",\"pauseSleepZero\":"<<zeroSleep.exchange(0)<<",\"pauseSleepPositive\":"<<positiveSleep.exchange(0)<<",\"diagnosticDrops\":"<<dropped.exchange(0)
     <<",\"sequence\":"<<end<<",\"retained\":"<<std::min<uint64_t>(end,copy.size())<<",\"eventFields\":\"sequence,monotonicMs,hostThread,guestEntry,stage,a,b,c\",\"events\":[";
    bool first=true;
    for(auto i=end>copy.size()?end-copy.size():0;i<end;++i){const auto& e=copy[i%copy.size()];if(!first)o<<',';first=false;
        o<<'['<<i<<','<<e.at<<','<<e.host<<','<<e.entry<<','<<e.stage<<','<<e.a<<','<<e.b<<','<<e.c<<']';}
    o<<"],\"ownerWindows\":[";first=true;
    for(auto& s:owners){if(!s.host.load())continue;if(!first)o<<',';first=false;
        o<<"{\"host\":"<<s.host.load()<<",\"entry\":"<<s.entry.load()<<",\"holds\":"<<s.calls.exchange(0)<<",\"holdMs\":"<<s.us.exchange(0)/1000.<<",\"maxHoldMs\":"<<s.maxUs.exchange(0)/1000.<<'}';}
    o<<"],\"ownerSnapshotSemantics\":\"atomic approximate live owner; ownerWindows identify completed outer holds; cross-thread times overlap other scopes\"}";result=o.str();return result.c_str();
}

extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_passive_keys_active(){return win32::nativewaitaudit::keyHook.load(std::memory_order_relaxed)!=nullptr;}
