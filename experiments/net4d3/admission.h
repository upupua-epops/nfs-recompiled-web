#pragma once
// Opt-in NET-4D3 only. Native readiness calls, never a global N-machine policy.
#include "../net1/barrier_admission.h"
#include <lib/pauseaudit.h>
namespace net4d3 {
using U=uint32_t;
struct Identity {
 U count=0,local=0;std::array<int16_t,8> slots{};std::array<U,8> peers{};U hostLive=0;
 bool operator==(const Identity& b)const{return count==b.count&&local==b.local&&slots==b.slots&&peers==b.peers&&hostLive==b.hostLive;}
};
inline Identity identity(win32::WinApplication* a,bool host){
 Identity i;i.count=uint16_t(a->getMemory<uint16_t>(0x7a2276));i.local=uint16_t(a->getMemory<uint16_t>(0x7a2278));
 for(U j=0;j<8;++j){i.slots[j]=int16_t(a->getMemory<uint16_t>(0x7a227a+2*j));if(host&&j&&j<i.count&&i.count<=8)i.peers[j]=a->getMemory<U>(0x7a21f0+4*j);}
 if(!host)i.hostLive=a->getMemory<U>(0x7a230c);return i;
}
inline bool members(const Identity& i,const Identity& before,bool host){
 if(!(i==before)||i.count<2||i.count>8||(host?i.local!=0:(!i.local||i.local>=i.count)))return false;
 std::array<unsigned,8> seen{};for(auto slot:i.slots){if(slot<0)continue;if(U(slot)>=i.count)return false;++seen[slot];}
 for(U j=0;j<i.count;++j)if(seen[j]!=1)return false;return true;
}
struct Guards{bool context=false,caller=false,role=false,session=false,membership=false,connection=false,order=false,pending=false,owner=false,depth=false,contenders=false;};
inline unsigned rejection(const Guards& g){
 const bool checks[]={g.context,g.caller,g.role,g.session,g.membership,g.connection,g.order,g.pending,g.owner,g.depth,g.contenders};
 for(unsigned n=0;n<std::size(checks);++n)if(!checks[n])return n+1;return 0;
}
inline bool sameArchitecturalCPU(const x86::CPU& before,const x86::CPU& after){
 // Thread::terminate() may legitimately publish this runtime control flag
 // while VM is released. Compare architecture without undoing cancellation.
 auto comparable=after;comparable.terminate=before.terminate;
 return std::memcmp(&before,&comparable,sizeof before)==0;
}
inline constexpr const char* names[]={"eligible","context/reentry","caller/arguments","role/PC","session/cancel","membership","connection","native-order","already-satisfied/gated","VM-owner","recursive-depth","no-contenders"};
#ifdef NFS_NET4D3_HARNESS
inline constexpr U mainEntry=0x600000;
#else
inline constexpr U mainEntry=0x4f7fa0;
#endif
inline std::atomic<unsigned> mode{0}; // 0 stable, 1 HOST-only test, 2 combined.
inline win32::WinApplication* boundApp=nullptr;
inline U boundFS=0;inline SDL_ThreadID boundThread=0;
inline std::atomic<bool> bound{false};
inline std::atomic<uint64_t> epoch{0},hostGrants{0},clientGrants{0},guardChecks{0};
inline std::array<std::atomic<uint64_t>,12> hostReject{},clientReject{};
inline std::array<std::array<std::atomic<unsigned>,8>,2> ackPublished{},ackConsumed{};
inline std::array<std::atomic<unsigned>,2> clientConsumed{},clientReplies{},clientReturns{};
inline std::atomic<unsigned> activeLeg{0},nativeCalls{0},nativeExits{0};
inline std::atomic<uint64_t> clientCallbacks{0},clientPublications{0},clientBase{0},finalCB{0},finalPub{0};
inline std::atomic<U> lastSource{0};inline std::atomic<bool> closed{true};
inline std::atomic<U> observedCount{0},observedLocal{0};
inline std::atomic<int> observedHost{-1};inline std::array<std::atomic<int>,8> observedSlots{};
inline std::mutex historyMutex;inline std::deque<std::string> history;
inline void event(const char* kind,U site,U peer,U value){
 std::unique_lock<std::mutex> l(historyMutex,std::try_to_lock);if(!l.owns_lock())return;
 std::ostringstream o;o<<"{\"event\":\""<<kind<<"\",\"epoch\":"<<epoch<<",\"site\":"<<site<<",\"peer\":"<<peer<<",\"value\":"<<value<<'}';
 if(history.size()==96)history.pop_front();history.push_back(o.str());
}
inline bool activate(win32::WinApplication* a,const x86::CPU& c){
 if(bound||!a->executionContextHeld(c)||win32::pauseaudit::entry()!=mainEntry)return false;
 boundApp=a;boundFS=c.efs;boundThread=SDL_GetCurrentThreadID();bound=true;
#ifndef NFS_NET4D3_HARNESS
 mode=2;
 std::fprintf(stderr,"[net4d3-profile] enabled at original entry=0x%x FS=0x%x; readiness only; MEMFS; relay8004; later barriers unchanged\n",mainEntry,boundFS);
#endif
 return true;
}
class Scope;inline thread_local Scope* current=nullptr;inline thread_local bool handingOff=false;
struct First {bool valid=false,consumed=false,replied=false,returned=false;Identity identity;U fs=0;uint64_t epoch=0;};
inline thread_local First first;
class Scope {
public:
 net1::BarrierCallScope stable;Scope* previous;win32::WinApplication* app;const x86::CPU* cpu;U fs,frame,site,timeout,phase;bool host,valid=false,observed=false;Identity initial;
 Scope(win32::WinApplication* a,const x86::CPU& c,U s):stable(a,c,s),previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),host(uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0){
#ifdef NFS_NET4D3_HARNESS
  if(mode&&!bound)NFS2_ASSERT(activate(a,c));
#endif
  current=this;initial=identity(a,host);
  valid=!previous&&a->executionContextHeld(c)&&bound&&boundApp==a&&boundFS==fs&&boundThread==SDL_GetCurrentThreadID()&&phase==1&&((s==0x49acb1&&timeout==60)||(s==0x49acc0&&timeout==30));
  // An invalid inner scope masks its parent but must not reset its epoch or
  // first-leg evidence. A still observes the real callers without enabling VM.
  if(previous||phase!=1||!((s==0x49acb1&&timeout==60)||(s==0x49acc0&&timeout==30)))return;
  observed=true;
  if(s==0x49acb1){
   first={};++epoch;nativeCalls=0;nativeExits=0;activeLeg=1;closed=false;
   for(auto& leg:ackPublished)for(auto& n:leg)n=0;for(auto& leg:ackConsumed)for(auto& n:leg)n=0;
   for(unsigned j=0;j<2;++j){clientConsumed[j]=0;clientReplies[j]=0;clientReturns[j]=0;}
   if(!host){const auto serial=clientPublications.load();first.valid=valid&&serial&&lastSource==0x7a22e8&&uint16_t(a->getMemory<uint16_t>(0x7a229c))==1;clientBase=serial?serial-1:0;}
   first.identity=initial;first.fs=fs;first.epoch=epoch.load();
  }else if(s==0x49acc0){activeLeg=2;}
  observedCount=initial.count;observedLocal=initial.local;observedHost=host?1:0;
  for(U j=0;j<8;++j)observedSlots[j]=initial.slots[j];
  ++nativeCalls;event("native-call",site,initial.local,timeout);
 }
 ~Scope(){
  NFS2_ASSERT(current==this);if(!observed){current=previous;return;}++nativeExits;event("scope-exit",site,initial.local,phase);
  if(site==0x49acc0){closed=true;finalCB=clientCallbacks.load();finalPub=clientPublications.load();first.valid=false;}
  current=previous;
 }
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline Guards guards(win32::WinApplication* a,const x86::CPU& c,U pc){
 Guards g;auto* s=current;if(!s)return g;
 g.context=bound&&boundApp==a&&boundFS==c.efs&&boundThread==SDL_GetCurrentThreadID()&&!handingOff&&!s->previous&&s->valid&&s->app==a&&s->cpu==&c&&s->fs==c.efs&&s->frame==c.ebp&&net1::barriers::current==&s->stable&&!c.terminate;
 if(!a->executionContextHeld(c))return g;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 g.caller=s->phase==1&&((host&&((s->site==0x49acb1&&s->timeout==60)||(s->site==0x49acc0&&s->timeout==30)))||(!host&&s->site==0x49acc0&&s->timeout==30));
 g.role=host==s->host&&(host?pc==0x4a6ab0:pc==0x4a6b87);
 g.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;
 const auto i=identity(a,host);g.membership=members(i,s->initial,host);
 if(host){
  g.connection=i.count>=2&&i.count<=8&&c.esi>0&&c.esi<i.count;unsigned live=0;
  for(U j=0;j<7;++j)if(U(a->getMemory<U>(0x7a22e8+108*j+36)))++live;
  if(live+1!=i.count)g.connection=false;
  if(i.count<=8)for(U j=1;j<i.count;++j){const U p=i.peers[j];if(p<0x7a22e8||p-0x7a22e8>=7*108||(p-0x7a22e8)%108||!win32::MemMap::containsRange(p,108)){g.connection=false;continue;}if(!U(a->getMemory<U>(p+36)))g.connection=false;for(U k=1;k<j;++k)if(i.peers[k]==p)g.connection=false;}
  g.order=true;
 }else{
  g.connection=win32::MemMap::containsRange(0x7a22e8,108)&&i.hostLive!=0;
  g.order=first.valid&&first.fs==c.efs&&first.epoch==epoch&&first.consumed&&first.replied&&first.returned&&i==first.identity&&clientPublications==clientBase+1&&clientCallbacks>=clientBase+1&&clientCallbacks<=clientBase+2;
 }
 if(c.ebp>=8&&win32::MemMap::containsRange(c.ebp-8,28)&&U(a->getMemory<U>(c.ebp-4))==s->phase){
  if(host&&c.esi<8)g.pending=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*c.esi))==0&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*c.esi))!=1;
  else if(!host)g.pending=uint16_t(a->getMemory<uint16_t>(0x7a229c))!=1;
 }
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot meta;
 if(vm->tryAdmissionSnapshot(meta)){g.owner=meta.ownerHost==SDL_GetCurrentThreadID()&&meta.ownerEntry==mainEntry;g.depth=meta.depth==1;g.contenders=meta.waiting!=0;}
 return g;
}
inline bool admit(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!mode||!current||!a->executionContextHeld(c)||uint16_t(a->getMemory<uint16_t>(0x7a2276))==2)return net1::barrierAdmission(a,c,pc);
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 if(!host&&mode<2)return false;
 const auto g=guards(a,c,pc);const auto deny=rejection(g);auto& counts=host?hostReject:clientReject;
 if(deny){if(++counts[deny]==1)event("guard-reject",current->site,deny,pc);return false;}
#ifdef NFS_NET4D3_HARNESS
 static thread_local bool checked=false;if(!checked){checked=true;const auto reject=[](const Guards& bad){NFS2_ASSERT(rejection(bad));++guardChecks;};
 for(unsigned j=0;j<11;++j){auto bad=g;bool* flags[]={&bad.context,&bad.caller,&bad.role,&bad.session,&bad.membership,&bad.connection,&bad.order,&bad.pending,&bad.owner,&bad.depth,&bad.contenders};*flags[j]=false;reject(bad);}
 const auto before=hostGrants+clientGrants;const auto copy=c;NFS2_ASSERT(!admit(a,copy,pc));++guardChecks;
 const uint64_t originalEpoch=epoch.load(),originalCalls=nativeCalls.load();
 {Scope invalid(a,c,0xdeadbeef);NFS2_ASSERT(!admit(a,c,pc));++guardChecks;}
 NFS2_ASSERT(epoch==originalEpoch&&nativeCalls==originalCalls);
 a->lockContext(c);NFS2_ASSERT(!admit(a,c,pc));a->unlockContext(c);++guardChecks;
 handingOff=true;NFS2_ASSERT(!admit(a,c,pc));handingOff=false;++guardChecks;NFS2_ASSERT(hostGrants+clientGrants==before);}
#endif
 const auto saved=c;std::array<U,7> stack{};for(U j=0;j<7;++j)stack[j]=a->getMemory<U>(c.ebp-8+4*j);
 handingOff=true;const auto waiting=net1::barriers::detail::handoff(a,c);handingOff=false;
 NFS2_ASSERT(sameArchitecturalCPU(saved,c));
 if(!c.terminate)for(U j=0;j<7;++j)NFS2_ASSERT(stack[j]==U(a->getMemory<U>(c.ebp-8+4*j)));
 if(!waiting)return false;auto& grants=host?hostGrants:clientGrants;if(++grants<=4)event("VM-handoff",current->site,current->initial.local,waiting);return true;
}
inline thread_local U clearingPeer=0,clearingLeg=0;inline thread_local bool clientClearing=false;
inline thread_local U phase1Source=0;
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c))return;const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 if(host){
  if(pc==0x4a60e0&&current&&c.ebx==4&&win32::MemMap::containsRange(c.edx,4)&&uint8_t(a->getMemory<uint8_t>(c.edx))==4&&uint16_t(a->getMemory<uint16_t>(c.edx+2))==1)event("HOST-request",current->site,0,1);
  const U leg=activeLeg;if(closed||leg<1||leg>2)return;
  if(pc==0x4a6c8b&&c.edx>0&&c.edx<16&&!(c.edx&1)&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+c.edx))==1){U peer=c.edx/2;if(U(a->getMemory<U>(0x7a21f0+4*peer))==c.edi){++ackPublished[leg-1][peer];event("ACK-published-native",leg,peer,c.edi);}}
  if(pc==0x4a6b60&&current){clearingPeer=c.esi;clearingLeg=leg;}
  if(pc==0x4a6b67&&clearingPeer){NFS2_ASSERT(clearingPeer<8&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*clearingPeer))==0);++ackConsumed[clearingLeg-1][clearingPeer];event("ACK-consumed-native",clearingLeg,clearingPeer,0);clearingPeer=clearingLeg=0;}
  return;
 }
 if(pc==0x4a6c40){phase1Source=0;if(c.eax==0x7a22e8&&win32::MemMap::containsRange(c.edx,4)&&uint16_t(a->getMemory<uint16_t>(c.edx+2))==1){phase1Source=c.eax;++clientCallbacks;event("CLIENT-callback",0,uint16_t(a->getMemory<uint16_t>(0x7a2278)),c.eax);}}
 if(pc==0x4a6ccd&&phase1Source&&uint16_t(a->getMemory<uint16_t>(0x7a229c))==1){lastSource=phase1Source;phase1Source=0;++clientPublications;event("CLIENT-request-published",0,uint16_t(a->getMemory<uint16_t>(0x7a2278)),1);}
 if(!current)return;const U leg=current->site==0x49acb1?0:1;
 if(pc==0x4a6c12)clientClearing=true;
 if(pc==0x4a6c19&&clientClearing){NFS2_ASSERT(uint16_t(a->getMemory<uint16_t>(0x7a229c))==0);++clientConsumed[leg];if(!leg)first.consumed=true;clientClearing=false;event("CLIENT-consumed",current->site,current->initial.local,1);}
 if(pc==0x4a6c33){NFS2_ASSERT(c.eax==0x7a22e8&&c.ebx==4);++clientReplies[leg];if(!leg)first.replied=true;event("CLIENT-response",current->site,current->initial.local,1);}
 if(pc==0x4a6c38){++clientReturns[leg];if(!leg)first.returned=true;event("CLIENT-return",current->site,current->initial.local,1);}
}
inline const char* snapshot(){
 static std::string result;std::unique_lock<std::mutex> l(historyMutex,std::try_to_lock);if(!l.owns_lock())return "{\"busy\":true}";
 std::ostringstream o;o<<"{\"schema\":1,\"mode\":"<<mode<<",\"bound\":"<<(bound?"true":"false")<<",\"mainEntry\":"<<mainEntry<<",\"epoch\":"<<epoch<<",\"machineCount\":"<<observedCount<<",\"localMachine\":"<<observedLocal<<",\"hostRole\":"<<observedHost<<",\"nativeSlots\":[";
 if(epoch)for(U j=0;j<8;++j){if(j)o<<',';o<<observedSlots[j];}o<<"],\"calls\":"<<nativeCalls<<",\"exits\":"<<nativeExits<<",\"closed\":"<<(closed?"true":"false")<<",\"hostGrants\":"<<hostGrants<<",\"clientGrants\":"<<clientGrants<<",\"guardChecks\":"<<guardChecks<<",\"rejects\":[";
 for(U role=0;role<2;++role){if(role)o<<',';o<<'{';for(U j=0;j<12;++j){if(j)o<<',';o<<'"'<<names[j]<<"\":"<<(role?clientReject[j].load():hostReject[j].load());}o<<'}';}o<<"],\"acks\":[";
 for(U leg=0;leg<2;++leg){if(leg)o<<',';o<<"{\"published\":[";for(U p=0;p<8;++p){if(p)o<<',';o<<ackPublished[leg][p];}o<<"],\"consumed\":[";for(U p=0;p<8;++p){if(p)o<<',';o<<ackConsumed[leg][p];}o<<"]}";}
 const auto cb=closed?finalCB.load():clientCallbacks.load(),pub=closed?finalPub.load():clientPublications.load(),base=clientBase.load();
 o<<"],\"clientEpochBase\":"<<base<<",\"clientCallbackSerial\":"<<cb<<",\"clientPublicationSerial\":"<<pub<<",\"clientLegs\":[";for(U j=0;j<2;++j){if(j)o<<',';o<<"{\"callbacks\":"<<(cb>base+j?1:0)<<",\"requests\":"<<(pub>base+j?1:0)<<",\"consumed\":"<<clientConsumed[j]<<",\"replies\":"<<clientReplies[j]<<",\"returns\":"<<clientReturns[j]<<'}';}o<<"],\"events\":[";bool firstEvent=true;for(const auto& e:history){if(!firstEvent)o<<',';firstEvent=false;o<<e;}o<<"]}";result=o.str();return result.c_str();
}
inline const char* combinedSnapshot(){static std::string result;result=net1::barriers::snapshot();if(result.size()<2||result.back()!='}')return result.c_str();result.pop_back();result+=",\"net4d3\":";result+=snapshot();result+='}';return result.c_str();}
}
#ifdef NFS_NET4D3_HARNESS
extern "C" EMSCRIPTEN_KEEPALIVE void net4d3_test_mode(unsigned value){NFS2_ASSERT(value<=2&&!net4d3::bound);net4d3::mode=value;}
extern "C" EMSCRIPTEN_KEEPALIVE const char* net4d3_snapshot(){return net4d3::snapshot();}
#endif
