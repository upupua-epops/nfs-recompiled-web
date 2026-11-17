#pragma once
// Explicit experimental Loading callsites only. Stable N2, readiness and D4B15/16 delegate unchanged.
#include "../net4d4b/admission.h"
namespace net4d5b {
using U=uint32_t;
struct Rule{U site,timeout,base;int role;bool indexed;};
inline constexpr Rule rules[]={
 {0x49bb07,60,15,1,true},{0x49bb83,60,15,0,true},
 {0x49bc3b,60,23,1,true},{0x49bc5c,60,23,0,true},
 {0x49acea,30,31,-1,false},{0x474cae,60,13,-1,false},
 {0x4c5f05,90,3,-1,false},{0x4c5f9e,30,4,-1,false},
 {0x4c6429,90,5,-1,false},{0x4c64c8,60,6,-1,false}
};
inline constexpr const Rule* lookup(U site){for(const auto& r:rules)if(r.site==site)return &r;return nullptr;}
inline constexpr bool arguments(U site,U timeout,U phase,U index,U count,bool host){
 const auto* r=lookup(site);return r&&count>=2&&count<=8&&timeout==r->timeout&&
 (r->role<0||host==bool(r->role))&&(!r->indexed||index<count)&&phase==r->base+(r->indexed?index:0);
}
#ifdef NFS_NET4D5B_HARNESS
inline std::atomic<bool> enabled{false};
#else
inline std::atomic<bool> enabled{true}; // Only the explicit generated profile includes this header.
#endif
inline std::atomic<uint64_t> hostGrants{0},clientGrants{0},checks{0},drops{0},completionSerial{0};
inline std::array<std::atomic<unsigned>,36> calls{},exits{},returns{},clientCB{},clientPub{},clientConsumed{},clientReplies{};
inline std::array<std::array<std::atomic<unsigned>,8>,36> ackPublished{},ackConsumed{};
inline std::array<std::atomic<uint64_t>,12> rejected{};
inline std::atomic<U> activeSite{0},activePhase{0},lastSite{0},lastCompleted{0},followingPC{0};
inline std::mutex publication;inline std::deque<std::string> history;
inline void event(const char* kind,U site,U phase,U peer){std::unique_lock<std::mutex> lock(publication,std::try_to_lock);if(!lock.owns_lock()){++drops;return;}
 std::ostringstream o;o.precision(15);o<<"{\"ms\":"<<emscripten_get_now()<<",\"event\":\""<<kind<<"\",\"site\":"<<site<<",\"phase\":"<<phase<<",\"peer\":"<<peer<<'}';if(history.size()==128)history.pop_front();history.push_back(o.str());}
class Scope;inline thread_local Scope* current=nullptr;inline thread_local bool handingOff=false;
class Scope {
public:
 net4d4b::Scope baseline;Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;U fs,frame,site,timeout,phase,index;SDL_ThreadID owner;bool host,valid=false;net4d3::Identity initial;const Rule* rule;
 Scope(win32::WinApplication* a,const x86::CPU& c,U s):baseline(a,c,s),previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),index(c.ecx),owner(SDL_GetCurrentThreadID()),host(uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0),rule(lookup(s)){
  current=this;initial=net4d3::identity(a,host);
  valid=!previous&&a->executionContextHeld(c)&&arguments(s,timeout,phase,index,initial.count,host)&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==fs&&net4d3::boundThread==owner;
  if(valid){++calls[phase];activeSite=site;activePhase=phase;U zero=0;if(completionSerial)followingPC.compare_exchange_strong(zero,site);event("native-call",site,phase,initial.local);}
 }
 ~Scope(){NFS2_ASSERT(current==this);if(valid){++exits[phase];activeSite=activePhase=0;event("scope-exit",site,phase,initial.local);}current=previous;}
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline net4d3::Guards guards(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d3::Guards g;auto* s=current;if(!s)return g;
 g.context=enabled&&!handingOff&&!s->previous&&s->valid&&s->app==a&&s->cpu==&c&&s->fs==c.efs&&s->frame==c.ebp&&s->owner==SDL_GetCurrentThreadID()&&net1::barriers::current==&s->baseline.stable&&!c.terminate&&net4d3::bound&&net4d3::boundApp==a&&net4d3::boundFS==c.efs&&net4d3::boundThread==SDL_GetCurrentThreadID();
 if(!a->executionContextHeld(c))return g;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;const auto i=net4d3::identity(a,host);
 g.caller=arguments(s->site,s->timeout,s->phase,s->index,i.count,host);
 g.role=host==s->host&&(host?pc==0x4a6ab0:pc==0x4a6b87);
 g.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;
 g.membership=net4d3::members(i,s->initial,host)&&(!s->rule||!s->rule->indexed||s->index<i.count);
 if(host){g.connection=i.count>=2&&i.count<=8&&c.esi>0&&c.esi<i.count;unsigned live=0;
  for(U j=0;j<7;++j)if(U(a->getMemory<U>(0x7a22e8+108*j+36)))++live;
  if(live+1!=i.count)g.connection=false;
  if(i.count<=8)for(U j=1;j<i.count;++j){const U p=i.peers[j];if(p<0x7a22e8||p-0x7a22e8>=7*108||(p-0x7a22e8)%108||!win32::MemMap::containsRange(p,108)){g.connection=false;continue;}if(!U(a->getMemory<U>(p+36)))g.connection=false;for(U k=1;k<j;++k)if(i.peers[k]==p)g.connection=false;}
 }else g.connection=win32::MemMap::containsRange(0x7a22e8,108)&&i.hostLive!=0;
 if(s->rule&&c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28)){
  g.order=U(a->getMemory<U>(c.ebp-4))==s->phase&&(!s->rule->indexed||U(a->getMemory<U>(c.ebp+12))==s->index);
  if(host&&c.esi>0&&c.esi<8)g.pending=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*c.esi))==0&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi))!=s->phase;
  else if(!host)g.pending=uint16_t(a->getMemory<uint16_t>(0x7a229c))!=s->phase;
 }
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot meta;
 if(vm->tryAdmissionSnapshot(meta)){g.owner=meta.ownerHost==SDL_GetCurrentThreadID()&&meta.ownerEntry==net4d3::mainEntry;g.depth=meta.depth==1;g.contenders=meta.waiting!=0;}return g;
}
inline bool admit(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c))return false;
 auto* s=current;
 if(!s||!enabled||uint16_t(a->getMemory<uint16_t>(0x7a2276))==2||((s->site==0x49bb07||s->site==0x49bb83)&&(s->phase==15||s->phase==16)))return net4d4b::admit(a,c,pc);
 const auto g=guards(a,c,pc);const auto deny=net4d3::rejection(g);if(deny){++rejected[deny];return false;}
#ifdef NFS_NET4D5B_HARNESS
 static thread_local std::array<bool,10> tested{};const U slot=U(s->rule-rules);
 if(!tested[slot]){tested[slot]=true;
  for(U j=0;j<11;++j){auto bad=g;bool* flags[]={&bad.context,&bad.caller,&bad.role,&bad.session,&bad.membership,&bad.connection,&bad.order,&bad.pending,&bad.owner,&bad.depth,&bad.contenders};*flags[j]=false;NFS2_ASSERT(net4d3::rejection(bad));++checks;}
  const auto before=hostGrants+clientGrants;auto copy=c;NFS2_ASSERT(!admit(a,copy,pc));++checks;
  NFS2_ASSERT(!admit(a,c,pc==0x4a6ab0?0x4a6b87:0x4a6ab0));++checks;
  {Scope invalid(a,c,0xdeadbeef);NFS2_ASSERT(!admit(a,c,pc));++checks;}
  a->lockContext(c);NFS2_ASSERT(!admit(a,c,pc));a->unlockContext(c);++checks;
  handingOff=true;NFS2_ASSERT(!admit(a,c,pc));handingOff=false;++checks;NFS2_ASSERT(hostGrants+clientGrants==before);
 }
#endif
 const auto saved=c;std::array<U,7> stack{};for(U j=0;j<7;++j)stack[j]=a->getMemory<U>(c.ebp-8+4*j);
 handingOff=true;const auto waiting=net1::barriers::detail::handoff(a,c);handingOff=false;
 NFS2_ASSERT(net4d3::sameArchitecturalCPU(saved,c));if(!c.terminate)for(U j=0;j<7;++j)NFS2_ASSERT(stack[j]==U(a->getMemory<U>(c.ebp-8+4*j)));
 if(!waiting)return false;++(s->host?hostGrants:clientGrants);return true;
}
inline thread_local U clearPhase=0,clearPeer=0,clientPhase=0;
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d4b::checkpoint(a,c,pc);if(!a->executionContextHeld(c))return;const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 if(pc==0x4a6c40){clientPhase=0;if(!host&&c.eax==0x7a22e8&&win32::MemMap::containsRange(c.edx,4)&&uint8_t(a->getMemory<uint8_t>(c.edx))==4){const U p=uint16_t(a->getMemory<uint16_t>(c.edx+2));if(p<36){clientPhase=p;++clientCB[p];}}}
 if(pc==0x4a6ccd&&clientPhase){const U p=uint16_t(a->getMemory<uint16_t>(0x7a229c));if(p==clientPhase)++clientPub[p];clientPhase=0;}
 if(host&&pc==0x4a6c8b&&c.edx>0&&c.edx<16&&!(c.edx&1)){const U p=uint16_t(a->getMemory<uint16_t>(0x7a22ba+c.edx)),peer=c.edx/2;if(p<36&&U(a->getMemory<U>(0x7a21f0+4*peer))==c.edi)++ackPublished[p][peer];}
 auto* s=current;if(!s||!s->valid||s->cpu!=&c||s->frame!=c.ebp)return;const U p=s->phase;
 if(host){if(pc==0x4a6b60){clearPhase=p;clearPeer=c.esi;}
  if(pc==0x4a6b67&&clearPhase==p&&clearPeer>0&&clearPeer<8){NFS2_ASSERT(uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*clearPeer))==0);++ackConsumed[p][clearPeer];clearPhase=clearPeer=0;}}
 else {if(pc==0x4a6c12)clearPhase=p;if(pc==0x4a6c19&&clearPhase==p){++clientConsumed[p];clearPhase=0;}if(pc==0x4a6c33)++clientReplies[p];}
 if(pc==0x4a6c38){++returns[p];lastSite=s->site;lastCompleted=p;followingPC=0;++completionSerial;event("native-return",s->site,p,s->initial.local);}
}
inline const char* snapshot(){static std::string result;std::unique_lock<std::mutex> lock(publication,std::try_to_lock);if(!lock.owns_lock())return "{\"busy\":true}";std::ostringstream o;
 o<<"{\"schema\":1,\"scope\":\"ten-audited-Loading-callsites-cumulative\",\"enabled\":"<<(enabled?"true":"false")<<",\"hostGrants\":"<<hostGrants<<",\"clientGrants\":"<<clientGrants<<",\"guardChecks\":"<<checks<<",\"drops\":"<<drops<<",\"activeSite\":"<<activeSite<<",\"activePhase\":"<<activePhase<<",\"lastCompleted\":"<<lastCompleted<<",\"lastSite\":"<<lastSite<<",\"completionSerial\":"<<completionSerial<<",\"firstFollowingPC\":"<<followingPC<<",\"phases\":[";
 for(U p=0;p<36;++p){if(p)o<<',';o<<"{\"phase\":"<<p<<",\"calls\":"<<calls[p]<<",\"exits\":"<<exits[p]<<",\"returns\":"<<returns[p]<<",\"callbacks\":"<<clientCB[p]<<",\"published\":"<<clientPub[p]<<",\"consumed\":"<<clientConsumed[p]<<",\"replies\":"<<clientReplies[p]<<",\"ackPublished\":[";for(U j=0;j<8;++j){if(j)o<<',';o<<ackPublished[p][j];}o<<"],\"ackConsumed\":[";for(U j=0;j<8;++j){if(j)o<<',';o<<ackConsumed[p][j];}o<<"]}";}
 o<<"],\"rejected\":[";for(U j=0;j<12;++j){if(j)o<<',';o<<rejected[j];}o<<"],\"events\":[";bool first=true;for(const auto& e:history){if(!first)o<<',';first=false;o<<e;}o<<"]}";result=o.str();return result.c_str();}
inline const char* combinedSnapshot(){static std::string result;result=net4d4b::combinedSnapshot();if(result.size()<2||result.back()!='}')return result.c_str();result.pop_back();result+=",\"net4d5b\":";result+=snapshot();result+='}';return result.c_str();}
}
#ifdef NFS_NET4D5B_HARNESS
extern "C" EMSCRIPTEN_KEEPALIVE void net4d5b_enable(unsigned value){NFS2_ASSERT(value<=1&&!net4d3::bound);net4d5b::enabled=value;}
extern "C" EMSCRIPTEN_KEEPALIVE const char* net4d5b_snapshot(){return net4d5b::snapshot();}
#endif
