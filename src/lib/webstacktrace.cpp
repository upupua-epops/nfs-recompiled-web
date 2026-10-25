#include <lib/webstacktrace.h>
#if defined(__EMSCRIPTEN__) && defined(NFS_WEB_STACK_TRACE)
#include <emscripten/emscripten.h>
#include <emscripten/threading.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <sstream>
#include <string>
namespace win32 {
namespace {
constexpr unsigned capacity = 65536, ringSize = 32;
struct Edge { std::atomic<unsigned> pc{0}, depth{0}, ticks{0}, esp{0}; };
struct Trace {
    std::atomic<unsigned> depth{0}, maximum{0}, entries{0}, exits{0}, sequence{0};
    std::atomic<unsigned> headHits{0}, bodyHits{0}, updates{0};
    std::atomic<unsigned> sourceTicks{0}, simTicks{0}, timerTicks{0}, esp{0}, ebp{0}, state{0}, exitFlag{0};
    std::atomic<uint64_t> thread{0};
    std::array<std::atomic<unsigned>, capacity> chain{};
    std::array<Edge, ringSize> ring;
} trace;
thread_local unsigned localDepth = 0;
void values(WinApplication& app, x86::CPU& cpu) {
    trace.sourceTicks.store(app.getMemory<x86::reg32>(0x79c4ac), std::memory_order_relaxed);
    trace.simTicks.store(app.getMemory<x86::reg32>(0x7d3688), std::memory_order_relaxed);
    trace.timerTicks.store(app.getMemory<x86::reg32>(0x5efdf8), std::memory_order_relaxed);
    trace.state.store(app.getMemory<x86::reg32>(0x6fd3a0), std::memory_order_relaxed);
    trace.exitFlag.store(app.getMemory<x86::reg32>(0x7d369c), std::memory_order_relaxed);
    trace.esp.store(cpu.esp,std::memory_order_relaxed);trace.ebp.store(cpu.ebp,std::memory_order_relaxed);
}
}
RaceLoopScope::RaceLoopScope(WinApplication& app,x86::CPU& cpu,unsigned entry) {
    ++localDepth;
    trace.thread.store(SDL_GetCurrentThreadID(),std::memory_order_relaxed);
    trace.depth.store(localDepth,std::memory_order_relaxed);
    trace.maximum.store(std::max(trace.maximum.load(std::memory_order_relaxed),localDepth),std::memory_order_relaxed);
    trace.entries.fetch_add(1,std::memory_order_relaxed);
    if(localDepth<=capacity)trace.chain[localDepth-1].store(entry,std::memory_order_relaxed);
    values(app,cpu);
}
RaceLoopScope::~RaceLoopScope() {
    --localDepth;
    trace.depth.store(localDepth,std::memory_order_relaxed);
    trace.exits.fetch_add(1,std::memory_order_relaxed);
}
void RaceLoopScope::checkpoint(WinApplication& app,x86::CPU& cpu,unsigned pc) {
    if(pc==0x4c4e84) trace.headHits.fetch_add(1,std::memory_order_relaxed);
    if(pc==0x4c5281) trace.bodyHits.fetch_add(1,std::memory_order_relaxed);
    if(pc==0x4c5243) trace.updates.fetch_add(1,std::memory_order_relaxed);
    values(app,cpu);
    auto n=trace.sequence.fetch_add(1,std::memory_order_relaxed);
    auto& edge=trace.ring[n%ringSize];edge.pc.store(pc,std::memory_order_relaxed);
    edge.depth.store(localDepth,std::memory_order_relaxed);
    edge.ticks.store(trace.simTicks.load(std::memory_order_relaxed),std::memory_order_relaxed);
    edge.esp.store(cpu.esp,std::memory_order_relaxed);
}
unsigned stackTracePresentationDelay(unsigned normalDelay) {
    static const int fps=MAIN_THREAD_EM_ASM_INT({
        const value=Number(new URL(location.href).searchParams.get('diagnosticFps'));
        return (value===15 || value===30 || value===60)?value:0;
    });
    if(!fps)return normalDelay;
    // Only extra presentation waiting. The guest clock, timer scheduler and
    // simulation steps remain unchanged. This is an upper FPS limit, not a
    // claim that rendering actually achieves that rate.
    static thread_local double last=0;
    double now=emscripten_get_now();
    unsigned delay=normalDelay;
    if(last && now-last<1000.0/fps)delay=std::max(delay,unsigned(1000.0/fps-(now-last)));
    last=now+delay;
    return delay;
}
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_web_stack_snapshot() {
    using namespace win32;
    static std::string result;std::ostringstream s;
    s<<"{\"thread\":"<<trace.thread.load()<<",\"depth\":"<<trace.depth.load()<<",\"maxDepth\":"<<trace.maximum.load()
     <<",\"entries\":"<<trace.entries.load()<<",\"exits\":"<<trace.exits.load()<<",\"headHits\":"<<trace.headHits.load()
     <<",\"bodyHits\":"<<trace.bodyHits.load()<<",\"updates\":"<<trace.updates.load()
     <<",\"sourceTicks\":"<<trace.sourceTicks.load()<<",\"simTicks\":"<<trace.simTicks.load()<<",\"timerTicks\":"<<trace.timerTicks.load()
     <<",\"guestESP\":"<<trace.esp.load()<<",\"guestEBP\":"<<trace.ebp.load()<<",\"state\":"<<trace.state.load()
     <<",\"exitFlag\":"<<trace.exitFlag.load()<<",\"ring\":[";
    auto seq=trace.sequence.load();auto begin=seq>ringSize?seq-ringSize:0;
    for(unsigned n=begin;n<seq;++n){auto& e=trace.ring[n%ringSize];if(n!=begin)s<<',';
        s<<"["<<e.pc.load()<<','<<e.depth.load()<<','<<e.ticks.load()<<','<<e.esp.load()<<']';}
    s<<"]}";result=s.str();return result.c_str();
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_web_stack_chain() {
    using namespace win32;
    static std::string result;std::ostringstream s;
    unsigned depth=trace.depth.load();s<<"{\"depth\":"<<depth<<",\"truncated\":"<<(depth>capacity?"true":"false")<<",\"entries\":[";
    for(unsigned n=0;n<std::min(depth,capacity);++n){if(n)s<<',';s<<trace.chain[n].load();}
    s<<"]}";result=s.str();return result.c_str();
}
#endif
