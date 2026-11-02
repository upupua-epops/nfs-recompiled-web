#include <lib/webperformance.h>
#ifdef NFS_WEB_PERFORMANCE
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
static thread_local WaitCapture* waitCapture=nullptr;
WaitCapture* exchangeWaitCapture(WaitCapture* value){auto* previous=waitCapture;waitCapture=value;return previous;}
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
void timerDue(double deadline) { due = deadline; }
void timerEntered() {
    static thread_local double last = 0;
    const double t = now();
    if (due) { sample(TimerVmLate, t-due); due = 0; }
    if (last) sample(TimerInterval, t-last);
    last = t;
}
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
    out << "}}"; result=out.str(); return result.c_str();
}
// These wrappers observe the SDK's legacy C proxy queue without changing it.
// Counts include SDL/context operations as well as GL, and exclude newer queues.
extern "C" EMSCRIPTEN_RESULT __real_emscripten_wait_for_call_v(em_queued_call*, double);
extern "C" EMSCRIPTEN_RESULT __wrap_emscripten_wait_for_call_v(em_queued_call* q, double timeout) {
    win32::webperf::Scope measured(win32::webperf::ProxyWait);
    return __real_emscripten_wait_for_call_v(q, timeout);
}
extern "C" void __real_emscripten_async_run_in_main_thread(em_queued_call*);
extern "C" void __wrap_emscripten_async_run_in_main_thread(em_queued_call* q) {
    win32::webperf::add(win32::webperf::ProxyCalls);
    __real_emscripten_async_run_in_main_thread(q);
}
#endif
