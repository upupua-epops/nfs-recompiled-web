// TEST ONLY: complete native barrier/stream functions, paired by the real relay.
// Including this implementation gives the test facade access to the existing
// Transport without adding a production API or changing its synchronization.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <fstream>
#include <map>
#include <memory>
#include <thread>
#include <emscripten/emscripten.h>
#include <winapi/kernel32.h>
#include <winapi/wrapper.h>
#include <lib/mutex.h>
#include <lib/thread.h>
#include "../experiments/net1/guest.cpp"
#include <net2h_fixture.h>

namespace net2h {
using U=uint32_t;
#ifndef NET2H_BLOCKED_PHASE
#define NET2H_BLOCKED_PHASE 16
#endif
static constexpr U blockedPhase=NET2H_BLOCKED_PHASE;
#ifdef NET2I_PRODUCTION_ADMISSION
static constexpr auto callKind=
#ifdef NET3A_EARLY_QUIT
 net1::barriers::CallKind::EarlyQuit32;
#elif defined(NET2S_SUMMARY)
 net1::barriers::CallKind::Summary33;
#elif defined(NET2P_FINISH)
 net1::barriers::CallKind::Finish;
#else
 blockedPhase==9?net1::barriers::CallKind::Continue:
 blockedPhase==8?net1::barriers::CallKind::Runtime8:net1::barriers::CallKind::Startup;
#endif
#endif
static constexpr U nativeTimeout=blockedPhase==32?20:blockedPhase==33?40:blockedPhase==7?120:blockedPhase==9?20:blockedPhase==8?30:60;
static constexpr U fixtureTarget=2591;
static void coordinationFixture(WinApplication* a){
 if(blockedPhase!=8)return;
 // Explicit established-cursor fixture, not a simulated native tag8 exchange.
 a->getMemory<U>(0x7d36c0)=1;a->getMemory<U>(0x7d36c8)=fixtureTarget;
 a->getMemory<U>(0x7d36cc)=fixtureTarget;a->getMemory<U>(0x7d5714)=fixtureTarget;
 a->getMemory<U>(0x560108)=1;
}
static std::mutex wireMutex,controlMutex;
static std::deque<std::vector<uint8_t>> outgoing;
static void wireOutput(const net1::Message& m){std::lock_guard<std::mutex> l(wireMutex);outgoing.push_back(m.encode());}
static std::condition_variable controlChanged;
static std::atomic<bool> go{false},resume{false},cleanup{false};
static bool host=false,negative=false;
#ifdef NET2R_FINISH
static bool inverse=false;
#endif
#ifdef NET2I_PRODUCTION_ADMISSION
static U primarySite(){return blockedPhase==32?0x4c590c:blockedPhase==33?(host?0x44e4f4:0x4415d1):blockedPhase==7?0x4c556e:blockedPhase==9?(host?0x4c588d:0x4c59f0):blockedPhase==8?0x4c56c7:host?0x49bb07:0x49bb83;}
#endif
static unsigned messageCount=0;
static SDL_Semaphore* queued=nullptr;
static SDL_Semaphore* receiverDone=nullptr;
#ifdef NET3A_EARLY_QUIT
static SDL_Semaphore* firstMessage=nullptr;
#endif
static std::atomic<unsigned> retirements{0},callbacks{0},consumed{0};
static std::atomic<unsigned> receiverEntries{0},criticalEnters{0},criticalLeaves{0};
static unsigned handoffs=0,guards=0,returns=0;
#ifdef NET2P_FINISH
constexpr U InputCritical=0x807300;
static unsigned teardownMarkers=0;
static unsigned inputDeletes=0;
#endif
static thread_local const Invocation* invocation=nullptr;
static thread_local U callerPC=0;
static thread_local bool borrowedGraphics=false;
static std::map<U,std::unique_ptr<win32::MemMap>> allocations;
constexpr U Connection=0x7a22e8,List=0x800000,Buffer=0x801000,Context=0x802000;
constexpr U BarrierCritical=0x803000,SocketCritical=0x803100,ListCritical=0x803200;
static U socketHandle;
class App:public WinApplication {
public:
 explicit App(const std::vector<x86::reg8>& image):WinApplication("NET2H isolated barrier test",0x400000,{{image.data(),0x400000,U(image.size())}}){}
};

static void retirement(WinApplication& a,const x86::CPU& c){
 assert(a.executionContextHeld(c));borrowedGraphics=false;++retirements;
}
static void criticalEnter(WinApplication* a,x86::CPU& c){
 const U p=a->getMemory<U>(c.esp+4);
 auto* original=static_cast<win32::Mutex*>(a->getMemory<win32::Mutex*>(p));assert(original);
 win32::Wrapper<decltype(&win32::kernel32::EnterCriticalSection),&win32::kernel32::EnterCriticalSection>::stdcall(a,c);
 auto* m=static_cast<win32::Mutex*>(a->getMemory<win32::Mutex*>(p));
 assert(m==original&&m->heldByCurrentThread());++criticalEnters;
}
static void criticalLeave(WinApplication* a,x86::CPU& c){
 const U p=a->getMemory<U>(c.esp+4);auto* m=static_cast<win32::Mutex*>(a->getMemory<win32::Mutex*>(p));
 assert(m&&m->heldByCurrentThread());++criticalLeaves;
 win32::Wrapper<decltype(&win32::kernel32::LeaveCriticalSection),&win32::kernel32::LeaveCriticalSection>::stdcall(a,c);
}
static win32::Mutex* mutex(WinApplication* a,const x86::CPU& c){return a->getMemory<win32::Mutex*>(c.efs+8);}
static win32::Mutex::AdmissionSnapshot metadata(win32::Mutex* m){
 win32::Mutex::AdmissionSnapshot out;
 for(unsigned n=0;n<10000;++n){if(m->tryAdmissionSnapshot(out))return out;(void)m->waitingCount();}
 std::abort();
}

// This predicate exists ONLY in the harness. Its scope is a host-side token
// tied to a verified caller fragment; translated CALL does not store native RA.
static bool policy(WinApplication* a,const x86::CPU& c,U pc){
#ifdef NET2L_CONTINUE
 if(c.terminate)return false;
#endif
#ifdef NET2I_PRODUCTION_ADMISSION
 if(c.ebp<256||!win32::MemMap::containsRange(c.ebp-256,280)){
  assert(!net1::barrierAdmission(a,c,pc));return false;
 }
#endif
#ifndef NET2I_PRODUCTION_ADMISSION
#ifdef NET2P_FINISH
 if(!host)return false;
#endif
 if(!invocation||callerPC!=(host?invocation->hostPC:invocation->clientPC))return false;
 if(pc!=(host?0x4a6ab0u:0x4a6b87u)||!a->executionContextHeld(c))return false;
 if(c.ebp<256||!win32::MemMap::containsRange(c.ebp-256,280))return false;
 if(U(a->getMemory<U>(c.ebp-4))!=invocation->phase)return false;
 if(invocation->phase>=15&&invocation->phase<=24&&
    U(a->getMemory<U>(c.ebp+12))!=invocation->index)return false;
 if(U(a->getMemory<U>(0x55e71c))!=2||U(a->getMemory<U>(0x7a22e0))!=3||
    uint16_t(a->getMemory<uint16_t>(0x7a2276))!=2||
    uint16_t(a->getMemory<uint16_t>(0x7a22dc))!=0||
    (uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0)!=host)return false;
 if(host){
  if(c.esi!=1||uint16_t(a->getMemory<uint16_t>(0x7a22cc))!=0||
     uint16_t(a->getMemory<uint16_t>(0x7a22bc))==invocation->phase)return false;
  const U p=a->getMemory<U>(0x7a21f4);
  if(p>0xffffffd7u||!win32::MemMap::containsRange(p,40)||U(a->getMemory<U>(p+36))==0)return false;
 }else if(uint16_t(a->getMemory<uint16_t>(0x7a229c))==invocation->phase||
           U(a->getMemory<U>(0x7a230c))==0)return false;
 win32::Mutex::AdmissionSnapshot m;
 if(!mutex(a,c)->tryAdmissionSnapshot(m)||m.depth!=1||!m.waiting)return false;
#endif
 const auto before=c;
 uint8_t stack[280];std::memcpy(stack,&a->getMemory<uint8_t>(c.ebp-256),sizeof stack);
 borrowedGraphics=true;
#ifdef NET2I_PRODUCTION_ADMISSION
 const bool admitted=net1::barrierAdmission(a,c,pc);
 if(!admitted){borrowedGraphics=false;return false;}
#else
 a->unlockContext(c);a->lockContext(c);
#endif
 assert(!borrowedGraphics&&a->executionContextHeld(c));
 assert(std::memcmp(&before,&c,sizeof c)==0);
 assert(std::memcmp(stack,&a->getMemory<uint8_t>(c.ebp-256),sizeof stack)==0);
 ++handoffs;return true;
}

static void guardTests(WinApplication* a,x86::CPU& c,U pc){
 // Deliberate negative preconditions, restored before the next native opcode.
 // They never publish an ACK or advance the paired protocol.
 const auto before=c;const U savedCaller=callerPC;
 auto releases=retirements.load();
 auto skip=[&](U at){assert(!policy(a,c,at));assert(retirements==releases);++guards;};
#ifdef NET2L_CONTINUE
 // Neither a numeric phase1 nor the shared wait PC grants production scope.
 for(auto kind:{net1::barriers::CallKind::Startup,net1::barriers::CallKind::Runtime8}){
  c.esp=before.ebp+24;c.eax=20;c.edx=invocation->phase;
  {net1::BarrierCallScope excluded(a,c,savedCaller,kind);c=before;
   assert(!net1::barrierAdmission(a,c,pc)&&retirements==releases);++guards;}
 }
 c.terminate=true;skip(pc);c=before;
#endif
 if(invocation->phase==16||invocation->phase==8){net1::phase1Admission(a,c,pc);net1::hostAck15Admission(a,c,pc);assert(retirements==releases);++guards;}
#if NET2H_BLOCKED_PHASE == 8
 {
  // Real runtime CALL is deliberately NOT on NET-2I's startup allowlist.
  c.esp=before.ebp+24;c.eax=30;c.edx=8;c.ecx=fixtureTarget;
  {net1::BarrierCallScope excluded(a,c,0x4c56c7);c=before;
   assert(!net1::barrierAdmission(a,c,pc)&&retirements==releases);++guards;}
 }
#endif
 skip(0x49e91f);
#ifdef NET2I_PRODUCTION_ADMISSION
 assert(net1::barriers::current);
 auto* outer=net1::barriers::current;
 {net1::BarrierCallScope invalid(a,c,0);skip(pc);}
 assert(net1::barriers::current==outer);
 auto invalidEntry=[&](U site,U timeout,U phase,U index){
  c.esp=before.ebp+24;c.eax=timeout;c.edx=phase;c.ecx=index;
  {net1::BarrierCallScope invalid(a,c,site);c=before;skip(pc);}
  assert(net1::barriers::current==outer);
 };
 invalidEntry(0x49bb07,59,16,1); // valid site, wrong timeout
 invalidEntry(0x49bb07,60,17,2); // out-of-range machine index
 invalidEntry(0x49bb07,60,23,1); // unauthorized phase at that site
 invalidEntry(host?0x49bb83:0x49bb07,60,16,1); // wrong role at valid site
 {
  c.esp=before.ebp+24;c.eax=60;c.edx=1;
  {net1::BarrierCallScope wrongKind(a,c,0x49acb1,net1::barriers::CallKind::Continue);c=before;skip(pc);}
  assert(net1::barriers::current==outer);
 }
 if(blockedPhase==9){
  auto invalidContinue=[&](U site,U timeout,U phase){
   c.esp=before.ebp+24;c.eax=timeout;c.edx=phase;
   {net1::BarrierCallScope invalid(a,c,site,callKind);c=before;skip(pc);}
   assert(net1::barriers::current==outer);
  };
  invalidContinue(savedCaller,19,invocation->phase);
  invalidContinue(savedCaller,20,invocation->phase==9?1:9);
  invalidContinue(host?(invocation->phase==9?0x4c59f0:0x4c5a0c):(invocation->phase==9?0x4c588d:0x4c58af),20,invocation->phase);
  invalidContinue(savedCaller+5,20,invocation->phase);
  invalidContinue(0x4c56c7,30,8);
  invalidContinue(0x49acb1,60,1);
 }
#ifdef NET2P_FINISH
 {
  auto invalidFinish=[&](U site,U timeout,U phase,net1::barriers::CallKind kind){
   c.esp=before.ebp+24;c.eax=timeout;c.edx=phase;
   {net1::BarrierCallScope invalid(a,c,site,kind);c=before;skip(pc);}
   assert(net1::barriers::current==outer);
  };
  for(auto kind:{net1::barriers::CallKind::Startup,net1::barriers::CallKind::Runtime8,net1::barriers::CallKind::Continue})
   invalidFinish(0x4c556e,120,7,kind);
  for(U phase:{1u,8u,9u,34u,35u})invalidFinish(0x4c556e,120,phase,callKind);
  invalidFinish(0x4c556e,119,7,callKind);
  for(U site:{0x4c5573u,0x4c7ed7u,0x4c7f77u,0x4c56c7u})invalidFinish(site,120,7,callKind);
  const uint16_t role=a->getMemory<uint16_t>(0x7a22da);
  a->getMemory<uint16_t>(0x7a22da)=host?0:1;
  invalidFinish(0x4c556e,120,7,callKind);
  a->getMemory<uint16_t>(0x7a22da)=role;
 }
#endif
#ifdef NET3A_EARLY_QUIT
 if(invocation->phase==32){
  const U mode=a->getMemory<U>(0x6fd3b0),input=a->getMemory<U>(0x6fd3a0);
  const uint16_t role=a->getMemory<uint16_t>(0x7a22da);
  auto invalidQuit=[&](U site,U timeout,U phase,U action,U nativeMode,U inputMode,uint16_t nativeRole,net1::barriers::CallKind kind){
   c.esp=before.ebp+24;c.eax=timeout;c.edx=phase;c.esi=action;
   a->getMemory<U>(0x6fd3b0)=nativeMode;a->getMemory<U>(0x6fd3a0)=inputMode;a->getMemory<uint16_t>(0x7a22da)=nativeRole;
   {net1::BarrierCallScope invalid(a,c,site,kind);c=before;skip(pc);}
   a->getMemory<U>(0x6fd3b0)=mode;a->getMemory<U>(0x6fd3a0)=input;a->getMemory<uint16_t>(0x7a22da)=role;
   assert(net1::barriers::current==outer);
  };
  const auto kind=net1::barriers::CallKind::EarlyQuit32;
  invalidQuit(0x4c5911,20,32,4,mode,input,role,kind);
  invalidQuit(0x4c590c,19,32,4,mode,input,role,kind);
  for(U phase:{7u,8u,9u,31u,33u,34u,35u})invalidQuit(0x4c590c,20,phase,4,mode,input,role,kind);
  for(U action:{0u,1u,2u,3u,5u})invalidQuit(0x4c590c,20,32,action,mode,input,role,kind);
  for(U nativeMode:{0u,1u})invalidQuit(0x4c590c,20,32,4,nativeMode,input,role,kind);
  invalidQuit(0x4c590c,20,32,4,mode,2,role,kind);
  invalidQuit(0x4c590c,20,32,4,mode,input,0,kind);
  for(auto wrong:{net1::barriers::CallKind::Startup,net1::barriers::CallKind::Runtime8,net1::barriers::CallKind::Continue,net1::barriers::CallKind::Finish,net1::barriers::CallKind::Summary33})
   invalidQuit(0x4c590c,20,32,4,mode,input,role,wrong);
 }
#endif
#ifdef NET2S_SUMMARY
 if(host){
  auto invalidSummary=[&](U site,U timeout,U phase,net1::barriers::CallKind kind){
   c.esp=before.ebp+24;c.eax=timeout;c.edx=phase;
   {net1::BarrierCallScope invalid(a,c,site,kind);c=before;skip(pc);}
   assert(net1::barriers::current==outer);
  };
  invalidSummary(0x4415d1,40,33,callKind);
  invalidSummary(0x44e4f4,39,33,callKind);
  for(U phase:{7u,8u,9u,34u,35u})invalidSummary(0x44e4f4,40,phase,callKind);
  for(auto kind:{net1::barriers::CallKind::Startup,net1::barriers::CallKind::Runtime8,net1::barriers::CallKind::Continue,net1::barriers::CallKind::Finish})
   invalidSummary(0x44e4f4,40,33,kind);
 }
#endif
 if(blockedPhase==8){
  auto invalidRuntime=[&](U site,U timeout,U phase,U target){
   c.esp=before.ebp+24;c.eax=timeout;c.edx=phase;c.ecx=target;
   {net1::BarrierCallScope invalid(a,c,site,callKind);c=before;skip(pc);}
   assert(net1::barriers::current==outer);
  };
  invalidRuntime(0x4c56c7,29,8,fixtureTarget);
  invalidRuntime(0x4c56c7,30,9,fixtureTarget);
  invalidRuntime(0x4c56c7,30,8,0);
  invalidRuntime(0x4c56cc,30,8,fixtureTarget);
  invalidRuntime(0x49acb1,60,1,fixtureTarget);
 }
 auto unwind=[&]{net1::BarrierCallScope invalid(a,c,0);return;};
 unwind();assert(net1::barriers::current==outer);++guards;
 {auto copy=c;assert(!net1::barrierAdmission(a,copy,pc));++guards;}
 // Same CPU but a different frame must not inherit this call authorization.
 c.ebp+=4;skip(pc);c=before;
#else
 callerPC=0;skip(pc);callerPC=savedCaller;
#endif
 const auto* savedInvocation=invocation;
 std::thread foreign([&]{
  invocation=savedInvocation;callerPC=savedCaller;assert(!a->executionContextHeld(c));
#ifdef NET2I_PRODUCTION_ADMISSION
  auto copy=c;copy.esp=c.ebp+24;copy.eax=nativeTimeout;copy.edx=invocation->phase;copy.ecx=blockedPhase==8?fixtureTarget:invocation->index;
  net1::BarrierCallScope scoped(a,copy,savedCaller,callKind);copy=c;
  assert(!net1::barrierAdmission(a,copy,pc));++guards;
#else
  skip(pc);
#endif
 });foreign.join();
 a->lockContext(c);assert(metadata(mutex(a,c)).depth==2);skip(pc);a->unlockContext(c);releases=retirements.load();
 auto word=[&](U address,uint16_t value){const uint16_t old=a->getMemory<uint16_t>(address);a->getMemory<uint16_t>(address)=value;skip(pc);a->getMemory<uint16_t>(address)=old;};
 word(0x7a22da,host?0:1);word(0x7a22dc,1);
 word(0x7a2276,3);
 word(host?0x7a22bc:0x7a229c,uint16_t(invocation->phase));
 if(host)word(0x7a22cc,1);
 auto dword=[&](U address,U value){const U old=a->getMemory<U>(address);a->getMemory<U>(address)=value;skip(pc);a->getMemory<U>(address)=old;};
 dword(0x55e71c,1);dword(0x7a22e0,4);dword(0x7a230c,0);
 if(host)dword(0x7a21f4,0xfffffff0u);
 if(invocation->phase>=15&&invocation->phase<=24)dword(c.ebp+12,99);
#ifdef NET2I_PRODUCTION_ADMISSION
 if(blockedPhase==8){
  dword(c.ebp+12,fixtureTarget+1);dword(0x7d36c0,0);dword(0x7d36c8,0);
  dword(0x7d36c8,fixtureTarget+1);dword(0x7d36cc,fixtureTarget+1);
  dword(0x7d5714,fixtureTarget-1);dword(0x560108,0);
 }
#endif
 if(host){c.esi=0;skip(pc);c.esi=2;skip(pc);c.esi=before.esi;}
 const U phase=a->getMemory<U>(c.ebp-4);a->getMemory<U>(c.ebp-4)=99;skip(pc);a->getMemory<U>(c.ebp-4)=phase;
 c.ebp=3;skip(pc);c=before;
#ifdef NET2I_PRODUCTION_ADMISSION
 c.efs+=4;skip(pc);c=before;
 c.terminate=true;skip(pc);c=before;
#endif
 assert(std::memcmp(&before,&c,sizeof c)==0&&a->executionContextHeld(c));
}

void observe(WinApplication* a,x86::CPU& c,U pc){
#ifdef NET2P_FINISH
 if(pc==0x4c5573||pc==0x4c559d){
  assert(a->executionContextHeld(c)&&returns==
#ifdef NET3A_EARLY_QUIT
   2
#else
   1
#endif
  );
  if(pc==0x4c5573){
   assert(teardownMarkers++==0&&U(a->getMemory<U>(0x560100))==1);
   assert(static_cast<win32::Mutex*>(a->getMemory<win32::Mutex*>(InputCritical)));
  }else{
   assert(teardownMarkers++==1&&U(a->getMemory<U>(0x560100))==0);
   assert(inputDeletes==1); // DeleteCriticalSection frees the resource, not the guest pointer slot.
   assert(U(a->getMemory<U>(InputCritical+28))==0x46524545);
   assert(U(a->getMemory<U>(0x564a64))==InputCritical);
  }
  net1::postFinishCheckpoint(a,c,pc);
  std::printf("NET2H-TEARDOWN {\"role\":\"%s\",\"pc\":\"0x%x\",\"inputEnabled\":%u}\n",host?"host":"client",pc,U(a->getMemory<U>(0x560100)));return;
 }
#endif
#ifdef NET2I_PRODUCTION_ADMISSION
 net1::barrierCheckpoint(a,c,pc);
 if(pc==0x4a6c40||pc==0x4a6a10||pc==0x4a6b60||pc==0x4a6b13||pc==0x4a6af9||pc==0x4a6ad8||pc==0x4a6bd5||pc==0x4a6bb2)return;
#endif
 if(pc==0x4a6ab0||pc==0x4a6b87){
  static thread_local bool tested=false,stalled=false;
  static thread_local unsigned pending=0,eligibleStart=0;
#ifdef NET2R_FINISH
  static thread_local bool announced=false;
  if(inverse&&!host&&!announced){
   announced=true;assert(pc==0x4a6b87&&callbacks==0);
   assert(a->executionContextHeld(c)&&metadata(mutex(a,c)).depth==1);
   std::puts("NET2R-WAITING client entered original pending7 before HOST send");std::fflush(stdout);
  }
#endif
#if defined(NET2L_CONTINUE) || defined(NET3A_EARLY_QUIT)
  static thread_local U testedPhase=0;
  if(invocation&&testedPhase!=invocation->phase){tested=false;testedPhase=invocation->phase;}
#endif
#ifdef NET3A_EARLY_QUIT
  static thread_local bool waitingSeven=false;
  if(!host&&invocation&&invocation->phase==7&&!waitingSeven){
   assert(callbacks==1&&a->getMemory<uint16_t>(0x7a229c)==0);
   waitingSeven=true;std::puts("NET2H-EARLYWAIT {\"phase\":7,\"callbacks\":1,\"request\":0}");std::fflush(stdout);
  }
#endif
  if(!tested&&invocation&&mutex(a,c)->waitingCount()){
   guardTests(a,c,pc);tested=true;
  }
  if(negative&&!resume
#ifdef NET2P_FINISH
     &&(host
#ifdef NET2R_FINISH
        ||inverse
#endif
       )
#endif
#ifdef NET2L_CONTINUE
     &&(host||invocation->phase==1)
#endif
    ){
   ++pending;
   if(!stalled&&pending>=500&&(pending%256)==0){
    auto s=net1::find(a,socketHandle);assert(s);
    std::lock_guard<std::mutex> lock(net1::transport.mutex);
    const auto m=metadata(mutex(a,c));
    const unsigned prior=
#ifdef NET2L_CONTINUE
      host?0:1;
#else
      0;
#endif
    if(s->received.size()==6&&s->consumedBytes==6*prior&&m.waiting&&m.depth==1){
     if(!eligibleStart)eligibleStart=pending;
     if(pending-eligibleStart<512)return;
     assert(a->getMemory<uint16_t>(host?0x7a22bc:0x7a229c)==0&&callbacks==prior);
#ifdef NET2S_SUMMARY
     assert(host);
     if(!net1::barriers::lookup(0x44e4f4)){
      assert(!policy(a,c,pc));
      std::printf("NET2S-POLICY missingScope=1 clock=%u callbacks=%u\n",U(a->getMemory<U>(0x79c1a4)),callbacks.load());
     }
#endif
#ifdef NET3A_EARLY_QUIT
     assert(host&&invocation->phase==32);
     if(!net1::barriers::lookup(0x4c590c)){
      assert(!policy(a,c,pc));
      std::printf("NET3A-POLICY missingScope=1 clock=%u callbacks=%u\n",U(a->getMemory<U>(0x79c1a4)),callbacks.load());
     }
#endif
#ifdef NET2R_FINISH
     if(inverse&&!host){
      // Measure the actual old production predicate before any controller rescue.
      // With NET-2P it must reject CLIENT; after NET-2R the controller still
      // holds the test opportunity until this identical retained state is seen.
      const bool oldHostOnly=net1::barriers::rules[17].role==1;
      if(oldHostOnly)assert(!policy(a,c,pc));
      std::printf("NET2R-POLICY oldHostOnly=%d clock=%u request=%u callbacks=%u\n",oldHostOnly,U(a->getMemory<U>(0x79c1a4)),unsigned(a->getMemory<uint16_t>(0x7a229c)),callbacks.load());
     }
#endif
#if !defined(NET2L_CONTINUE) && !defined(NET2P_FINISH)
     assert(s->recvCalls==0);
     if(!host)assert(receiverEntries==0&&s->readChecks==0);
#endif
     std::printf("NET2H-BLOCKED {\"role\":\"%s\",\"pc\":\"0x%x\",\"phase\":%u,\"queued\":6,\"consumed\":%u,\"readChecks\":%llu,\"recvCalls\":%llu,\"receiverEntries\":%u,\"pendingPolls\":%u,\"pendingWithBytes\":%u,\"depth\":1,\"waiting\":%u}\n",host?"host":"client",pc,invocation->phase,6*prior,s->readChecks,s->recvCalls,receiverEntries.load(),pending,pending-eligibleStart,m.waiting);
     std::fflush(stdout);stalled=true;
    }
   }
   return;
  }
  (void)policy(a,c,pc);return;
 }
 U phase=0;
 if(pc==0x4a6440){
#ifdef NET2I_PRODUCTION_ADMISSION
  assert(net1::barriers::current==nullptr); // receiver cannot inherit sender's scope
#endif
  assert(uint8_t(a->getMemory<uint8_t>(c.edx))==4);
  phase=a->getMemory<uint16_t>(c.edx+2);++callbacks;
 }else if(pc==0x4a6c8b)phase=a->getMemory<uint16_t>(0x7a22bc);
 else if(pc==0x4a6ccd)phase=a->getMemory<uint16_t>(0x7a229c);
 else {
  phase=a->getMemory<U>(c.ebp-4);
  if(pc==0x4a6b67)assert(a->getMemory<uint16_t>(0x7a22bc)==0);
  if(pc==0x4a6c19)assert(a->getMemory<uint16_t>(0x7a229c)==0);
  if(pc==0x4a6c38)++returns;
 }
 std::printf("NET2H-NATIVE {\"role\":\"%s\",\"pc\":\"0x%x\",\"phase\":%u,\"callback\":%u}\n",host?"host":"client",pc,phase,callbacks.load());
}

void boundary(WinApplication* a,x86::CPU& c,U address){
 // Explicit, functioning test allocator: no native heap/bootstrap is claimed.
 if(address==0x4e1620){
  assert(a->executionContextHeld(c)&&c.edx>0&&c.edx<=4096);
  auto p=std::make_unique<win32::MemMap>(c.edx);const U base=p->getBlockStart();
  assert(!allocations.count(base));allocations.emplace(base,std::move(p));c.eax=base;c.esp+=4;return;
 }
 if(address==0x4e1890){assert(allocations.erase(c.eax)==1);c.eax=0;c.esp+=4;return;}
 std::fprintf(stderr,"NET2H-UNAVAILABLE native=0x%x eip=0x%x eax=0x%x edx=0x%x\n",address,U(c.ip),U(c.eax),U(c.edx));std::abort();
}

static U call(WinApplication* a,x86::CPU& c,unsigned index,std::initializer_list<U> args){
 const auto before=c;U p=c.esp-128;c.esp=p;
 unsigned n=0;for(U x:args)a->getMemory<U>(p+4+4*n++)=x;
 a->dynamic_call(0x400a83+index,c);const U result=c.eax;
 assert(c.esp==p+4+4*args.size());c=before;return result;
}
static void receiver(WinApplication* a,x86::CPU& c){
 assert(win32::Thread::currentThreadId()!=1);
 ++receiverEntries;
 std::printf("NET2H-THREAD {\"role\":\"%s\",\"kind\":\"receiver\",\"guestThread\":%u,\"hostThread\":%llu,\"fs\":%u}\n",host?"host":"client",win32::Thread::currentThreadId(),SDL_GetCurrentThreadID(),U(c.efs));
 for(unsigned i=0;i<messageCount;++i){
  a->getMemory<U>(0x804000)=1;a->getMemory<U>(0x804004)=socketHandle;
  assert(call(a,c,10,{0,0x804000,0,0,0})==1);
  const U sp=c.esp;c.eax=Context;c.edx=Connection;c.esp-=4;
  Methods::sub_4f6640(a,c);assert(c.esp==sp&&c.eax==0);
  ++consumed;
#ifdef NET3A_EARLY_QUIT
  if(i==0)SDL_SignalSemaphore(firstMessage);
#endif
 }
 SDL_SignalSemaphore(receiverDone);
}

static void exercise(WinApplication* a,x86::CPU& c){
 std::printf("NET2H-THREAD {\"role\":\"%s\",\"kind\":\"main\",\"guestThread\":%u,\"hostThread\":%llu,\"fs\":%u}\n",host?"host":"client",win32::Thread::currentThreadId(),SDL_GetCurrentThreadID(),U(c.efs));
 for(unsigned i=0;i<25;++i)a->registerMethod(0x400a83+i,{"uninstalled NET2H import",[](WinApplication*,x86::CPU&){std::abort();}});
 a->registerMethod(0x400ab5,{"unused original metrics",[](WinApplication*,x86::CPU&){std::abort();}});
 net1::install(*a);net1::transport.wire=wireOutput;installIat(a);
 a->registerMethod(0x400a14,{"real critical enter",criticalEnter});
 a->registerMethod(0x400a48,{"real critical leave",criticalLeave});
 a->getMemory<U>(0x5344b8)=0x400a14;a->getMemory<U>(0x534588)=0x400a48;
#ifdef NET2P_FINISH
 a->registerMethod(0x600003,{"original input critical delete",[](WinApplication* app,x86::CPU& cpu){
  assert(app->getMemory<U>(cpu.esp+4)==InputCritical);
  assert(U(app->getMemory<U>(0x560100))==0);
  auto* m=static_cast<win32::Mutex*>(app->getMemory<win32::Mutex*>(InputCritical));
  assert(m&&!m->heldByCurrentThread());
  const U resource=m->getResourceIndex();assert(app->getResource(resource)==m);
  win32::Wrapper<decltype(&win32::kernel32::DeleteCriticalSection),&win32::kernel32::DeleteCriticalSection>::stdcall(app,cpu);
  assert(app->getResource(resource)==nullptr);
  ++inputDeletes;
 }});
 a->getMemory<U>(0x5344ac)=0x600003;
 win32::kernel32::InitializeCriticalSection(a,c,&a->getMemory<win32::Mutex*>(InputCritical));
 a->getMemory<U>(0x7d36d8)=InputCritical;a->getMemory<U>(0x560100)=1;
 a->getMemory<U>(0x7d36b4)=0; // Original no-replay cleanup branch.
#endif
 a->registerMethod(0x4a6440,{"original EA dispatcher",Methods::sub_4a6440});
 a->registerMethod(0x4a6c40,{"original EA type4",Methods::sub_4a6c40});
 a->registerMethod(0x4f7030,{"original native TCP framing/send",Methods::sub_4f7030});
 for(U p:{BarrierCritical,SocketCritical,ListCritical}){
  // The direct C++ API takes a HOST pointer. Guest numeric pointers are
  // translated only by Wrapper/Unpacker at the stdcall boundary.
  win32::kernel32::InitializeCriticalSection(a,c,&a->getMemory<win32::Mutex*>(p));
  assert(static_cast<win32::Mutex*>(a->getMemory<win32::Mutex*>(p))!=nullptr);
 }
 for(U left:{BarrierCritical,SocketCritical,ListCritical})for(U right:{BarrierCritical,SocketCritical,ListCritical})
  if(left!=right)assert(static_cast<win32::Mutex*>(a->getMemory<win32::Mutex*>(left))!=static_cast<win32::Mutex*>(a->getMemory<win32::Mutex*>(right)));
 a->getMemory<U>(0x55ecb8)=BarrierCritical;a->getMemory<U>(0x564480)=SocketCritical;
#if defined(NET2L_CONTINUE) || defined(NET3A_EARLY_QUIT)
 // Real native reset functions run on explicitly empty valid lists. Nonempty
 // callbacks/heap paths remain fatal boundaries, not successful doubles.
 a->getMemory<U>(0x554f04)=0x807000;a->getMemory<U>(0x807008)=0;
 a->getMemory<U>(0x5537a0)=0x807100;a->getMemory<U>(0x807100)=ListCritical;
 a->getMemory<U>(0x807104)=0;
 a->getMemory<U>(0x56010c)=1;a->getMemory<U>(0x7d36c4)=1;
#endif
#ifdef NET3A_EARLY_QUIT
 win32::kernel32::InitializeCriticalSection(a,c,&a->getMemory<win32::Mutex*>(0x803300));
 a->getMemory<U>(0x7f7478)=0x803300;
 a->getMemory<U>(0x7f7474)=a->getMemory<U>(0x7f747c)=0; // Valid empty native key queue.
 a->getMemory<U>(0x6fd3b0)=4;a->getMemory<U>(0x6fd3a0)=0;a->getMemory<U>(0x6fd514)=2;
 a->getMemory<U>(0x7d36c4)=0;
 a->getMemory<U>(0x5efda4)=2;
 for(unsigned i=0;i<2;++i){a->getMemory<U>(0x5efa48+i*4)=0x809000+i*0x1000;a->getMemory<U>(0x8092c4+i*0x1000)=3+i;}
#endif
 a->getMemory<U>(List+24)=ListCritical; // initialized empty native event list
 socketHandle=call(a,c,23,{2,1,6});assert(socketHandle!=0xffffffffu);
 a->getMemory<uint16_t>(0x805000)=2;
 a->getMemory<uint8_t>(0x805002)=9803>>8;a->getMemory<uint8_t>(0x805003)=9803&255;
 a->getMemory<U>(0x805004)=host?0:0x0100000a;
 if(host){
  assert(call(a,c,16,{socketHandle,0x805000,16})==0);
  const U result=call(a,c,5,{socketHandle,2});
  if(result!=0){std::fprintf(stderr,"NET2H listen failed result=0x%x error=%u\n",result,call(a,c,14,{}));}
  assert(result==0);
  const U listener=socketHandle;socketHandle=call(a,c,8,{listener,0,0});assert(socketHandle!=0xffffffffu);
  assert(call(a,c,22,{listener})==0);
 }else assert(call(a,c,7,{socketHandle,0x805000,16})==0);
 // Declared established-session fixture; NOT a replay of game Start/lobby.
 a->getMemory<U>(Connection+4)=0x566e8c; // actual PE TCP method table
 a->getMemory<U>(Connection+16)=Buffer;a->getMemory<uint16_t>(Buffer+4)=1022;
 a->getMemory<U>(Connection+36)=1;a->getMemory<U>(Connection+48)=List;
 a->getMemory<U>(Connection+72)=socketHandle;
 const U stack=c.esp;c.eax=Connection;c.esp-=4;Methods::sub_4a6410(a,c);assert(c.esp==stack);
 a->getMemory<uint16_t>(0x7a22da)=host?1:0;
 a->getMemory<uint16_t>(0x7a2276)=2;a->getMemory<uint16_t>(0x7a2278)=host?0:1;
 a->getMemory<U>(0x7a21f4)=Connection;
 a->getMemory<U>(0x7a22e0)=3;a->getMemory<U>(0x7a22e4)=1;a->getMemory<U>(0x55e71c)=2;
 coordinationFixture(a);
#ifdef NET2S_SUMMARY
 a->getMemory<U>(0x6fd3b0)=4; // Declared established original multiplayer mode.
#endif
 // Isolated native early-cancellation case, before any paired barrier traffic.
 a->getMemory<uint16_t>(0x7a22dc)=1;c.eax=nativeTimeout;c.edx=blockedPhase;c.esp-=4;
 const auto callbacksBefore=callbacks.load();Methods::sub_4a6a10(a,c);
 assert(c.esp==stack&&a->getMemory<uint16_t>(0x7a22dc)==1&&callbacks==callbacksBefore);
 a->getMemory<uint16_t>(0x7a22dc)=0;returns=0;
 {
  // Independent no-contender predicate fixture, not a native ACK publication.
  const auto before=c;invocation=nullptr;
  for(const auto& item:sequence)if(item.phase==blockedPhase){invocation=&item;break;}
  assert(invocation);callerPC=host?invocation->hostPC:invocation->clientPC;
  c.ebp=0x806000;c.esi=1;a->getMemory<U>(c.ebp-4)=blockedPhase;a->getMemory<U>(c.ebp+12)=invocation->index;
  assert(metadata(mutex(a,c)).waiting==0);const auto n=retirements.load();
#ifdef NET2I_PRODUCTION_ADMISSION
  const auto inside=c;c.esp=c.ebp+24;c.eax=nativeTimeout;c.edx=blockedPhase;c.ecx=invocation->index;
#ifdef NET3A_EARLY_QUIT
  c.esi=4;
#endif
  net1::BarrierCallScope scoped(a,c,callerPC,callKind);c=inside;
#endif
  assert(!policy(a,c,host?0x4a6ab0:0x4a6b87)&&retirements==n);++guards;
  c=before;invocation=nullptr;callerPC=0;
 }
#ifdef NET2I_PRODUCTION_ADMISSION
 if((blockedPhase!=7||host
#ifdef NET2R_FINISH
    ||net1::barriers::rules[17].role==-1
#endif
   )&&(blockedPhase!=33||(host&&net1::barriers::lookup(0x44e4f4)))&&
      (blockedPhase!=32||(host&&net1::barriers::lookup(0x4c590c))))
 {
  // Real contender changes cancellation during admission, not a fabricated ACK.
  // This component fixture precedes all paired EA traffic.
  const auto before=c;
  c.ebp=0x806000;c.esi=1;a->getMemory<U>(c.ebp-4)=blockedPhase;a->getMemory<U>(c.ebp+12)=blockedPhase==8?fixtureTarget:1;
  const auto inside=c;c.esp=c.ebp+24;c.eax=nativeTimeout;c.edx=blockedPhase;c.ecx=blockedPhase==8?fixtureTarget:blockedPhase==9?0:1;
#ifdef NET3A_EARLY_QUIT
  c.esi=4;
#endif
  {
   net1::BarrierCallScope scoped(a,c,primarySite(),callKind);c=inside;
   while(SDL_TryWaitSemaphore(queued)){}
   a->registerMethod(0x600002,{"NET2I cancellation contender",[](WinApplication* app,x86::CPU& cpu){
    assert(app->executionContextHeld(cpu));app->getMemory<uint16_t>(0x7a22dc)=1;
   }});
   auto canceller=std::make_unique<win32::Thread>(a,0x600002,0,0);
   assert(SDL_WaitSemaphoreTimeout(queued,5000));
   assert(policy(a,c,host?0x4a6ab0:0x4a6b87));
   assert(a->getMemory<uint16_t>(0x7a22dc)==1&&std::memcmp(&c,&inside,sizeof c)==0);++guards;
   a->unlockContext(c);canceller.reset();a->lockContext(c);
  }
  assert(net1::barriers::current==nullptr);
  a->getMemory<uint16_t>(0x7a22dc)=0;c=before;
 }
#endif
 const unsigned handoffsBeforePair=handoffs;
 std::printf("NET2H-READY {\"role\":\"%s\",\"socket\":%u,\"temporaryMEMFS\":true}\n",host?"host":"client",socketHandle);std::fflush(stdout);
 a->unlockContext(c);
 {std::unique_lock<std::mutex> l(controlMutex);controlChanged.wait(l,[]{return go.load();});}
 a->lockContext(c);
 while(SDL_TryWaitSemaphore(queued)){}
 a->registerMethod(0x600001,{"NET2H receiver",receiver});
 auto worker=std::make_unique<win32::Thread>(a,0x600001,0,0);
 assert(SDL_WaitSemaphoreTimeout(queued,5000));
 assert(metadata(mutex(a,c)).waiting>0);
#if defined(NET2P_FINISH) || defined(NET2S_SUMMARY)
 if(!host
#ifdef NET2R_FINISH
    &&!inverse
#endif
   ){
  // Explicit event synchronization: original request callback runs before
  // CLIENT enters teardown, matching Safari. No guest request/ACK is injected.
  a->unlockContext(c);
#ifdef NET3A_EARLY_QUIT
  assert(SDL_WaitSemaphoreTimeout(firstMessage,5000));
#else
  assert(SDL_WaitSemaphoreTimeout(receiverDone,5000));SDL_SignalSemaphore(receiverDone);
#endif
  a->lockContext(c);
  assert(callbacks==1&&a->getMemory<uint16_t>(0x7a229c)==blockedPhase);
 }
#endif
 unsigned ordinal=0;
 for(const auto& item:sequence){
  if(negative&&item.phase!=blockedPhase
#if defined(NET2L_CONTINUE) || defined(NET3A_EARLY_QUIT)
     &&false
#endif
    )continue;
  invocation=&item;callerPC=host?item.hostPC:item.clientPC;
  c.ecx=item.index;c.esi=0;c.ebx=1;
  // No-contender guard was covered separately before worker startup;
  // full-function preservation checks concern the native callee-saved ABI.
  const auto before=c;
  (host?item.host:item.client)(a,c);
#ifdef NET2I_PRODUCTION_ADMISSION
  assert(net1::barriers::current==nullptr);
  assert(!net1::barrierAdmission(a,c,host?0x4a6ab0:0x4a6b87));
#endif
  assert(c.esp==before.esp&&c.ebp==before.ebp&&c.edi==before.edi&&c.esi==before.esi&&c.ecx==before.ecx&&c.ebx==before.ebx);
  assert(a->getMemory<uint16_t>(0x7a22dc)==0);
  assert(a->getMemory<uint16_t>(host?0x7a22bc:0x7a229c)==0);
#ifdef NET3A_EARLY_QUIT
  if(item.phase==32){
   assert(c.eax==4&&a->getMemory<U>(0x8092c4)==1&&a->getMemory<U>(0x80a2c4)==1);
   std::printf("NET2H-QUITCONTROL {\"role\":\"%s\",\"action\":4,\"nativeCarsReset\":2}\n",host?"host":"client");
  }
#endif
#ifdef NET2L_CONTINUE
  if(item.phase==1){assert(c.ecx==0); // EDX is a volatile native result register.
   assert(a->getMemory<U>(0x56010c)==0);
   if(host)assert(a->getMemory<U>(0x7d36c4)==0);
  }
#endif
  std::printf("NET2H-COMPLETE {\"role\":\"%s\",\"ordinal\":%u,\"phase\":%u,\"caller\":\"0x%x\",\"scope\":\"original caller fragment and whole barrier\"}\n",host?"host":"client",ordinal++,item.phase,callerPC);
 }
 invocation=nullptr;callerPC=0;
 a->unlockContext(c);assert(SDL_WaitSemaphoreTimeout(receiverDone,5000));worker.reset();a->lockContext(c);
 assert(consumed==messageCount&&callbacks==messageCount&&returns==messageCount&&allocations.empty());
 assert(criticalEnters==criticalLeaves);
#ifdef NET2P_FINISH
 assert(teardownMarkers==2);
 if(!host
#ifdef NET3A_EARLY_QUIT
    &&false
#endif
   ){
#ifdef NET2R_FINISH
  assert(inverse?handoffs>handoffsBeforePair:handoffs==handoffsBeforePair);
#else
  assert(handoffs==0); // Historical HOST-only NET-2P component.
#endif
 }
#endif
 {
  std::lock_guard<std::mutex> l(net1::transport.mutex);
  for(const auto& pair:net1::transport.streams){const auto& s=*pair.second;
   if(s.state!=net1::Established)continue;
   assert(s.received.empty()&&s.rxBytes==6*messageCount&&s.consumedBytes==s.rxBytes&&s.txBytes==6*messageCount);
   std::printf("NET2H-TRANSPORT {\"role\":\"%s\",\"tx\":%llu,\"rx\":%llu,\"consumed\":%llu,\"queued\":0}\n",host?"host":"client",s.txBytes,s.rxBytes,s.consumedBytes);
  }
 }
 std::printf("NET2H-DRAINED {\"role\":\"%s\"}\n",host?"host":"client");std::fflush(stdout);
 // Paired test teardown, after both original native barriers have returned.
 a->unlockContext(c);{std::unique_lock<std::mutex> l(controlMutex);controlChanged.wait(l,[]{return cleanup.load();});}a->lockContext(c);
 assert(call(a,c,22,{socketHandle})==0);
 for(U p:{BarrierCritical,SocketCritical,ListCritical})win32::kernel32::DeleteCriticalSection(a,c,&a->getMemory<win32::Mutex*>(p));
#ifdef NET3A_EARLY_QUIT
 win32::kernel32::DeleteCriticalSection(a,c,&a->getMemory<win32::Mutex*>(0x803300));
#endif
#ifdef NET2I_PRODUCTION_ADMISSION
 assert(net1::barriers::calls==net1::barriers::exits&&net1::barriers::handoffs==handoffs);
 uint64_t callbackTotal=0;for(const auto& count:net1::barriers::callbacks)callbackTotal+=count.load();
 assert(callbackTotal==callbacks);
#ifdef NET2L_CONTINUE
 assert(net1::barriers::continueReturns[0]==1&&net1::barriers::continueReturns[1]==1);
#endif
 std::printf("NET2I-POLICY %s\n",net1::barriers::snapshot());
#endif
 std::printf("NET2H-PASS {\"role\":\"%s\",\"barriers\":%u,\"callbacks\":%u,\"handoffs\":%u,\"pairHandoffs\":%u,\"guards\":%u,\"retirements\":%u,\"nativeClockUnchanged\":%s,\"nativeHeap\":false,\"graphicsContext\":false}\n",host?"host":"client",ordinal,callbacks.load(),handoffs,handoffs-handoffsBeforePair,guards,retirements.load(),U(a->getMemory<U>(0x79c1a4))==0?"true":"false");
}
} // namespace net2h

extern "C" {
EMSCRIPTEN_KEEPALIVE void net2h_init(){
 net1::transport.wire=net2h::wireOutput;
}
EMSCRIPTEN_KEEPALIVE void net2h_receive(const uint8_t* p,unsigned size){
 net1::Message m;assert(net1::Message::decode(p,size,m));net1::transport.receive(m);
}
EMSCRIPTEN_KEEPALIVE const uint8_t* net2h_take(){
 static std::vector<uint8_t> result;
 std::lock_guard<std::mutex> l(net2h::wireMutex);if(net2h::outgoing.empty())return nullptr;
 auto data=std::move(net2h::outgoing.front());net2h::outgoing.pop_front();result.resize(data.size()+4);
 const uint32_t size=data.size();std::memcpy(result.data(),&size,4);std::memcpy(result.data()+4,data.data(),size);return result.data();
}
EMSCRIPTEN_KEEPALIVE void net2h_control(unsigned command){
 {std::lock_guard<std::mutex> l(net2h::controlMutex);if(command==1)net2h::go=true;else if(command==2)net2h::resume=true;else if(command==3)net2h::cleanup=true;else std::abort();}
 net2h::controlChanged.notify_all();
}
}

int main(int argc,char** argv){
 assert(argc==3);net2h::host=std::strcmp(argv[1],"host")==0;net2h::negative=std::strncmp(argv[2],"retention",9)==0;
#ifdef NET2R_FINISH
 net2h::inverse=std::strcmp(argv[2],"inverse7")==0;
 net2h::negative=net2h::negative||net2h::inverse;
#endif
 assert(net2h::host||std::strcmp(argv[1],"client")==0);
 net2h::messageCount=
#if defined(NET2L_CONTINUE) || defined(NET3A_EARLY_QUIT)
 std::size(net2h::sequence);
#else
 net2h::negative?1:std::size(net2h::sequence);
#endif
 assert(SDL_Init(SDL_INIT_EVENTS));net2h::queued=SDL_CreateSemaphore(0);net2h::receiverDone=SDL_CreateSemaphore(0);
#ifdef NET3A_EARLY_QUIT
 net2h::firstMessage=SDL_CreateSemaphore(0);
#endif
 {
  auto* m=SDL_CreateMutex();assert(m);SDL_LockMutex(m);
  bool foreignAcquired=false;
  std::thread t([&]{foreignAcquired=SDL_TryLockMutex(m);if(foreignAcquired)SDL_UnlockMutex(m);});t.join();
  std::printf("NET2H-SDL-MUTEX foreignTry=%d\n",foreignAcquired);
  assert(!foreignAcquired);SDL_UnlockMutex(m);SDL_DestroyMutex(m);
 }
 std::ifstream in("/guest-image.bin",std::ios::binary);assert(in.good());
 std::vector<x86::reg8> image((std::istreambuf_iterator<char>(in)),{});assert(image.size()>=0x500000);
 {
  net2h::App a(image);
  a.enableFairExecutionAdmission(net2h::queued);a.setExecutionRelease(net2h::retirement);
  a.registerMethod(0x600000,{"NET2H fixture entry",net2h::exercise});x86::CPU c{};a.runThread(c,0x600000);
 }
 SDL_DestroySemaphore(net2h::queued);SDL_DestroySemaphore(net2h::receiverDone);SDL_Quit();
}
