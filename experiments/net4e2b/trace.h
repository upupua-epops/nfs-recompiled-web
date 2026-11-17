#pragma once
// TEMPORARY NET-4E2B diagnostics. Only this opt-in profile includes this file.
#include "../net4d5b/milestones.h"
#include <lib/thread.h>
#if __has_include(<web_build_info.h>)
#include <web_build_info.h>
#endif
#ifndef NFS_WEB_BUILD_ID
#define NFS_WEB_BUILD_ID "NET-4E2B-contract-test-not-a-game-build"
#endif
namespace net4e2b {
using U=uint32_t;
inline std::atomic<uint64_t> grants{0},traceDrops{0},sequence{0},calls{0},exits{0};
inline std::array<std::atomic<uint64_t>,12> denials{};
inline std::array<std::atomic<uint64_t>,8> ackPublished8{},ackConsumed8{};
inline std::atomic<uint64_t> callbacks8{0},callbackExits8{0},requests8{0},consumedRequests8{0},replyCalls8{0},epilogues8{0};
inline std::deque<std::string> events;
inline bool watched=false; // VM-owned, per application instance; not a native flag.
inline void trace(win32::WinApplication* a,const x86::CPU& c,const char* event,U pc,U peer=0,U connection=0,U phase=8){
 if(!a->executionContextHeld(c))return;
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock()){++traceDrops;return;}
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 const auto id=net4d3::identity(a,host);win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot own{};const bool sampled=vm->tryAdmissionSnapshot(own);
 std::ostringstream s;s.precision(15);const auto serial=++sequence;
 s<<"{\"schema\":1,\"temporary\":true,\"build\":\""<<NFS_WEB_BUILD_ID<<"\",\"sequence\":"<<serial<<",\"monotonicMs\":"<<emscripten_get_now()<<",\"event\":\""<<event<<"\",\"pc\":"<<pc<<",\"phase\":"<<phase<<",\"host\":"<<host<<",\"machine\":"<<id.local<<",\"machines\":"<<id.count<<",\"peer\":"<<peer<<",\"connection\":"<<connection<<",\"guestThread\":"<<U(win32::Thread::currentThreadId())<<",\"hostThread\":"<<uint64_t(SDL_GetCurrentThreadID())<<",\"guestFS\":"<<U(c.efs)<<",\"vmSampled\":"<<sampled<<",\"owner\":"<<uint64_t(own.ownerHost)<<",\"ownerEntry\":"<<own.ownerEntry<<",\"depth\":"<<own.depth<<",\"holdMs\":"<<own.holdMs<<",\"contenders\":"<<own.waiting<<",\"eax\":"<<U(c.eax)<<",\"edx\":"<<U(c.edx)<<",\"ecx\":"<<U(c.ecx)<<",\"esi\":"<<U(c.esi)<<",\"pendingCoordination\":"<<U(a->getMemory<U>(0x7d36c0))<<",\"publishedPauseCursor\":"<<U(a->getMemory<U>(0x7d36cc))<<",\"inputDisabled\":"<<U(a->getMemory<U>(0x560108))<<",\"request\":"<<uint16_t(a->getMemory<uint16_t>(0x7a229c))<<",\"target\":"<<U(a->getMemory<U>(0x7d36c8))<<",\"consumedInput\":"<<U(a->getMemory<U>(0x7d5714))<<",\"nativeClock\":"<<U(a->getMemory<U>(0x79c1a4))<<",\"cancel\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22dc))<<",\"pause\":"<<U(a->getMemory<U>(0x7d36a0))<<",\"slots\":[";
 for(U j=0;j<8;++j){if(j)s<<',';s<<id.slots[j];}s<<"],\"peers\":[";for(U j=0;j<8;++j){if(j)s<<',';s<<id.peers[j];}s<<"]}";
 if(events.size()==192)events.pop_front();events.push_back(s.str());
 if(serial<=96)std::fprintf(stderr,"[NET-4E2B] %s\n",events.back().c_str());
}
inline const char* snapshot(){static thread_local std::string value;std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock())return "{\"busy\":true}";
 std::ostringstream s;s<<"{\"schema\":1,\"temporary\":true,\"scope\":\"Runtime8-only-Ngt2; Continue observation only\",\"sequence\":"<<sequence<<",\"drops\":"<<traceDrops<<",\"calls\":"<<calls<<",\"exits\":"<<exits<<",\"handoffs\":"<<grants<<",\"denials\":[";
 for(U j=0;j<12;++j){if(j)s<<',';s<<denials[j];}s<<"],\"callbacks8\":"<<callbacks8<<",\"callbackExits8\":"<<callbackExits8<<",\"requests8\":"<<requests8<<",\"consumedRequests8\":"<<consumedRequests8<<",\"replyCalls8\":"<<replyCalls8<<",\"epilogues8\":"<<epilogues8<<",\"ackPublished8\":[";for(U j=0;j<8;++j){if(j)s<<',';s<<ackPublished8[j];}s<<"],\"ackConsumed8\":[";for(U j=0;j<8;++j){if(j)s<<',';s<<ackConsumed8[j];}s<<"],\"recent\":[";bool first=true;for(const auto& e:events){if(!first)s<<',';first=false;s<<e;}s<<"]}";value=s.str();return value.c_str();
}
}
