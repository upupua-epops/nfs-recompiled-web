#pragma once
#include "admission.h"
namespace net4e12n {
inline Scope* watching=nullptr; // Only accessed with the original VM held.
inline std::atomic<uint64_t> sequence{0},drops{0};inline std::deque<std::string> history;
inline void trace(win32::WinApplication* a,const x86::CPU& c,const char* event,U pc,U peer,unsigned selected){
 if(!a->executionContextHeld(c))return;
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock()){++drops;return;}
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot m{};const bool sampled=vm->tryAdmissionSnapshot(m);
 std::ostringstream o;o.precision(15);const auto serial=++sequence;
 o<<"{\"sequence\":"<<serial<<",\"monotonicMs\":"<<emscripten_get_now()<<",\"event\":\""<<event<<"\",\"pc\":"<<pc<<",\"kind\":"<<selected<<",\"phase\":"<<(selected==1?11:10)<<",\"machine\":"<<uint16_t(a->getMemory<uint16_t>(0x7a2278))<<",\"machines\":"<<uint16_t(a->getMemory<uint16_t>(0x7a2276))<<",\"peer\":"<<peer<<",\"ownerSampled\":"<<sampled<<",\"owner\":"<<uint64_t(m.ownerHost)<<",\"entry\":"<<m.ownerEntry<<",\"depth\":"<<m.depth<<",\"contenders\":"<<m.waiting<<",\"cancel\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22dc))<<",\"nativeClock\":"<<U(a->getMemory<U>(0x79c1a4))<<'}';
 if(history.size()==128)history.pop_front();history.push_back(o.str());if(serial<=48)std::fprintf(stderr,"[NET-4E12N] %s\n",history.back().c_str());
}
struct After {win32::WinApplication* app=nullptr;const x86::CPU* cpu=nullptr;U fs=0,frame=0,pc=0;unsigned selected=0;};
inline thread_local After after;
inline void observeOnly(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c))return;
 if(pc==0x4c58d1||pc==0x4c5951){if(after.app==a&&after.cpu==&c&&after.fs==c.efs&&after.frame==c.ebp&&after.pc==pc){++stats[after.selected].continuations;trace(a,c,"native-continuation",pc,0,after.selected);}after={};return;}
 auto* s=watching;if(!s||!s->valid||s->app!=a)return;const auto op=s->selected;
 if(!identityMapped()||!uint16_t(a->getMemory<uint16_t>(0x7a22da)))return;
 const auto id=net4d3::identity(a,true);
 if(!net4d3::members(id,s->initial,true)||!win32::MemMap::containsRange(0x7a22ba,2*id.count))return;
 if(pc==0x4a6c40&&win32::MemMap::containsRange(c.edx,4)&&uint8_t(a->getMemory<uint8_t>(c.edx))==4&&uint16_t(a->getMemory<uint16_t>(c.edx+2))==s->phase){
  for(U j=1;j<id.count;++j)if(id.peers[j]==c.eax){++stats[op].callbacks[j];trace(a,c,"original-callback",pc,j,op);}}
 if(pc==0x4a6c8b&&c.edx>0&&c.edx<2*id.count&&!(c.edx&1)){const U j=c.edx/2;if(id.peers[j]==c.edi&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*j))==s->phase){++stats[op].published[j];trace(a,c,"ACK-published",pc,j,op);}}
 if(s!=current||s->cpu!=&c||s->fs!=c.efs||s->frame!=c.ebp)return;
 if(pc==0x4a6b60&&c.esi>0&&c.esi<id.count&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi))==s->phase){s->clearPeer=c.esi;}
 if(pc==0x4a6b67&&s->clearPeer){const U j=s->clearPeer;s->clearPeer=0;if(uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*j))==0){++stats[op].consumed[j];trace(a,c,"ACK-consumed",pc,j,op);}}
 if(pc==0x4a6c38&&!c.terminate&&!uint16_t(a->getMemory<uint16_t>(0x7a22dc))&&c.esi==id.count){++stats[op].returns;after={a,&c,c.efs,U(a->getMemory<U>(c.ebp)),s->site+5,op};trace(a,c,"native-epilogue",pc,0,op);}
}
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){net4e12c::checkpoint(a,c,pc);observeOnly(a,c,pc);}
inline const char* diagnosticSnapshot(){
 static thread_local std::string value;value=net4e12c::diagnosticSnapshot();if(value.empty()||value.back()!='}')return value.c_str();
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock())return value.c_str();
 std::ostringstream o;o<<",\"net4e12n\":{\"schema\":1,\"scope\":\"HOST CS N=3..8 all active, action3/11 and action2/10 only\",\"drops\":"<<drops<<",\"sequence\":"<<sequence<<",\"operations\":[";
 for(unsigned k=1;k<=2;++k){if(k>1)o<<',';auto& s=stats[k];o<<"{\"phase\":"<<(k==1?11:10)<<",\"calls\":"<<s.calls<<",\"scopeExits\":"<<s.exits<<",\"handoffs\":"<<s.handoffs<<",\"nativeReturns\":"<<s.returns<<",\"continuations\":"<<s.continuations;
  for(const auto& name:{"callbacks","published","consumed"}){o<<",\""<<name<<"\":[";auto& arr=std::string(name)=="callbacks"?s.callbacks:std::string(name)=="published"?s.published:s.consumed;for(U j=0;j<8;++j){if(j)o<<',';o<<arr[j];}o<<']';}
  o<<",\"rejected\":[";for(U j=0;j<12;++j){if(j)o<<',';o<<s.rejected[j];}o<<"]}";}
 o<<"],\"recent\":[";bool comma=false;for(const auto& e:history){if(comma)o<<',';comma=true;o<<e;}o<<"]}}";value.pop_back();value+=o.str();return value.c_str();
}
}
