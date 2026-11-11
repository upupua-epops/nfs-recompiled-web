#ifdef NDEBUG
#undef NDEBUG
#endif
#include <lib/winapp.h>
#include <lib/mutex.h>
#include <winapi/kernel32.h>
#include <winapi/wrapper.h>
#include <SDL3/SDL.h>
#include <cassert>
#include <atomic>
#include <cstring>
#include <thread>
#include "../experiments/net1/guest.h"
#include "../experiments/net1/stream.h"
#include <net1_address_fixture.h>
#include <net2b_transition_fixture.h>
namespace net1::fixture {void ready();Message take();void event(const Message&);}
extern "C" const char* nfs_net2b_transition_snapshot();
namespace net1_address_original {void observe(win32::WinApplication*,x86::CPU&,uint32_t){std::abort();}}
namespace net1_address_corrected {void observe(win32::WinApplication*,x86::CPU&,uint32_t){std::abort();}}
static SDL_Semaphore* queued;
static std::atomic<bool> consumed{false},entered{false};
static SDL_ThreadID mainHost;
static unsigned mainReleases=0;
static bool hostCase=false;
static uint16_t incomingPhase=1;
static void retirement(win32::WinApplication& a,const x86::CPU& c){
 assert(a.executionContextHeld(c));
 if(SDL_GetCurrentThreadID()==mainHost)++mainReleases;
}
static win32::Mutex::AdmissionSnapshot metadata(win32::Mutex* vm){
 win32::Mutex::AdmissionSnapshot out;
 // The queue semaphore is posted while the worker still holds metadata.
 // A try-snapshot may legitimately fail at that instant. Synchronize with
 // that short metadata critical section, never release/acquire the guest VM.
 for(unsigned i=0;i<10000;++i){
  if(vm->tryAdmissionSnapshot(out))return out;
  (void)vm->waitingCount();
 }
 std::abort();
}
class App:public win32::WinApplication {public:App():WinApplication("NET-2B mechanism",0x400000,{{nullptr,0x400000,0x500000}}){}};
static void missing(win32::WinApplication*,x86::CPU&){std::abort();}
static void reader(win32::WinApplication* a,x86::CPU& c){
 const uint32_t h=a->getMemory<uint32_t>(c.esp+4);c.esp=0x488000;
 auto call=[&](unsigned index,std::initializer_list<uint32_t> args){c.esp=0x488000;unsigned i=0;for(auto v:args)a->getMemory<uint32_t>(c.esp+4+4*i++)=v;a->dynamic_call(0x400a83+index,c);return uint32_t(c.eax);};
 a->getMemory<uint32_t>(0x484000)=1;a->getMemory<uint32_t>(0x484004)=h;
 a->getMemory<uint32_t>(0x484100)=a->getMemory<uint32_t>(0x484104)=0;
 assert(call(10,{0,0x484000,0,0,0x484100})==1);
 assert(call(12,{h,0x485000,6,0})==6);assert(net1::fixture::take().a==6);
 c.esp=0x488000;c.edx=0x485002;c.eax=0x7a22e8;entered=true;
 const uint16_t cancelled=a->getMemory<uint16_t>(0x7a22dc);
 const auto phaseWord=hostCase?0x7a22bc:0x7a229c;
 const uint16_t previousPhase=a->getMemory<uint16_t>(phaseWord);
 net1_address_corrected::Methods::sub_4a6440(a,c);
 // Original 4a6451 skips dispatch when native cancellation is already set.
 if(cancelled)assert(a->getMemory<uint16_t>(0x7a22dc)==cancelled&&a->getMemory<uint16_t>(phaseWord)==previousPhase);
 else if(incomingPhase==12)assert(a->getMemory<uint16_t>(0x7a22dc)==1);
 else assert(a->getMemory<uint16_t>(phaseWord)==incomingPhase);
 consumed=true;
}
static void exercise(win32::WinApplication* a,x86::CPU& c){
 for(unsigned i=0;i<25;++i)a->registerMethod(0x400a83+i,{"fixture",missing});
 a->registerMethod(0x400ab5,{"unused metrics",missing});net1::install(*a);net1::fixture::ready();net1_address_corrected::installIat(a);
 a->getMemory<uint32_t>(0x55eccc)=0x4a6c40;
 a->registerMethod(0x4a6c40,{"actual original type4",net2b_fixture::Methods::sub_4a6c40});
 a->getMemory<uint32_t>(0x5344b8)=0x400a14;a->getMemory<uint32_t>(0x534588)=0x400a48;
 a->registerMethod(0x400a14,{"real critical enter",&win32::Wrapper<decltype(&win32::kernel32::EnterCriticalSection),&win32::kernel32::EnterCriticalSection>::stdcall});
 a->registerMethod(0x400a48,{"real critical leave",&win32::Wrapper<decltype(&win32::kernel32::LeaveCriticalSection),&win32::kernel32::LeaveCriticalSection>::stdcall});
 a->getMemory<uint32_t>(0x55ecb8)=0x470000;
 win32::kernel32::InitializeCriticalSection(a,c,win32::LPCRITICAL_SECTION(0x470000));
 auto call=[&](unsigned index,std::initializer_list<uint32_t> args){c.esp=0x480000;unsigned i=0;for(auto v:args)a->getMemory<uint32_t>(c.esp+4+4*i++)=v;a->dynamic_call(0x400a83+index,c);return uint32_t(c.eax);};
 mainHost=SDL_GetCurrentThreadID();a->setExecutionRelease(retirement);
 auto* vm=static_cast<win32::Mutex*>(a->getMemory<win32::Mutex*>(c.efs+8));
 a->registerMethod(0x600001,{"controlled native receive",reader});
 // No arbitrary delay: queued semaphore fires from real FIFO contention.
 for(unsigned test=0;test<12;++test){
 hostCase=test==1||test==3||test==6||test==8||test==9||test==10;
 const uint16_t expectedPhase=test==11?16:test>=6?15:1;
 incomingPhase=test==5?12:expectedPhase;consumed=false;entered=false;
 const auto h=call(23,{2,1,6});a->getMemory<uint32_t>(0x482000)=1;assert(call(4,{h,0x8004667e,0x482000})==0);
 a->getMemory<uint16_t>(0x482100)=2;a->getMemory<uint8_t>(0x482102)=9803>>8;a->getMemory<uint8_t>(0x482103)=9803&255;a->getMemory<uint32_t>(0x482104)=0x0100000a;
 assert(call(7,{h,0x482100,16})==0xffffffffu);const auto req=net1::fixture::take();
 net1::fixture::event({net1::Connected,req.id,uint32_t(req.bytes[0]|uint16_t(req.bytes[1])<<8),0,{}});
 // Controlled test transport, never a packet injected into a real game.
 // Phases 15/16 replay logged native payloads 04fb0f00 / 04fb1000 with the original
 // length prefix. No alternate protocol or synthetic ACK publication.
 net1::fixture::event({net1::Data,req.id,0,0,{0,4,4,uint8_t(expectedPhase>=15?0xfb:0xf9),uint8_t(incomingPhase),0}});
 a->getMemory<uint16_t>(0x7a22da)=hostCase?1:0;
 a->getMemory<uint16_t>(0x7a229c)=a->getMemory<uint16_t>(0x7a22dc)=0;
 a->getMemory<uint16_t>(0x7a22bc)=a->getMemory<uint16_t>(0x7a22cc)=0;
 a->getMemory<uint32_t>(0x55e71c)=2;a->getMemory<uint32_t>(0x7a22e0)=3;
 a->getMemory<uint16_t>(0x7a2276)=2;a->getMemory<uint16_t>(0x7a2278)=hostCase?0:1;
 a->getMemory<uint32_t>(0x7a21f4)=0x7a22e8;
 a->getMemory<uint32_t>(0x7a230c)=1;a->getMemory<uint32_t>(0x56466c)=a->getMemory<uint32_t>(0x564674)=a->getMemory<uint32_t>(0x79c1a0)=0;
 a->getMemory<uint32_t>(0x79c1a4)=0;
 c.esp=0x480000;c.ebp=0x481000;c.edi=7680;c.esi=1;a->getMemory<uint32_t>(c.ebp-4)=expectedPhase;
 const uint32_t pc=hostCase?0x4a6ab0:0x4a6b87;
 unsigned char cpuBytes[sizeof c],stateBytes[256];std::memcpy(cpuBytes,&c,sizeof c);std::memcpy(stateBytes,&a->getMemory<uint8_t>(0x7a2200),256);
 net1::transitionCheckpoint(a,c,0x4a6a10);
 assert(std::memcmp(cpuBytes,&c,sizeof c)==0&&std::memcmp(stateBytes,&a->getMemory<uint8_t>(0x7a2200),256)==0);
 if(test==0){
  win32::Mutex legacy("isolated legacy diagnostic");legacy.lock();std::thread inspect([&]{win32::Mutex::AdmissionSnapshot untouched;untouched.waiting=99;assert(!legacy.tryAdmissionSnapshot(untouched)&&untouched.waiting==99);});inspect.join();legacy.unlock();
 }
 while(SDL_TryWaitSemaphore(queued)){}
 std::thread worker([&]{x86::CPU peer{};a->runThread(peer,0x600001,h);});assert(SDL_WaitSemaphoreTimeout(queued,5000));
 auto meta=metadata(vm);
 assert(meta.waiting>=1&&meta.ownerHost==mainHost&&meta.depth==1);
 net1::transitionCheckpoint(a,c,pc);
 if(test==11){
  // NET-2F diagnostic only: exact captured host request 16 delivered to a
  // client with a genuinely queued receiver. Neither existing policy applies.
  unsigned char stack[512];std::memcpy(stack,&a->getMemory<uint8_t>(0x47ff00),512);
  const auto releases=mainReleases;net1::phase1Admission(a,c,pc);net1::hostAck15Admission(a,c,pc);
  assert(mainReleases==releases&&std::memcmp(cpuBytes,&c,sizeof c)==0&&std::memcmp(stack,&a->getMemory<uint8_t>(0x47ff00),512)==0);
  for(unsigned i=0;i<500;++i)assert(net2b_fixture::Methods::clientPollAck15(a,c)==net2b_fixture::Poll::Pending);
  assert(!entered&&!consumed&&a->getMemory<uint16_t>(0x7a229c)==0);
  std::printf("NET2F-BEFORE-SNAPSHOT:%s\n",nfs_net2b_transition_snapshot());
  std::puts("NET2F-RETENTION-PASS: client expected16, six logged request bytes queued, 500 NET2E polls Pending, no dispatch, no existing-policy handoff");
  // Causal control, never installed as a production barrier-16 admission rule.
  a->unlockContext(c);worker.join();a->lockContext(c);
  assert(consumed&&a->getMemory<uint16_t>(0x7a229c)==16);
  assert(net2b_fixture::Methods::clientPollAck15(a,c)==net2b_fixture::Poll::Ready);
  std::printf("NET2F-AFTER-SNAPSHOT:%s\n",nfs_net2b_transition_snapshot());
  std::puts("NET2F-CONTROL-PASS: test-only release permits select/recv and native 4a6c40 -> request16 publication; original poll Ready; no client reply or host ACK16 claimed");
 }else if(test==8||test==10){
  const auto nonOwnerReleases=mainReleases;
  std::thread nonOwner([&]{
   x86::CPU foreign=c;unsigned char before[sizeof foreign];std::memcpy(before,&foreign,sizeof foreign);
   assert(!a->executionContextHeld(foreign));net1::hostAck15Admission(a,foreign,pc);
   assert(std::memcmp(before,&foreign,sizeof foreign)==0);
  });nonOwner.join();assert(mainReleases==nonOwnerReleases&&!entered);
  // All exclusions use this same genuinely queued receiver and packet.
  auto skipped=[&](uint32_t at){
   unsigned char before[sizeof c],state[256],stack[512];
   std::memcpy(before,&c,sizeof c);std::memcpy(state,&a->getMemory<uint8_t>(0x7a2200),256);std::memcpy(stack,&a->getMemory<uint8_t>(0x47ff00),512);
   const auto releases=mainReleases;net1::hostAck15Admission(a,c,at);
   assert(mainReleases==releases&&!entered&&a->executionContextHeld(c));
   assert(std::memcmp(before,&c,sizeof c)==0&&std::memcmp(state,&a->getMemory<uint8_t>(0x7a2200),256)==0&&std::memcmp(stack,&a->getMemory<uint8_t>(0x47ff00),512)==0);
  };
  skipped(0x4a6b87);skipped(0x49e91f);
  for(uint32_t phase:{1u,16u,23u,31u}){a->getMemory<uint32_t>(c.ebp-4)=phase;skipped(pc);}a->getMemory<uint32_t>(c.ebp-4)=15;
  c.ebp=3;skipped(pc);c.ebp=0xfffffffeu;skipped(pc);c.ebp=0x481000;
  a->getMemory<uint16_t>(0x7a22da)=0;skipped(pc);a->getMemory<uint16_t>(0x7a22da)=1;
  a->getMemory<uint32_t>(0x55e71c)=1;skipped(pc);a->getMemory<uint32_t>(0x55e71c)=2;
  a->getMemory<uint32_t>(0x7a22e0)=4;skipped(pc);a->getMemory<uint32_t>(0x7a22e0)=3;
  a->getMemory<uint16_t>(0x7a22dc)=1;skipped(pc);a->getMemory<uint16_t>(0x7a22dc)=0;
  a->getMemory<uint16_t>(0x7a22bc)=15;skipped(pc);a->getMemory<uint16_t>(0x7a22bc)=0;
  a->getMemory<uint16_t>(0x7a22cc)=1;skipped(pc);a->getMemory<uint16_t>(0x7a22cc)=0;
  a->getMemory<uint32_t>(0x7a230c)=0;skipped(pc);a->getMemory<uint32_t>(0x7a230c)=1;
  for(uint32_t index:{0u,2u,8u}){c.esi=index;skipped(pc);}c.esi=1;
  a->getMemory<uint32_t>(0x7a21f4)=0xfffffff0u;skipped(pc);a->getMemory<uint32_t>(0x7a21f4)=0x7a22e8;
  a->lockContext(c);skipped(pc);meta=metadata(vm);assert(meta.depth==2&&meta.waiting>=1);
  a->lockContext(c);skipped(pc);meta=metadata(vm);assert(meta.depth==3&&meta.waiting>=1);a->unlockContext(c);a->unlockContext(c);
  // The new helper itself must preserve the entire CPU and main guest stack.
  unsigned char stack[512];std::memcpy(stack,&a->getMemory<uint8_t>(0x47ff00),512);std::memcpy(cpuBytes,&c,sizeof c);
  const auto releases=mainReleases;
  if(test==8){
   for(unsigned i=0;i<10000&&mainReleases==releases;++i){(void)metadata(vm);net1::hostAck15Admission(a,c,pc);}
   assert(mainReleases==releases+1&&std::memcmp(cpuBytes,&c,sizeof c)==0&&std::memcmp(stack,&a->getMemory<uint8_t>(0x47ff00),512)==0);
  } // test 10 reaches the production handoff exclusively via the derived poll.
  net2b_fixture::Poll result=net2b_fixture::Poll::Pending;
  for(unsigned i=0;i<1000000&&result==net2b_fixture::Poll::Pending;++i)result=net2b_fixture::Methods::hostPollAck15(a,c);
  assert(entered&&result==net2b_fixture::Poll::Ready&&a->getMemory<uint16_t>(0x7a22bc)==15&&mainReleases>releases);
  std::printf("NET2E-SNAPSHOT:%s\n",nfs_net2b_transition_snapshot());
  std::printf("NET2E-AFTER-PASS: profileOnly=%d real select/recv consumes six replayed bytes; original EA callback publishes ACK15; original poll takes Ready; retirement preserved\n",test==10);
 }else if(test==9){
  a->getMemory<uint16_t>(0x7a22dc)=1;const auto releases=mainReleases;std::memcpy(cpuBytes,&c,sizeof c);
  net1::hostAck15Admission(a,c,pc);
  assert(mainReleases==releases&&!entered&&std::memcmp(cpuBytes,&c,sizeof c)==0&&a->getMemory<uint16_t>(0x7a22dc)==1);
  assert(net2b_fixture::Methods::hostPollAck15(a,c)==net2b_fixture::Poll::Cancelled);
  assert(a->getMemory<uint16_t>(0x7a22dc)==1);
  std::puts("NET2E-CANCEL-PASS: native cancellation retained; no handoff, original poll takes Cancelled");
 }else if(test>=6){
  const auto releases=mainReleases;
  // NET-2C must NOT silently extend admission from phase 1 to phase 15.
  net1::phase1Admission(a,c,pc);
  assert(mainReleases==releases&&std::memcmp(cpuBytes,&c,sizeof c)==0);
  for(unsigned i=0;i<500;++i)assert((hostCase?net2b_fixture::Methods::hostPollAdmitted(a,c):net2b_fixture::Methods::clientPollAdmitted(a,c))==net2b_fixture::Poll::Pending);
  assert(!entered&&!consumed&&a->getMemory<uint16_t>(hostCase?0x7a22bc:0x7a229c)==0);
  std::printf("NET2D-RETENTION-PASS: role=%s expected=15 polls=500 queuedBytes=6 callbackBlocked=1 phase1HandoffInactive=1\n",hostCase?"host":"client");
  // Controlled causal experiment ONLY. This is NOT a production phase-15
  // policy: admit the original receiver, then observe the original EA writer.
  a->unlockContext(c);worker.join();a->lockContext(c);
  assert(consumed&&a->getMemory<uint16_t>(hostCase?0x7a22bc:0x7a229c)==15);
  assert((hostCase?net2b_fixture::Methods::hostPoll(a,c):net2b_fixture::Methods::clientPoll(a,c))==net2b_fixture::Poll::Ready);
  std::printf("NET2D-CONTROL-PASS: role=%s selectRecv=6 nativeCallback=4a6c40 nativePhase=15 originalExit=Ready; explicit test-only VM release, not game transition\n",hostCase?"host":"client");
 }else if(test<2){
  std::printf("NET2B-SNAPSHOT:%s\n",nfs_net2b_transition_snapshot());
  for(unsigned i=0;i<500;++i)assert((hostCase?net2b_fixture::Methods::hostPoll(a,c):net2b_fixture::Methods::clientPoll(a,c))==net2b_fixture::Poll::Pending);
  assert(!entered&&!consumed&&a->executionContextHeld(c));
  assert(a->getMemory<uint16_t>(hostCase?0x7a22bc:0x7a229c)==0);
  std::printf("NET2C-BEFORE-PASS: role=%s originalPolls=500 receiverBlocked=1 nativePhase=0\n",hostCase?"host":"client");
 }else{
  // Guards are tested with the same genuinely queued receiver. No release is
  // allowed; CPU bytes and the surrounding native state must stay identical.
  auto skipped=[&](uint32_t at){
   unsigned char before[sizeof c],state[256];std::memcpy(before,&c,sizeof c);std::memcpy(state,&a->getMemory<uint8_t>(0x7a2200),256);
   const auto n=mainReleases;net1::phase1Admission(a,c,at);
   assert(mainReleases==n&&!entered&&a->executionContextHeld(c));
   assert(std::memcmp(before,&c,sizeof c)==0&&std::memcmp(state,&a->getMemory<uint8_t>(0x7a2200),256)==0);
  };
  skipped(0x49e91f);
  c.ebp=3;skipped(pc);c.ebp=0xfffffffeu;skipped(pc);c.ebp=0x481000;
  a->getMemory<uint32_t>(c.ebp-4)=2;skipped(pc);a->getMemory<uint32_t>(c.ebp-4)=1;
  a->getMemory<uint32_t>(0x55e71c)=1;skipped(pc);a->getMemory<uint32_t>(0x55e71c)=2;
  a->getMemory<uint32_t>(0x7a22e0)=4;skipped(pc);a->getMemory<uint32_t>(0x7a22e0)=3;
  a->getMemory<uint16_t>(0x7a22da)=hostCase?0:1;skipped(pc);a->getMemory<uint16_t>(0x7a22da)=hostCase?1:0;
  a->getMemory<uint16_t>(0x7a22dc)=1;skipped(pc);a->getMemory<uint16_t>(0x7a22dc)=0;
  const uint32_t phaseWord=hostCase?0x7a22bc:0x7a229c;
  a->getMemory<uint16_t>(phaseWord)=1;skipped(pc);a->getMemory<uint16_t>(phaseWord)=0;
  a->getMemory<uint32_t>(0x7a230c)=0;skipped(pc);a->getMemory<uint32_t>(0x7a230c)=1;
  if(hostCase){
   a->getMemory<uint16_t>(0x7a22cc)=1;skipped(pc);a->getMemory<uint16_t>(0x7a22cc)=0;
   c.esi=8;skipped(pc);c.esi=1;
   a->getMemory<uint32_t>(0x7a21f4)=0xfffffff0u;skipped(pc);a->getMemory<uint32_t>(0x7a21f4)=0x7a22e8;
  }
  a->lockContext(c);skipped(pc);meta=metadata(vm);assert(meta.depth==2&&meta.waiting>=1);a->unlockContext(c);
  std::memcpy(cpuBytes,&c,sizeof c);const auto releases=mainReleases;
  for(unsigned i=0;i<10000&&mainReleases==releases;++i){
   (void)metadata(vm);net1::phase1Admission(a,c,pc);
  }
  assert(mainReleases==releases+1&&std::memcmp(cpuBytes,&c,sizeof c)==0);
  net2b_fixture::Poll result=net2b_fixture::Poll::Pending;unsigned polls=0;
  for(;polls<1000000&&result==net2b_fixture::Poll::Pending;++polls){
   result=hostCase?net2b_fixture::Methods::hostPollAdmitted(a,c):net2b_fixture::Methods::clientPollAdmitted(a,c);
  }
  assert(entered&&result==(incomingPhase==12?net2b_fixture::Poll::Cancelled:net2b_fixture::Poll::Ready));
  assert(a->getMemory<uint16_t>(incomingPhase==12?0x7a22dc:phaseWord)==1);
  std::printf("NET2C-AFTER-PASS: role=%s incomingPhase=%u polls=%u nativeExit=%s CPU-preserved=1 retirement-before-release=1\n",hostCase?"host":"client",incomingPhase,polls,incomingPhase==12?"Cancelled":"Ready");
 }
 // Test teardown only: allow the callback's normal critical-section exit and
 // runThread cleanup to finish. Success above was established before teardown.
 if(worker.joinable()){a->unlockContext(c);worker.join();a->lockContext(c);}assert(consumed);
 // A valid pending phase without any contender must not release ownership.
 a->getMemory<uint16_t>(hostCase?0x7a22bc:0x7a229c)=0;
 a->getMemory<uint16_t>(0x7a22dc)=0;
 meta=metadata(vm);assert(meta.waiting==0&&meta.depth==1);
 std::memcpy(cpuBytes,&c,sizeof c);std::memcpy(stateBytes,&a->getMemory<uint8_t>(0x7a2200),256);
 const auto n=mainReleases;net1::phase1Admission(a,c,pc);net1::hostAck15Admission(a,c,pc);
 assert(mainReleases==n&&std::memcmp(cpuBytes,&c,sizeof c)==0&&std::memcmp(stateBytes,&a->getMemory<uint8_t>(0x7a2200),256)==0);
 assert(call(22,{h})==0);net1::fixture::take();
 }
 a->setExecutionRelease(nullptr);
 win32::kernel32::DeleteCriticalSection(a,c,win32::LPCRITICAL_SECTION(0x470000));
 std::puts("NET2C-CONTRACT-PASS: original host/client callback publication, admitted Ready/Cancelled, guards, recursion, CPU and retirement; bounded polls, not full native barrier or Safari validation");
}
int main(){assert(SDL_Init(SDL_INIT_EVENTS));queued=SDL_CreateSemaphore(0);{App a;a.enableFairExecutionAdmission(queued);a.registerMethod(0x600000,{"NET-2B reproduction",exercise});x86::CPU c{};a.runThread(c,0x600000);}SDL_DestroySemaphore(queued);SDL_Quit();}
