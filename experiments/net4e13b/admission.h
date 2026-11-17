#pragma once
// HOST action3/ACK11, N=2 only. Existing policies remain the fallback.
#include "../net4e8/observe.h"
namespace net4e13b {
using U=uint32_t;
inline constexpr bool arguments(U site,U timeout,U phase,U count,bool host,U action){
 return site==0x4c594c&&timeout==20&&phase==11&&count==2&&host&&action==3;
}
inline constexpr bool pending(U gate,U ack){return gate==0&&ack!=11;}
inline std::atomic<uint64_t> calls{0},exits{0},handoffs{0},nativeReturns{0},continuations{0};
inline std::array<std::atomic<uint64_t>,12> rejected{};
inline std::atomic<bool> observing{false};inline std::atomic<U> observedConnection{0};
void trace(win32::WinApplication*,const x86::CPU&,const char*,U);
class Scope;inline thread_local Scope* current=nullptr;
inline thread_local bool handingOff=false;
class Scope {
public:
 net1::BarrierCallScope stable;Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;
 U fs,frame,site,timeout,phase,action;SDL_ThreadID owner;net4d3::Identity initial;
 bool valid=false,returned=false;unsigned reports=0,deniedMask=0;
 Scope(win32::WinApplication* a,const x86::CPU& c,U s)
 :stable(a,c,s),previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),
 site(s),timeout(c.eax),phase(c.edx),action(c.esi),owner(SDL_GetCurrentThreadID()){
  current=this;if(!a->executionContextHeld(c))return;
  const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;initial=net4d3::identity(a,host);
  valid=!previous&&arguments(site,timeout,phase,initial.count,host,action)&&net4d3::bound&&
   net4d3::boundApp==a&&net4d3::boundFS==fs&&net4d3::boundThread==owner;
  if(valid){observedConnection=initial.peers[1];observing=true;++calls;trace(a,c,"HOST11-enter",site);}
 }
 ~Scope(){NFS2_ASSERT(current==this);if(valid){++exits;trace(app,*cpu,"HOST11-scope-exit",site);observing=false;}current=previous;}
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline net4d3::Guards guards(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d3::Guards g;auto* s=current;if(!s)return g;
 g.context=!handingOff&&!s->previous&&s->valid&&s->app==a&&s->cpu==&c&&s->fs==c.efs&&s->frame==c.ebp&&
  s->owner==SDL_GetCurrentThreadID()&&net1::barriers::current==&s->stable&&!net4e8::current&&
  !net4e6::current&&!net4e4::current&&!net4e2b::current&&!net4d5b::current&&!net4d4b::current&&!net4d3::current&&
  !c.terminate&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==c.efs&&net4d3::boundThread==SDL_GetCurrentThreadID();
 if(!g.context||!a->executionContextHeld(c))return g;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;const auto id=net4d3::identity(a,host);
 g.caller=arguments(s->site,s->timeout,s->phase,id.count,host,s->action);g.role=host&&pc==0x4a6ab0;
 g.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&
  U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0&&
  U(a->getMemory<U>(0x6fd3b0))>1&&int32_t(U(a->getMemory<U>(0x6fd3a0)))<=1;
 g.membership=net4d3::members(id,s->initial,true);
 const U p=id.peers[1];unsigned live=0;for(U j=0;j<7;++j)if(U(a->getMemory<U>(0x7a22e8+108*j+36)))++live;
 g.connection=id.count==2&&c.esi==1&&live==1&&p>=0x7a22e8&&p-0x7a22e8<7*108&&
  (p-0x7a22e8)%108==0&&win32::MemMap::containsRange(p,108)&&U(a->getMemory<U>(p+36))!=0;
 g.order=c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28)&&U(a->getMemory<U>(c.ebp-4))==11;
 g.pending=pending(uint16_t(a->getMemory<uint16_t>(0x7a22cc)),uint16_t(a->getMemory<uint16_t>(0x7a22bc)));
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot meta{};
 if(vm->tryAdmissionSnapshot(meta)){g.owner=meta.ownerHost==SDL_GetCurrentThreadID()&&meta.ownerEntry==net4d3::mainEntry;g.depth=meta.depth==1;g.contenders=meta.waiting!=0;}
 return g;
}
inline bool pendingAdmission(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!current)return net4e8::pendingAdmission(a,c,pc);
 if(!a->executionContextHeld(c))return false;
 auto* s=current;const auto deny=net4d3::rejection(guards(a,c,pc));
 if(deny){++rejected[deny];if(s->valid&&s->cpu==&c&&s->frame==c.ebp&&!(s->deniedMask&(1u<<deny))){s->deniedMask|=1u<<deny;trace(a,c,net4d3::names[deny],pc);}return false;}
 const bool report=s->reports++<2;if(report)trace(a,c,"HOST11-release-request",pc);
 const auto saved=c;std::array<U,7> stack{};for(U j=0;j<7;++j)stack[j]=a->getMemory<U>(c.ebp-8+4*j);
 handingOff=true;const auto waiting=net1::barriers::detail::handoff(a,c);handingOff=false;
 NFS2_ASSERT(net4d3::sameArchitecturalCPU(saved,c));
 if(!c.terminate)for(U j=0;j<7;++j)NFS2_ASSERT(stack[j]==U(a->getMemory<U>(c.ebp-8+4*j)));
 if(!waiting)return false;++handoffs;if(report)trace(a,c,"HOST11-reacquired",pc);return true;
}
}
