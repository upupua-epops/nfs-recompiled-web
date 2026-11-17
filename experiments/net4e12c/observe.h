#pragma once
// Diagnostic-only wrapper. All admission decisions are returned unchanged.
#include "../net4e13b/observe.h"
#ifdef NFS_NET4E12J_DIAGNOSTICS
#include "../net4e12j/observe.h"
#endif
namespace net4e12c {
using U=uint32_t;
// Writers hold the existing VM. Published cells are immutable and never reused;
// acquire/release publication permits Download log without taking any mutex.
struct Cell {std::atomic<bool> ready{false};std::string json;};
inline std::array<Cell,48> cells;
inline unsigned used=0,resetEpoch=0,following=0;
#ifdef NFS_NET4E12J_DIAGNOSTICS
inline unsigned nextDiagnosticSequence(){return used+1;}
#endif
inline bool first9=false,first1=false;
#ifdef NFS_NET4E12E_HOST9_RETIREMENT
inline bool creditSeen=false;
#endif
#ifdef NFS_NET4E12G_HOST1_RETIREMENT
inline bool host1CreditSeen=false;
#endif
inline std::atomic<unsigned> overflow{0};
inline void publish(std::string text){
 if(used==cells.size()){++overflow;return;}
 cells[used].json=std::move(text);cells[used].ready.store(true,std::memory_order_release);++used;
}
inline bool arena(U p){return p>=0x7a22e8&&p-0x7a22e8<7*108&&(p-0x7a22e8)%108==0;}
inline bool countMatches(U live,U n){return live+1==n;}
inline bool liveRequired(U live){return live!=0;} // Current guard; no gate exception.
inline void capture(win32::WinApplication* a,const x86::CPU& c,const char* event,U pc,bool result,unsigned rejection){
 if(!a->executionContextHeld(c))return;
 if(used==cells.size()){++overflow;return;}
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 const auto id=net4d3::identity(a,host);
 auto* s9=net4e4::current;auto* s1=net4e8::current;
 const net4d3::Identity* initial=s9?&s9->initial:(s1?&s1->initial:nullptr);
 std::ostringstream o;o.precision(15);
 o<<"{\"event\":\""<<event<<"\",\"sequence\":"<<used+1<<",\"monotonicMs\":"<<emscripten_get_now()
  <<",\"diagnosticResetEpoch\":"<<resetEpoch<<",\"nativeMembershipGeneration\":null,\"readinessObservationEpoch\":"<<net4d3::epoch.load()
  <<",\"pc\":"<<pc<<",\"callsite\":"<<(s9?s9->site:(s1?s1->site:0))<<",\"timeout\":"<<(s9?s9->timeout:(s1?s1->timeout:0))
  <<",\"phase\":"<<(s9?s9->phase:(s1?s1->phase:0))<<",\"host\":"<<host<<",\"machine\":"<<id.local<<",\"machines\":"<<id.count
  <<",\"currentPeer\":"<<U(c.esi)<<",\"admissionReturned\":";if(pc==0x4a6ab0)o<<result;else o<<"null";o<<",\"originalFirstFailedGuard\":";if(rejection)o<<rejection;else o<<"null";o
  <<",\"provider\":"<<U(a->getMemory<U>(0x55e71c))<<",\"session\":"<<U(a->getMemory<U>(0x7a22e0))<<",\"topology\":"<<U(a->getMemory<U>(0x7a22e4))
  <<",\"cancel\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22dc))<<",\"nativeClock\":"<<U(a->getMemory<U>(0x79c1a4))
  <<",\"nativeIterationCountSigned\":"<<int16_t(id.count)<<",\"expectedArenaLive\":"<<(id.count?int(id.count)-1:-1)
  <<",\"membershipMatchesEntry\":"<<(initial&&net4d3::members(id,*initial,host))<<",\"slots\":[";
 for(U j=0;j<8;++j){if(j)o<<',';o<<id.slots[j];}
 o<<"],\"entryPeers\":[";for(U j=0;j<8;++j){if(j)o<<',';o<<(initial?initial->peers[j]:0);}
 o<<"],\"arena\":[";U live=0;bool allArena=true;
 for(U j=0;j<7;++j){if(j)o<<',';U p=0x7a22e8+108*j;const bool mapped=win32::MemMap::containsRange(p,108);U value=mapped?U(a->getMemory<U>(p+36)):0;allArena&=mapped;if(mapped&&value)++live;
  o<<"{\"pointer\":"<<p<<",\"mapped\":"<<mapped<<",\"status36\":";if(mapped)o<<value;else o<<"null";o<<'}';}
 o<<"],\"arenaOperandsAvailable\":"<<allArena<<",\"arenaLive\":"<<live<<",\"liveCountEqualsExpected\":"<<(allArena&&countMatches(live,id.count))
  <<",\"currentPeerInRange\":"<<net4e2b::hostPeer(id.count,c.esi)<<",\"participants\":[";bool peersPass=true;unsigned failingMask=0;
 for(U j=0;j<id.count&&j<8;++j){if(j)o<<',';const U p=id.peers[j];const bool remote=j!=0;
  const bool valid=remote&&arena(p)&&win32::MemMap::containsRange(p,108);const U g=uint16_t(a->getMemory<uint16_t>(0x7a22ca+2*j));const U l=valid?U(a->getMemory<U>(p+36)):0;bool unique=true;
  for(U k=1;k<j;++k)if(id.peers[k]==p)unique=false;
  if(remote&&!(valid&&unique&&l!=0)){peersPass=false;failingMask|=1u<<j;}
  o<<"{\"machine\":"<<j<<",\"local\":"<<!remote<<",\"pointer\":"<<p<<",\"validArenaRange\":"<<valid<<",\"unique\":"<<unique
   <<",\"gate\":"<<g<<",\"activity\":\""<<(g==0?"ungated":g==1?"native-cleanup-processed":g==2?"native-retirement-pending":"unknown-native-gate")<<"\",\"status36\":";
  if(valid)o<<l;else o<<"null";
  o<<",\"oldLivePredicate\":";if(valid)o<<liveRequired(l);else o<<"null";
  o<<",\"nativeBarrierEligible\":";if(valid)o<<(g==0&&l!=0);else o<<"null";
  o<<",\"oldPeerConjunct\":";if(remote)o<<(valid&&unique&&l!=0);else o<<"null";
  o<<",\"ackWord\":"<<uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*j))<<",\"ack9Published\":"<<net4e4::ackPublished9[j].load()<<",\"ack9Consumed\":"<<net4e4::ackConsumed9[j].load()
   <<",\"socketState\":null,\"socketMapping\":\"not-proven; no transport lookup\"}";
 }
#ifdef NFS_NET4E12E_HOST9_RETIREMENT
 o<<"],\"authorizedRetirementOperands\":";
 if(s9&&s9->retirementCredit){const auto& r=s9->creditedInput;
  o<<"{\"count\":"<<r.count<<",\"current\":"<<r.current<<",\"hostGate\":"<<r.hostGate<<",\"arenaLive\":"<<r.arenaLive<<",\"peers\":[";
  for(U j=1;j<3;++j){if(j>1)o<<',';o<<"{\"machine\":"<<j<<",\"pointer\":"<<r.peers[j].pointer<<",\"status36\":"<<r.peers[j].status<<",\"gate\":"<<r.peers[j].gate<<",\"mapped\":"<<r.peers[j].mapped<<'}';}o<<"]}";
 }
#ifdef NFS_NET4E12G_HOST1_RETIREMENT
 else if(s1&&s1->retirementCredit){const auto& r=s1->creditedInput;
  o<<"{\"count\":"<<r.count<<",\"current\":"<<r.current<<",\"hostGate\":"<<r.hostGate<<",\"arenaLive\":"<<r.arenaLive<<",\"peers\":[";
  for(U j=1;j<3;++j){if(j>1)o<<',';o<<"{\"machine\":"<<j<<",\"pointer\":"<<r.peers[j].pointer<<",\"status36\":"<<r.peers[j].status<<",\"gate\":"<<r.peers[j].gate<<",\"mapped\":"<<r.peers[j].mapped<<'}';}o<<"]}";
 }
#endif
 else o<<"null";
#else
 o<<"]";
#endif
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot v{};const bool sampled=vm->tryAdmissionSnapshot(v);
 o<<",\"failingOldPeerMask\":"<<failingMask<<",\"oldConnectionCompositeFromOperands\":"<<(net4e2b::hostPeer(id.count,c.esi)&&allArena&&countMatches(live,id.count)&&peersPass)<<",\"vm\":{\"sampled\":"<<sampled<<",\"owner\":"<<uint64_t(v.ownerHost)<<",\"entry\":"<<v.ownerEntry<<",\"depth\":"<<v.depth<<",\"contenders\":"<<v.waiting<<",\"holdMs\":"<<v.holdMs<<"}}";
 publish(o.str());
}
inline bool pendingAdmission(win32::WinApplication* a,const x86::CPU& c,U pc){
 const bool watch=!first9&&net4e4::current&&net4e4::current->valid&&pc==0x4a6ab0;
 const auto before=watch?net4e4::rejected[6].load():0;
 // Exactly one invocation of the existing complete policy chain.
 const bool result=net4e13b::pendingAdmission(a,c,pc);
 if(watch&&!result&&net4e4::rejected[6].load()!=before){first9=true;capture(a,c,"HOST9-first-connection-rejection",pc,result,6);}
#ifdef NFS_NET4E12E_HOST9_RETIREMENT
 // result=true here denotes the existing policy's completed VM handoff.
 // No capture/credit is published on a connection-only success with no waiters.
 if(result&&!creditSeen&&net4e4::current&&net4e4::current->valid&&net4e4::current->retirementCredit){
  creditSeen=true;first9=true;capture(a,c,"HOST9-retirement-credit-handoff",pc,result,0);
 }
#endif
#ifdef NFS_NET4E12G_HOST1_RETIREMENT
 if(result&&!host1CreditSeen&&net4e8::current&&net4e8::current->valid&&net4e8::current->retirementCredit){
  host1CreditSeen=true;capture(a,c,"HOST1-retirement-credit-handoff",pc,result,0);
 }
#endif
 if(first9&&!first1&&net4e8::current&&net4e8::current->valid&&pc==0x4a6ab0){first1=true;capture(a,c,"HOST1-first-observed-poll",pc,result,0);}
 return result;
}
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4e13b::checkpoint(a,c,pc);
 if(!a->executionContextHeld(c))return;
 if(pc==0x4a6390){++resetEpoch;first9=first1=false;following=0;
#ifdef NFS_NET4E12E_HOST9_RETIREMENT
  creditSeen=false;
#endif
#ifdef NFS_NET4E12G_HOST1_RETIREMENT
  host1CreditSeen=false;
#endif
#ifdef NFS_NET4E12J_DIAGNOSTICS
  ++net4e12j::resetObservation;
#endif
  return;}
 if(first9&&following<4&&(pc==0x4a6c8b||pc==0x4a6b67||pc==0x4c5892||pc==0x4c58b4)){
  ++following;capture(a,c,"post-rejection-native-milestone",pc,false,0);
 }
}
inline const char* diagnosticSnapshot(){
 static thread_local std::string value;value=net4e13b::diagnosticSnapshot();if(value.empty()||value.back()!='}')return value.c_str();
 std::ostringstream o;o<<",\"net4e12c\":{\"schema\":1,\"passiveOnly\":true,\"maxImmutableRecords\":48,\"overflow\":"<<overflow.load()<<",\"records\":[";bool comma=false;
 for(const auto& cell:cells){if(!cell.ready.load(std::memory_order_acquire))break;if(comma)o<<',';comma=true;o<<cell.json;}
 o<<"]}}";value.pop_back();value+=o.str();return value.c_str();
}
}
