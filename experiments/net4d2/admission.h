#pragma once
// TEST ONLY. Never included by a production target or a Safari profile.
#include "../net1/barrier_admission.h"
namespace net4d2 {
using U=uint32_t;
enum class Deny { None,Disabled,Scope,Caller,Role,Phase,Members,Connection,Pending,Owner,Depth,Contenders,Count };
inline constexpr const char* reasons[]={"eligible","disabled","context/reentry","caller/arguments","role/PC","session/phase","membership","connection","already-satisfied/gated","VM ownership","recursive-depth","no-contenders"};
struct Identity {
 U count=0,local=0;std::array<int16_t,8> slots{};std::array<U,8> peers{};
 bool operator==(const Identity& b)const{return count==b.count&&local==b.local&&slots==b.slots&&peers==b.peers;}
};
inline bool membership(const Identity& i,const Identity& initial){
 if(!(i==initial)||i.count<2||i.count>8||i.local!=0)return false;
 std::array<unsigned,8> seen{};
 for(auto slot:i.slots){if(slot<0)continue;if(U(slot)>=i.count)return false;++seen[slot];}
 for(U j=0;j<i.count;++j)if(seen[j]!=1)return false;
 return true;
}
struct Facts {
 bool enabled=false,context=false,host=false,session=false,members=false,connections=false,pending=false,owner=false;
 U site=0,timeout=0,phase=0,pc=0,depth=0,waiting=0,entry=0,peer=0;
};
inline Deny eligibility(const Facts& f){
 if(!f.enabled)return Deny::Disabled;
 if(!f.context)return Deny::Scope;
 if(!((f.site==0x49acb1&&f.timeout==60)||(f.site==0x49acc0&&f.timeout==30))||f.phase!=1)return Deny::Caller;
 if(!f.host||f.pc!=0x4a6ab0)return Deny::Role;
 if(!f.session)return Deny::Phase;
 if(!f.members)return Deny::Members;
 if(!f.connections)return Deny::Connection;
 if(!f.pending)return Deny::Pending;
 if(!f.owner||f.entry!=0x600000)return Deny::Owner;
 if(f.depth!=1)return Deny::Depth;
 if(!f.waiting)return Deny::Contenders;
 return Deny::None;
}
inline std::atomic<bool> enabled{false},started{false};
inline std::atomic<uint64_t> granted{0},delegated{0},negativeChecks{0},realNegativeChecks{0};
inline std::array<std::atomic<uint64_t>,size_t(Deny::Count)> rejected{};
inline std::array<std::array<std::atomic<uint64_t>,8>,2> ackPublished{},ackConsumed{};
inline std::atomic<unsigned> publishedLeg{0};
inline std::mutex historyMutex;inline std::deque<std::string> history;
inline thread_local bool handingOff=false;
inline Identity identity(win32::WinApplication* a){
 Identity i;i.count=uint16_t(a->getMemory<uint16_t>(0x7a2276));i.local=uint16_t(a->getMemory<uint16_t>(0x7a2278));
 for(U j=0;j<8;++j){i.slots[j]=int16_t(a->getMemory<uint16_t>(0x7a227a+2*j));if(j&&j<i.count&&i.count<=8)i.peers[j]=a->getMemory<U>(0x7a21f0+4*j);}
 return i;
}
inline void event(const char* kind,U site,U peer,U value){
 std::unique_lock<std::mutex> l(historyMutex,std::try_to_lock);if(!l.owns_lock())return;
 std::ostringstream o;o<<"{\"kind\":\""<<kind<<"\",\"site\":"<<site<<",\"peer\":"<<peer<<",\"value\":"<<value<<'}';
 if(history.size()==64)history.pop_front();history.push_back(o.str());
}
class CallScope;inline thread_local CallScope* current=nullptr;
class CallScope {
public:
 net1::BarrierCallScope native;
 CallScope* previous;win32::WinApplication* app;const x86::CPU* cpu;U fs,frame,site,timeout,phase;SDL_ThreadID owner;Identity initial;unsigned reports=0;
 CallScope(win32::WinApplication* a,const x86::CPU& c,U s):native(a,c,s),previous(current),app(a),cpu(&c),fs(c.efs),frame(c.esp>=24?c.esp-24:0),site(s),timeout(c.eax),phase(c.edx),owner(SDL_GetCurrentThreadID()){
  started=true;current=this;if(a->executionContextHeld(c))initial=identity(a);
 }
 ~CallScope(){NFS2_ASSERT(current==this);current=previous;}
};
inline Facts facts(win32::WinApplication* a,const x86::CPU& c,U pc){
 Facts f;f.enabled=enabled.load();f.pc=pc;auto* s=current;
 if(!s)return f;
 f.site=s->site;f.timeout=s->timeout;f.phase=s->phase;
 f.context=!handingOff&&!s->previous&&s->app==a&&s->cpu==&c&&s->owner==SDL_GetCurrentThreadID()&&s->fs==c.efs&&s->frame==c.ebp&&
  net1::barriers::current==&s->native&&!c.terminate;
 if(!a->executionContextHeld(c))return f;
 f.host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 f.session=U(a->getMemory<U>(0x55e71c))==2&&U(a->getMemory<U>(0x7a22e0))==3&&U(a->getMemory<U>(0x7a22e4))==1&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;
 const auto i=identity(a);f.members=membership(i,s->initial);
 f.peer=c.esi;f.connections=i.count>=2&&i.count<=8&&f.peer>0&&f.peer<i.count;
 unsigned live=0;
 for(U j=0;j<7;++j)if(U(a->getMemory<U>(0x7a22e8+108*j+36)))++live;
 if(live+1!=i.count)f.connections=false;
 if(i.count<=8)for(U j=1;j<i.count;++j){
  U p=i.peers[j];
  if(p<0x7a22e8||p-0x7a22e8>=7*108||(p-0x7a22e8)%108||!win32::MemMap::containsRange(p,108)){f.connections=false;continue;}
  if(!U(a->getMemory<U>(p+36)))f.connections=false;
  for(U k=1;k<j;++k)if(i.peers[k]==p)f.connections=false;
 }
 if(f.peer<8&&c.ebp>=4&&win32::MemMap::containsRange(c.ebp-4,4))
  f.pending=U(a->getMemory<U>(c.ebp-4))==s->phase&&uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*f.peer))==0&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*f.peer))!=s->phase;
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot meta;
 if(vm->tryAdmissionSnapshot(meta)){f.owner=meta.ownerHost==SDL_GetCurrentThreadID();f.entry=meta.ownerEntry;f.depth=meta.depth;f.waiting=meta.waiting;}
 return f;
}
inline void negatives(const Facts& valid){
 static thread_local bool done=false;if(done)return;done=true;
 NFS2_ASSERT(eligibility(valid)==Deny::None);
 const auto check=[&](Facts f){NFS2_ASSERT(eligibility(f)!=Deny::None);++negativeChecks;};
 Facts f=valid;f.enabled=false;check(f);f=valid;f.context=false;check(f);
 f=valid;f.site=0x49acea;check(f);f=valid;++f.timeout;check(f);f=valid;++f.phase;check(f);
 f=valid;f.host=false;check(f);f=valid;f.pc=0x4a6b87;check(f);
 f=valid;f.session=false;check(f);f=valid;f.members=false;check(f);
 f=valid;f.connections=false;check(f);f=valid;f.pending=false;check(f);
 f=valid;f.owner=false;check(f);f=valid;f.entry=0x4df730;check(f);
 f=valid;f.depth=2;check(f);f=valid;f.depth=0;check(f);f=valid;f.waiting=0;check(f);
}
inline bool admit(win32::WinApplication* a,const x86::CPU& c,U pc){
 // Exactly the old decision/helper on A and for ALL two-machine sessions.
 if(!enabled.load()||!a->executionContextHeld(c)||uint16_t(a->getMemory<uint16_t>(0x7a2276))==2){++delegated;return net1::barrierAdmission(a,c,pc);}
 const Facts f=facts(a,c,pc);const Deny deny=eligibility(f);
 if(deny!=Deny::None){++rejected[size_t(deny)];return false;}
 negatives(f);
 static thread_local bool realTested=false;
 if(!realTested){
  realTested=true;const auto count=granted.load();x86::CPU wrongContext=c;
  NFS2_ASSERT(!admit(a,wrongContext,pc));++realNegativeChecks;
  NFS2_ASSERT(!admit(a,c,0x4a6b87));++realNegativeChecks;
  {CallScope nested(a,c,0xdeadbeef);NFS2_ASSERT(!admit(a,c,pc));++realNegativeChecks;}
  a->lockContext(c);NFS2_ASSERT(!admit(a,c,pc));a->unlockContext(c);++realNegativeChecks;
  auto changed=current->initial;changed.count=0;NFS2_ASSERT(!membership(changed,changed));++negativeChecks;
  changed=current->initial;changed.count=9;NFS2_ASSERT(!membership(changed,changed));++negativeChecks;
  changed=current->initial;changed.slots.fill(-1);NFS2_ASSERT(!membership(changed,changed));++negativeChecks;
  changed=current->initial;changed.slots[1]=0;NFS2_ASSERT(!membership(changed,changed));++negativeChecks;
  changed=current->initial;++changed.count;NFS2_ASSERT(!membership(changed,current->initial));++negativeChecks;
  NFS2_ASSERT(granted==count);
 }
 handingOff=true;const auto saved=c;
 const unsigned waiting=net1::barriers::detail::handoff(a,c);handingOff=false;
 NFS2_ASSERT(std::memcmp(&saved,&c,sizeof c)==0);
 if(!waiting)return false;
 ++granted;if(current->reports++<2)event("HOST-handoff",current->site,f.peer,f.waiting);
 return true;
}
inline thread_local unsigned clearPeer=0,clearLeg=0;
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c)||uint16_t(a->getMemory<uint16_t>(0x7a22da))==0)return;
 if(pc==0x4a60e0&&current&&win32::MemMap::containsRange(c.edx,4)&&uint8_t(a->getMemory<uint8_t>(c.edx))==4&&uint16_t(a->getMemory<uint16_t>(c.edx+2))==1){
  publishedLeg=current->site==0x49acb1?1:2;event("HOST-request",current->site,0,publishedLeg);return;
 }
 unsigned leg=publishedLeg.load();if(leg<1||leg>2)return;
 if(pc==0x4a6c8b&&c.edx<16){
  const U peer=c.edx/2;NFS2_ASSERT(peer>0&&peer<8);
  NFS2_ASSERT(U(a->getMemory<U>(0x7a21f0+4*peer))==c.edi);
  ++ackPublished[leg-1][peer];event("ACK-published-native",leg,peer,U(c.edi));
 }
 if(pc==0x4a6b60&&current){clearPeer=c.esi;clearLeg=current->site==0x49acb1?1:2;}
 if(pc==0x4a6b67&&clearPeer){
  NFS2_ASSERT(clearPeer<8&&uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*clearPeer))==0);
  ++ackConsumed[clearLeg-1][clearPeer];event("ACK-consumed-native",clearLeg,clearPeer,0);clearPeer=clearLeg=0;
 }
}
inline const char* snapshot(){
 static std::string result;std::unique_lock<std::mutex> l(historyMutex,std::try_to_lock);if(!l.owns_lock())return "{\"busy\":true}";
 std::ostringstream o;o<<"{\"enabled\":"<<(enabled?"true":"false")<<",\"HOSTOnly\":true,\"granted\":"<<granted<<",\"delegatedOriginal\":"<<delegated<<",\"negativeProjectionChecks\":"<<negativeChecks<<",\"realNegativeChecks\":"<<realNegativeChecks<<",\"rejections\":{";
 for(unsigned i=0;i<unsigned(Deny::Count);++i){if(i)o<<',';o<<'"'<<reasons[i]<<"\":"<<rejected[i];}o<<"},\"acks\":[";
 for(unsigned leg=0;leg<2;++leg){if(leg)o<<',';o<<"{\"leg\":"<<leg+1<<",\"published\":[";for(unsigned p=0;p<8;++p){if(p)o<<',';o<<ackPublished[leg][p];}o<<"],\"consumed\":[";for(unsigned p=0;p<8;++p){if(p)o<<',';o<<ackConsumed[leg][p];}o<<"]}";}o<<"],\"events\":[";
 bool first=true;for(const auto& e:history){if(!first)o<<',';first=false;o<<e;}o<<"]}";result=o.str();return result.c_str();
}
}
extern "C" EMSCRIPTEN_KEEPALIVE void net4d2_enable(unsigned value){NFS2_ASSERT(!net4d2::started);net4d2::enabled=value!=0;}
extern "C" EMSCRIPTEN_KEEPALIVE const char* net4d2_snapshot(){return net4d2::snapshot();}
