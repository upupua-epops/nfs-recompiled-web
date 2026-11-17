#pragma once
// TEMPORARY NET-4E4 diagnostics. Only this opt-in profile includes this file.
#include "admission.h"
#include <lib/thread.h>
#if __has_include(<web_build_info.h>)
#include <web_build_info.h>
#endif
#ifndef NFS_WEB_BUILD_ID
#define NFS_WEB_BUILD_ID "NET-4E4-contract-test-not-a-game-build"
#endif
namespace net4e4 {
using U=uint32_t;
inline std::atomic<uint64_t> traceDrops{0},sequence{0},returns9{0};
inline std::array<std::atomic<uint64_t>,8> ackPublished9{},ackConsumed9{};
inline std::array<std::atomic<uint64_t>,2> callbacks{},requests{},consumedRequests{},replyCalls{},nativeReturns{};
inline std::deque<std::string> events;
inline bool watched=false;
inline void trace(win32::WinApplication* a,const x86::CPU& c,const char* event,U pc,U peer,U connection,U phase){
 if(!a->executionContextHeld(c))return;
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock()){++traceDrops;return;}
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 const auto id=net4d3::identity(a,host);win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot own{};const bool sampled=vm->tryAdmissionSnapshot(own);
 std::ostringstream s;s.precision(15);const auto serial=++sequence;
 s<<"{\"schema\":1,\"temporary\":true,\"build\":\""<<NFS_WEB_BUILD_ID<<"\",\"sequence\":"<<serial<<",\"monotonicMs\":"<<emscripten_get_now()<<",\"event\":\""<<event<<"\",\"pc\":"<<pc<<",\"phase\":"<<phase<<",\"host\":"<<host<<",\"machine\":"<<id.local<<",\"machines\":"<<id.count<<",\"peer\":"<<peer<<",\"connection\":"<<connection<<",\"guestThread\":"<<U(win32::Thread::currentThreadId())<<",\"hostThread\":"<<uint64_t(SDL_GetCurrentThreadID())<<",\"guestFS\":"<<U(c.efs)<<",\"vmSampled\":"<<sampled<<",\"owner\":"<<uint64_t(own.ownerHost)<<",\"ownerEntry\":"<<own.ownerEntry<<",\"depth\":"<<own.depth<<",\"holdMs\":"<<own.holdMs<<",\"contenders\":"<<own.waiting<<",\"eax\":"<<U(c.eax)<<",\"edx\":"<<U(c.edx)<<",\"ecx\":"<<U(c.ecx)<<",\"esi\":"<<U(c.esi)<<",\"pendingCoordination\":"<<U(a->getMemory<U>(0x7d36c0))<<",\"publishedPauseCursor\":"<<U(a->getMemory<U>(0x7d36cc))<<",\"inputDisabled\":"<<U(a->getMemory<U>(0x560108))<<",\"request\":"<<uint16_t(a->getMemory<uint16_t>(0x7a229c))<<",\"target\":"<<U(a->getMemory<U>(0x7d36c8))<<",\"consumedInput\":"<<U(a->getMemory<U>(0x7d5714))<<",\"nativeClock\":"<<U(a->getMemory<U>(0x79c1a4))<<",\"cancel\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22dc))<<",\"pause\":"<<U(a->getMemory<U>(0x7d36a0))<<",\"slots\":[";
 for(U j=0;j<8;++j){if(j)s<<',';s<<id.slots[j];}s<<"],\"peers\":[";for(U j=0;j<8;++j){if(j)s<<',';s<<id.peers[j];}s<<"]}";
 if(events.size()==192)events.pop_front();events.push_back(s.str());
 if(serial<=96)std::fprintf(stderr,"[NET-4E4] %s\n",events.back().c_str());
}
inline const char* snapshot(){static thread_local std::string value;std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock())return "{\"busy\":true}";
 std::ostringstream s;s<<"{\"schema\":1,\"scope\":\"HOST9-only-Ngt2; phase1 observation only\",\"sequence\":"<<sequence<<",\"drops\":"<<traceDrops<<",\"calls\":"<<calls<<",\"exits\":"<<exits<<",\"handoffs\":"<<handoffs<<",\"host9NativeReturns\":"<<returns9<<",\"rejected\":[";
 for(U j=0;j<12;++j){if(j)s<<',';s<<rejected[j];}s<<"],\"phases\":[";
 for(U i=0;i<2;++i){if(i)s<<',';s<<"{\"phase\":"<<(i?1:9)<<",\"callbacks\":"<<callbacks[i]<<",\"requests\":"<<requests[i]<<",\"consumedRequests\":"<<consumedRequests[i]<<",\"replyCalls\":"<<replyCalls[i]<<",\"nativeReturns\":"<<nativeReturns[i]<<'}';}
 s<<"],\"ackPublished9\":[";for(U j=0;j<8;++j){if(j)s<<',';s<<ackPublished9[j];}s<<"],\"ackConsumed9\":[";for(U j=0;j<8;++j){if(j)s<<',';s<<ackConsumed9[j];}s<<"],\"recent\":[";bool first=true;for(const auto& e:events){if(!first)s<<',';first=false;s<<e;}s<<"]}";value=s.str();return value.c_str();
}
}
