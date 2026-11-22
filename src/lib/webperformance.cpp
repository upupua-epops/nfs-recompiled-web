#include <lib/webperformance.h>
#ifdef NFS_WEB_PERFORMANCE
#include <lib/pauseaudit.h>
#include <SDL3/SDL.h>
#include <atomic>
#include <array>
#include <string>
#include <sstream>
#include <algorithm>
#include <emscripten/emscripten.h>
#include <emscripten/threading_legacy.h>

namespace win32::webperf {
// Fixed 2 ms buckets through 126 ms, then an overflow bucket. No allocation,
// locks or per-event logging on the measured path. Snapshots are approximate
// across threads; totals may cross a reporting boundary by a few events.
struct Stats {
    std::atomic<uint64_t> count{0}, us{0}, maximum{0};
    std::array<std::atomic<uint32_t>, 65> histogram{};
};
static Stats metrics[MetricCount];
static std::atomic<uint64_t> counters[CounterCount]{};
// Completed long spans only. The diagnostics gate is always try-only, even
// while VM metadata is held. Never wait to write or collect a witness.
struct PacingSpan {
    Metric metric;
    double begin,end;
    uint64_t thread,priorOwner;
    uint32_t entry,priorEntry;
};
static std::atomic<bool> pacingAudit{false};
static std::atomic_flag pacingGate=ATOMIC_FLAG_INIT;
static std::array<PacingSpan,32> pacingRing{};
static uint64_t pacingWritten=0,pacingRead=0;
static std::atomic<uint64_t> pacingBusyDrops{0};
// TLS scopes follow the logical call across a handoff. Elapsed time is charged
// to the innermost scope only, and stops at each outer VM release.
struct OwnerTime {
    double total=0,longest=0,longestEnd=0,proxy=0,maxProxy=0,proxyEnd=0;
};
struct OwnerHold {
    double begin=0,end=0,firstTickAt=0,lastTickAt=0,lastSwapAt=0;
    uint64_t thread=0;
    uint32_t entry=0,firstTick=0,lastTick=0,swapTick=0,updates=0,swaps=0;
    std::array<OwnerTime,unsigned(OwnerWork::Count)> work{};
};
static constexpr const char* ownerNames[]={"other","raceLoop","worldUpdate","nativeScene",
    "glideAcquire","glideRelease","swap","ipxSend","ipxReceive","diagnostics",
    "call4e7630","call423b80","call4215c0","call485640","call426680","call4c4480","call4c67a0"};
static_assert(std::size(ownerNames)==unsigned(OwnerWork::Count));
static std::atomic<bool> ownerAudit{false};
static thread_local OwnerWork ownerWork=OwnerWork::Other;
static thread_local OwnerHold ownerHold{};
static thread_local double ownerSegmentStart=0;
static std::atomic_flag ownerGate=ATOMIC_FLAG_INIT;
static std::array<OwnerHold,8> longestMain{},longestOther{};
static std::array<PacingSpan,8> longestTimerWait{};
static std::atomic<uint64_t> ownerDrops{0};
static uint64_t ownerLongHolds=0;

template<typename T,size_t N>
static void keepLongest(std::array<T,N>& bank,const T& sample) {
    auto length=[](const auto& s){return s.end-s.begin;};
    auto smallest=std::min_element(bank.begin(),bank.end(),[&](const auto& a,const auto& b){return length(a)<length(b);});
    if(length(sample)>length(*smallest))*smallest=sample;
}
static void endOwnerSegment(double at) {
    auto& s=ownerHold.work[unsigned(ownerWork)];
    const auto elapsed=at-ownerSegmentStart;
    s.total+=elapsed;
    if(elapsed>s.longest){s.longest=elapsed;s.longestEnd=at;}
    ownerSegmentStart=at;
}
OwnerScope::OwnerScope(OwnerWork work,bool eligible)
    :previous(ownerWork),armed(eligible && work!=ownerWork &&
        (work==OwnerWork::RaceLoop || ownerAudit.load(std::memory_order_relaxed)))
{
    if(!armed)return;
    if(ownerHold.begin)endOwnerSegment(now());
    ownerWork=work;
}
OwnerScope::~OwnerScope() {
    if(!armed)return;
    if(ownerHold.begin)endOwnerSegment(now());
    ownerWork=previous;
}
void ownerAcquired(double at,uint64_t thread,uint32_t entry) {
    if(!ownerAudit.load(std::memory_order_relaxed) ||
       (entry!=0x4f7fa0 && entry!=0x48ed30 && entry!=0x4df730 && entry!=0x4f5b10))return;
    ownerHold={};
    ownerHold.begin=ownerSegmentStart=at;
    ownerHold.thread=thread;ownerHold.entry=entry;
}
void ownerReleased(double at) {
    if(!ownerHold.begin)return;
    if(at-ownerHold.begin>=10){
        endOwnerSegment(at);ownerHold.end=at;
        if(ownerGate.test_and_set(std::memory_order_acquire))++ownerDrops;
        else {
            ++ownerLongHolds;
            keepLongest(ownerHold.entry==0x4f7fa0?longestMain:longestOther,ownerHold);
            ownerGate.clear(std::memory_order_release);
        }
    }
    ownerHold.begin=0;
}
void ownerProgress(double at,uint32_t tick,bool update,bool swap) {
    if(!ownerHold.begin)return;
    if(update){
        if(!ownerHold.updates++){ownerHold.firstTickAt=at;ownerHold.firstTick=tick;}
        ownerHold.lastTickAt=at;ownerHold.lastTick=tick;
    }
    if(swap){++ownerHold.swaps;ownerHold.lastSwapAt=at;ownerHold.swapTick=tick;}
}
static void ownerProxy(double begin,double end) {
    if(!ownerHold.begin || begin<ownerHold.begin)return;
    auto& s=ownerHold.work[unsigned(ownerWork)];
    const auto elapsed=end-begin;
    s.proxy+=elapsed;
    if(elapsed>s.maxProxy){s.maxProxy=elapsed;s.proxyEnd=end;}
}
static void ownerTimerWait(double begin,double end,uint64_t thread,uint64_t prior,uint32_t priorEntry) {
    if(ownerGate.test_and_set(std::memory_order_acquire)){++ownerDrops;return;}
    keepLongest(longestTimerWait,PacingSpan{VmWait,begin,end,thread,prior,0x48ed30,prior?priorEntry:0});
    ownerGate.clear(std::memory_order_release);
}
void pacingSpan(Metric metric,double begin,double end,uint64_t priorOwner,uint32_t priorEntry) {
    if(metric==VmWait && end-begin>=8 && ownerAudit.load(std::memory_order_relaxed) && pauseaudit::entry()==0x48ed30)
        ownerTimerWait(begin,end,SDL_GetCurrentThreadID(),priorOwner,priorEntry);
    if(end-begin<16 || !pacingAudit.load(std::memory_order_relaxed))return;
    if(pacingGate.test_and_set(std::memory_order_acquire)){++pacingBusyDrops;return;}
    pacingRing[pacingWritten++%pacingRing.size()]={metric,begin,end,SDL_GetCurrentThreadID(),priorOwner,
                                                 pauseaudit::entry(),priorEntry};
    pacingGate.clear(std::memory_order_release);
}
static void writeOwnerSnapshot(std::ostream& out) {
    out<<",\"ownerAudit\":{";
    if(ownerGate.test_and_set(std::memory_order_acquire)){out<<"\"busy\":true}";return;}
    const auto main=longestMain,other=longestOther;
    const auto waits=longestTimerWait;
    const auto seen=ownerLongHolds;
    longestMain={};longestOther={};longestTimerWait={};ownerLongHolds=0;
    ownerGate.clear(std::memory_order_release);
    out<<"\"holdsAtLeast10Ms\":"<<seen<<",\"busyDrops\":"<<ownerDrops.exchange(0)
       <<",\"workFields\":\"kind,totalMs,longestMs,longestEndMs,proxyMs,maxProxyMs,proxyEndMs\",\"holds\":[";
    bool first=true;
    for(const auto* bank:{&main,&other})for(const auto& h:*bank){
        if(!h.begin)continue;
        if(!first)out<<',';
        first=false;
        out<<"{\"begin\":"<<h.begin<<",\"end\":"<<h.end<<",\"thread\":"<<h.thread<<",\"entry\":"<<h.entry
           <<",\"updates\":"<<h.updates<<",\"firstTick\":"<<h.firstTick<<",\"firstTickAt\":"<<h.firstTickAt
           <<",\"lastTick\":"<<h.lastTick<<",\"lastTickAt\":"<<h.lastTickAt
           <<",\"swaps\":"<<h.swaps<<",\"swapTick\":"<<h.swapTick<<",\"lastSwapAt\":"<<h.lastSwapAt<<",\"work\":[";
        bool firstWork=true;
        for(unsigned i=0;i<h.work.size();++i){
            const auto& s=h.work[i];
            if(s.total==0 && s.proxy==0)continue;
            if(!firstWork)out<<',';
            firstWork=false;
            out<<"[\""<<ownerNames[i]<<"\","<<s.total<<','<<s.longest<<','<<s.longestEnd<<','
               <<s.proxy<<','<<s.maxProxy<<','<<s.proxyEnd<<']';
        }
        out<<"]}";
    }
    out<<"],\"timerWaitFields\":\"beginMs,endMs,thread,initialOwner,initialOwnerEntry\",\"timerWaits\":[";
    first=true;
    for(const auto& s:waits){
        if(!s.begin)continue;
        if(!first)out<<',';
        first=false;
        out<<'['<<s.begin<<','<<s.end<<','<<s.thread<<','<<s.priorOwner<<','<<s.priorEntry<<']';
    }
    out<<"]}";
}
static thread_local WaitCapture* waitCapture=nullptr;
WaitCapture* exchangeWaitCapture(WaitCapture* value){auto* previous=waitCapture;waitCapture=value;return previous;}
bool hasWaitCapture(){return waitCapture!=nullptr;}
static const char* names[] = {"softwareFrame", "glideFrame", "presentationInterval",
    "present", "pacing", "softwareUpload", "glideSubmit", "textureUpload", "context",
    "vmWait", "vmHold", "otherWait", "sleep", "timerLate", "timerVmLate", "timerInterval",
    "timerCallback", "fileRead", "audioFeed", "proxyWait"};
static const char* counterNames[] = {"softwareFrames", "glideFrames", "presentations",
    "softwareUploads", "uploadBytes", "palettePixels", "glideVertices", "glideDraws",
    "timerDispatches", "readBytes", "fileErrors", "audioRequestedBytes", "audioFedBytes",
    "audioSourceShortBytes", "audioSourceShortEvents", "audioWrittenBytes", "legacyProxyCalls", "applicationGlRequests", "mprotectCalls", "mprotectFailures"};
double now() { return emscripten_get_now(); }
void sample(Metric metric, double ms) {
    if(waitCapture){if(metric==VmWait)waitCapture->vm+=ms;else if(metric==OtherWait)waitCapture->other+=ms;else if(metric==ProxyWait)waitCapture->proxy+=ms;}
    auto& s = metrics[metric];
    const uint64_t us = static_cast<uint64_t>(std::max(0.0, ms) * 1000);
    s.count.fetch_add(1, std::memory_order_relaxed);
    s.us.fetch_add(us, std::memory_order_relaxed);
    auto old = s.maximum.load(std::memory_order_relaxed);
    while (old < us && !s.maximum.compare_exchange_weak(old, us, std::memory_order_relaxed)) {}
    s.histogram[std::min(64u, static_cast<unsigned>(std::max(0.0, ms) / 2))]
        .fetch_add(1, std::memory_order_relaxed);
}
void add(Counter counter, uint64_t n) { counters[counter].fetch_add(n, std::memory_order_relaxed); }
void frame(bool glide) {
    static thread_local double last[2]{};
    const double t = now();
    if (last[glide]) sample(glide ? GlideFrame : SoftwareFrame, t-last[glide]);
    last[glide] = t;
    add(glide ? GlideFrames : SoftwareFrames);
}
static thread_local double due = 0;
void timerDue(double at,double lateness) {
    due=at-lateness;
    pacingSpan(TimerLate,due,at);
}
void timerEntered() {
    static thread_local double last = 0;
    const double t = now();
    if (due) {
        sample(TimerVmLate,t-due);
        pacingSpan(TimerVmLate,due,t);
        due=0;
    }
    if (last) sample(TimerInterval, t-last);
    last = t;
}
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_web_pacing_audit(int value) {
    win32::webperf::pacingAudit.store(value!=0,std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_web_owner_audit(int value) {
    win32::webperf::ownerAudit.store(value!=0,std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_web_perf_snapshot() {
    using namespace win32::webperf;
    static std::string result;
    std::ostringstream out;
    out.precision(15);
    out << "{\"nowMs\":" << now() << ",\"bucketMs\":2,\"overflowMs\":128,\"metrics\":{";
    for (unsigned i=0; i<MetricCount; ++i) {
        auto& s=metrics[i];
        if (i) out << ',';
        out << '"' << names[i] << "\":{\"n\":" << s.count.exchange(0)
            << ",\"totalMs\":" << s.us.exchange(0)/1000.0
            << ",\"maxMs\":" << s.maximum.exchange(0)/1000.0 << ",\"hist\":[";
        for (unsigned j=0;j<65;++j) { if(j) out << ','; out << s.histogram[j].exchange(0); }
        out << "]}";
    }
    out << "},\"counters\":{";
    for(unsigned i=0;i<CounterCount;++i) {
        if(i) out << ',';
        out << '"' << counterNames[i] << "\":" << counters[i].exchange(0);
    }
    out << '}';
    if(pacingAudit.load(std::memory_order_relaxed)){
        out<<",\"pacingSpans\":{";
        if(pacingGate.test_and_set(std::memory_order_acquire))out<<"\"busy\":true";
        else{
            const auto end=pacingWritten;
            const auto begin=std::max(pacingRead,end>pacingRing.size()?end-pacingRing.size():0);
            const auto overwritten=begin-pacingRead;
            const auto copy=pacingRing;
            pacingRead=end;
            pacingGate.clear(std::memory_order_release);
            out<<"\"overwritten\":"<<overwritten<<",\"busyDrops\":"<<pacingBusyDrops.exchange(0)
               <<",\"fields\":\"seq,metric,beginMs,endMs,thread,entry,initialOwner,initialOwnerEntry\",\"spans\":[";
            for(auto i=begin;i<end;++i){
                const auto& s=copy[i%copy.size()];
                if(i!=begin)out<<',';
                out<<'['<<i<<",\""<<names[s.metric]<<"\","<<s.begin<<','<<s.end<<','<<s.thread
                   <<','<<s.entry<<','<<s.priorOwner<<','<<s.priorEntry<<']';
            }
            out<<']';
        }
        out<<'}';
    }
    if(ownerAudit.load(std::memory_order_relaxed))writeOwnerSnapshot(out);
    out<<'}'; result=out.str(); return result.c_str();
}
// These wrappers observe the SDK's legacy C proxy queue without changing it.
// Counts include SDL/context operations as well as GL, and exclude newer queues.
extern "C" EMSCRIPTEN_RESULT __real_emscripten_wait_for_call_v(em_queued_call*, double);
extern "C" EMSCRIPTEN_RESULT __wrap_emscripten_wait_for_call_v(em_queued_call* q, double timeout) {
    using namespace win32::webperf;
    const auto begin=now();
    const auto result=__real_emscripten_wait_for_call_v(q,timeout);
    const auto end=now();
    ownerProxy(begin,end);
    sample(ProxyWait,end-begin);
    pacingSpan(ProxyWait,begin,end);
    return result;
}
extern "C" void __real_emscripten_async_run_in_main_thread(em_queued_call*);
extern "C" void __wrap_emscripten_async_run_in_main_thread(em_queued_call* q) {
    win32::webperf::add(win32::webperf::ProxyCalls);
    __real_emscripten_async_run_in_main_thread(q);
}
#endif
