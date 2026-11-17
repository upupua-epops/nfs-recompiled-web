#pragma once
// NET-4E12Q: exact all-active N3 teardown7, independent of menu-action policies.
#include "../net4e12p/observe.h"
namespace net4e12r {
using U=uint32_t;
inline constexpr bool arguments(U site,U timeout,U phase,U count){return site==0x4c556e&&timeout==120&&phase==7&&count==3;}
inline constexpr bool address(U p){return p>=0x7a22e8&&p-0x7a22e8<7*108&&(p-0x7a22e8)%108==0;}
struct Peer {U pointer=0,status=0,gate=0;bool mapped=false;};
struct Connections {U count=0,current=0,live=0,hostGate=0;std::array<Peer,3> peers{};};
inline constexpr bool hostConnections(const Connections& i){
 if(i.count!=3||i.current<1||i.current>2||i.live!=2||i.hostGate)return false;
 for(U j=1;j<3;++j)if(!address(i.peers[j].pointer)||!i.peers[j].mapped||!i.peers[j].status||i.peers[j].gate)return false;
 return i.peers[1].pointer!=i.peers[2].pointer;
}
inline constexpr bool rolePc(bool host,U local,U pc){return host?(local==0&&pc==0x4a6ab0):((local==1||local==2)&&pc==0x4a6b87);}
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
 net1::barriers::CallScope* outerStable;net1::BarrierCallScope stable;Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;U fs,frame,site,timeout,phase;SDL_ThreadID owner;bool host=false,selected=false,valid=false;net4d3::Identity initial;U clearPeer=0;bool requestCleared=false;std::array<U,3> reports{};U denials=0;
 Scope(win32::WinApplication* a,const x86::CPU& c,U s):outerStable(net1::barriers::current),stable(a,c,s,net1::barriers::CallKind::Finish),previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),owner(SDL_GetCurrentThreadID()){
  current=this;if(!a->executionContextHeld(c))return;host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;initial=net4d3::identity(a,host);selected=initial.count==3&&site==0x4c556e;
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
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;const auto i=net4d3::identity(a,host);
 g.caller=arguments(s->site,s->timeout,s->phase,i.count);
 g.role=host==s->host&&rolePc(host,i.local,pc);
 g.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;
 g.membership=net4d3::members(i,s->initial,host);
 if(host){Connections in;in.count=i.count;in.current=c.esi;in.hostGate=uint16_t(a->getMemory<uint16_t>(0x7a22ca));
  for(U j=0;j<7;++j)if(U(a->getMemory<U>(0x7a22e8+108*j+36)))++in.live;
  if(i.count==3)for(U j=1;j<3;++j){auto& p=in.peers[j];p.pointer=i.peers[j];p.mapped=address(p.pointer)&&win32::MemMap::containsRange(p.pointer,108);if(p.mapped)p.status=a->getMemory<U>(p.pointer+36);p.gate=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*j));}
  g.connection=hostConnections(in);
 }else g.connection=win32::MemMap::containsRange(0x7a22e8,108)&&i.hostLive!=0;
 g.order=c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28)&&U(a->getMemory<U>(c.ebp-4))==7;
 if(host&&c.esi>0&&c.esi<3)g.pending=pending(true,uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*c.esi)),uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi)),0);
 else if(!host)g.pending=pending(false,0,0,uint16_t(a->getMemory<uint16_t>(0x7a229c)));
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot meta{};
 if(vm->tryAdmissionSnapshot(meta)){g.owner=meta.ownerHost==SDL_GetCurrentThreadID()&&meta.ownerEntry==net4d3::mainEntry;g.depth=meta.depth==1;g.contenders=meta.waiting!=0;}return g;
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
 const auto saved=c;std::array<U,7> stack{};for(U j=0;j<7;++j)stack[j]=a->getMemory<U>(c.ebp-8+4*j);
 handingOff=true;const auto waited=net1::barriers::detail::handoff(a,c);handingOff=false;
 NFS2_ASSERT(net4d3::sameArchitecturalCPU(saved,c));if(!c.terminate)for(U j=0;j<7;++j)NFS2_ASSERT(stack[j]==U(a->getMemory<U>(c.ebp-8+4*j)));
 if(!waited)return false;++stats.handoffs;if(report)event(a,c,"VM-reacquired",pc,peer);return true;
}
}
