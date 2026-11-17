#pragma once
#include "admission.h"
namespace net4e6 {
inline std::atomic<uint64_t> sequence{0},drops{0},callbacks1{0},requests1{0},consumed1{0},replies1{0},returns1{0};
inline std::array<std::atomic<uint64_t>,8> ackPublished1{},ackConsumed1{};
inline std::deque<std::string> events;
inline void trace(win32::WinApplication* a,const x86::CPU& c,const char* event,U pc,U peer,U connection){
 if(!a->executionContextHeld(c))return;
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock()){++drops;return;}
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;const auto id=net4d3::identity(a,host);
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot own{};const bool sampled=vm->tryAdmissionSnapshot(own);
 const auto serial=++sequence;std::ostringstream s;s.precision(15);
 s<<"{\"schema\":1,\"temporary\":true,\"build\":\""<<NFS_WEB_BUILD_ID<<"\",\"sequence\":"<<serial<<",\"monotonicMs\":"<<emscripten_get_now()<<",\"event\":\""<<event<<"\",\"pc\":"<<pc<<",\"phase\":1,\"machine\":"<<id.local<<",\"machines\":"<<id.count<<",\"host\":"<<host<<",\"peer\":"<<peer<<",\"connection\":"<<connection<<",\"guestThread\":"<<U(win32::Thread::currentThreadId())<<",\"hostThread\":"<<uint64_t(SDL_GetCurrentThreadID())<<",\"guestFS\":"<<U(c.efs)<<",\"vmSampled\":"<<sampled<<",\"owner\":"<<uint64_t(own.ownerHost)<<",\"ownerEntry\":"<<own.ownerEntry<<",\"depth\":"<<own.depth<<",\"contenders\":"<<own.waiting<<",\"holdMs\":"<<own.holdMs<<",\"request\":"<<uint16_t(a->getMemory<uint16_t>(0x7a229c))<<",\"pause\":"<<U(a->getMemory<U>(0x7d36a0))<<",\"inputDisabled\":"<<U(a->getMemory<U>(0x560108))<<",\"nativeClock\":"<<U(a->getMemory<U>(0x79c1a4))<<",\"cancel\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22dc))<<",\"client1Scope\":"<<bool(current)<<",\"predecessorVerified\":"<<(current?current->ordered:false)<<",\"pauseObservation\":"<<pauseEpoch<<'}';
 if(events.size()==128)events.pop_front();events.push_back(s.str());if(serial<=64)std::fprintf(stderr,"[NET-4E6] %s\n",events.back().c_str());
}
inline const char* snapshot(){static thread_local std::string value;std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock())return "{\"busy\":true}";
 std::ostringstream s;s<<"{\"schema\":1,\"scope\":\"CLIENT1-only-Ngt2; HOST1 observation only\",\"sequence\":"<<sequence<<",\"drops\":"<<drops<<",\"calls\":"<<calls<<",\"exits\":"<<exits<<",\"handoffs\":"<<handoffs<<",\"callbacks1\":"<<callbacks1<<",\"requests1\":"<<requests1<<",\"consumed1\":"<<consumed1<<",\"replyCalls1\":"<<replies1<<",\"nativeEpilogues1\":"<<returns1<<",\"rejected\":[";
 for(U j=0;j<12;++j){if(j)s<<',';s<<rejected[j];}s<<"],\"ackPublished1\":[";for(U j=0;j<8;++j){if(j)s<<',';s<<ackPublished1[j];}s<<"],\"ackConsumed1\":[";for(U j=0;j<8;++j){if(j)s<<',';s<<ackConsumed1[j];}s<<"],\"recent\":[";bool first=true;for(const auto& e:events){if(!first)s<<',';first=false;s<<e;}s<<"]}";value=s.str();return value.c_str();
}
}
