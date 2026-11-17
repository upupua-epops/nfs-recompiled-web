#pragma once
// Experimental Loading 15/16 only. Readiness and stable two-machine policy remain separate.
#include "../net4d3/admission.h"
namespace net4d4b {
using U=uint32_t;
#ifdef NFS_NET4D4B_HARNESS
inline std::atomic<bool> enabled{false};
#else
inline std::atomic<bool> enabled{true}; // Header is included only by the explicit profile.
#endif
inline constexpr bool caller(U site,U timeout,U phase,U index,bool host){
 return timeout==60&&index<2&&phase==15+index&&
   (host?site==0x49bb07:site==0x49bb83);
}
inline std::atomic<uint64_t> hostGrants{0},clientGrants{0},checks{0},drops{0};
inline std::array<std::atomic<unsigned>,2> calls{},exits{},returns{},clientCB{},clientPublished{},clientConsumed{},clientReplies{};
inline std::array<std::array<std::atomic<unsigned>,8>,2> ackPublished{},ackConsumed{};
inline std::array<std::atomic<uint64_t>,12> rejected{};
inline std::mutex publication;inline std::deque<std::string> history;
inline void event(const char* kind,U site,U phase,U peer){
 std::unique_lock<std::mutex> lock(publication,std::try_to_lock);if(!lock.owns_lock()){++drops;return;}
 std::ostringstream o;o.precision(15);o<<"{\"ms\":"<<emscripten_get_now()<<",\"event\":\""<<kind<<"\",\"site\":"<<site<<",\"phase\":"<<phase<<",\"peer\":"<<peer<<'}';
 if(history.size()==96)history.pop_front();history.push_back(o.str());
}
class Scope;inline thread_local Scope* current=nullptr;inline thread_local bool handingOff=false;
class Scope {
public:
 net1::BarrierCallScope stable;Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;
 U fs,frame,site,timeout,phase,index;SDL_ThreadID owner;bool host,valid=false,observed=false;net4d3::Identity initial;
 Scope(win32::WinApplication* a,const x86::CPU& c,U s):stable(a,c,s),previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),index(c.ecx),owner(SDL_GetCurrentThreadID()),host(uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0){
  current=this;initial=net4d3::identity(a,host);
  valid=!previous&&a->executionContextHeld(c)&&caller(site,timeout,phase,index,host)&&index<initial.count&&
    net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==fs&&net4d3::boundThread==owner;
  if(valid){observed=true;++calls[index];event("native-call",site,phase,initial.local);}
 }
 ~Scope(){NFS2_ASSERT(current==this);if(observed){++exits[index];event("scope-exit",site,phase,initial.local);}current=previous;}
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline net4d3::Guards guards(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d3::Guards g;auto* s=current;if(!s)return g;
 g.context=enabled&&!handingOff&&!s->previous&&s->valid&&s->app==a&&s->cpu==&c&&s->fs==c.efs&&s->frame==c.ebp&&s->owner==SDL_GetCurrentThreadID()&&net1::barriers::current==&s->stable&&!c.terminate&&
  net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==c.efs&&net4d3::boundThread==SDL_GetCurrentThreadID();
 if(!a->executionContextHeld(c))return g;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 g.caller=caller(s->site,s->timeout,s->phase,s->index,host);
 g.role=host==s->host&&(host?pc==0x4a6ab0:pc==0x4a6b87);
 g.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;
 const auto i=net4d3::identity(a,host);g.membership=net4d3::members(i,s->initial,host)&&s->index<i.count;
 if(host){
  g.connection=i.count>=2&&i.count<=8&&c.esi>0&&c.esi<i.count;unsigned live=0;
  for(U j=0;j<7;++j)if(U(a->getMemory<U>(0x7a22e8+108*j+36)))++live;
  if(live+1!=i.count)g.connection=false;
  if(i.count<=8)for(U j=1;j<i.count;++j){const U p=i.peers[j];
   if(p<0x7a22e8||p-0x7a22e8>=7*108||(p-0x7a22e8)%108||!win32::MemMap::containsRange(p,108)){g.connection=false;continue;}
   if(!U(a->getMemory<U>(p+36)))g.connection=false;
   for(U k=1;k<j;++k)if(i.peers[k]==p)g.connection=false;
  }
 }else g.connection=win32::MemMap::containsRange(0x7a22e8,108)&&i.hostLive!=0;
 if(c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28)){
  g.order=U(a->getMemory<U>(c.ebp-4))==s->phase&&U(a->getMemory<U>(c.ebp+12))==s->index;
  if(host&&c.esi>0&&c.esi<8)g.pending=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*c.esi))==0&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi))!=s->phase;
  else if(!host)g.pending=uint16_t(a->getMemory<uint16_t>(0x7a229c))!=s->phase;
 }
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot meta;
 if(vm->tryAdmissionSnapshot(meta)){g.owner=meta.ownerHost==SDL_GetCurrentThreadID()&&meta.ownerEntry==net4d3::mainEntry;g.depth=meta.depth==1;g.contenders=meta.waiting!=0;}
 return g;
}
inline bool admit(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!current||!enabled||uint16_t(a->getMemory<uint16_t>(0x7a2276))==2)return net4d3::admit(a,c,pc);
 const auto g=guards(a,c,pc);const auto deny=net4d3::rejection(g);if(deny){++rejected[deny];return false;}
#ifdef NFS_NET4D4B_HARNESS
 static thread_local bool tested=false;if(!tested){tested=true;
  for(unsigned j=0;j<11;++j){auto bad=g;bool* flags[]={&bad.context,&bad.caller,&bad.role,&bad.session,&bad.membership,&bad.connection,&bad.order,&bad.pending,&bad.owner,&bad.depth,&bad.contenders};*flags[j]=false;NFS2_ASSERT(net4d3::rejection(bad));++checks;}
  const auto saved=hostGrants+clientGrants;auto copy=c;NFS2_ASSERT(!admit(a,copy,pc));++checks;
  NFS2_ASSERT(!admit(a,c,pc==0x4a6ab0?0x4a6b87:0x4a6ab0));++checks;
  {Scope invalid(a,c,0xdeadbeef);NFS2_ASSERT(!admit(a,c,pc));++checks;}
  a->lockContext(c);NFS2_ASSERT(!admit(a,c,pc));a->unlockContext(c);++checks;
  handingOff=true;NFS2_ASSERT(!admit(a,c,pc));handingOff=false;++checks;NFS2_ASSERT(hostGrants+clientGrants==saved);
 }
#endif
 const auto saved=c;std::array<U,7> stack{};for(U j=0;j<7;++j)stack[j]=a->getMemory<U>(c.ebp-8+4*j);
 handingOff=true;const auto waiting=net1::barriers::detail::handoff(a,c);handingOff=false;
 NFS2_ASSERT(net4d3::sameArchitecturalCPU(saved,c));if(!c.terminate)for(U j=0;j<7;++j)NFS2_ASSERT(stack[j]==U(a->getMemory<U>(c.ebp-8+4*j)));
 if(!waiting)return false;const bool host=current->host;++(host?hostGrants:clientGrants);return true;
}
inline thread_local U clearingPhase=0,clearingPeer=0,clientPhase=0;
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d3::checkpoint(a,c,pc);if(!a->executionContextHeld(c))return;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 if(pc==0x4a6c40){clientPhase=0;
  if(!host&&c.eax==0x7a22e8&&win32::MemMap::containsRange(c.edx,4)&&uint8_t(a->getMemory<uint8_t>(c.edx))==4){
   const U p=uint16_t(a->getMemory<uint16_t>(c.edx+2));if(p==15||p==16){clientPhase=p;++clientCB[p-15];event("CLIENT-callback",0,p,0);}}
 }
 if(pc==0x4a6ccd&&clientPhase){const U p=uint16_t(a->getMemory<uint16_t>(0x7a229c));if(p==clientPhase){++clientPublished[p-15];event("CLIENT-request-published",0,p,0);}clientPhase=0;}
 if(host&&pc==0x4a6c8b&&c.edx>0&&c.edx<16&&!(c.edx&1)){
  const U p=uint16_t(a->getMemory<uint16_t>(0x7a22ba+c.edx)),peer=c.edx/2;
  if((p==15||p==16)&&U(a->getMemory<U>(0x7a21f0+4*peer))==c.edi){++ackPublished[p-15][peer];event("ACK-published",0,p,peer);}
 }
 auto* s=current;if(!s||!s->valid||!s->observed||s->cpu!=&c||s->frame!=c.ebp)return;
 const U leg=s->index;
 if(host){
  if(pc==0x4a6b60){clearingPhase=s->phase;clearingPeer=c.esi;}
  if(pc==0x4a6b67&&clearingPhase==s->phase&&clearingPeer>0&&clearingPeer<8){NFS2_ASSERT(uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*clearingPeer))==0);++ackConsumed[leg][clearingPeer];event("ACK-consumed",s->site,s->phase,clearingPeer);clearingPhase=clearingPeer=0;}
 }else{
  if(pc==0x4a6c12)clearingPhase=s->phase;
  if(pc==0x4a6c19&&clearingPhase==s->phase){NFS2_ASSERT(uint16_t(a->getMemory<uint16_t>(0x7a229c))==0);++clientConsumed[leg];clearingPhase=0;}
  if(pc==0x4a6c33){NFS2_ASSERT(c.eax==0x7a22e8&&c.ebx==4);++clientReplies[leg];}
 }
 if(pc==0x4a6c38){++returns[leg];event("native-return",s->site,s->phase,s->initial.local);}
}
inline const char* snapshot(){
 static std::string result;std::unique_lock<std::mutex> lock(publication,std::try_to_lock);if(!lock.owns_lock())return "{\"busy\":true}";
 std::ostringstream o;o<<"{\"schema\":1,\"scope\":\"source-call-15-16-only-cumulative\",\"enabled\":"<<(enabled?"true":"false")<<",\"hostGrants\":"<<hostGrants<<",\"clientGrants\":"<<clientGrants<<",\"guardChecks\":"<<checks<<",\"drops\":"<<drops<<",\"phases\":[";
 for(U leg=0;leg<2;++leg){if(leg)o<<',';o<<"{\"phase\":"<<15+leg<<",\"calls\":"<<calls[leg]<<",\"exits\":"<<exits[leg]<<",\"returns\":"<<returns[leg]<<",\"clientCallbacks\":"<<clientCB[leg]<<",\"clientPublished\":"<<clientPublished[leg]<<",\"clientConsumed\":"<<clientConsumed[leg]<<",\"clientReplies\":"<<clientReplies[leg]<<",\"ackPublished\":[";
  for(U j=0;j<8;++j){if(j)o<<',';o<<ackPublished[leg][j];}o<<"],\"ackConsumed\":[";for(U j=0;j<8;++j){if(j)o<<',';o<<ackConsumed[leg][j];}o<<"]}";}
 o<<"],\"rejected\":[";for(U j=0;j<12;++j){if(j)o<<',';o<<rejected[j];}o<<"],\"events\":[";bool first=true;for(const auto& e:history){if(!first)o<<',';first=false;o<<e;}o<<"]}";result=o.str();return result.c_str();
}
inline const char* combinedSnapshot(){static std::string result;result=net4d3::combinedSnapshot();if(result.size()<2||result.back()!='}')return result.c_str();result.pop_back();result+=",\"net4d4b\":";result+=snapshot();result+='}';return result.c_str();}
}
#ifdef NFS_NET4D4B_HARNESS
extern "C" EMSCRIPTEN_KEEPALIVE void net4d4b_enable(unsigned value){NFS2_ASSERT(value<=1&&!net4d3::bound);net4d4b::enabled=value;}
extern "C" EMSCRIPTEN_KEEPALIVE const char* net4d4b_snapshot(){return net4d4b::snapshot();}
#endif
