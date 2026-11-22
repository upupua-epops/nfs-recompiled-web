#include "guest.h"
#if defined(NFS_NET4S2_HOST_MENU)
#include "net4s2/observe.h"
#elif defined(NFS_NET4E12R_FINISH7)
#include "net4e12r/observe.h"
#elif defined(NFS_NET4E12P_PASSIVE)
#include "net4e12p/observe.h"
#elif defined(NFS_NET4E12N_HOST_MENU)
#include "net4e12n/observe.h"
#elif defined(NFS_NET4E12C_DIAGNOSTICS)
#include "net4e12c/observe.h"
#elif defined(NFS_NET4E13B_HOST11)
#include "net4e13b/observe.h"
#elif defined(NFS_NET4E8_HOST1)
#include "net4e8/observe.h"
#elif defined(NFS_NET4E6_CLIENT1)
#include "net4e6/observe.h"
#elif defined(NFS_NET4E4_HOST9)
#include "net4e4/observe.h"
#elif defined(NFS_NET4E2B_RUNTIME8)
#include "net4e2b/observe.h"
#elif defined(NFS_NET4D5B_LOADING)
#include "net4d5b/milestones.h"
#elif defined(NFS_NET4D4B_LOADING)
#include "net4d4b/admission.h"
#elif defined(NFS_NET4D3_READINESS)
#include "net4d3/admission.h"
#endif
#include "stream.h"
#include "websocket_init.h"
#include "role_selection.h"
#include "lobby_audit.h"
#include <winapi/wsock32.h>
#include <lib/file.h>
#include <winapi/wrapper.h>
#include <emscripten/emscripten.h>
#include <emscripten/websocket.h>
#include <emscripten/threading.h>
#include <chrono>
#include <cstring>
#include <cstdio>
#include <thread>
#include <atomic>
#include <array>
#include <sstream>
#include <lib/pauseaudit.h>
#include <lib/mutex.h>
#include <SDL3/SDL.h>
#include "transition_audit.h"

namespace net1 {
using namespace win32;
using U=uint32_t;using I=int32_t;using P=Packed<void>;
#ifdef NFS_NET3_AUTOMATIC_ROLE
namespace {
RoleSelection roleSelection;
std::atomic<unsigned> desiredRole{0};
std::atomic<int> roleOverride{0};
}
#endif
void transitionCheckpoint(WinApplication* a,const x86::CPU& c,uint32_t pc){transition::checkpoint(a,c,pc);}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_net2b_transition_snapshot(){return transition::snapshot();}
namespace {
unsigned handoffQueuedVm(WinApplication* a,const x86::CPU& c,std::atomic<uint64_t>& recursiveSkips){
 // Callers establish native pending-state guards while holding the VM.
 Mutex* vm=a->getMemory<Mutex*>(c.efs+8);Mutex::AdmissionSnapshot meta;
 if(!vm->tryAdmissionSnapshot(meta)||!meta.waiting)return 0;
 // Never partially release recursive ownership; this opportunity is skipped.
 if(meta.depth!=1){++recursiveSkips;return 0;}
 // No guest reference crosses the boundary. Existing unlock retires graphics
 // before releasing ownership; existing lock preserves FIFO readmission.
 a->unlockContext(c);a->lockContext(c);
 return meta.waiting;
}
}
namespace barriers::detail {
unsigned handoff(WinApplication* a,const x86::CPU& c){return handoffQueuedVm(a,c,barriers::recursiveSkips);}
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_net2i_barrier_snapshot(){
#if defined(NFS_NET4S2_HOST_MENU)
 return net4s2::diagnosticSnapshot();
#elif defined(NFS_NET4E12R_FINISH7)
 return net4e12r::diagnosticSnapshot();
#elif defined(NFS_NET4E12P_PASSIVE)
 return net4e12p::diagnosticSnapshot();
#elif defined(NFS_NET4E12N_HOST_MENU)
 return net4e12n::diagnosticSnapshot();
#elif defined(NFS_NET4E12C_DIAGNOSTICS)
 return net4e12c::diagnosticSnapshot();
#elif defined(NFS_NET4E13B_HOST11)
 return net4e13b::diagnosticSnapshot();
#elif defined(NFS_NET4E8_HOST1)
 return net4e8::diagnosticSnapshot();
#elif defined(NFS_NET4E6_CLIENT1)
 return net4e6::diagnosticSnapshot();
#elif defined(NFS_NET4E4_HOST9)
 return net4e4::diagnosticSnapshot();
#elif defined(NFS_NET4E2B_RUNTIME8)
 return net4e2b::diagnosticSnapshot();
#elif defined(NFS_NET4D5B_LOADING)
 return net4d5b::diagnosticSnapshot();
#elif defined(NFS_NET4D4B_LOADING)
 return net4d4b::combinedSnapshot();
#elif defined(NFS_NET4D3_READINESS)
 return net4d3::combinedSnapshot();
#else
 return barriers::snapshot();
#endif
}
void phase1Admission(WinApplication* a,const x86::CPU& c,U pc){
 // Only the two confirmed pending paths; the original instruction follows us.
 if(pc!=0x4a6ab0&&pc!=0x4a6b87)return;
 if(!a->executionContextHeld(c))return;
 if(U(a->getMemory<U>(0x55e71c))!=2||U(a->getMemory<U>(0x7a22e0))!=3||
    uint16_t(a->getMemory<uint16_t>(0x7a22dc))!=0)return;
 if(c.ebp<4||!MemMap::containsRange(c.ebp-4,4)||U(a->getMemory<U>(c.ebp-4))!=1)return;
 const bool host=pc==0x4a6ab0;
 if((uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0)!=host)return;
 if(host){
  if(c.esi<1||c.esi>=8||c.esi>=uint16_t(a->getMemory<uint16_t>(0x7a2276)))return;
  if(uint16_t(a->getMemory<uint16_t>(0x7a22ba+c.esi*2))==1||
     uint16_t(a->getMemory<uint16_t>(0x7a22ca+c.esi*2))!=0)return;
  const U connection=a->getMemory<U>(0x7a21f0+c.esi*4);
  if(connection>0xffffffd7u||!MemMap::containsRange(connection,0x28)||
     U(a->getMemory<U>(connection+0x24))==0)return;
 }else if(uint16_t(a->getMemory<uint16_t>(0x7a229c))==1||U(a->getMemory<U>(0x7a230c))==0)return;
 const unsigned queued=handoffQueuedVm(a,c,transition::phase1RecursiveSkips);if(!queued)return;
 auto& count=transition::phase1Handoffs[host?0:1];const auto n=++count;
 if(n<=4)std::fprintf(stderr,"[net2c-phase1-admission] pc=0x%x host=%d queued=%u handoffs=%llu; existing retirement/FIFO, no guest writes\n",pc,host,queued,(unsigned long long)n);
}
void hostAck15Admission(WinApplication* a,const x86::CPU& c,U pc){
 // NET-2E is host-only and exactly barrier 15. Shared PCs do NOT authorize 16.
 if(pc!=0x4a6ab0||!a->executionContextHeld(c))return;
 if(uint16_t(a->getMemory<uint16_t>(0x7a22da))==0||
    U(a->getMemory<U>(0x55e71c))!=2||U(a->getMemory<U>(0x7a22e0))!=3||
    uint16_t(a->getMemory<uint16_t>(0x7a22dc))!=0)return;
 if(c.ebp<4||!MemMap::containsRange(c.ebp-4,4)||U(a->getMemory<U>(c.ebp-4))!=15)return;
 if(c.esi<1||c.esi>=8||c.esi>=uint16_t(a->getMemory<uint16_t>(0x7a2276)))return;
 if(uint16_t(a->getMemory<uint16_t>(0x7a22ba+c.esi*2))==15||
    uint16_t(a->getMemory<uint16_t>(0x7a22ca+c.esi*2))!=0)return;
 const U connection=a->getMemory<U>(0x7a21f0+c.esi*4);
 if(connection>0xffffffd7u||!MemMap::containsRange(connection,0x28)||
    U(a->getMemory<U>(connection+0x24))==0)return;
 const unsigned queued=handoffQueuedVm(a,c,transition::hostAck15RecursiveSkips);if(!queued)return;
 const auto n=++transition::hostAck15Handoffs;
 if(n<=4)std::fprintf(stderr,"[net2e-host-ack15-admission] pc=0x%x expected=15 queued=%u handoffs=%llu; existing retirement/FIFO, no guest writes\n",pc,queued,(unsigned long long)n);
}
static Transport transport;
static std::atomic<EMSCRIPTEN_WEBSOCKET_T> websocket{0};
static unsigned startups=0;
static thread_local int lastError=0;
static unsigned reports=0;
struct WaitWitness {std::atomic<uint64_t> host{0},began{0},woke{0},resumed{0};std::atomic<unsigned> stage{0};std::atomic<U> entry{0};};
static std::array<WaitWitness,8> waits;
static WaitWitness* waitWitness(){
 static thread_local WaitWitness* slot=nullptr;if(slot)return slot;
 const uint64_t host=SDL_GetCurrentThreadID();
 for(auto& s:waits){uint64_t empty=0;if(s.host.compare_exchange_strong(empty,host)){slot=&s;s.entry=win32::pauseaudit::entry();return slot;}}
 return nullptr;
}
static std::atomic<U> joinLatch{0},joinPc{0},workerPc{0};
static std::atomic<uint64_t> joinHandoffs{0};
namespace {
std::mutex lobbyPublication;
std::deque<std::string> lobbyRecent;
uint64_t lobbySequence=0;
std::atomic<uint64_t> lobbyDrops{0},lobbyInvalid{0};
std::atomic<bool> lobbyEnabled{false};
std::string lobbyLatest,lobbyLatestState;
std::array<std::atomic<uint64_t>,6> lobbyRecords{};
void publishLobby(std::string body){
 std::unique_lock<std::mutex> l(lobbyPublication,std::try_to_lock);
 if(!l.owns_lock()){++lobbyDrops;return;}
 std::ostringstream o;o.precision(15);o<<"{\"sequence\":"<<++lobbySequence<<",\"monotonicMs\":"<<emscripten_get_now()<<','<<body<<'}';
 lobbyLatest=o.str();if(body.find("\"event\":\"native-state\"")==0)lobbyLatestState=lobbyLatest;
 if(lobbyRecent.size()==32)lobbyRecent.pop_front();lobbyRecent.push_back(lobbyLatest);
 // Keep startup evidence bounded; the cached recent ring remains live afterward.
 if(lobbySequence<=128)std::fprintf(stderr,"[net2a-lobby] %s\n",lobbyLatest.c_str());
}
}
const char* lobbySnapshot(){
 static std::string result;
 std::unique_lock<std::mutex> l(lobbyPublication,std::try_to_lock);
 if(!l.owns_lock())return "{\"schema\":1,\"busy\":true}";
 std::ostringstream o;o<<"{\"schema\":1,\"enabled\":"<<(lobbyEnabled.load()?"true":"false")
   <<",\"events\":"<<lobbySequence<<",\"publicationDrops\":"<<lobbyDrops.load()<<",\"invalidObservations\":"<<lobbyInvalid.load()
   <<",\"scope\":\"passive native lobby; UI text submission is not pixel verification\",\"latestState\":"
   <<(lobbyLatestState.empty()?"null":lobbyLatestState)<<",\"recordCallsSendThenReceiveTags123\":[";
 for(unsigned i=0;i<lobbyRecords.size();++i){if(i)o<<',';o<<lobbyRecords[i].load();}
 o<<"],\"recent\":[";
 bool first=true;for(const auto& row:lobbyRecent){if(!first)o<<',';first=false;o<<row;}o<<"]}";result=o.str();return result.c_str();
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_net2a_lobby_snapshot(){return lobbySnapshot();}
void lobbyCheckpoint(WinApplication* a,const x86::CPU& c,U pc){
 // All guest reads occur at verified native boundaries with existing VM ownership.
 // The browser export only sees copied host data and never waits for that VM.
 if(!a->executionContextHeld(c)){++lobbyInvalid;return;}
 lobbyEnabled=true;
 auto readBytes=[&](U p,void* out,size_t n){if(!p||n>0xffffffffu||!MemMap::containsRange(p,U(n)))return false;
  std::memcpy(out,&a->getMemory<uint8_t>(p),n);return true;};
 auto prefix=[&](const char* event){return std::string("\"event\":\"")+event+"\",\"pc\":"+std::to_string(pc);};
 if(pc==0x4a60e0||pc==0x4a68d0||pc==0x49b2b0||pc==0x49b310){
  uint8_t tag=0;if(!readBytes(c.edx,&tag,1)){++lobbyInvalid;return;}
  const unsigned size=tag==1?124:tag==2?40:tag==3?96:0;
  if(!size)return; // Other protocol messages remain outside this audit.
  ++lobbyRecords[(pc==0x4a60e0?0:3)+tag-1];
  if(pc==0x4a60e0&&c.ebx!=size){++lobbyInvalid;return;}
  std::array<uint8_t,124> bytes{};if(!readBytes(c.edx,bytes.data(),size)){++lobbyInvalid;return;}
  // Coalesce repeated identical records, retaining counts for each message/slot.
  struct Last{std::array<uint8_t,124> bytes{};unsigned size=0;uint64_t calls=0;};
  static std::array<Last,20> last;
  const unsigned slot=tag==3?lobby::le(bytes.data()+4,4):0;
  if(tag==3&&slot>=8){++lobbyInvalid;return;}
  const unsigned key=(pc==0x4a60e0?0:10)+(tag==3?2+slot:tag-1);auto& previous=last[key];++previous.calls;
  if(previous.size==size&&previous.bytes==bytes)return;
  previous.size=size;previous.bytes=bytes;
  publishLobby(prefix(pc==0x4a60e0?"native-send-record":"native-receive-record")+
    ",\"tag\":"+std::to_string(tag)+",\"calls\":"+std::to_string(previous.calls)+
    ",\"recipientGuest\":"+std::to_string(pc==0x4a60e0?c.eax:0)+",\"bytes\":"+std::to_string(size)+
    ",\"hash\":"+std::to_string(lobby::hash(bytes.data(),size))+",\"raw\":\""+lobby::hex(bytes.data(),size)+"\"");
  return;
 }
 if(pc==0x49b0e5||pc==0x49af9e||pc==0x49afd5){
  unsigned slot=8;std::string name="null";const char* state=pc==0x49b0e5?"name":pc==0x49af9e?"empty":"pending";
  if(pc==0x49b0e5){if(c.eax>=lobby::Players+9&&(c.eax-lobby::Players-9)%96==0)slot=(c.eax-lobby::Players-9)/96;
   uint8_t text[11];if(slot<8&&readBytes(c.eax,text,11))name=lobby::quoted(text,11);else{++lobbyInvalid;return;}}
  else if(c.ebx%96==0)slot=c.ebx/96;
  if(slot>=8){++lobbyInvalid;return;}
  static std::array<std::string,8> prior;std::string body="\"event\":\"ui-row\",\"slot\":"+std::to_string(slot)+",\"state\":\""+state+"\",\"name\":"+name;
  if(body!=prior[slot]){prior[slot]=body;publishLobby(body+",\"pc\":"+std::to_string(pc));}return;
 }
 // Poll at the end of the native lobby draw, not per draw/triangle. Event
 // boundaries bypass the poll throttle but unchanged coherent states coalesce.
 static double lastPoll=-1000;
 if(pc==0x49b2a7){const double now=emscripten_get_now();if(now-lastPoll<1000)return;lastPoll=now;}
 lobby::Snapshot snapshot;if(!lobby::capture(readBytes,snapshot)){++lobbyInvalid;return;}
 static lobby::Snapshot previous;static bool valid=false;
 // Dirty flags are observable but are not themselves a new lobby/config value.
 auto stable=snapshot;stable.sessionDirty=stable.optionsDirty=stable.playersDirty=0;
 if(valid&&stable==previous)return;previous=stable;valid=true;
 publishLobby(prefix("native-state")+",\"state\":"+lobby::json(snapshot));
}
void joinAdmission(WinApplication* a,const x86::CPU& cpu){
 // Only the demonstrated native TCP join wait, not a global scheduler hook.
 if(U(a->getMemory<U>(0x55e71c))!=2 || U(a->getMemory<U>(0x7a22e0))!=3)return;
 NFS2_ASSERT(a->executionContextHeld(cpu));
 Mutex* vm=a->getMemory<Mutex*>(cpu.efs+8);
 const unsigned queued=vm->waitingCount();if(!queued)return;
 // No borrowed guest data spans this boundary. Keep the existing graphics
 // retirement and FIFO admission; do not sleep, wait on a timer or change CPU.
 a->unlockContext(cpu);
 if(a->executionContextHeld(cpu)){
  a->lockContext(cpu); // Restore the caller's depth before failing explicitly.
  std::fputs("[net1-join-error] nested VM ownership at native join boundary; refusing partial handoff\n",stderr);std::abort();
 }
 a->lockContext(cpu);
 const auto count=++joinHandoffs;if(count<=8)std::fprintf(stderr,"[net1-join-admission] nativePC=0x49e929 queued=%u handoffs=%llu; existing FIFO, no native state writes\n",queued,(unsigned long long)count);
}
const char* receiveSnapshot(){
 static std::string result;
 std::unique_lock<std::mutex> l(transport.mutex,std::try_to_lock);
 if(!l.owns_lock())return "{\"busy\":true}";
 std::ostringstream o;o.precision(15);o<<"{\"monotonicMs\":"<<emscripten_get_now()<<",\"dead\":"<<transport.dead<<",\"joinPc\":"<<joinPc.load()<<",\"joinLatch\":"<<joinLatch.load()<<",\"joinHandoffs\":"<<joinHandoffs.load()<<",\"workerPc\":"<<workerPc.load()<<",\"streams\":[";
 bool first=true;for(const auto& p:transport.streams){const auto& s=*p.second;if(!first)o<<',';first=false;
  o<<"{\"id\":"<<s.id<<",\"state\":"<<s.state<<",\"error\":"<<s.error<<",\"rxBytes\":"<<s.rxBytes<<",\"rxHash\":"<<s.rxHash<<",\"txBytes\":"<<s.txBytes<<",\"txHash\":"<<s.txHash<<",\"queued\":"<<s.received.size()<<",\"consumed\":"<<s.consumedBytes<<",\"recvCalls\":"<<s.recvCalls<<",\"peeks\":"<<s.peekCalls<<",\"readChecks\":"<<s.readChecks<<",\"readReady\":"<<s.readReady<<'}';}
 o<<"],\"waits\":[";first=true;for(auto& s:waits){if(!s.host.load())continue;if(!first)o<<',';first=false;o<<"{\"host\":"<<s.host.load()<<",\"entry\":"<<s.entry.load()<<",\"stage\":"<<s.stage.load()<<",\"began\":"<<s.began.load()<<",\"transportWake\":"<<s.woke.load()<<",\"vmReacquired\":"<<s.resumed.load()<<'}';}
 o<<"],\"waitStages\":\"1 before VM release; 2 transport wait; 3 transport woke, acquiring VM; 4 VM reacquired\"}";result=o.str();return result.c_str();
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_net1_receive_snapshot(){return receiveSnapshot();}
static void delayedReceiveSnapshot(void*){
 std::fprintf(stderr,"[net1-rx-snapshot] %s\n",receiveSnapshot());
}
void addressCheckpoint(WinApplication* a,const x86::CPU& c,U pc){
 static unsigned count=0;if(count++>=96)return;
 std::fprintf(stderr,"[net1-address] pc=0x%x eax=0x%x ebx=0x%x ecx=0x%x edx=0x%x esp=0x%x ebp=0x%x esi=0x%x edi=0x%x ebxMapped=%d stackMapped=%d\n",
 pc,c.eax,c.ebx,c.ecx,c.edx,c.esp,c.ebp,c.esi,c.edi,MemMap::containsRange(c.ebx,1),MemMap::containsRange(c.esp,32));
 if((pc==0x43f6e2||pc==0x43f6e7)&&MemMap::containsRange(c.esp,32)){
  std::fprintf(stderr,"[net1-address-stack] pc=0x%x",pc);
  for(U i=0;i<8;++i)std::fprintf(stderr," %08x",U(a->getMemory<U>(c.esp+i*4)));
  std::fputc('\n',stderr);
 }
}
static MethodPtr originalMetrics=nullptr;
void joinCheckpoint(WinApplication* a,const x86::CPU& c,U pc){
 static thread_local bool sawPoll=false;
 if(pc==0x49e91f){if(sawPoll)return;sawPoll=true;}
 joinPc=pc;joinLatch=unsigned(a->getMemory<uint16_t>(0x7a2296));
 static unsigned count=0;if(count++>=96)return;
 std::fprintf(stderr,"[net1-join] pc=0x%x eax=0x%x ebx=0x%x ecx=0x%x edx=0x%x esp=0x%x ebp=0x%x phase=%u connectedFlag=%u negotiated=%u\n",
 pc,c.eax,c.ebx,c.ecx,c.edx,c.esp,c.ebp,U(a->getMemory<U>(0x7a22e0)),U(a->getMemory<U>(0x7a0434)),unsigned(a->getMemory<uint16_t>(0x7a2296)));
}
void receiveCheckpoint(WinApplication* a,const x86::CPU& c,U pc){
 // Each boundary retains at most four observations per guest thread. No guest writes.
 static thread_local std::array<U,32> pcs{};static thread_local std::array<unsigned,32> counts{};
 unsigned slot=0;while(slot<pcs.size()&&pcs[slot]&&pcs[slot]!=pc)++slot;
 if(slot==pcs.size())return;pcs[slot]=pc;if(counts[slot]>=4)return;++counts[slot];
 if(pc>=0x4f68c0&&pc<=0x4f6c3d)workerPc=pc;
 std::fprintf(stderr,"[net1-rx-native] ms=%.3f host=%llu entry=0x%x pc=0x%x eax=0x%x edx=0x%x ebx=0x%x esi=0x%x esp=0x%x latch=%u vmHeld=%d\n",emscripten_get_now(),(unsigned long long)SDL_GetCurrentThreadID(),win32::pauseaudit::entry(),pc,c.eax,c.edx,c.ebx,c.esi,c.esp,unsigned(a->getMemory<uint16_t>(0x7a2296)),a->executionContextHeld(c));
 if(pc==0x4f6746&&c.ebx<=0xffffffbb&&MemMap::containsRange(c.ebx+0x40,4))
  std::fprintf(stderr,"[net1-rx-callback] originalTarget=0x%x context=0x%x connectionArgument=0x%x\n",U(a->getMemory<U>(c.ebx+0x40)),c.ebx,c.eax);
 if(pc==0x4a645e&&c.ecx<19)
  std::fprintf(stderr,"[net1-ea-dispatch] kind=%u originalTarget=0x%x guestPayload=0x%x\n",c.ecx,U(a->getMemory<U>(0x55ecbc+c.ecx*4)),c.edx);
}
static void metrics(WinApplication* a,x86::CPU& cpu){
 const I index=a->getMemory<I>(cpu.esp+4);
 if(index!=63){originalMetrics(a,cpu);return;}
 // SM_NETWORK reports an installed network provider, not an established
 // connection or successful WSAStartup. NET-1 supplies the virtual TCP provider
 // only where the browser actually supplies WebSocket support.
 cpu.eax=emscripten_websocket_is_supported()?1:0;cpu.esp+=8;
 std::fprintf(stderr,"[net1-capability] SM_NETWORK=%u virtual-TCP provider; connection still checked by WSAStartup\n",cpu.eax);
}
struct Resource:GenericResource{std::shared_ptr<Stream> stream;explicit Resource(std::shared_ptr<Stream> s):stream(std::move(s)){};};
static int fail(int n){lastError=n;return -1;}
static bool range(U p,size_t n){return p && n<=0xffffffffu && MemMap::containsRange(p,U(n));}
static std::shared_ptr<Stream> find(WinApplication* a,U h){auto* r=dynamic_cast<Resource*>(a->getResource(h));if(!r){lastError=10038;return {};}return r->stream;}
template<class T> static T read(WinApplication* a,U p){return a->getMemory<T>(p);}
template<class T> static void write(WinApplication* a,U p,T v){a->getMemory<T>(p)=v;}
static bool string(WinApplication* a,U p,std::string& out,size_t limit=255){
 for(size_t i=0;i<limit;++i){if(!range(p+U(i),1))return false;char c=read<char>(a,p+U(i));if(!c)return true;out+=c;}return false;
}
// No guest pointer survives a wait. The lock is reacquired through the existing
// FIFO admission, which also retains the renderer's pre-unlock retirement hook.
static void wait(WinApplication* a,x86::CPU& cpu,uint64_t revision,std::chrono::milliseconds timeout){
 auto* witness=waitWitness();if(witness){++witness->began;witness->stage=1;}
 const bool held=a->executionContextHeld(cpu);if(held)a->unlockContext(cpu);
 if(witness)witness->stage=2;
 {std::unique_lock<std::mutex> lock(transport.mutex);transport.changed.wait_for(lock,timeout,[&]{return transport.revision!=revision || transport.dead;});}
 if(witness){++witness->woke;witness->stage=3;}
 if(held)a->lockContext(cpu);
 if(witness){++witness->resumed;witness->stage=4;}
}
#ifdef NFS_NET3_AUTOMATIC_ROLE
static void emit(const Message&);
static int roleFailure(){std::lock_guard<std::mutex> l(transport.mutex);return roleSelection.error;}
static void selectNativeRole(WinApplication* a,x86::CPU& cpu,unsigned wanted){
 desiredRole=wanted;
 if(roleOverride.load()!=0)return; // Explicit URL overrides retain legacy identity.
 U serial;
 {std::lock_guard<std::mutex> l(transport.mutex);
  if(!transport.ready||transport.dead)return; // Startup will apply the intent.
  if(!roleSelection.pending&&!roleSelection.error&&roleSelection.confirmed==wanted)return;
  Mutex* vm=a->getMemory<Mutex*>(cpu.efs+8);Mutex::AdmissionSnapshot ownership;
  if(!vm->tryAdmissionSnapshot(ownership)||ownership.depth!=1){roleSelection.error=10045;return;}
  if(!roleSelection.begin(wanted)){roleSelection.error=10037;return;}
  serial=roleSelection.serial;
 }
 transport.emit({Role,0,wanted,serial,{}});
 const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(10);
 for(;;){uint64_t rev;
  {std::lock_guard<std::mutex> l(transport.mutex);
   if(transport.dead){roleSelection.disconnected();break;}
   if(!roleSelection.pending)break;
   if(std::chrono::steady_clock::now()>=deadline){roleSelection.error=10060;break;}
   rev=transport.revision;
  }
  wait(a,cpu,rev,std::chrono::seconds(1));
 }
 std::lock_guard<std::mutex> l(transport.mutex);
 std::fprintf(stderr,"[net3-role] requested=%u confirmed=%u error=%d pending=%d serial=%u; relay control only, no EA state writes\n",
 wanted,roleSelection.confirmed,roleSelection.error,roleSelection.pending,serial);
}
#endif
static bool openCallback(int,const EmscriptenWebSocketOpenEvent* e,void*){
 if(e->socket!=websocket)return true;
#ifdef NFS_NET3_AUTOMATIC_ROLE
 const int selected=EM_ASM_INT({const p=new URLSearchParams(location.search);if(!p.has('netRole'))return 0;const v=p.get('netRole');return v==='host'?1:v==='client'?2:-1;});
 roleOverride=selected;
 std::fprintf(stderr,"[net3-registration] override=%d; 0 is neutral, not CLIENT\n",selected);
 if(selected<0){std::fputs("[net3-role] invalid explicit netRole; registration rejected\n",stderr);transport.disconnected();return true;}
 Message hello{Hello,0,U(selected),0,{}};
#else
 const int role=EM_ASM_INT({return new URLSearchParams(location.search).get('netRole')==='host'?1:2;});
 Message hello{Hello,0,U(role),0,{}};
#endif
 auto bytes=hello.encode();emscripten_websocket_send_binary(websocket,bytes.data(),bytes.size());return true;
}
#ifdef NFS_NET3_AUTOMATIC_ROLE
static bool roleControl(const Message& m){
 if(m.id!=0||(m.op!=RoleReady&&m.op!=Failure))return false;
 std::lock_guard<std::mutex> l(transport.mutex);
 if(!roleSelection.acknowledge(m.b,m.a,m.op==Failure?int(m.a):0)){
  std::fprintf(stderr,"[net3-role] unmatched control response op=%u error=%u serial=%u; transport rejected\n",m.op,m.a,m.b);
  roleSelection.disconnected();transport.dead=true;transport.ready=false;
 }
 ++transport.revision;transport.changed.notify_all();return true;
}
#endif
static bool messageCallback(int,const EmscriptenWebSocketMessageEvent* e,void*){
 if(e->socket!=websocket)return true;
 Message m;if(e->isText || !Message::decode(static_cast<uint8_t*>(e->data),e->numBytes,m)){transport.disconnected();return true;}
#ifdef NFS_NET3_AUTOMATIC_ROLE
 if(roleControl(m))return true;
#endif
 transport.receive(m);
 static unsigned dataReports=0;if(m.op==Data&&dataReports++<16)std::fprintf(stderr,"[net1-rx-queue] socket=%u bytes=%zu payloadHash=%u snapshot=%s\n",m.id,m.bytes.size(),byteHash(2166136261u,m.bytes.data(),m.bytes.size()),receiveSnapshot());
 // Four bounded browser-runtime observations after the first actual bytes.
 // These do not enter the VM or change any native/network timer.
 static bool scheduled=false;if(m.op==Data&&!scheduled){scheduled=true;for(int delay:{1000,5000,15000,30000})emscripten_async_call(delayedReceiveSnapshot,nullptr,delay);}
 if(m.op!=Data&&m.op!=Credit)std::fprintf(stderr,"[net1-event] op=%u socket=%u a=%u b=%u\n",m.op,m.id,m.a,m.b);return true;
}
static bool closeCallback(int,const EmscriptenWebSocketCloseEvent* e,void*){if(e->socket!=websocket)return true;std::fprintf(stderr,"[net1-close] code=%u clean=%d\n",e->code,e->wasClean);transport.disconnected();return true;}
static bool errorCallback(int,const EmscriptenWebSocketErrorEvent* e,void*){if(e->socket!=websocket)return true;std::fputs("[net1-error] WebSocket transport failed\n",stderr);transport.disconnected();return true;}
static void emit(const Message& m){auto bytes=m.encode();if(emscripten_websocket_send_binary(websocket,bytes.data(),bytes.size())!=EMSCRIPTEN_RESULT_SUCCESS)transport.disconnected();}
static void audit(WinApplication* a,const char* name,int n){
 static double last=0;const double now=emscripten_get_now();
 if(reports++<24 || now-last>2000){last=now;std::fprintf(stderr,"[net1-native] api=%s result=%d guestState=%u machinesWord=0x%x host=%u localPlayer=%u readyFirst=%u version=\"%.32s\"\n",name,n,
 U(read<U>(a,0x7a22e0)),U(read<U>(a,0x7a2274)),unsigned(read<uint16_t>(a,0x7a22da)),U(read<U>(a,0x6fd4f4)),unsigned(read<uint8_t>(a,0x79f5f8)),&a->getMemory<char>(0x55e898));}
}
static int startup(WinApplication* a,x86::CPU& cpu,U version,P output){
 if(version!=0x101)return 10092;if(!range(output,sizeof(wsock32::WSADATA)))return 10014;
 if(!websocket){
  if(!emscripten_websocket_is_supported())return 10091;
  EmscriptenWebSocketCreateAttributes attrs{};
#if defined(NFS_NET4B_THREE_LOBBY)
  attrs.url="ws://127.0.0.1:8004/net1"; // Explicit isolated three-endpoint lobby profile.
#elif defined(NFS_NET3_AUTOMATIC_ROLE)
  attrs.url="ws://127.0.0.1:8003/net1"; // Separate experimental relay; 8002 remains intact.
#else
  attrs.url="ws://127.0.0.1:8002/net1";
#endif
#if defined(NFS_NET4G6B_RELAY)
  attrs.url="ws://127.0.0.1:8014/net1";
#endif
  attrs.createOnMainThread=true;
  const int setup=socketinit::initialize(websocket,attrs,{openCallback,messageCallback,closeCallback,errorCallback});
  if(setup!=EMSCRIPTEN_RESULT_SUCCESS)return 10091;
 }
 const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(10);
 for(;;){uint64_t rev;{std::lock_guard<std::mutex> lock(transport.mutex);if(transport.ready)break;if(transport.dead)return 10091;rev=transport.revision;}
  if(std::chrono::steady_clock::now()>=deadline){std::fputs("[net1-error] relay startup timeout; no Winsock success\n",stderr);return 10091;}wait(a,cpu,rev,std::chrono::seconds(1));}
#ifdef NFS_NET3_AUTOMATIC_ROLE
 selectNativeRole(a,cpu,desiredRole.load());if(const int e=roleFailure())return e;
#endif
 if(!range(output,sizeof(wsock32::WSADATA)))return 10014;
 wsock32::WSADATA data{0x101,0x101,64,0,Packed<char>(),{}, {}};
 std::memcpy(&a->getMemory<char>(output),&data,sizeof(data));++startups;audit(a,"WSAStartup",0);return 0;
}
static int cleanup(WinApplication*,x86::CPU&){if(!startups)return fail(10093);if(--startups)return 0;
 std::vector<std::shared_ptr<Stream>> all;{std::lock_guard<std::mutex> l(transport.mutex);for(auto& p:transport.streams)all.push_back(p.second);}for(auto& s:all)transport.close(s);
 const auto old=websocket.exchange(0);if(old){emscripten_websocket_close(old,1000,"NET-1 WSACleanup");emscripten_websocket_delete(old);}
 {std::lock_guard<std::mutex> l(transport.mutex);transport.ready=false;transport.dead=false;
#ifdef NFS_NET3_AUTOMATIC_ROLE
 roleSelection=RoleSelection{};desiredRole=0;
#endif
 }return 0;}
static U socket(WinApplication* a,x86::CPU&,I af,I type,I protocol){
#ifdef NFS_NET3_AUTOMATIC_ROLE
 if(const int e=roleFailure()){fail(e);return ~U(0);}
#endif
 if(af!=2||type!=1||(protocol!=0&&protocol!=6)){fail(10047);std::fprintf(stderr,"[net1-unsupported] socket af=%d type=%d protocol=%d; only virtual AF_INET/TCP\n",af,type,protocol);return ~U(0);}
 {std::lock_guard<std::mutex> l(transport.mutex);if(!transport.ready){fail(10093);return ~U(0);}}
 auto s=transport.create();if(!s){fail(10055);return ~U(0);}U h=a->allocateResource(new Resource(s));audit(a,"socket",h);return h;
}
static bool address(WinApplication* a,U p,I n,U& ip,uint16_t& port){
 if(n<16||!range(p,16)){fail(10014);return false;}if(read<uint16_t>(a,p)!=2){fail(10047);return false;}
 port=uint16_t((read<uint8_t>(a,p+2)<<8)|read<uint8_t>(a,p+3));ip=read<U>(a,p+4);return true;
}
static bool putAddress(WinApplication* a,U p,U count,U ip,uint16_t port){
 if(!range(count,4)||read<I>(a,count)<16||!range(p,16)){fail(10014);return false;}
 std::memset(&a->getMemory<char>(p),0,16);write<uint16_t>(a,p,2);write<uint8_t>(a,p+2,uint8_t(port>>8));write<uint8_t>(a,p+3,uint8_t(port));write<U>(a,p+4,ip);write<U>(a,count,16);return true;
}
static int bind(WinApplication* a,x86::CPU&,U h,P p,I n){auto s=find(a,h);if(!s)return -1;U ip;uint16_t port;if(!address(a,p,n,ip,port))return -1;
 const int result=transport.bind(s,ip,port);uint16_t applied;{std::lock_guard<std::mutex> l(transport.mutex);applied=s->port;}
 static unsigned observations=0;if(observations++<24)std::fprintf(stderr,"[net1-bind] handle=0x%x ip=0x%x requestedPort=%u appliedPort=%u result=%d error=%d\n",h,ip,unsigned(port),unsigned(applied),result? -1:0,result?-result:0);
 return result?fail(-result):0;}
static int listen(WinApplication* a,x86::CPU& cpu,U h,I backlog){auto s=find(a,h);if(!s)return -1;if(backlog<1)return fail(10022);
#ifdef NFS_NET3_AUTOMATIC_ROLE
 if(const int e=roleFailure())return fail(e);
#endif
 {std::lock_guard<std::mutex> l(transport.mutex);if(s->state!=Bound)return fail(10022);s->state=WaitingListen;}
 transport.emit({Listen,s->id,s->port,0,{}});
 for(;;){uint64_t rev;{std::lock_guard<std::mutex> l(transport.mutex);if(s->error)return fail(s->error);if(s->state==Listener){audit(a,"listen",0);return 0;}rev=transport.revision;}wait(a,cpu,rev,std::chrono::seconds(30));}
}
static int connect(WinApplication* a,x86::CPU& cpu,U h,P p,I n){auto s=find(a,h);if(!s)return -1;U ip;uint16_t port;if(!address(a,p,n,ip,port))return -1;
#ifdef NFS_NET3_AUTOMATIC_ROLE
 if(const int e=roleFailure())return fail(e);
#endif
 bool nonblocking;Message request;const int result=transport.beginConnect(s,ip,port,request,nonblocking);if(result)return fail(-result);
 static unsigned observations=0;if(observations++<24)std::fprintf(stderr,"[net1-connect] handle=0x%x socket=%u remoteIP=0x%x remotePort=%u localPort=%u nonblocking=%d; completion requires relay event\n",h,s->id,ip,unsigned(port),unsigned(request.bytes[0]|uint16_t(request.bytes[1])<<8),nonblocking);
 transport.emit(request);if(nonblocking)return fail(10035);
 for(;;){uint64_t rev;{std::lock_guard<std::mutex> l(transport.mutex);if(s->error)return fail(s->error);if(s->state==Established){audit(a,"connect",0);return 0;}rev=transport.revision;}wait(a,cpu,rev,std::chrono::seconds(30));}
}
static U accept(WinApplication* a,x86::CPU& cpu,U h,P p,P count){auto s=find(a,h);if(!s)return ~U(0);
 if(U(p)&&(!range(count,4)||read<I>(a,count)<16||!range(p,16))){fail(10014);return ~U(0);}
 for(;;){uint64_t rev;std::shared_ptr<Stream> child;{std::lock_guard<std::mutex> l(transport.mutex);if(s->error){fail(s->error);return ~U(0);}if(s->state!=Listener){fail(10022);return ~U(0);}if(!s->accepted.empty()){child=s->accepted.front();s->accepted.pop_front();}else if(s->nonblocking){fail(10035);return ~U(0);}rev=transport.revision;}
  if(child){if(U(p)&&!putAddress(a,p,count,child->peer,child->peerPort)){transport.close(child);return ~U(0);}U result=a->allocateResource(new Resource(child));audit(a,"accept",result);return result;}wait(a,cpu,rev,std::chrono::seconds(30));}
}
static int send(WinApplication* a,x86::CPU& cpu,U h,P p,I n,I flags){auto s=find(a,h);if(!s)return -1;if(n<0||(n>0&&!range(p,n)))return fail(10014);if(flags)return fail(10045);
 std::vector<uint8_t> owned;if(n>0){auto* bytes=&a->getMemory<uint8_t>(p);owned.assign(bytes,bytes+std::min<U>(U(n),Chunk));}
 for(;;){uint64_t rev;bool nb;{std::lock_guard<std::mutex> l(transport.mutex);rev=transport.revision;nb=s->nonblocking;}int result=transport.send(s,owned.data(),owned.size());if(result!=-10035||nb){static unsigned seen=0;if(result>0&&seen++<16)std::fprintf(stderr,"[net1-tx-bytes] socket=%u guest=0x%x bytes=%d hash=%u\n",s->id,U(p),result,byteHash(2166136261u,owned.data(),result));audit(a,"send",result);return result<0?fail(-result):result;}wait(a,cpu,rev,std::chrono::seconds(30));}
}
static int recv(WinApplication* a,x86::CPU& cpu,U h,P p,I n,I flags){auto s=find(a,h);if(!s)return -1;if(n<0||(n>0&&!range(p,n)))return fail(10014);if(flags&~2)return fail(10045);
 for(;;){uint64_t rev;bool nb;{std::lock_guard<std::mutex> l(transport.mutex);rev=transport.revision;nb=s->nonblocking;}
  // Revalidate after reacquiring the VM; asynchronous callbacks never touch guest memory.
  if(n>0&&!range(p,n))return fail(10014);std::vector<uint8_t> owned;int result=transport.recv(s,owned,n,(flags&2)!=0);
  if(result!=-10035||nb){if(result>0)std::memcpy(&a->getMemory<uint8_t>(p),owned.data(),owned.size());static unsigned seen=0;if(seen++<24)std::fprintf(stderr,"[net1-rx-guest] socket=%u guest=0x%x requested=%d flags=%d result=%d guestHash=%u\n",s->id,U(p),n,flags,result,result>0?byteHash(2166136261u,&a->getMemory<uint8_t>(p),result):0);audit(a,"recv",result);return result<0?fail(-result):result;}wait(a,cpu,rev,std::chrono::seconds(30));}
}
static int close(WinApplication* a,x86::CPU&,U h){auto s=find(a,h);if(!s)return -1;transport.close(s);a->freeResource(h);return 0;}
static int shutdown(WinApplication* a,x86::CPU&,U h,I how){auto s=find(a,h);if(!s)return -1;if(how<0||how>2)return fail(10022);if(how!=1){std::fprintf(stderr,"[net1-unsupported] shutdown how=%d\n",how);return fail(10045);}
 {std::lock_guard<std::mutex> l(transport.mutex);if(s->state!=Established)return fail(10057);s->writeFin=true;}transport.emit({Fin,s->id,0,0,{}});return 0;}
static int ioctl(WinApplication* a,x86::CPU&,U h,I cmd,P p){auto s=find(a,h);if(!s)return -1;if(!range(p,4))return fail(10014);std::lock_guard<std::mutex> l(transport.mutex);
 if(U(cmd)==0x8004667e){s->nonblocking=read<U>(a,p)!=0;return 0;}if(U(cmd)==0x4004667f){write<U>(a,p,U(s->received.size()));return 0;}return fail(10022);}
static int name(WinApplication* a,x86::CPU&,U h,P p,P n){auto s=find(a,h);if(!s)return -1;U ip;uint16_t port;{std::lock_guard<std::mutex> l(transport.mutex);ip=s->address;port=s->port;}return putAddress(a,p,n,ip,port)?0:-1;}
static int error(WinApplication*,x86::CPU&){return lastError;}
static uint16_t swap(WinApplication*,x86::CPU&,uint16_t p){return uint16_t(p<<8|p>>8);}
static U parseIp(const std::string& text){unsigned a,b,c,d;char tail;if(std::sscanf(text.c_str(),"%u.%u.%u.%u%c",&a,&b,&c,&d,&tail)!=4||a>255||b>255||c>255||d>255)return ~U(0);return a|(b<<8)|(c<<16)|(d<<24);}
static U inet(WinApplication* a,x86::CPU&,P p){std::string s;if(!string(a,p,s))return ~U(0);return parseIp(s);}
static int host(WinApplication* a,x86::CPU&,P p,I n){const char* value="net1";if(n<5||!range(p,5))return fail(10014);std::memcpy(&a->getMemory<char>(p),value,5);return 0;}
static P resolve(WinApplication* a,x86::CPU&,P p){std::string s;if(!string(a,p,s)){fail(10014);return P();}U ip;{std::lock_guard<std::mutex> lock(transport.mutex);ip=s=="net1"?transport.address:parseIp(s);}if(ip==~U(0)){fail(11001);return P();}
 static MemMap* scratch=new MemMap(4096);U q=scratch->getBlockStart();std::memset(&a->getMemory<char>(q),0,256);write<U>(a,q,q+64);write<U>(a,q+4,q+80);write<uint16_t>(a,q+8,2);write<uint16_t>(a,q+10,4);write<U>(a,q+12,q+96);write<U>(a,q+96,q+112);write<U>(a,q+112,ip);std::memcpy(&a->getMemory<char>(q+64),"net1",5);return P(q);}
static P ntoa(WinApplication* a,x86::CPU&,U ip){static MemMap* scratch=new MemMap(4096);U p=scratch->getBlockStart();std::snprintf(&a->getMemory<char>(p),16,"%u.%u.%u.%u",ip&255,(ip>>8)&255,(ip>>16)&255,ip>>24);return P(p);}
static int option(WinApplication* a,x86::CPU&,U h,I level,I opt,P p,I n){if(!find(a,h))return -1;if(n!=4||!range(p,4))return fail(10014);
 // Browser WebSocket does not expose TCP options. Do not claim enforcement.
 std::fprintf(stderr,"[net1-unsupported] setsockopt level=%d option=%d value=%u\n",level,opt,read<U>(a,p));return fail(10042);}
static int fdIsSet(WinApplication* a,x86::CPU&,U h,P p){if(!range(p,4))return 0;U n=read<U>(a,p);if(n>64||!range(p,4+4*n))return 0;for(U i=0;i<n;++i)if(read<U>(a,U(p)+4+4*i)==h)return 1;return 0;}
static int select(WinApplication* a,x86::CPU& cpu,I,P r,P w,P e,P timeout){
 struct Set{U p;int kind;std::vector<std::pair<U,std::shared_ptr<Stream>>> entries;};std::vector<Set> sets;
 for(auto pair:{std::pair<U,int>{r,1},{w,2},{e,4}}){if(!pair.first)continue;if(!range(pair.first,4))return fail(10014);U count=read<U>(a,pair.first);if(count>64||!range(pair.first,4+count*4))return fail(10014);Set set{pair.first,pair.second,{}};for(U i=0;i<count;++i){U h=read<U>(a,pair.first+4+i*4);auto s=find(a,h);if(!s)return -1;set.entries.emplace_back(h,s);}sets.push_back(std::move(set));}
 int64_t ms=-1;if(U(timeout)){if(!range(timeout,8))return fail(10014);I sec=read<I>(a,timeout),usec=read<I>(a,U(timeout)+4);if(sec<0||usec<0||usec>=1000000)return fail(10022);ms=int64_t(sec)*1000+(usec+999)/1000;}
 const auto start=std::chrono::steady_clock::now();
 for(;;){uint64_t rev;int total=0;std::vector<std::vector<U>> ready;
  {std::lock_guard<std::mutex> l(transport.mutex);rev=transport.revision;for(auto& set:sets){std::vector<U> matches;for(auto& pair:set.entries){auto& s=*pair.second;
    if(s.state==Closed)return fail(10038);
    bool yes=set.kind==1?(!s.received.empty()||s.peerFin||!s.accepted.empty()||(s.error&&s.state==Established)):
     set.kind==2?(s.state==Established&&!s.writeFin&&!s.error&&s.outstanding<Window):(s.error&&s.state==Connecting);
    if(set.kind==1){++s.readChecks;if(yes)++s.readReady;}
    if(yes)matches.push_back(pair.first);}total+=int(matches.size());ready.push_back(std::move(matches));}}
  auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
  if(total||ms==0||(ms>=0&&elapsed>=ms)){for(size_t i=0;i<sets.size();++i){auto& set=sets[i];if(!range(set.p,4+4*set.entries.size()))return fail(10014);write<U>(a,set.p,U(ready[i].size()));for(size_t j=0;j<ready[i].size();++j)write<U>(a,set.p+4+4*j,ready[i][j]);}return total;}
  wait(a,cpu,rev,std::chrono::milliseconds(ms<0?30000:std::min<int64_t>(30000,ms-elapsed)));
 }
}
static int unsupportedDatagram(WinApplication*,x86::CPU&,U,P,I,I,P,I){std::fputs("[net1-unsupported] sendto; no UDP/IPX transport\n",stderr);return fail(10045);}
static int unsupportedReceive(WinApplication*,x86::CPU&,U,P,I,I,P,P){std::fputs("[net1-unsupported] recvfrom; no UDP/IPX transport\n",stderr);return fail(10045);}
void install(WinApplication& app){
 // Modern embeds this protocol identifier in its verified image and sends it
 // at 0x4a6ced. It is NOT the PE FileVersion (2016.10.28.0301), and no version
 // API is imported by this Modern translation. Preserve the native check.
 if(std::memcmp(&app.getMemory<char>(0x55e898),"27, 2.0",8)!=0){
#ifndef NFS_NET1_TEST
  std::fputs("[net1-version-error] native Modern protocol identifier differs from pinned image; refusing to fabricate compatibility\n",stderr);std::abort();
#endif
 }
 transport.wire=emit;
 // These tokens are pinned by the verified Modern constructor; no native EA
 // routine is replaced. stdcall wrappers retain its original guest ABI.
 const MethodPtr methods[]={
 &Wrapper<decltype(&host),&host>::stdcall,&Wrapper<decltype(&swap),&swap>::stdcall,
 &Wrapper<decltype(&inet),&inet>::stdcall,&Wrapper<decltype(&resolve),&resolve>::stdcall,
 &Wrapper<decltype(&ioctl),&ioctl>::stdcall,&Wrapper<decltype(&listen),&listen>::stdcall,
 &Wrapper<decltype(&shutdown),&shutdown>::stdcall,&Wrapper<decltype(&connect),&connect>::stdcall,
 &Wrapper<decltype(&accept),&accept>::stdcall,&Wrapper<decltype(&fdIsSet),&fdIsSet>::stdcall,
 &Wrapper<decltype(&select),&select>::stdcall,&Wrapper<decltype(&send),&send>::stdcall,
 &Wrapper<decltype(&recv),&recv>::stdcall,&Wrapper<decltype(&unsupportedDatagram),&unsupportedDatagram>::stdcall,
 &Wrapper<decltype(&error),&error>::stdcall,&Wrapper<decltype(&name),&name>::stdcall,
 &Wrapper<decltype(&bind),&bind>::stdcall,&Wrapper<decltype(&swap),&swap>::stdcall,
 &Wrapper<decltype(&ntoa),&ntoa>::stdcall,&Wrapper<decltype(&option),&option>::stdcall,
 &Wrapper<decltype(&unsupportedReceive),&unsupportedReceive>::stdcall,&Wrapper<decltype(&cleanup),&cleanup>::stdcall,
 &Wrapper<decltype(&close),&close>::stdcall,&Wrapper<decltype(&socket),&socket>::stdcall,
 &Wrapper<decltype(&startup),&startup>::stdcall};
 for(unsigned i=0;i<25;++i)app.replaceMethod(0x400a83+i,{"NET-1 virtual Winsock",methods[i]});
 originalMetrics=app.replaceMethod(0x400ab5,{"NET-1 SM_NETWORK; delegate all other metrics",metrics});
#if defined(NFS_NET4E13B_HOST11)
 std::fputs("[NET-4E13B] HOST action3 N=2 call4c594c(20,11) only; MEMFS; Race Results pending Safari\n",stderr);
#elif defined(NFS_NET4E8_HOST1)
 std::fputs("[NET-4E8] HOST1-only N>2 admission; original HOST9/reset context required; MEMFS; Continue pending Safari\n",stderr);
#elif defined(NFS_NET4E6_CLIENT1)
 std::fputs("[NET-4E6] CLIENT1-only N>2 admission; HOST1 unchanged; original CLIENT9/reset context required; MEMFS; Continue pending Safari\n",stderr);
#endif
#if defined(NFS_NET4G6B_RELAY)
 std::fputs("[NET-4G6B] TCP Client-Server; relay8014 capacity 8; temporary MEMFS; native Create/Join roles; Safari validation pending\n",stderr);
#elif defined(NFS_NET4E4_HOST9)
 std::fputs("[NET-4E4] HOST9-only N>2 admission; phase1 observation only; relay8004; MEMFS; Continue pending Safari\n",stderr);
#elif defined(NFS_NET4E2B_RUNTIME8)
 std::fputs("[NET-4E2B] temporary Runtime8-only N>2 admission; Continue observation only; relay8004; MEMFS; three-Safari validation pending\n",stderr);
#elif defined(NFS_NET4D5B_LOADING)
 std::fputs("[net4d5b-profile] Ten authenticated Loading callsites; stable N2/readiness/15-16 retained; relay8004; MEMFS; Safari pending\n",stderr);
#elif defined(NFS_NET4D4B_LOADING)
 std::fputs("[net4d4b-profile] Loading15/16 only; readiness retained; relay8004; MEMFS; phase17+ unchanged\n",stderr);
#elif defined(NFS_NET4D3_READINESS)
 std::fputs("[net4d3-profile] explicit readiness-only profile; relay8004; MEMFS; later N barriers not enabled\n",stderr);
#elif defined(NFS_NET4B_THREE_LOBBY)
 std::fputs("[net4b-profile] automatic roles; relay loopback8004; temporary MEMFS; lobby only; three-machine race admission NOT enabled\n",stderr);
#elif defined(NFS_NET3_AUTOMATIC_ROLE)
 std::fputs("[net3-profile] automatic native Create/Join role; relay loopback8003; optional explicit netRole override; temporary MEMFS\n",stderr);
#else
 std::fputs("[net1-profile] isolated virtual AF_INET/TCP; relay loopback8002; temporary MEMFS; no EA/physics/clock replacements\n",stderr);
#endif
}
#ifdef NFS_NET3_AUTOMATIC_ROLE
void nativeRoleCheckpoint(WinApplication* a,x86::CPU& cpu,U pc){
 if(!a->executionContextHeld(cpu))return;
 // After original provider cleanup, before the Create provider is opened.
 if(pc==0x49e6e8&&cpu.ebp>=8&&MemMap::containsRange(cpu.ebp-8,4)&&
    U(a->getMemory<U>(cpu.ebp-8))==2)selectNativeRole(a,cpu,1);
 else if(pc==0x49e800&&U(a->getMemory<U>(0x55e71c))==2)selectNativeRole(a,cpu,2);
 else if(pc==0x49ef95&&desiredRole.load()!=0)selectNativeRole(a,cpu,0);
}
#endif
#ifdef NFS_NET1_TEST
namespace fixture {
static std::deque<Message> emitted;
void withLobbyLock(const std::function<void()>& callback){std::lock_guard<std::mutex> l(lobbyPublication);callback();}
void withTransportLock(const std::function<void()>& callback){std::lock_guard<std::mutex> l(transport.mutex);callback();}
void ready(){transport.wire=[](const Message& m){emitted.push_back(m);};transport.receive({Ready,0,0x0200000a,0,{}});}
Message take(){NFS2_ASSERT(!emitted.empty());auto m=emitted.front();emitted.pop_front();return m;}
void event(const Message& m){transport.receive(m);}
#ifdef NFS_NET3_AUTOMATIC_ROLE
void roleSetup(const std::function<void(const Message&)>& wire,int fixed){
 std::lock_guard<std::mutex> l(transport.mutex);
 transport.wire=wire;transport.ready=true;transport.dead=false;
 roleSelection=RoleSelection{};desiredRole=0;roleOverride=fixed;
}
void roleEvent(const Message& m){NFS2_ASSERT(roleControl(m));}
RoleSelection roleState(){std::lock_guard<std::mutex> l(transport.mutex);return roleSelection;}
#endif
}
#endif
}
