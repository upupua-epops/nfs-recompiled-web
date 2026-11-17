#pragma once
#include "admission.h"
namespace net4e13b {
inline std::atomic<uint64_t> sequence{0},drops{0},callbacks{0},published{0},consumed{0};
inline std::deque<std::string> events;
inline void trace(win32::WinApplication* a,const x86::CPU& c,const char* event,U pc){
 if(!a->executionContextHeld(c))return;
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock()){++drops;return;}
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot own{};const bool sampled=vm->tryAdmissionSnapshot(own);
 std::ostringstream s;s.precision(15);const auto serial=++sequence;
 s<<"{\"schema\":1,\"sequence\":"<<serial<<",\"monotonicMs\":"<<emscripten_get_now()<<",\"event\":\""<<event<<"\",\"pc\":"<<pc
  <<",\"machine\":"<<uint16_t(a->getMemory<uint16_t>(0x7a2278))<<",\"machines\":"<<uint16_t(a->getMemory<uint16_t>(0x7a2276))
  <<",\"guestFS\":"<<U(c.efs)<<",\"vmSampled\":"<<sampled<<",\"owner\":"<<uint64_t(own.ownerHost)<<",\"depth\":"<<own.depth<<",\"contenders\":"<<own.waiting
  <<",\"ack11Peer1\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22bc))<<",\"nativeClock\":"<<U(a->getMemory<U>(0x79c1a4))<<",\"cancel\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22dc))<<'}';
 if(events.size()==64)events.pop_front();events.push_back(s.str());if(serial<=32)std::fprintf(stderr,"[NET-4E13B] %s\n",events.back().c_str());
}
struct Continuation {win32::WinApplication* app=nullptr;const x86::CPU* cpu=nullptr;U fs=0,frame=0;};
inline thread_local Continuation after;
inline thread_local bool clearing=false;
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4e8::checkpoint(a,c,pc);
 if(!a->executionContextHeld(c))return;
 if(pc==0x4c5951){
  if(after.app==a&&after.cpu==&c&&after.fs==c.efs&&after.frame==c.ebp){++continuations;trace(a,c,"HOST11-native-continuation",pc);}after={};return;
 }
 if(uint16_t(a->getMemory<uint16_t>(0x7a2276))!=2||!uint16_t(a->getMemory<uint16_t>(0x7a22da)))return;
 // These are observations at original callback/store instructions, never writes.
 if(!observing||net4d3::boundApp!=a)return;
 const U connection=a->getMemory<U>(0x7a21f4);if(connection!=observedConnection)return;
 if(pc==0x4a6c40&&c.eax==connection&&win32::MemMap::containsRange(c.edx,4)&&
    uint8_t(a->getMemory<uint8_t>(c.edx))==4&&uint16_t(a->getMemory<uint16_t>(c.edx+2))==11){++callbacks;trace(a,c,"HOST-ACK11-callback",pc);}
 if(pc==0x4a6c8b&&c.edi==connection&&c.edx==2&&uint16_t(a->getMemory<uint16_t>(0x7a22bc))==11){++published;trace(a,c,"HOST-ACK11-published",pc);}
 auto* s=current;if(!s||!s->valid||s->app!=a||s->cpu!=&c||s->frame!=c.ebp)return;
 if(pc==0x4a6b60)clearing=c.esi==1&&uint16_t(a->getMemory<uint16_t>(0x7a22bc))==11;
 if(pc==0x4a6b67&&clearing){clearing=false;if(uint16_t(a->getMemory<uint16_t>(0x7a22bc))==0){++consumed;trace(a,c,"HOST-ACK11-consumed",pc);}}
 if(pc==0x4a6c38){
  if(!c.terminate&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0&&c.esi==2){++nativeReturns;s->returned=true;after={a,&c,c.efs,U(a->getMemory<U>(c.ebp))};trace(a,c,"HOST11-native-epilogue",pc);}
 }
}
inline const char* diagnosticSnapshot(){
 static thread_local std::string value;value=net4e8::diagnosticSnapshot();if(value.empty()||value.back()!='}')return value.c_str();
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock())return value.c_str();
 std::ostringstream s;s<<",\"net4e13b\":{\"schema\":1,\"scope\":\"HOST action3 N2 call4c594c(20,11) only\",\"calls\":"<<calls<<",\"scopeExits\":"<<exits
  <<",\"handoffs\":"<<handoffs<<",\"callbacks\":"<<callbacks<<",\"ackPublished\":"<<published<<",\"ackConsumed\":"<<consumed<<",\"nativeReturns\":"<<nativeReturns<<",\"continuations\":"<<continuations
  <<",\"sequence\":"<<sequence<<",\"drops\":"<<drops<<",\"rejected\":[";
 for(U j=0;j<12;++j){if(j)s<<',';s<<rejected[j];}s<<"],\"recent\":[";bool first=true;for(const auto& e:events){if(!first)s<<',';first=false;s<<e;}s<<"]}}";
 value.pop_back();value+=s.str();return value.c_str();
}
}
