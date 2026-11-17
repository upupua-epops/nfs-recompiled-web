#pragma once
// Only included after the complete original policy/observer declarations.
#include <limits>
namespace net4e12c {inline unsigned nextDiagnosticSequence();inline void publish(std::string);}
namespace net4e12j {
inline unsigned captureAttempts=0; // VM-owned; never read by Download log.

struct Value {bool available=false;U value=0;};
inline std::ostream& operator<<(std::ostream& o,const Value& v){if(v.available)o<<v.value;else o<<"null";return o;}
// These exact static sections are pinned by the profile verifier and remain
// mapped until WinApplication destruction. No allocation-map mutex is queried.
inline constexpr bool staticMapped(U p,U bytes){
 const uint64_t end=uint64_t(p)+bytes;
 return bytes&&((p>=0x536000&&end<=0x56d600)||(p>=0x56e000&&end<=0xa1f000));
}
struct Reader {
 win32::WinApplication* app;U frame=0;bool frameValidated=false;
 Value read(U p,U bytes)const{
  if((bytes!=2&&bytes!=4)||p>std::numeric_limits<U>::max()-(bytes-1)||!(staticMapped(p,bytes)||(frameValidated&&uint64_t(p)>=uint64_t(frame)-8&&uint64_t(p)+bytes<=uint64_t(frame)+20)))return {};
  return {true,bytes==2?U(app->getMemory<uint16_t>(p)):U(app->getMemory<U>(p))};
 }
 Value word(U p)const{return read(p,2);}Value dword(U p)const{return read(p,4);}
};
inline bool arena(U p){return p>=0x7a22e8&&p-0x7a22e8<7*108&&(p-0x7a22e8)%108==0;}
inline void capture(win32::WinApplication* a,const x86::CPU& c,U pc,const net4d3::Guards& g,unsigned deny,unsigned observation){
 auto* s=net4e2b::current;if(!s||!g.context)return;
 if(captureAttempts==32)return;
 ++captureAttempts;
 Reader r{a,U(c.ebp),g.order};const auto id=net4d3::identity(a,true);auto& diag=s->diagnostic;
 const bool guards[]={g.context,g.caller,g.role,g.session,g.membership,g.connection,g.order,g.pending,g.owner,g.depth,g.contenders};
 std::ostringstream o;o.precision(15);
 o<<"{\"sequence\":"<<net4e12c::nextDiagnosticSequence()<<",\"monotonicMs\":"<<emscripten_get_now()<<",\"build\":\""<<NFS_WEB_BUILD_ID<<"\",\"application\":"<<uintptr_t(a)
  <<",\"event\":\""<<(observation==1?"Runtime8-first-connection-rejection":"Runtime8-rejection-with-contenders")<<"\",\"scopeOrdinal\":"<<diag.ordinal
  <<",\"diagnosticResetObservation\":"<<diag.reset<<",\"nativeMembershipGeneration\":null,\"operandTiming\":\"same uninterrupted VM lease after single original guard evaluation\""
  <<",\"mappingProof\":\"pinned static .data/.bss lifetime; frame only when original order guard passed\",\"pc\":"<<pc<<",\"callsite\":"<<s->site<<",\"timeout\":"<<s->timeout<<",\"phase\":"<<s->phase<<",\"scopeTarget\":"<<s->target
  <<",\"cpuFS\":"<<U(c.efs)<<",\"frame\":"<<U(c.ebp)<<",\"hostThread\":"<<uint64_t(SDL_GetCurrentThreadID())
  <<",\"hostRole\":"<<r.word(0x7a22da)<<",\"machine\":"<<id.local<<",\"machines\":"<<id.count<<",\"currentPeer\":"<<U(c.esi)
  <<",\"firstFailedGuard\":"<<deny<<",\"firstFailedGuardName\":\""<<net4d3::names[deny]<<"\",\"guards\":[";
 for(U j=0;j<11;++j){if(j)o<<',';o<<guards[j];}
 o<<"],\"guardOrder\":\"context,caller,role,session,membership,connection,order,pending,owner,depth,contenders\""
  <<",\"membershipMatchesEntry\":"<<net4d3::members(id,s->initial,true)<<",\"slots\":[";
 for(U j=0;j<8;++j){if(j)o<<',';o<<id.slots[j];}o<<"],\"entrySlots\":[";
 for(U j=0;j<8;++j){if(j)o<<',';o<<s->initial.slots[j];}o<<"],\"entryPeers\":[";
 for(U j=0;j<8;++j){if(j)o<<',';o<<s->initial.peers[j];}
 o<<"],\"provider\":"<<r.dword(0x55e71c)<<",\"session\":"<<r.dword(0x7a22e0)<<",\"topology\":"<<r.dword(0x7a22e4)
  <<",\"cancel\":"<<r.word(0x7a22dc)<<",\"mode\":"<<r.dword(0x6fd3b0)<<",\"submodeRaw\":"<<r.dword(0x6fd3a0)
  <<",\"framePhase\":"<<(c.ebp>=4?r.dword(c.ebp-4):Value{})<<",\"savedTarget\":"<<(c.ebp<=0xfffffff3?r.dword(c.ebp+12):Value{})
  <<",\"pendingCoordination7d36c0\":"<<r.dword(0x7d36c0)<<",\"publishedTarget7d36c8\":"<<r.dword(0x7d36c8)
  <<",\"previousCursor7d36cc\":"<<r.dword(0x7d36cc)<<",\"inputDisabled\":"<<r.dword(0x560108)<<",\"consumedInput7d5714\":"<<r.dword(0x7d5714)
  <<",\"nativePause\":"<<r.dword(0x7d36a0)<<",\"nativeClock\":"<<r.dword(0x79c1a4)<<",\"arena\":[";
 bool allArena=true;U live=0;
 for(U j=0;j<7;++j){if(j)o<<',';U p=0x7a22e8+108*j;bool mapped=staticMapped(p,108);Value status=mapped?r.dword(p+36):Value{};
  allArena&=status.available;if(status.available&&status.value)++live;
  o<<"{\"position\":"<<j<<",\"pointer\":"<<p<<",\"fullMapped\":"<<mapped<<",\"status36\":"<<status<<'}';}
 o<<"],\"evaluatedArenaLive\":"<<diag.evaluatedArenaLive<<",\"observedArenaLive\":"<<Value{allArena,live}
  <<",\"expectedArenaLive\":"<<(id.count?id.count-1:0)<<",\"arenaEquality\":"<<(diag.evaluatedArenaLive+1==id.count)<<",\"participants\":[";
 U failingMask=0,eligible=0;bool eligibilityKnown=id.count<=8,allPeers=true;
 for(U j=0;j<id.count&&j<8;++j){if(j)o<<',';const bool remote=j!=0;const U p=id.peers[j];const bool inRange=remote&&p>=0x7a22e8&&p-0x7a22e8<7*108,aligned=remote&&p>=0x7a22e8&&(p-0x7a22e8)%108==0;
  const bool range=inRange&&aligned,mapped=range&&staticMapped(p,108);bool unique=true;
  for(U k=1;k<j;++k)if(id.peers[k]==p)unique=false;
  const Value status=mapped?r.dword(p+36):Value{},gate=r.word(0x7a22ca+2*j),ack=r.word(0x7a22ba+2*j);
  const bool known=remote&&status.available&&gate.available,active=known&&status.value!=0&&gate.value==0;
  if(remote){eligibilityKnown&=known;if(active)++eligible;if(!(range&&mapped&&unique&&status.available&&status.value)){failingMask|=1u<<j;allPeers=false;}}
  U slotCount=0,slot=0;for(U k=0;k<8;++k)if(id.slots[k]==int16_t(j)){++slotCount;slot=k;}
  const auto published=net4e2b::ackPublished8[j].load(),consumed=net4e2b::ackConsumed8[j].load();
  o<<"{\"machine\":"<<j<<",\"local\":"<<!remote<<",\"pointer\":";if(remote)o<<p;else o<<"null";
  o<<",\"arenaPosition\":";if(range)o<<(p-0x7a22e8)/108;else o<<"null";
  o<<",\"slotOccurrences\":"<<slotCount<<",\"nativeSlot\":";if(slotCount==1)o<<slot;else o<<"null";
  o<<",\"entryPointerMatches\":"<<(p==s->initial.peers[j])<<",\"inArenaRange\":"<<inRange<<",\"aligned\":"<<aligned<<",\"inArenaAligned\":"<<range<<",\"fullMapped\":"<<mapped<<",\"unique\":"<<unique<<",\"status36\":"<<status<<",\"gate\":"<<gate
   <<",\"nativeStatusLive\":";if(status.available)o<<(status.value!=0);else o<<"null";
  o<<",\"oldPeerConjunct\":";if(remote)o<<(range&&mapped&&unique&&status.available&&status.value);else o<<"null";
  o<<",\"nativeBarrierEligible\":";if(known)o<<active;else o<<"null";
  o<<",\"cleanupMeaning\":\""<<(!remote?"local-not-a-remote":!gate.available?"unavailable":gate.value==0?"ungated":gate.value==1?"native-cleanup-processed":gate.value==2?"native-retirement-pending":"unknown-native-gate")<<"\",\"ackWord\":"<<ack
   <<",\"ack8PublishedTotal\":"<<published<<",\"ack8ConsumedTotal\":"<<consumed<<",\"ack8PublishedAtScopeEntry\":"<<diag.publishedAtEntry[j]
   <<",\"ack8ConsumedAtScopeEntry\":"<<diag.consumedAtEntry[j]<<",\"ack8PublishedDelta\":"<<published-diag.publishedAtEntry[j]<<",\"ack8ConsumedDelta\":"<<consumed-diag.consumedAtEntry[j]
   <<",\"socketState\":null,\"transportReceipt\":null}";
 }
 o<<"],\"nativeEligibleRemoteCount\":"<<Value{eligibilityKnown,eligible}<<",\"nativeEligibleIncludingHostCount\":"<<Value{eligibilityKnown,eligible+1}
  <<",\"activeCountMeaning\":\"status36 nonzero AND gate0, not original membership or socket count\",\"failingOldPeerMask\":"<<failingMask
  <<",\"observedOldConnectionComposite\":";if(allArena)o<<(net4e2b::hostPeer(id.count,c.esi)&&live+1==id.count&&allPeers);else o<<"null";
 o<<",\"callbacks8AtScopeEntry\":"<<diag.callbacksAtEntry<<",\"callbacks8Total\":"<<net4e2b::callbacks8.load()<<",\"vm\":{\"available\":";
 win32::Mutex::AdmissionSnapshot meta{};bool sampled=false;
 if(diag.evaluatedVm)sampled=diag.evaluatedVm->tryAdmissionSnapshot(meta);
 o<<sampled<<",\"owner\":";if(sampled)o<<uint64_t(meta.ownerHost);else o<<"null";
 o<<",\"entry\":";if(sampled)o<<meta.ownerEntry;else o<<"null";
 o<<",\"depth\":";if(sampled)o<<meta.depth;else o<<"null";
 o<<",\"contenders\":";if(sampled)o<<meta.waiting;else o<<"null";
 o<<",\"holdMs\":";if(sampled)o<<meta.holdMs;else o<<"null";o<<"}}";
 net4e12c::publish(o.str());
}
inline void rejected(win32::WinApplication* a,const x86::CPU& c,U pc,const net4d3::Guards& g,unsigned deny){
 auto* s=net4e2b::current;if(!s||s->diagnostic.finished()||!s->valid||!s->host||pc!=0x4a6ab0||deny!=6||!g.context)return;
 const auto observation=s->diagnostic.observation(true,g.contenders);
 if(observation)capture(a,c,pc,g,deny,observation);
}
}
