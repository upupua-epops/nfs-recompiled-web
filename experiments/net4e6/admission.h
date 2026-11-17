#pragma once
#include "context.h"
namespace net4e6 {
inline constexpr bool pending(U request){return request!=1;}
inline constexpr bool nativeOrder(U phase,U pause,U disabled,U control){return phase==1&&pause==1&&disabled==1&&control==0;}
inline std::atomic<uint64_t> calls{0},exits{0},handoffs{0};inline std::array<std::atomic<uint64_t>,12> rejected{};
void trace(win32::WinApplication*,const x86::CPU&,const char*,U,U=0,U=0);
class Scope;inline thread_local Scope* current=nullptr;inline thread_local bool handingOff=false;
class Scope {
public:
 net1::BarrierCallScope stable;Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;U fs,frame,site,timeout,phase;SDL_ThreadID owner;bool valid=false,ordered=false;net4d3::Identity initial;uint64_t pause;unsigned reports=0,deniedMask=0;
 Scope(win32::WinApplication* a,const x86::CPU& c,U s):stable(a,c,s,net1::barriers::CallKind::Continue),previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),owner(SDL_GetCurrentThreadID()),pause(pauseEpoch){
  current=this;const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;initial=net4d3::identity(a,host);
  ordered=outerMatches(predecessor,a,c)&&complete(predecessor.facts)&&net4d3::members(initial,predecessor.identity,false);predecessor={};
  valid=!previous&&a->executionContextHeld(c)&&arguments(site,timeout,phase,initial.count,host)&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==fs&&net4d3::boundThread==owner;
  if(valid){++calls;trace(a,c,"CLIENT1-enter",site);}
 }
 ~Scope(){NFS2_ASSERT(current==this);if(valid){++exits;trace(app,*cpu,"CLIENT1-scope-exit",site);}current=previous;}
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline net4d3::Guards guards(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d3::Guards g;auto* s=current;if(!s)return g;
 g.context=!handingOff&&!s->previous&&s->valid&&s->app==a&&s->cpu==&c&&s->fs==c.efs&&s->frame==c.ebp&&s->owner==SDL_GetCurrentThreadID()&&net1::barriers::current==&s->stable&&!net4e4::current&&!net4e2b::current&&!c.terminate&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==c.efs&&net4d3::boundThread==SDL_GetCurrentThreadID();
 if(!g.context||!a->executionContextHeld(c))return g;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;const auto id=net4d3::identity(a,host);
 g.caller=arguments(s->site,s->timeout,s->phase,id.count,host);g.role=!host&&pc==0x4a6b87;
 g.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0&&U(a->getMemory<U>(0x6fd3b0))>1&&int32_t(U(a->getMemory<U>(0x6fd3a0)))<=1;
 g.membership=net4d3::members(id,s->initial,false);g.connection=win32::MemMap::containsRange(0x7a22e8,108)&&id.hostLive!=0;
 if(c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28))g.order=s->ordered&&s->pause&&s->pause==pauseEpoch&&nativeOrder(U(a->getMemory<U>(c.ebp-4)),U(a->getMemory<U>(0x7d36a0)),U(a->getMemory<U>(0x560108)),U(a->getMemory<U>(0x56010c)));
 g.pending=pending(uint16_t(a->getMemory<uint16_t>(0x7a229c)));
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot meta{};if(vm->tryAdmissionSnapshot(meta)){g.owner=meta.ownerHost==SDL_GetCurrentThreadID()&&meta.ownerEntry==net4d3::mainEntry;g.depth=meta.depth==1;g.contenders=meta.waiting!=0;}return g;
}
inline bool admit(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c))return false;
 if(!current||uint16_t(a->getMemory<uint16_t>(0x7a2276))==2)return net4e4::pendingAdmission(a,c,pc);
 auto* s=current;const auto deny=net4d3::rejection(guards(a,c,pc));if(deny){++rejected[deny];if(s->valid&&s->cpu==&c&&s->frame==c.ebp&&!(s->deniedMask&(1u<<deny))){s->deniedMask|=1u<<deny;trace(a,c,net4d3::names[deny],pc);}return false;}
 const bool report=s->reports++<2;if(report)trace(a,c,"CLIENT1-release-request",pc,0,0x7a22e8);
 const auto saved=c;std::array<U,7> stack{};for(U j=0;j<7;++j)stack[j]=a->getMemory<U>(c.ebp-8+4*j);
 handingOff=true;const auto waiting=net1::barriers::detail::handoff(a,c);handingOff=false;
 NFS2_ASSERT(net4d3::sameArchitecturalCPU(saved,c));if(!c.terminate)for(U j=0;j<7;++j)NFS2_ASSERT(stack[j]==U(a->getMemory<U>(c.ebp-8+4*j)));
 if(!waiting)return false;++handoffs;if(report)trace(a,c,"CLIENT1-reacquired",pc,0,0x7a22e8);return true;
}
}
