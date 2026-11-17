#pragma once
// Experimental HOST menu actions only. No CLIENT/legacy policy is changed.
#include "../net4e12c/observe.h"
namespace net4e12n {
using U=uint32_t;
inline constexpr unsigned kind(U site,U timeout,U phase,U count,bool host,U action){
 if(!host||count!=3||timeout!=20)return 0;
 return site==0x4c594c&&phase==11&&action==3?1u:site==0x4c58cc&&phase==10&&action==2?2u:0u;
}
inline constexpr bool pending(U gate,U ack,U phase){return gate==0&&ack!=phase;}
struct Peer {U pointer=0,status=0,gate=0;bool mapped=false;};
struct Connections {U count=0,current=0,hostGate=0,live=0;std::array<Peer,3> peers{};};
inline constexpr bool address(U p){return p>=0x7a22e8&&p-0x7a22e8<7*108&&(p-0x7a22e8)%108==0;}
inline constexpr bool connections(const Connections& i){
 if(i.count!=3||i.current==0||i.current>=3||i.hostGate||i.live!=2)return false;
 for(U j=1;j<3;++j)if(!address(i.peers[j].pointer)||!i.peers[j].mapped||!i.peers[j].status||i.peers[j].gate)return false;
 return i.peers[1].pointer!=i.peers[2].pointer;
}
struct Stats {std::atomic<uint64_t> calls{0},exits{0},handoffs{0},returns{0},continuations{0};std::array<std::atomic<uint64_t>,8> callbacks{},published{},consumed{};std::array<std::atomic<uint64_t>,12> rejected{};};
inline std::array<Stats,3> stats;
class Scope;inline thread_local Scope* current=nullptr;inline thread_local bool handingOff=false;
extern Scope* watching;
void trace(win32::WinApplication*,const x86::CPU&,const char*,U,U=0,unsigned=0);
class Scope {
public:
 Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;U fs,frame,site,timeout,phase,action;SDL_ThreadID owner;net4d3::Identity initial;unsigned selected=0;bool valid=false;std::array<unsigned,8> reports{};unsigned deniedMask=0;U clearPeer=0;
 Scope(win32::WinApplication* a,const x86::CPU& c,U s):previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),action(c.esi),owner(SDL_GetCurrentThreadID()){
  current=this;if(!a->executionContextHeld(c))return;const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;initial=net4d3::identity(a,host);
  selected=kind(site,timeout,phase,initial.count,host,action);
  valid=selected&&!previous&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==fs&&net4d3::boundThread==owner;
  if(valid){NFS2_ASSERT(!watching);watching=this;++stats[selected].calls;trace(a,c,"call",site,0,selected);}
 }
 ~Scope(){NFS2_ASSERT(current==this);if(valid){NFS2_ASSERT(watching==this);watching=nullptr;++stats[selected].exits;trace(app,*cpu,"scope-exit",site,0,selected);}current=previous;}
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline net4d3::Guards guards(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d3::Guards g;auto* s=current;if(!s)return g;
 g.context=!handingOff&&!s->previous&&s->valid&&s->app==a&&s->cpu==&c&&s->fs==c.efs&&s->frame==c.ebp&&s->owner==SDL_GetCurrentThreadID()&&!c.terminate&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==c.efs&&net4d3::boundThread==s->owner&&!net4e8::current&&!net4e6::current&&!net4e4::current&&!net4e2b::current&&!net4d5b::current&&!net4d4b::current&&!net4d3::current;
 if(!g.context||!a->executionContextHeld(c))return g;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;const auto id=net4d3::identity(a,host);
 g.caller=kind(s->site,s->timeout,s->phase,id.count,host,s->action)==s->selected&&s->selected;
 g.role=host&&id.local==0&&pc==0x4a6ab0;
 g.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0&&U(a->getMemory<U>(0x6fd3b0))>1&&int32_t(U(a->getMemory<U>(0x6fd3a0)))<=1;
 g.membership=net4d3::members(id,s->initial,true);
 unsigned live=0;for(U j=0;j<7;++j)if(U(a->getMemory<U>(0x7a22e8+108*j+36)))++live;
 Connections conn;conn.count=id.count;conn.current=c.esi;conn.live=live;conn.hostGate=uint16_t(a->getMemory<uint16_t>(0x7a22ca));
 if(id.count==3)for(U j=1;j<3;++j){auto& p=conn.peers[j];p.pointer=id.peers[j];
  p.mapped=address(p.pointer)&&win32::MemMap::containsRange(p.pointer,108);
  if(p.mapped)p.status=a->getMemory<U>(p.pointer+36);
  p.gate=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*j));
 }
 g.connection=connections(conn);
 g.order=c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28)&&U(a->getMemory<U>(c.ebp-4))==s->phase;
 if(c.esi>0&&c.esi<3)g.pending=pending(uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*c.esi)),uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi)),s->phase);
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot meta{};
 if(vm->tryAdmissionSnapshot(meta)){g.owner=meta.ownerHost==SDL_GetCurrentThreadID()&&meta.ownerEntry==net4d3::mainEntry;g.depth=meta.depth==1;g.contenders=meta.waiting!=0;}return g;
}
inline bool pendingAdmission(win32::WinApplication* a,const x86::CPU& c,U pc){
 auto* s=current;if(!s||!s->selected)return net4e12c::pendingAdmission(a,c,pc);
 if(!a->executionContextHeld(c))return false;
 const auto deny=net4d3::rejection(guards(a,c,pc));if(deny){++stats[s->selected].rejected[deny];if(!(s->deniedMask&(1u<<deny))){s->deniedMask|=1u<<deny;trace(a,c,net4d3::names[deny],pc,0,s->selected);}return false;}
 const U peer=c.esi;const bool report=s->reports[peer]++<2;if(report)trace(a,c,"release-request",pc,peer,s->selected);
 const auto saved=c;std::array<U,7> stack{};for(U j=0;j<7;++j)stack[j]=a->getMemory<U>(c.ebp-8+4*j);
 handingOff=true;const auto waited=net1::barriers::detail::handoff(a,c);handingOff=false;
 NFS2_ASSERT(net4d3::sameArchitecturalCPU(saved,c));if(!c.terminate)for(U j=0;j<7;++j)NFS2_ASSERT(stack[j]==U(a->getMemory<U>(c.ebp-8+4*j)));
 if(!waited)return false;++stats[s->selected].handoffs;if(report)trace(a,c,"VM-reacquired",pc,peer,s->selected);return true;
}
}
