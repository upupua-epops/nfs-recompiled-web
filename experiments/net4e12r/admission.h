#pragma once
// Exact teardown7 only, independent of menu-action policies.
#include "../net4e12p/observe.h"
#include "../net1/barrier_vm_handoff.h"
namespace net4e12r {
using U=uint32_t;
inline constexpr bool finishCount(U count){return count>2&&count<=8;}
inline constexpr bool arguments(U site,U timeout,U phase,U count){return site==0x4c556e&&timeout==120&&phase==7&&finishCount(count);}
inline constexpr bool address(U p){return p>=0x7a22e8&&p-0x7a22e8<7*108&&(p-0x7a22e8)%108==0;}
struct Peer {U pointer=0,status=0,gate=0;bool mapped=false;};
struct Connections {U count=0,current=0,live=0,hostGate=0;std::array<Peer,3> peers{};};
inline constexpr bool hostConnections(const Connections& i){
 if(i.count!=3||i.current<1||i.current>2||i.live!=2||i.hostGate)return false;
 for(U j=1;j<3;++j)if(!address(i.peers[j].pointer)||!i.peers[j].mapped||!i.peers[j].status||i.peers[j].gate)return false;
 return i.peers[1].pointer!=i.peers[2].pointer;
}
// Keep the original two-remote predicate above for the independent S2 policy.
struct FinishConnections {
 U count=0,current=0,live=0,hostGate=0;
 bool arenaMapped=false;
 std::array<Peer,8> peers{};
};
inline constexpr bool finishHostConnections(const FinishConnections& in){
 if(!finishCount(in.count)||!in.current||in.current>=in.count||in.hostGate||!in.arenaMapped)return false;
 U live=0;
 for(U j=1;j<in.count;++j){
  const auto& p=in.peers[j];
  if(!address(p.pointer)||!p.mapped||!p.status||p.gate)return false;
  for(U k=1;k<j;++k)if(in.peers[k].pointer==p.pointer)return false;
  ++live;
 }
 // Validate that every live broadcast target is represented in the native
 // machine map. This is an admission guard, never an ACK or return condition.
 return live==in.live;
}
inline constexpr bool rolePc(bool host,U local,U pc,U count){return host?(local==0&&pc==0x4a6ab0):(local>0&&local<count&&pc==0x4a6b87);}
inline constexpr bool clientGates(U count,const std::array<U,8>& gates){
 if(!finishCount(count))return false;
 // R did not check remote gates on the existing three-machine CLIENT path.
 if(count==3)return true;
 for(U j=0;j<count;++j)if(gates[j])return false;
 return true;
}
inline constexpr bool pending(bool host,U gate,U ack,U request){return host?gate==0&&ack!=7:request!=7;}
#ifdef NFS_NET4E12R_HARNESS
inline std::atomic<U> policyMask{3}; // Test-only off/HOST/CLIENT controls; no guest writes.
#endif
struct Stats {std::atomic<uint64_t> calls{0},exits{0},handoffs{0},returns{0},cleanup{0};std::array<std::atomic<uint64_t>,8> callbacks{},published{},consumed{},responses{};std::array<std::atomic<uint64_t>,12> rejected{};};
inline Stats stats;
class Scope;inline thread_local Scope* current=nullptr;inline thread_local bool handingOff=false;
inline Scope* watching=nullptr; // Access only with original VM owned.
void event(win32::WinApplication*,const x86::CPU&,const char*,U,U=0);
class Scope {
public:
 net1::barriers::CallScope* outerStable;net1::BarrierCallScope stable;Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;U fs,frame,site,timeout,phase;SDL_ThreadID owner;bool host=false,selected=false,valid=false;net4d3::Identity initial;U clearPeer=0;bool requestCleared=false;std::array<U,8> reports{};U denials=0;
 Scope(win32::WinApplication* a,const x86::CPU& c,U s):outerStable(net1::barriers::current),stable(a,c,s,net1::barriers::CallKind::Finish),previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),owner(SDL_GetCurrentThreadID()){
  current=this;if(!a->executionContextHeld(c))return;
  selected=finishCount(uint16_t(a->getMemory<uint16_t>(0x7a2276)))&&site==0x4c556e;
  if(!selected)return;
  host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
  if(!host&&!win32::MemMap::containsRange(0x7a22e8,108))return;
  initial=net4d3::identity(a,host);
  valid=selected&&!previous&&!outerStable&&arguments(site,timeout,phase,initial.count)&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==fs&&net4d3::boundThread==owner;
  if(valid){NFS2_ASSERT(!watching);watching=this;++stats.calls;event(a,c,"call",site);}
 }
 ~Scope(){NFS2_ASSERT(current==this);if(valid){NFS2_ASSERT(watching==this);watching=nullptr;++stats.exits;event(app,*cpu,"scope-exit",site);}current=previous;}
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline net4d3::Guards guards(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d3::Guards g;auto* s=current;if(!s)return g;
 g.context=!handingOff&&!s->previous&&!s->outerStable&&s->valid&&s->app==a&&s->cpu==&c&&s->fs==c.efs&&s->frame==c.ebp&&s->owner==SDL_GetCurrentThreadID()&&!c.terminate&&net1::barriers::current==&s->stable&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==c.efs&&net4d3::boundThread==s->owner&&!net4e12n::current&&!net4e13b::current&&!net4e8::current&&!net4e6::current&&!net4e4::current&&!net4e2b::current&&!net4d5b::current&&!net4d4b::current&&!net4d3::current;
 if(!g.context||!a->executionContextHeld(c))return g;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 if(!host&&!win32::MemMap::containsRange(0x7a22e8,108))return g;
 const auto i=net4d3::identity(a,host);
 g.caller=arguments(s->site,s->timeout,s->phase,i.count);
 g.role=host==s->host&&rolePc(host,i.local,pc,i.count);
 g.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;
 g.membership=net4d3::members(i,s->initial,host);
 if(host){
  FinishConnections in;in.count=i.count;in.current=c.esi;in.hostGate=uint16_t(a->getMemory<uint16_t>(0x7a22ca));
  in.arenaMapped=true;
  for(U j=0;j<7;++j){
   const U p=0x7a22e8+108*j;
   if(!win32::MemMap::containsRange(p,108)){in.arenaMapped=false;break;}
   if(U(a->getMemory<U>(p+36)))++in.live;
  }
  if(finishCount(i.count))for(U j=1;j<i.count;++j){
   auto& p=in.peers[j];p.pointer=i.peers[j];
   p.mapped=address(p.pointer)&&win32::MemMap::containsRange(p.pointer,108);
   if(p.mapped)p.status=a->getMemory<U>(p.pointer+36);
   p.gate=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*j));
  }
  g.connection=finishHostConnections(in);
 }else{
  std::array<U,8> gates{};
  if(finishCount(i.count)&&i.count>3)for(U j=0;j<i.count;++j)gates[j]=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*j));
  g.connection=i.hostLive!=0&&clientGates(i.count,gates);
 }
 g.order=c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28)&&U(a->getMemory<U>(c.ebp-4))==7;
 if(host&&finishCount(i.count)&&c.esi>0&&c.esi<i.count)g.pending=pending(true,uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*c.esi)),uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi)),0);
 else if(!host)g.pending=pending(false,0,0,uint16_t(a->getMemory<uint16_t>(0x7a229c)));
 const auto meta=net1::barriers::vm::sample(a,c,net4d3::mainEntry);
 g.owner=meta.owner;g.depth=meta.depth;g.contenders=meta.contenders;return g;
}
inline bool pendingAdmission(win32::WinApplication* a,const x86::CPU& c,U pc){
 auto* s=current;if(!s||!s->selected)return net4e12n::pendingAdmission(a,c,pc);
#ifdef NFS_NET4E12R_HARNESS
 if(!(policyMask.load()&(s->host?1u:2u)))return net4e12n::pendingAdmission(a,c,pc);
#endif
 if(!a->executionContextHeld(c))return false;
 const auto deny=net4d3::rejection(guards(a,c,pc));if(deny){++stats.rejected[deny];if(!(s->denials&(1u<<deny))){s->denials|=1u<<deny;event(a,c,net4d3::names[deny],pc);}return false;}
#ifdef NFS_NET4E12R_HARNESS
 static thread_local bool checked=false;if(!checked){checked=true;const auto before=stats.handoffs.load();
  auto copy=c;NFS2_ASSERT(!pendingAdmission(a,copy,pc));
  NFS2_ASSERT(!pendingAdmission(a,c,pc==0x4a6ab0?0x4a6b87:0x4a6ab0));
  {Scope invalid(a,c,0xdeadbeef);NFS2_ASSERT(!pendingAdmission(a,c,pc));}
  a->lockContext(c);NFS2_ASSERT(!pendingAdmission(a,c,pc));a->unlockContext(c);
  handingOff=true;NFS2_ASSERT(!pendingAdmission(a,c,pc));handingOff=false;
  NFS2_ASSERT(stats.handoffs==before&&a->executionContextHeld(c));
  std::fprintf(stderr,"NET4E12R-REAL-NEGATIVES PASS CPU/PC/scope/recursion/reentry; no handoffs\n");
 }
#endif
 const U peer=s->host?U(c.esi):0;const bool report=s->reports[peer]++<2;if(report)event(a,c,"release-request",pc,peer);
 const auto waited=net1::barriers::vm::handoffPreservingFrame(a,c,handingOff);
 if(!waited)return false;++stats.handoffs;if(report)event(a,c,"VM-reacquired",pc,peer);return true;
}
}
