#pragma once
// NET-2I startup / NET-2K runtime8 / NET-2M Continue opt-in scopes. Linking enables no
// scheduling: only the separately generated experimental profile creates scopes
// and calls admission at the two verified pending instructions.
#include <lib/winapp.h>
#include <lib/mutex.h>
#include <emscripten/emscripten.h>
#include <SDL3/SDL.h>
#include <array>
#include <atomic>
#include <deque>
#include <mutex>
#include <sstream>

namespace net1::barriers {
using U=uint32_t;
enum class CallKind { Startup, Runtime8, Continue, Finish, Summary33, EarlyQuit32 };
struct Rule {U callsite,timeout,phase;int role;bool indexed;CallKind kind=CallKind::Startup;};
// role: -1 either, 0 client, 1 host. Indexed phase is base+saved caller ECX.
inline constexpr Rule rules[]={
 {0x49acb1,60,1,-1,false},{0x49acc0,30,1,-1,false},
 {0x49bb07,60,15,1,true},{0x49bb83,60,15,0,true},
 {0x49bc3b,60,23,1,true},{0x49bc5c,60,23,0,true},
 {0x49acea,30,31,-1,false},{0x474cae,60,13,-1,false},
 {0x4c5f05,90,3,-1,false},{0x4c5f9e,30,4,-1,false},
 {0x4c6429,90,5,-1,false},{0x4c64c8,60,6,-1,false},
 {0x4c56c7,30,8,-1,false,CallKind::Runtime8},
 {0x4c588d,20,9,1,false,CallKind::Continue},
 {0x4c59f0,20,9,0,false,CallKind::Continue},
 {0x4c58af,20,1,1,false,CallKind::Continue},
 {0x4c5a0c,20,1,0,false,CallKind::Continue},
 {0x4c556e,120,7,-1,false,CallKind::Finish},
 {0x44e4f4,40,33,1,false,CallKind::Summary33},
 {0x4c590c,20,32,1,false,CallKind::EarlyQuit32},
};
inline const Rule* lookup(U site){for(const auto& r:rules)if(r.callsite==site)return &r;return nullptr;}
inline std::atomic<uint64_t> calls{0},exits{0},handoffs{0},recursiveSkips{0},drops{0};
inline std::array<std::atomic<uint64_t>,std::size(rules)> perSite{};
inline constexpr U phases[]={1,3,4,5,6,13,15,16,23,24,31,8,9,7,33,32};
inline std::array<std::atomic<uint64_t>,std::size(phases)> callbacks{};
inline std::array<std::atomic<uint64_t>,2> continueCalls{},continueExits{},continueReturns{};
inline std::atomic<uint64_t> finishCalls{0},finishExits{0},finishReturns{0};
inline std::atomic<uint64_t> clientFinishCalls{0},clientFinishExits{0},clientFinishReturns{0};
inline std::array<std::atomic<uint64_t>,2> finishHandoffs{}; // HOST, CLIENT
inline std::atomic<uint64_t> summaryCalls{0},summaryExits{0},summaryReturns{0},summaryHandoffs{0};
inline std::atomic<uint64_t> earlyQuitCalls{0},earlyQuitExits{0},earlyQuitReturns{0},earlyQuitHandoffs{0};
inline thread_local bool earlyQuitReturned=false;
inline std::array<std::atomic<unsigned>,4> summaryUiSamples{};
inline std::atomic<uint64_t> ackMatches{0},timeoutExits{0},inactiveExits{0},cancelExits{0};
inline thread_local const x86::CPU* ackCPU=nullptr;
inline thread_local U ackFrame=0;
inline thread_local bool continueReturned=false;
inline thread_local U continueLastSite=0;
inline thread_local unsigned continueMilestones=0;
inline std::atomic<uint64_t> runtimeCalls{0},runtimeExits{0},runtimeRequestPublished{0},runtimeAckPublished{0},runtimeRequestConsumed{0},runtimeAckConsumed{0},runtimeReturns{0};
inline std::atomic<U> runtimeTarget{0};
inline thread_local bool runtimeSeen=false;
inline thread_local unsigned runtimeMilestones=0;
inline std::mutex publication;
inline std::deque<std::string> recent;
inline uint64_t sequence=0;
inline void record(const char* event,U site,U phase,U pc,bool host,unsigned queued=0,const std::string& details={}){
 std::unique_lock<std::mutex> lock(publication,std::try_to_lock);
 if(!lock.owns_lock()){++drops;return;}
 std::ostringstream o;o.precision(15);
 o<<"{\"sequence\":"<<++sequence<<",\"monotonicMs\":"<<emscripten_get_now()
  <<",\"event\":\""<<event<<"\",\"callsite\":"<<site<<",\"phase\":"<<phase
  <<",\"pc\":"<<pc<<",\"host\":"<<(host?1:0)<<",\"queuedBefore\":"<<queued<<details<<'}';
 if(recent.size()==128)recent.pop_front();recent.push_back(o.str());
 if(sequence<=64)std::fprintf(stderr,"[net2i-barrier] %s\n",recent.back().c_str());
}
inline const char* snapshot(){
 static thread_local std::string result;
 std::unique_lock<std::mutex> lock(publication,std::try_to_lock);
 if(!lock.owns_lock())return "{\"schema\":1,\"busy\":true}";
 std::ostringstream o;o<<"{\"schema\":7,\"policy\":\"audited-startup-runtime8-continue-finish7-summary33-host-earlyquit32-v7\",\"calls\":"<<calls.load()
  <<",\"scopeExits\":"<<exits.load()<<",\"handoffs\":"<<handoffs.load()
  <<",\"recursiveSkips\":"<<recursiveSkips.load()<<",\"drops\":"<<drops.load()<<",\"sites\":[";
 for(unsigned i=0;i<std::size(rules);++i){if(i)o<<',';o<<"{\"callsite\":"<<rules[i].callsite<<",\"handoffs\":"<<perSite[i].load()<<'}';}
 o<<"],\"callbacks\":[";for(unsigned i=0;i<std::size(phases);++i){if(i)o<<',';o<<"{\"phase\":"<<phases[i]<<",\"count\":"<<callbacks[i].load()<<'}';}
 o<<"],\"runtime8\":{\"calls\":"<<runtimeCalls.load()<<",\"scopeExits\":"<<runtimeExits.load()<<",\"handoffs\":"<<perSite[12].load()
  <<",\"callbacks\":"<<callbacks[11].load()<<",\"requestPublished\":"<<runtimeRequestPublished.load()<<",\"ackPublished\":"<<runtimeAckPublished.load()
  <<",\"requestConsumed\":"<<runtimeRequestConsumed.load()<<",\"ackConsumed\":"<<runtimeAckConsumed.load()<<",\"nativeReturns\":"<<runtimeReturns.load()<<",\"lastTarget\":"<<runtimeTarget.load()<<'}';
 o<<",\"continue\":[";for(unsigned i=0;i<2;++i){if(i)o<<',';
  o<<"{\"phase\":"<<(i?1:9)<<",\"calls\":"<<continueCalls[i].load()<<",\"scopeExits\":"<<continueExits[i].load()
   <<",\"nativeReturns\":"<<continueReturns[i].load()<<'}';}o<<']';
 o<<",\"hostFinish7\":{\"calls\":"<<finishCalls.load()<<",\"scopeExits\":"<<finishExits.load()
  <<",\"nativeReturns\":"<<finishReturns.load()<<",\"handoffs\":"<<finishHandoffs[0].load()<<'}';
 o<<",\"clientFinish7\":{\"calls\":"<<clientFinishCalls.load()<<",\"scopeExits\":"<<clientFinishExits.load()
  <<",\"nativeReturns\":"<<clientFinishReturns.load()<<",\"handoffs\":"<<finishHandoffs[1].load()<<'}';
 o<<",\"waitOutcomes\":{\"ackConsumed\":"<<ackMatches.load()<<",\"timeoutBranches\":"<<timeoutExits.load()
  <<",\"inactivePeerBranches\":"<<inactiveExits.load()<<",\"cancelBranches\":"<<cancelExits.load()<<'}';
 o<<",\"hostSummary33\":{\"calls\":"<<summaryCalls.load()<<",\"scopeExits\":"<<summaryExits.load()
  <<",\"nativeReturns\":"<<summaryReturns.load()<<",\"handoffs\":"<<summaryHandoffs.load()<<'}';
 o<<",\"hostEarlyQuit32\":{\"calls\":"<<earlyQuitCalls.load()<<",\"scopeExits\":"<<earlyQuitExits.load()
  <<",\"nativeReturns\":"<<earlyQuitReturns.load()<<",\"handoffs\":"<<earlyQuitHandoffs.load()<<'}';
 o<<",\"recent\":[";bool first=true;for(const auto& row:recent){if(!first)o<<',';first=false;o<<row;}o<<"]}";
 result=o.str();return result.c_str();
}
namespace detail { unsigned handoff(win32::WinApplication*,const x86::CPU&); }
class CallScope;
inline thread_local CallScope* current=nullptr;
class CallScope {
public:
 CallScope(win32::WinApplication* app,const x86::CPU& cpu,U site,CallKind kind=CallKind::Startup)
  :previous(current),application(app),context(&cpu),fs(cpu.efs),frame(cpu.esp>=24?cpu.esp-24:0),
   rule(lookup(site)),phase(cpu.edx),index(cpu.ecx),owner(SDL_GetCurrentThreadID()){
  // Always mask an outer scope, even when this inner caller/argument is invalid.
  current=this;
  valid=rule&&frame&&kind==rule->kind&&cpu.eax==rule->timeout&&
    phase==rule->phase+(rule->indexed?index:0)&&(!rule->indexed||index<2)&&
    (site!=0x4c56c7||index!=0);
  if(valid&&app->executionContextHeld(cpu)){
   host=uint16_t(app->getMemory<uint16_t>(0x7a22da))!=0;
   // The native HOST action4 branch alone authorizes early Quit32. CLIENT's
   // shared CALL responds to an already published request and gains no scope.
   if(kind==CallKind::EarlyQuit32){
    const U mode=app->getMemory<U>(0x6fd3b0);
    if(!host||cpu.esi!=4||mode==0||mode==1||int32_t(U(app->getMemory<U>(0x6fd3a0)))>1){valid=false;return;}
    earlyQuitReturned=false;
   }
   // NET-2R also covers CLIENT entering this exact teardown before request7.
   // The role-specific pending-PC/request/connection checks remain in admit().
   ++calls;reported=true;record("call",rule->callsite,phase,0,host);
   if(site==0x4c56c7){++runtimeCalls;runtimeTarget=index;runtimeSeen=true;runtimeMilestones=0;}
   if(kind==CallKind::Continue){++continueCalls[phase==9?0:1];
    if(phase==9){continueReturned=false;continueMilestones=0;}}
   if(kind==CallKind::Finish)++(host?finishCalls:clientFinishCalls);
   if(kind==CallKind::Summary33)++summaryCalls;
   if(kind==CallKind::EarlyQuit32)++earlyQuitCalls;
  }
 }
 ~CallScope(){
  NFS2_ASSERT(current==this);current=previous;
  if(reported){++exits;if(rule->callsite==0x4c56c7)++runtimeExits;
   if(rule->kind==CallKind::Continue)++continueExits[phase==9?0:1];
   if(rule->kind==CallKind::Finish)++(host?finishExits:clientFinishExits);
   if(rule->kind==CallKind::Summary33)++summaryExits;
   if(rule->kind==CallKind::EarlyQuit32)++earlyQuitExits;
   record("scope-exit",rule->callsite,phase,0,host);}
 }
 CallScope(const CallScope&)=delete;CallScope& operator=(const CallScope&)=delete;
private:
 friend bool admit(win32::WinApplication*,const x86::CPU&,U);
 friend void checkpoint(win32::WinApplication*,const x86::CPU&,U);
 CallScope* previous;win32::WinApplication* application;const x86::CPU* context;
 U fs,frame;const Rule* rule;U phase,index;SDL_ThreadID owner;
 bool valid=false,reported=false,host=false,pendingReported=false;
 unsigned reports=0;
};
inline bool admit(win32::WinApplication* app,const x86::CPU& cpu,U pc){
 if(cpu.terminate||(pc!=0x4a6ab0&&pc!=0x4a6b87))return false;
 auto* s=current;
 if(!s||!s->valid||s->application!=app||s->context!=&cpu||s->owner!=SDL_GetCurrentThreadID()||
    s->fs!=cpu.efs||s->frame!=cpu.ebp||!app->executionContextHeld(cpu))return false;
 if(cpu.ebp<4||!win32::MemMap::containsRange(cpu.ebp-4,20)||
    U(app->getMemory<U>(cpu.ebp-4))!=s->phase)return false;
 if(s->rule->indexed&&U(app->getMemory<U>(cpu.ebp+12))!=s->index)return false;
 if(s->rule->callsite==0x4c56c7){
  // Native 4c5695..4c56c7 established this coordination before the CALL.
  // ECX is its input cursor target, not a resource-loop machine index.
  if(!s->index||U(app->getMemory<U>(cpu.ebp+12))!=s->index||
     U(app->getMemory<U>(0x7d36c0))==0||U(app->getMemory<U>(0x7d36c8))!=s->index||
     U(app->getMemory<U>(0x7d36cc))!=s->index||U(app->getMemory<U>(0x560108))!=1||
     int32_t(U(app->getMemory<U>(0x7d5714)))<int32_t(s->index))return false;
 }
 if(U(app->getMemory<U>(0x55e71c))!=2||U(app->getMemory<U>(0x7a22e0))!=3||
    uint16_t(app->getMemory<uint16_t>(0x7a2276))!=2||
    uint16_t(app->getMemory<uint16_t>(0x7a22dc))!=0)return false;
 const bool host=uint16_t(app->getMemory<uint16_t>(0x7a22da))!=0;
 if((s->rule->role!=-1&&host!=bool(s->rule->role))||host!=(pc==0x4a6ab0))return false;
 if(host){
  if(cpu.esi!=1||uint16_t(app->getMemory<uint16_t>(0x7a22cc))!=0||
     uint16_t(app->getMemory<uint16_t>(0x7a22bc))==s->phase)return false;
  const U p=app->getMemory<U>(0x7a21f4);
  if(p>0xffffffd7u||!win32::MemMap::containsRange(p,40)||U(app->getMemory<U>(p+36))==0)return false;
 }else if(!win32::MemMap::containsRange(0x7a22e8,40)||
          uint16_t(app->getMemory<uint16_t>(0x7a229c))==s->phase||U(app->getMemory<U>(0x7a230c))==0)return false;
 if(!s->pendingReported){s->pendingReported=true;record("pending",s->rule->callsite,s->phase,pc,host);}
 const unsigned queued=detail::handoff(app,cpu);if(!queued)return false;
 ++handoffs;++perSite[s->rule-rules];
 if(s->rule->kind==CallKind::Finish)++finishHandoffs[host?0:1];
 if(s->rule->kind==CallKind::Summary33)++summaryHandoffs;
 if(s->rule->kind==CallKind::EarlyQuit32)++earlyQuitHandoffs;
 if(s->reports++<2)record("handoff",s->rule->callsite,s->phase,pc,host,queued);
 return true;
}
// Passive milestones at original callback/publication/consumption instructions.
// These do not authorize admission or modify the native message/state.
inline void checkpoint(win32::WinApplication* app,const x86::CPU& cpu,U pc){
 if(!app->executionContextHeld(cpu))return;
 if(pc==0x4a6a10){ackCPU=nullptr;ackFrame=0;return;}
 if(pc==0x4a6b60){ackCPU=&cpu;ackFrame=cpu.ebp;return;}
 U phase=0;const char* event=nullptr;bool consumedAck=false;
 if(pc==0x4a6c40){
  if(!win32::MemMap::containsRange(cpu.edx,4)||uint8_t(app->getMemory<uint8_t>(cpu.edx))!=4)return;
  phase=app->getMemory<uint16_t>(cpu.edx+2);event="EA-type4-callback";
 }else if(pc==0x4a6c8b){
  if(cpu.edx>=16)return;
  phase=app->getMemory<uint16_t>(0x7a22ba+cpu.edx);event="ACK-published";
 }else if(pc==0x4a6ccd){phase=app->getMemory<uint16_t>(0x7a229c);event="request-published";
 }else if(pc==0x4a6b67||pc==0x4a6c19||pc==0x4a6c38||pc==0x4a6b13||pc==0x4a6af9||pc==0x4a6ad8||pc==0x4a6bd5||pc==0x4a6bb2){
  if(cpu.ebp<4||!win32::MemMap::containsRange(cpu.ebp-4,4))return;
  phase=app->getMemory<U>(cpu.ebp-4);
  if(pc==0x4a6b67){
   consumedAck=ackCPU==&cpu&&ackFrame==cpu.ebp;
   event=consumedAck?"ACK-consumed":"peer-wait-exit";
   ackCPU=nullptr;ackFrame=0;
   if(consumedAck)++ackMatches;
  }else if(pc==0x4a6b13||pc==0x4a6bd5){event="native-timeout";++timeoutExits;}
  else if(pc==0x4a6af9){event="peer-inactive";++inactiveExits;}
  else if(pc==0x4a6ad8||pc==0x4a6bb2){event="native-cancel-or-closed";++cancelExits;}
  else event=pc==0x4a6c38?"native-return":"request-consumed";
 }else return;
 for(unsigned i=0;i<std::size(phases);++i)if(phases[i]==phase){
  if(pc==0x4a6c40)++callbacks[i];
  if(phase==8){
   if(pc==0x4a6c8b)++runtimeAckPublished;
   else if(pc==0x4a6ccd)++runtimeRequestPublished;
   else if(pc==0x4a6b67&&consumedAck)++runtimeAckConsumed;
   else if(pc==0x4a6c19)++runtimeRequestConsumed;
   else if(pc==0x4a6c38)++runtimeReturns;
  }
  U site=0;auto* s=current;
  if(s&&s->valid&&s->rule->kind==CallKind::Continue&&s->application==app&&s->context==&cpu&&
     s->owner==SDL_GetCurrentThreadID()&&s->fs==cpu.efs&&s->frame==cpu.ebp&&phase==s->phase){
   site=s->rule->callsite;
   if(pc==0x4a6c38){++continueReturns[phase==9?0:1];
    if(phase==1){continueReturned=true;continueLastSite=site;}}
  }
  if(s&&s->valid&&s->rule->kind==CallKind::Finish&&s->application==app&&s->context==&cpu&&
     s->owner==SDL_GetCurrentThreadID()&&s->fs==cpu.efs&&s->frame==cpu.ebp&&phase==7){
   site=s->rule->callsite;if(pc==0x4a6c38)++(s->host?finishReturns:clientFinishReturns);
  }
  if(s&&s->valid&&s->rule->kind==CallKind::Summary33&&s->application==app&&s->context==&cpu&&
     s->owner==SDL_GetCurrentThreadID()&&s->fs==cpu.efs&&s->frame==cpu.ebp&&phase==33){
   site=s->rule->callsite;if(pc==0x4a6c38)++summaryReturns;
  }
  if(s&&s->valid&&s->rule->kind==CallKind::EarlyQuit32&&s->application==app&&s->context==&cpu&&
     s->owner==SDL_GetCurrentThreadID()&&s->fs==cpu.efs&&s->frame==cpu.ebp&&phase==32){
   site=s->rule->callsite;if(pc==0x4a6c38){++earlyQuitReturns;earlyQuitReturned=true;}
  }
  // Only milestone history; callback counters remain exact even after history fills.
  record(event,site,phase,pc,uint16_t(app->getMemory<uint16_t>(0x7a22da))!=0);return;
 }
}
inline void postRuntime8(win32::WinApplication* app,const x86::CPU& cpu,U pc){
 unsigned bit=pc==0x4c56cc?1:pc==0x4c56dd?2:pc==0x4c56ef?4:pc==0x4c4dc4?8:0;
 if(!bit||!runtimeSeen||(runtimeMilestones&bit)||!app->executionContextHeld(cpu))return;
 runtimeMilestones|=bit;
 std::ostringstream d;d<<",\"coordPending\":"<<U(app->getMemory<U>(0x7d36c0))
  <<",\"target\":"<<U(app->getMemory<U>(0x7d36c8))<<",\"consumedCursor\":"<<U(app->getMemory<U>(0x7d5714))
  <<",\"nativePause\":"<<U(app->getMemory<U>(0x7d36a0))<<",\"nativeOtherPause\":"<<U(app->getMemory<U>(0x7d36a8))
  <<",\"cancelled\":"<<uint16_t(app->getMemory<uint16_t>(0x7a22dc));
 record("post-runtime8",0x4c56c7,8,pc,uint16_t(app->getMemory<uint16_t>(0x7a22da))!=0,0,d.str());
}
inline void postContinue(win32::WinApplication* app,const x86::CPU& cpu,U pc){
 const unsigned bit=pc==0x4c58b4?1:pc==0x4c5a11?2:pc==0x4c4c37?4:0;
 if(!bit||!continueReturned||(continueMilestones&bit)||cpu.terminate||!app->executionContextHeld(cpu))return;
 continueMilestones|=bit;
 std::ostringstream d;d<<",\"nativePause\":"<<U(app->getMemory<U>(0x7d36a0))
  <<",\"nativeOtherPause\":"<<U(app->getMemory<U>(0x7d36a8))
  <<",\"pauseControl\":"<<U(app->getMemory<U>(0x560108))
  <<",\"worldTicks\":"<<U(app->getMemory<U>(0x7d3684))
  <<",\"cancelled\":"<<uint16_t(app->getMemory<uint16_t>(0x7a22dc));
 record("post-continue",continueLastSite,1,pc,uint16_t(app->getMemory<uint16_t>(0x7a22da))!=0,0,d.str());
}
inline void postFinish(win32::WinApplication* app,const x86::CPU& cpu,U pc){
 if((pc!=0x4c5573&&pc!=0x4c559d)||!app->executionContextHeld(cpu))return;
 std::ostringstream d;d<<",\"inputEnabled\":"<<U(app->getMemory<U>(0x560100))
  <<",\"nativeClock\":"<<U(app->getMemory<U>(0x79c1a4))
  <<",\"cancelled\":"<<uint16_t(app->getMemory<uint16_t>(0x7a22dc));
 record("post-finish7",0x4c556e,7,pc,uint16_t(app->getMemory<uint16_t>(0x7a22da))!=0,0,d.str());
}
// Passive original UI/helper milestones. Raw callback arguments are not labelled
// as a particular physical click. Eight samples per PC, independent counters.
inline void summaryCheckpoint(win32::WinApplication* app,const x86::CPU& cpu,U pc){
 const unsigned slot=pc==0x44e510?0:pc==0x44e600?1:pc==0x44e4f9?2:pc==0x44e540?3:4;
 if(slot==4||!app->executionContextHeld(cpu))return;
 if(summaryUiSamples[slot].load()>=8||summaryUiSamples[slot].fetch_add(1)>=8)return;
 std::ostringstream d;d<<",\"argumentEax\":"<<U(cpu.eax)<<",\"argumentEdx\":"<<U(cpu.edx)
  <<",\"nativeClock\":"<<U(app->getMemory<U>(0x79c1a4))
  <<",\"cancelled\":"<<uint16_t(app->getMemory<uint16_t>(0x7a22dc));
 record(slot<2?"summary-ui-entry":"summary-helper-continued",0x44e4f4,33,pc,
        uint16_t(app->getMemory<uint16_t>(0x7a22da))!=0,0,d.str());
}
inline void postEarlyQuit(win32::WinApplication* app,const x86::CPU& cpu,U pc){
 if(!earlyQuitReturned||!app->executionContextHeld(cpu))return;
 if(pc!=0x4c5911&&pc!=0x4c591b&&pc!=0x4c5923)return;
 std::ostringstream d;d<<",\"nativeClock\":"<<U(app->getMemory<U>(0x79c1a4))
  <<",\"returnEax\":"<<U(cpu.eax)<<",\"cancelled\":"<<uint16_t(app->getMemory<uint16_t>(0x7a22dc));
 record("post-earlyquit32",0x4c590c,32,pc,true,0,d.str());
 if(pc==0x4c5923)earlyQuitReturned=false;
}
} // namespace net1::barriers
namespace net1 {
using BarrierCallScope=barriers::CallScope;
inline bool barrierAdmission(win32::WinApplication* a,const x86::CPU& c,uint32_t pc){return barriers::admit(a,c,pc);}
inline void barrierCheckpoint(win32::WinApplication* a,const x86::CPU& c,uint32_t pc){barriers::checkpoint(a,c,pc);}
inline void postRuntime8Checkpoint(win32::WinApplication* a,const x86::CPU& c,uint32_t pc){barriers::postRuntime8(a,c,pc);}
inline void postContinueCheckpoint(win32::WinApplication* a,const x86::CPU& c,uint32_t pc){barriers::postContinue(a,c,pc);}
inline void postFinishCheckpoint(win32::WinApplication* a,const x86::CPU& c,uint32_t pc){barriers::postFinish(a,c,pc);}
}
