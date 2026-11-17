#pragma once
#include "trace.h"
#ifdef NFS_NET4E12L_RUNTIME8_RETIREMENT
#include "../net4e12l/predicate.h"
#endif
#ifdef NFS_NET4E12J_DIAGNOSTICS
#include "../net4e12j/state.h"
#endif
namespace net4e2b {
inline constexpr bool arguments(U site,U timeout,U phase,U target,U count){return site==0x4c56c7&&timeout==30&&phase==8&&target!=0&&count>2&&count<=8;}
struct Order {U phase,target,savedTarget,pending,publishedTarget,previousTarget,disabled,consumed;};
inline constexpr bool rolePc(bool host,U pc){return host?pc==0x4a6ab0:pc==0x4a6b87;}
inline constexpr bool hostPeer(U count,U peer){return count>2&&count<=8&&peer>0&&peer<count;}
inline constexpr bool pending(bool host,U gate,U ack,U request){return host?(gate==0&&ack!=8):request!=8;}
inline constexpr bool nativeOrder(const Order& o){return o.phase==8&&o.target&&o.target==o.savedTarget&&o.pending&&o.publishedTarget==o.target&&o.previousTarget==o.target&&o.disabled==1&&int32_t(o.consumed)>=int32_t(o.target);}
class Scope;inline thread_local Scope* current=nullptr;inline thread_local bool handingOff=false;
class Scope {
public:
#ifdef NFS_NET4E12L_RUNTIME8_RETIREMENT
 bool retirementCredit=false; // Recomputed per poll; never native membership.
#endif
#ifdef NFS_NET4E12J_DIAGNOSTICS
 net4e12j::ScopeState diagnostic;
#endif
 net1::BarrierCallScope stable;Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;U fs,frame,site,timeout,phase,target;SDL_ThreadID owner;bool host,valid=false;net4d3::Identity initial;std::array<unsigned,8> reports{};U pendingPeer=0xffffffff;unsigned deniedMask=0;
 Scope(win32::WinApplication* a,const x86::CPU& c,U s):stable(a,c,s,net1::barriers::CallKind::Runtime8),previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),target(c.ecx),owner(SDL_GetCurrentThreadID()),host(uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0){
  current=this;initial=net4d3::identity(a,host);valid=!previous&&a->executionContextHeld(c)&&arguments(site,timeout,phase,target,initial.count)&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==fs&&net4d3::boundThread==owner;
  if(valid){watched=true;++calls;trace(a,c,"Runtime8-enter",site);}
#ifdef NFS_NET4E12J_DIAGNOSTICS
  if(valid&&host)diagnostic.start();
#endif
 }
 ~Scope(){NFS2_ASSERT(current==this);if(valid){++exits;trace(app,*cpu,"Runtime8-scope-exit",site);}current=previous;}
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline net4d3::Guards guards(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d3::Guards g;auto* s=current;if(!s)return g;
 g.context=!handingOff&&!s->previous&&s->valid&&s->app==a&&s->cpu==&c&&s->fs==c.efs&&s->frame==c.ebp&&s->owner==SDL_GetCurrentThreadID()&&net1::barriers::current==&s->stable&&!c.terminate&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==c.efs&&net4d3::boundThread==SDL_GetCurrentThreadID();
 if(!a->executionContextHeld(c))return g;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;const auto id=net4d3::identity(a,host);
 g.caller=arguments(s->site,s->timeout,s->phase,s->target,id.count);
 g.role=host==s->host&&rolePc(host,pc);
 g.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0&&U(a->getMemory<U>(0x6fd3b0))>1&&int32_t(U(a->getMemory<U>(0x6fd3a0)))<=1;
 g.membership=net4d3::members(id,s->initial,host);
 if(host){g.connection=hostPeer(id.count,c.esi);unsigned live=0;for(U j=0;j<7;++j)if(U(a->getMemory<U>(0x7a22e8+108*j+36)))++live;if(live+1!=id.count)g.connection=false;
  if(id.count<=8)for(U j=1;j<id.count;++j){const U p=id.peers[j];if(p<0x7a22e8||p-0x7a22e8>=7*108||(p-0x7a22e8)%108||!win32::MemMap::containsRange(p,108)){g.connection=false;continue;}if(!U(a->getMemory<U>(p+36)))g.connection=false;for(U k=1;k<j;++k)if(id.peers[k]==p)g.connection=false;}
#ifdef NFS_NET4E12L_RUNTIME8_RETIREMENT
  s->retirementCredit=false;
  // C_old above is retained. NET-4E12K permits only this HOST Runtime8 N3
  // alternative; order/pending/ownership/depth/contention still gate handoff.
  if(!g.connection&&g.context&&g.caller&&g.role&&g.session&&g.membership&&id.count==3){
   retirement::Input r;r.count=id.count;r.current=c.esi;r.arenaLive=live;
   r.hostGate=uint16_t(a->getMemory<uint16_t>(0x7a22ca));
   for(U j=1;j<3;++j){auto& p=r.peers[j];p.pointer=id.peers[j];
    p.mapped=retirement::address(p.pointer)&&win32::MemMap::containsRange(p.pointer,108);
    if(p.mapped)p.status=a->getMemory<U>(p.pointer+36);
    p.gate=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*j));
   }
   s->retirementCredit=retirement::completed(r);
   g.connection=g.connection||s->retirementCredit;
  }
#endif
#ifdef NFS_NET4E12J_DIAGNOSTICS
  if(s->valid&&!s->diagnostic.finished())s->diagnostic.evaluatedArenaLive=live;
#endif
 }else g.connection=win32::MemMap::containsRange(0x7a22e8,108)&&id.hostLive!=0;
 if(c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28))g.order=nativeOrder({U(a->getMemory<U>(c.ebp-4)),s->target,U(a->getMemory<U>(c.ebp+12)),U(a->getMemory<U>(0x7d36c0)),U(a->getMemory<U>(0x7d36c8)),U(a->getMemory<U>(0x7d36cc)),U(a->getMemory<U>(0x560108)),U(a->getMemory<U>(0x7d5714))});
 if(host&&c.esi>0&&c.esi<8)g.pending=pending(true,uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*c.esi)),uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi)),0);
 else if(!host)g.pending=pending(false,0,0,uint16_t(a->getMemory<uint16_t>(0x7a229c)));
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);
#ifdef NFS_NET4E12J_DIAGNOSTICS
 if(s->valid&&!s->diagnostic.finished())s->diagnostic.evaluatedVm=vm;
#endif
 win32::Mutex::AdmissionSnapshot meta{};if(vm->tryAdmissionSnapshot(meta)){g.owner=meta.ownerHost==SDL_GetCurrentThreadID()&&meta.ownerEntry==net4d3::mainEntry;g.depth=meta.depth==1;g.contenders=meta.waiting!=0;}return g;
}
inline bool admit(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c))return false;
 if(!current||uint16_t(a->getMemory<uint16_t>(0x7a2276))==2)return net4d5b::admit(a,c,pc);
 auto* s=current;const auto g=guards(a,c,pc);const auto deny=net4d3::rejection(g);if(deny){++denials[deny];if(s->valid&&s->cpu==&c&&s->frame==c.ebp&&!(s->deniedMask&(1u<<deny))){s->deniedMask|=1u<<deny;trace(a,c,net4d3::names[deny],pc);}
#ifdef NFS_NET4E12J_DIAGNOSTICS
  net4e12j::rejected(a,c,pc,g,deny);
#endif
 return false;}
 const U peer=s->host?U(c.esi):0,connection=s->host?s->initial.peers[peer]:0x7a22e8;
 if(s->pendingPeer!=peer){s->pendingPeer=peer;trace(a,c,"Runtime8-pending",pc,peer,connection);}
 const bool report=s->reports[peer]++<2;
#ifdef NFS_NET4E12L_RUNTIME8_RETIREMENT
 if(report)trace(a,c,s->retirementCredit?"Runtime8-retirement-credit-release":"VM-release-request",pc,peer,connection);
#else
 if(report)trace(a,c,"VM-release-request",pc,peer,connection);
#endif
 const auto saved=c;std::array<U,7> stack{};for(U j=0;j<7;++j)stack[j]=a->getMemory<U>(c.ebp-8+4*j);
 handingOff=true;const auto waiting=net1::barriers::detail::handoff(a,c);handingOff=false;
 NFS2_ASSERT(net4d3::sameArchitecturalCPU(saved,c));if(!c.terminate)for(U j=0;j<7;++j)NFS2_ASSERT(stack[j]==U(a->getMemory<U>(c.ebp-8+4*j)));
 if(!waiting)return false;++grants;if(report)trace(a,c,"VM-reacquired",pc,peer,connection);return true;
}
inline const char* diagnosticSnapshot(){static thread_local std::string result;result=net4d5b::diagnosticSnapshot();if(result.empty()||result.back()!='}')return result.c_str();result.pop_back();result+=",\"net4e2b\":";result+=snapshot();result+='}';return result.c_str();}
}
