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
#ifdef NFS_WEB_PERFORMANCE
// Optional sampled observer, host-thread local. Uses existing measurements;
// adds no clock, synchronization or logging to mutex/proxy events.
struct WaitCapture {double vm=0,other=0,proxy=0;};
WaitCapture* exchangeWaitCapture(WaitCapture*);
double now();
void sample(Metric metric, double milliseconds);
void add(Counter counter, uint64_t value = 1);
void frame(bool glide);
void timerDue(double deadline);
void timerEntered();
struct Scope {
    Metric metric; double start;
    explicit Scope(Metric value) : metric(value), start(now()) {}
    ~Scope() { sample(metric, now() - start); }
};
#else
inline double now() { return 0; }
inline void sample(Metric, double) {}
inline void add(Counter, uint64_t = 1) {}
inline void frame(bool) {}
inline void timerDue(double) {}
inline void timerEntered() {}
struct Scope { explicit Scope(Metric) {} };
#endif
}
#endif
