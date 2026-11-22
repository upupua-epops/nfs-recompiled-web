#ifndef LIB_WEBPERFORMANCE_H_
#define LIB_WEBPERFORMANCE_H_
#include <cstdint>
namespace win32::webperf {
enum Metric { SoftwareFrame, GlideFrame, PresentationInterval, Present, Pacing,
    SoftwareUpload, GlideSubmit, TextureUpload, Context, VmWait, VmHold,
    OtherWait, Sleep, TimerLate, TimerVmLate, TimerInterval, TimerCallback,
    FileRead, AudioFeed, ProxyWait, MetricCount };
enum Counter { SoftwareFrames, GlideFrames, Presentations, SoftwareUploads,
    UploadBytes, PalettePixels, GlideVertices, GlideDraws, TimerDispatches,
    ReadBytes, FileErrors, AudioRequestedBytes, AudioFedBytes, AudioShortBytes,
    AudioShortEvents, AudioWrittenBytes, ProxyCalls, WebGLRequests, MemoryProtectCalls, MemoryProtectFailures, CounterCount };
enum class OwnerWork : unsigned {
    Other, RaceLoop, WorldUpdate, NativeScene, GlideAcquire, GlideRelease, Swap,
    IpxSend, IpxReceive, Diagnostics, Call4e7630, Call423b80, Call4215c0, Call485640,
    Call426680, Call4c4480, Call4c67a0, Count
};
#ifdef NFS_WEB_PERFORMANCE
// Optional sampled observer, host-thread local. Uses existing measurements;
// adds no clock, synchronization or logging to mutex/proxy events.
struct WaitCapture {double vm=0,other=0,proxy=0;};
WaitCapture* exchangeWaitCapture(WaitCapture*);
bool hasWaitCapture();
double now();
void sample(Metric metric, double milliseconds);
void add(Counter counter, uint64_t value = 1);
void frame(bool glide);
void timerDue(double at, double lateness);
void timerEntered();
void pacingSpan(Metric, double begin, double end, uint64_t priorOwner = 0, uint32_t priorEntry = 0);
void ownerAcquired(double at, uint64_t thread, uint32_t entry);
void ownerReleased(double at);
void ownerProgress(double at, uint32_t tick, bool update, bool swap);
struct OwnerScope {
    explicit OwnerScope(OwnerWork, bool eligible = true);
    ~OwnerScope();
    OwnerScope(const OwnerScope&) = delete;
    OwnerScope& operator=(const OwnerScope&) = delete;
private:
    OwnerWork previous;
    bool armed;
};
struct Scope {
    Metric metric; double start;
    explicit Scope(Metric value) : metric(value), start(now()) {}
    ~Scope() { sample(metric, now() - start); }
};
#else
inline double now() { return 0; }
inline void sample(Metric, double) {}
inline bool hasWaitCapture() {return false;}
inline void add(Counter, uint64_t = 1) {}
inline void frame(bool) {}
inline void timerDue(double, double) {}
inline void timerEntered() {}
inline void pacingSpan(Metric, double, double, uint64_t = 0, uint32_t = 0) {}
struct OwnerScope { explicit OwnerScope(OwnerWork, bool = true) {} };
struct Scope { explicit Scope(Metric) {} };
#endif
}
#endif
