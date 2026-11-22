#pragma once
// Exact all-active HOST scopes. N=2 delegates to the prior policies.
#include "../net4e12r/observe.h"
#include "../net1/barrier_vm_handoff.h"
namespace net4s2 {
using U=uint32_t;
enum class Operation:U { None=0, Summary33=1, EarlyQuit32=2 };
inline constexpr bool operationCount(U site,U count){
 return count>=3&&count<=8&&(site==0x44e4f4||site==0x4c590c);
}
inline constexpr Operation arguments(U caller,U site,U timeout,U phase,U count,bool host,U action){
 if(!host||!operationCount(site,count))return Operation::None;
 if(caller==0x44e4c0&&site==0x44e4f4&&timeout==40&&phase==33)return Operation::Summary33;
 if(caller==0x4c5720&&site==0x4c590c&&timeout==20&&phase==32&&action==4)return Operation::EarlyQuit32;
 return Operation::None;
}
inline constexpr bool rolePc(bool host,U local,U pc){return host&&local==0&&pc==0x4a6ab0;}
inline constexpr bool session(Operation op,U provider,U phase,U topology,U cancel,U mode,U input){
 if(provider!=2||phase!=3||topology!=1||cancel!=0)return false;
 if(op==Operation::Summary33)return int32_t(mode)>1;
 return op==Operation::EarlyQuit32&&mode>1&&int32_t(input)<=1;
}
inline constexpr bool pending(U gate,U ack,U phase){return gate==0&&ack!=phase;}
// Reuse the already audited all-active arena predicate, without retirement credit.
using Connections=net4e12n::Connections;
using net4e12n::connections;
#ifdef NFS_NET4S2_HARNESS
inline std::atomic<bool> enabled{true}; // Test-only prior-policy control; no native writes.
#endif
struct Stats {
 std::atomic<uint64_t> calls{0},exits{0},returns{0},handoffs{0};
 std::array<std::atomic<uint64_t>,8> callbacks{},published{},consumed{},satisfiedPolls{};
 std::array<std::atomic<uint64_t>,12> rejected{};
};
inline std::array<Stats,3> stats;
class Scope;inline thread_local Scope* current=nullptr;inline thread_local bool handingOff=false;
inline Scope* watching=nullptr; // Original VM ownership protects observer lifetime.
void event(win32::WinApplication*,const x86::CPU&,const char*,U,U=0);
class Scope {
public:
 net1::barriers::CallScope* outerStable;
 net1::BarrierCallScope stable;
 Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;
 U fs,frame,caller,site,timeout,phase,action;SDL_ThreadID owner;
 bool selected=false,valid=false;Operation operation=Operation::None;
 // Immutable scalar provenance only, explicitly approved by the user in NET-4S2.
 // Never a live guest reference or an admission decision. Every poll rereads state.
 net4d3::Identity entryIdentity;
 U clearPeer=0,denials=0;std::array<U,8> reports{};
 Scope(win32::WinApplication* a,const x86::CPU& c,U fn,U s,net1::barriers::CallKind kind)
  :outerStable(net1::barriers::current),stable(a,c,s,kind),previous(current),app(a),cpu(&c),
   fs(c.efs),frame(c.esp>=24?c.esp-24:0),caller(fn),site(s),timeout(c.eax),phase(c.edx),action(c.esi),owner(SDL_GetCurrentThreadID()){
  current=this;if(!a->executionContextHeld(c)||!net4e12n::identityMapped())return;
  if(!uint16_t(a->getMemory<uint16_t>(0x7a22da)))return;
  entryIdentity=net4d3::identity(a,true);
  selected=operationCount(site,entryIdentity.count);
  operation=arguments(caller,site,timeout,phase,entryIdentity.count,true,action);
  const bool matchingKind=(operation==Operation::Summary33&&kind==net1::barriers::CallKind::Summary33)||
   (operation==Operation::EarlyQuit32&&kind==net1::barriers::CallKind::EarlyQuit32);
  valid=selected&&matchingKind&&!previous&&!outerStable&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==fs&&net4d3::boundThread==owner;
  if(valid){NFS2_ASSERT(!watching);watching=this;++stats[U(operation)].calls;event(a,c,"call",site);}
 }
 ~Scope(){NFS2_ASSERT(current==this);if(valid){NFS2_ASSERT(watching==this);++stats[U(operation)].exits;event(app,*cpu,"scope-exit",site);watching=nullptr;}current=previous;}
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline net4d3::Guards guards(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d3::Guards g;auto* s=current;if(!s)return g;
 g.context=s->valid&&!handingOff&&!s->previous&&!s->outerStable&&s->app==a&&s->cpu==&c&&s->fs==c.efs&&s->frame==c.ebp&&s->owner==SDL_GetCurrentThreadID()&&!c.terminate&&
  net1::barriers::current==&s->stable&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==c.efs&&net4d3::boundThread==s->owner&&
  !net4e12r::current&&!net4e12n::current&&!net4e13b::current&&!net4e8::current&&!net4e6::current&&!net4e4::current&&!net4e2b::current&&!net4d5b::current&&!net4d4b::current&&!net4d3::current;
 if(!g.context||!a->executionContextHeld(c)||!net4e12n::identityMapped())return g;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 const auto id=net4d3::identity(a,true);
 g.caller=arguments(s->caller,s->site,s->timeout,s->phase,id.count,host,s->action)==s->operation&&s->operation!=Operation::None;
 g.role=rolePc(host,id.local,pc);
 if(win32::MemMap::containsRange(0x55e71c,4)&&win32::MemMap::containsRange(0x7a22dc,12)&&
    win32::MemMap::containsRange(0x6fd3b0,4)&&win32::MemMap::containsRange(0x6fd3a0,4)){
  g.session=session(s->operation,a->getMemory<U>(0x55e71c),a->getMemory<U>(0x7a22e0),a->getMemory<U>(0x7a22e4),
   uint16_t(a->getMemory<uint16_t>(0x7a22dc)),a->getMemory<U>(0x6fd3b0),a->getMemory<U>(0x6fd3a0));
 }
 g.membership=net4d3::members(id,s->entryIdentity,true);
 if(operationCount(s->site,id.count)&&win32::MemMap::containsRange(0x7a22ca,2*id.count)){
  Connections in;in.count=id.count;in.current=c.esi;in.hostGate=uint16_t(a->getMemory<uint16_t>(0x7a22ca));
  bool arenaMapped=true;
  for(U j=0;j<7;++j){const U p=0x7a22e8+108*j;const bool mapped=win32::MemMap::containsRange(p,108);arenaMapped&=mapped;if(mapped&&U(a->getMemory<U>(p+36)))++in.live;}
  for(U j=1;j<id.count;++j){auto& p=in.peers[j];p.pointer=id.peers[j];
   p.mapped=net4e12n::address(p.pointer)&&win32::MemMap::containsRange(p.pointer,108);
   if(p.mapped)p.status=a->getMemory<U>(p.pointer+36);
   p.gate=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*j));
  }
  g.connection=arenaMapped&&connections(in);
  const U peer=c.esi;
  if(peer>0&&peer<id.count&&win32::MemMap::containsRange(0x7a22ba+2*peer,2)){
   g.pending=pending(in.peers[peer].gate,uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*peer)),s->phase);
  }
 }
 g.order=c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28)&&U(a->getMemory<U>(c.ebp-4))==s->phase;
 const auto metadata=net1::barriers::vm::sample(a,c,net4d3::mainEntry);
 g.owner=metadata.owner;g.depth=metadata.depth;g.contenders=metadata.contenders;
 return g;
}
inline bool pendingAdmission(win32::WinApplication* a,const x86::CPU& c,U pc){
 auto* s=current;if(!s||!s->selected)return net4e12r::pendingAdmission(a,c,pc);
#ifdef NFS_NET4S2_HARNESS
 if(!enabled)return net4e12r::pendingAdmission(a,c,pc);
#endif
 if(!a->executionContextHeld(c))return false;
 const auto deny=net4d3::rejection(guards(a,c,pc));
 if(deny){
  if(s->valid){auto& stat=stats[U(s->operation)];++stat.rejected[deny];
   if(deny==8&&c.esi>0&&c.esi<s->entryIdentity.count)++stat.satisfiedPolls[c.esi];
   if(!(s->denials&(1u<<deny))){s->denials|=1u<<deny;event(a,c,net4d3::names[deny],pc,c.esi);}}
  return false;
 }
#ifdef NFS_NET4S2_HARNESS
 static thread_local std::array<bool,3> checked{};
 if(!checked[U(s->operation)]){checked[U(s->operation)]=true;const auto before=stats[U(s->operation)].handoffs.load();
  auto copy=c;NFS2_ASSERT(!pendingAdmission(a,copy,pc));
  NFS2_ASSERT(!pendingAdmission(a,c,0x4a6b87));
  {Scope invalid(a,c,0,0,net1::barriers::CallKind::Startup);NFS2_ASSERT(!pendingAdmission(a,c,pc));}
  a->lockContext(c);NFS2_ASSERT(!pendingAdmission(a,c,pc));a->unlockContext(c);
  handingOff=true;NFS2_ASSERT(!pendingAdmission(a,c,pc));handingOff=false;
  NFS2_ASSERT(stats[U(s->operation)].handoffs==before&&a->executionContextHeld(c));
  std::fprintf(stderr,"NET4S2-REAL-NEGATIVES PASS phase=%u CPU/PC/nested-scope/recursion/reentry\n",s->phase);
 }
#endif
 const U peer=c.esi;const bool report=s->reports[peer]++<2;
 if(report)event(a,c,"release-request",pc,peer);
 if(!net1::barriers::vm::handoffPreservingFrame(a,c,handingOff))return false;
 ++stats[U(s->operation)].handoffs;if(report)event(a,c,"VM-reacquired",pc,peer);return true;
}
}
