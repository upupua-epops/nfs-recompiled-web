#pragma once
#include "admission.h"
namespace net4s2 {
inline std::atomic<uint64_t> sequence{0},drops{0};inline std::deque<std::string> history;
inline void event(win32::WinApplication* a,const x86::CPU& c,const char* what,U pc,U peer){
 if(!a->executionContextHeld(c))return;auto* s=watching;if(!s)return;
 if(!win32::MemMap::containsRange(0x7a2276,4)||!win32::MemMap::containsRange(0x7a22dc,2))return;
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock()){++drops;return;}
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot m{};const bool sampled=vm&&vm->tryAdmissionSnapshot(m);
 const auto serial=++sequence;std::ostringstream o;o.precision(15);
 o<<"{\"sequence\":"<<serial<<",\"monotonicMs\":"<<emscripten_get_now()<<",\"event\":\""<<what<<"\",\"pc\":"<<pc<<",\"caller\":"<<s->caller<<",\"site\":"<<s->site<<",\"phase\":"<<s->phase<<",\"timeout\":"<<s->timeout<<",\"actionAtEntry\":"<<s->action
  <<",\"machine\":"<<uint16_t(a->getMemory<uint16_t>(0x7a2278))<<",\"machines\":"<<uint16_t(a->getMemory<uint16_t>(0x7a2276))<<",\"peer\":"<<peer<<",\"ownerSampled\":"<<sampled<<",\"owner\":"<<uint64_t(m.ownerHost)<<",\"entry\":"<<m.ownerEntry<<",\"depth\":"<<m.depth<<",\"contenders\":"<<m.waiting<<",\"cancel\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22dc))<<'}';
 if(history.size()==96)history.pop_front();history.push_back(o.str());if(serial<=48)std::fprintf(stderr,"[NET-4S2] %s\n",history.back().c_str());
}
inline void observeOnly(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c))return;auto* s=watching;if(!s||!s->valid||s->app!=a)return;
 if(!net4e12n::identityMapped()||!uint16_t(a->getMemory<uint16_t>(0x7a22da))||
    !net4d3::members(net4d3::identity(a,true),s->entryIdentity,true))return;
 const U count=s->entryIdentity.count;
 if(!win32::MemMap::containsRange(0x7a22ba,2*count)||!win32::MemMap::containsRange(0x7a22dc,2))return;
 auto& stat=stats[U(s->operation)];
 if(pc==0x4a6c40&&win32::MemMap::containsRange(c.edx,4)&&uint8_t(a->getMemory<uint8_t>(c.edx))==4&&uint16_t(a->getMemory<uint16_t>(c.edx+2))==s->phase)
  for(U j=1;j<count;++j)if(s->entryIdentity.peers[j]==c.eax){++stat.callbacks[j];event(a,c,"original-callback",pc,j);}
 if(pc==0x4a6c8b&&c.edx>0&&c.edx<2*count&&!(c.edx&1)){const U j=c.edx/2;
  if(s->entryIdentity.peers[j]==c.edi&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*j))==s->phase){++stat.published[j];event(a,c,"ACK-published",pc,j);}}
 if(s!=current||s->cpu!=&c||s->fs!=c.efs||s->frame!=c.ebp)return;
 if(pc==0x4a6b60&&c.esi>0&&c.esi<count&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi))==s->phase)s->clearPeer=c.esi;
 if(pc==0x4a6b67&&s->clearPeer){const U j=s->clearPeer;s->clearPeer=0;if(uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*j))==0){++stat.consumed[j];event(a,c,"ACK-consumed",pc,j);}}
 if(pc==0x4a6c38&&!c.terminate&&!uint16_t(a->getMemory<uint16_t>(0x7a22dc))){++stat.returns;event(a,c,"native-epilogue",pc);}
}
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){net4e12r::checkpoint(a,c,pc);observeOnly(a,c,pc);}
inline const char* diagnosticSnapshot(){
 static thread_local std::string value;value=net4e12r::diagnosticSnapshot();if(value.empty()||value.back()!='}')return value.c_str();
 std::unique_lock<std::mutex> lock(net4d5b::publication,std::try_to_lock);if(!lock.owns_lock())return value.c_str();
 std::ostringstream o;o<<",\"net4s2\":{\"schema\":2,\"scope\":\"all-active HOST Summary33 and action4 EarlyQuit32 only\",\"sequence\":"<<sequence<<",\"drops\":"<<drops<<",\"operations\":[";
 for(U i=1;i<3;++i){if(i>1)o<<',';auto& s=stats[i];o<<"{\"phase\":"<<(i==1?33:32)<<",\"calls\":"<<s.calls<<",\"scopeExits\":"<<s.exits<<",\"nativeReturns\":"<<s.returns<<",\"handoffs\":"<<s.handoffs;
  for(const char* name:{"callbacks","published","consumed","satisfiedPolls"}){auto& arr=std::string(name)=="callbacks"?s.callbacks:std::string(name)=="published"?s.published:std::string(name)=="consumed"?s.consumed:s.satisfiedPolls;o<<",\""<<name<<"\":[";for(U j=0;j<arr.size();++j){if(j)o<<',';o<<arr[j];}o<<']';}
  o<<",\"rejected\":[";for(U j=0;j<12;++j){if(j)o<<',';o<<s.rejected[j];}o<<"]}";
 }
 o<<"],\"recent\":[";bool comma=false;for(const auto& row:history){if(comma)o<<',';comma=true;o<<row;}o<<"]}}";value.pop_back();value+=o.str();return value.c_str();
}
}
#ifdef NFS_NET4S2_HARNESS
extern "C" EMSCRIPTEN_KEEPALIVE const char* net4s2_snapshot(){return net4s2::diagnosticSnapshot();}
#endif
