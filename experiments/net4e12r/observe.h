#pragma once
#include "admission.h"
namespace net4e12r {
inline std::atomic<uint64_t> sequence{0},drops{0};inline std::deque<std::string> history;
inline void event(win32::WinApplication* a,const x86::CPU& c,const char* what,U pc,U peer){
 if(!a->executionContextHeld(c))return;
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock()){++drops;return;}
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot m{};const bool sampled=vm->tryAdmissionSnapshot(m);
 const auto serial=++sequence;std::ostringstream o;o.precision(15);o<<"{\"sequence\":"<<serial<<",\"monotonicMs\":"<<emscripten_get_now()<<",\"event\":\""<<what<<"\",\"pc\":"<<pc<<",\"site\":5002606,\"phase\":7,\"machine\":"<<uint16_t(a->getMemory<uint16_t>(0x7a2278))<<",\"machines\":"<<uint16_t(a->getMemory<uint16_t>(0x7a2276))<<",\"hostRole\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22da))<<",\"peer\":"<<peer<<",\"ownerSampled\":"<<sampled<<",\"owner\":"<<uint64_t(m.ownerHost)<<",\"entry\":"<<m.ownerEntry<<",\"depth\":"<<m.depth<<",\"contenders\":"<<m.waiting<<",\"cancel\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22dc))<<'}';
 if(history.size()==96)history.pop_front();history.push_back(o.str());if(serial<=48)std::fprintf(stderr,"[NET-4E12R] %s\n",history.back().c_str());
}
inline void observeOnly(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c))return;auto* s=watching;if(!s||!s->valid||s->app!=a)return;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;if(host!=s->host||!net4d3::members(net4d3::identity(a,host),s->initial,host))return;
 const U local=s->initial.local,count=s->initial.count;
 if(pc==0x4a6c40&&win32::MemMap::containsRange(c.edx,4)&&uint8_t(a->getMemory<uint8_t>(c.edx))==4&&uint16_t(a->getMemory<uint16_t>(c.edx+2))==7){
  if(host){for(U j=1;j<count;++j)if(s->initial.peers[j]==c.eax){++stats.callbacks[j];event(a,c,"original-callback",pc,j);}}
  else if(c.eax==0x7a22e8){++stats.callbacks[local];event(a,c,"original-callback",pc,local);}}
 if(host&&pc==0x4a6c8b&&c.edx>0&&c.edx<2*count&&!(c.edx&1)){const U j=c.edx/2;if(s->initial.peers[j]==c.edi&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*j))==7){++stats.published[j];event(a,c,"ACK-published",pc,j);}}
 if(!host&&pc==0x4a6ccd&&uint16_t(a->getMemory<uint16_t>(0x7a229c))==7){++stats.published[local];event(a,c,"request-published",pc,local);}
 if(s!=current||s->cpu!=&c||s->fs!=c.efs||s->frame!=c.ebp)return;
 if(host){if(pc==0x4a6b60&&c.esi>0&&c.esi<count&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi))==7)s->clearPeer=c.esi;
  if(pc==0x4a6b67&&s->clearPeer){const U j=s->clearPeer;s->clearPeer=0;if(uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*j))==0){++stats.consumed[j];event(a,c,"ACK-consumed",pc,j);}}
 }else{
  if(pc==0x4a6c12&&uint16_t(a->getMemory<uint16_t>(0x7a229c))==7)s->requestCleared=true;
  if(pc==0x4a6c19&&s->requestCleared){s->requestCleared=false;if(uint16_t(a->getMemory<uint16_t>(0x7a229c))==0){++stats.consumed[local];event(a,c,"request-consumed",pc,local);}}
  if(pc==0x4a6c33&&c.eax==0x7a22e8&&c.ebx==4){++stats.responses[local];event(a,c,"original-response",pc,local);}
 }
 if(pc==0x4a6c38&&!c.terminate&&!uint16_t(a->getMemory<uint16_t>(0x7a22dc))){++stats.returns;event(a,c,"native-epilogue",pc,local);}
}
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){net4e12p::priorCheckpoint(a,c,pc);observeOnly(a,c,pc);}
inline const char* diagnosticSnapshot(){
 static thread_local std::string value;value=net4e12p::diagnosticSnapshot();if(value.empty()||value.back()!='}')return value.c_str();
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock())return value.c_str();
 std::ostringstream o;o<<",\"net4e12r\":{\"schema\":1,\"scope\":\"bilateral CS Finish7 4c556e(120,7) only\",\"calls\":"<<stats.calls<<",\"scopeExits\":"<<stats.exits<<",\"nativeReturns\":"<<stats.returns<<",\"handoffs\":"<<stats.handoffs<<",\"drops\":"<<drops;
 for(const auto name:{"callbacks","published","consumed","responses"}){auto& arr=std::string(name)=="callbacks"?stats.callbacks:std::string(name)=="published"?stats.published:std::string(name)=="consumed"?stats.consumed:stats.responses;o<<",\""<<name<<"\":[";for(U j=0;j<8;++j){if(j)o<<',';o<<arr[j];}o<<']';}
 o<<",\"rejected\":[";for(U j=0;j<12;++j){if(j)o<<',';o<<stats.rejected[j];}o<<"],\"recent\":[";bool comma=false;for(const auto& row:history){if(comma)o<<',';comma=true;o<<row;}o<<"]}}";value.pop_back();value+=o.str();return value.c_str();
}
}
