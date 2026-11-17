#pragma once
// Private harness only: append-only shared diagnostic storage, no native writes,
// synchronization waits, allocation, proxy, transport call or diagnostic mutex.
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <SDL3/SDL.h>
#include <emscripten/emscripten.h>
namespace readytrace {
using U=uint32_t;
enum Event:U { StartupEnter=1,VersionGuard,RangeGuard,SupportGuard,CreateBegin,
 CreateEnd,InstallResult,StartupObserve,StartupDead,StartupTimeout,StartupSuccess,
 OpenEntry,OpenSocketGuard,OpenRoleGuard,HelloSend,MessageEntry,SocketGuard,
 DecodeGuard,RoleConsumed,TransportEnter,TransportReturn,ReadyPublished,
 CloseEntry,ErrorEntry,CleanupEnter,CleanupSocket,CleanupReset,
 WaitRelease,WaitTransport,WaitWake,WaitReadmit,WaitDone,HarnessReady };
struct alignas(8) Row {
 std::atomic<U> published{0};U event=0,generation=0,invocation=0;
 U threadLow=0,threadHigh=0,eventSocket=0,currentSocket=0,a=0,b=0,c=0,d=0;
 double ms=0;U machine=0xffffffffu,reserved=0;
};
static_assert(sizeof(Row)==64&&offsetof(Row,ms)==48);
inline constexpr U capacity=1024;
inline Row rows[capacity];
inline std::atomic<U> count{0},generation{0},invocation{0};
inline void record(Event event,U es=0,U cs=0,U a=0,U b=0,U c=0,U d=0){
 const U index=count.fetch_add(1,std::memory_order_relaxed);if(index>=capacity)return;
 auto& r=rows[index];const auto thread=uint64_t(SDL_GetCurrentThreadID());
 r.event=event;r.generation=generation.load(std::memory_order_relaxed);
 r.invocation=invocation.load(std::memory_order_relaxed);
 r.threadLow=U(thread);r.threadHigh=U(thread>>32);r.eventSocket=es;r.currentSocket=cs;
 r.a=a;r.b=b;r.c=c;r.d=d;r.ms=emscripten_get_now();
 // Bootstrap has not assigned a native machine; unknown remains explicit.
 r.published.store(index+1,std::memory_order_release);
}
inline bool decision(Event event,bool value,U es=0,U cs=0,U a=0){record(event,es,cs,U(value),a);return value;}
inline void state(Event event,bool ready,bool dead,uint64_t rev){record(event,0,0,U(ready),U(dead),U(rev),U(rev>>32));}
}
extern "C" EMSCRIPTEN_KEEPALIVE uintptr_t nfs_net4e6b_trace_base(){return reinterpret_cast<uintptr_t>(readytrace::rows);}
extern "C" EMSCRIPTEN_KEEPALIVE uintptr_t nfs_net4e6b_trace_count(){return reinterpret_cast<uintptr_t>(&readytrace::count);}
