// Native socket/bind helper and the NET-1 stdcall surface; no game main.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <SDL3/SDL.h>
#include <lib/winapp.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <thread>
#include <lib/mutex.h>
#include "../experiments/net1/guest.h"
#include "../experiments/net1/stream.h"
#include <net1_address_fixture.h>
namespace net1::fixture {void ready();Message take();void event(const Message&);}
namespace net1_address_original {void observe(WinApplication*,x86::CPU&,uint32_t){std::abort();}}
namespace net1_address_corrected {void observe(WinApplication*,x86::CPU&,uint32_t){std::abort();}}
class App:public win32::WinApplication {public:App():WinApplication("NET-1 connect ABI",0x400000,{{nullptr,0x400000,0x500000}}){}};
static void missing(win32::WinApplication*,x86::CPU&){std::abort();}
static SDL_Semaphore* queuedObserver=nullptr;
static std::atomic<bool> readerEntered{false};
static std::atomic<unsigned> retirements{0};
static void retirementHook(win32::WinApplication& a,const x86::CPU& c){assert(a.executionContextHeld(c));++retirements;}
static void receiveWorker(win32::WinApplication* a,x86::CPU& c){
 readerEntered=true;const uint32_t h=a->getMemory<uint32_t>(c.esp+4);
 // Real native fd-set builder: now the connection is no longer pending.
 c.esp=0x489000;c.eax=0x486000;c.edx=0x485000;
 net1_address_corrected::Methods::sub_4f6570(a,c);
 assert(a->getMemory<uint32_t>(0x485004)==1&&a->getMemory<uint32_t>(0x485008)==h);
 auto call=[&](unsigned i,std::initializer_list<uint32_t> args){c.esp=0x489000;unsigned k=0;for(auto v:args)a->getMemory<uint32_t>(c.esp+4+4*k++)=v;a->dynamic_call(0x400a83+i,c);assert(c.esp==0x489004+4*args.size());return uint32_t(c.eax);};
 a->getMemory<uint32_t>(0x485400)=a->getMemory<uint32_t>(0x485404)=0;
 assert(call(10,{0,0x485004,0,0,0x485400})==1);
 assert(call(12,{h,0x488000,2,2})==2);
 assert(call(12,{h,0x488000,126,2})==126);
 assert(call(12,{h,0x488000,126,0})==126);
 assert(net1::fixture::take().a==126);
 c.esp=0x489000;c.edx=0x488002;
 net1_address_corrected::Methods::sub_4a6440(a,c);
 assert(a->getMemory<uint16_t>(0x7a2296)==1);
}
static void joinRetentionCase(win32::WinApplication* a,x86::CPU& c,uint32_t h,uint32_t stream,bool adapted){
 // The pending-connect exclusion is native; a completed/published connection
 // becomes eligible on the next worker fd-set build, not in an old select set.
 std::memset(&a->getMemory<uint8_t>(0x484000),0,0x5000);
 a->getMemory<uint32_t>(0x485000)=0x484000;
 a->getMemory<uint32_t>(0x484038)=0x486000;
 a->getMemory<uint32_t>(0x486004)=0x487000;
 a->getMemory<uint32_t>(0x486010)=0x487100;
 a->getMemory<uint32_t>(0x486048)=h;a->getMemory<uint32_t>(0x487000)=1;
 c.esp=0x480000;c.eax=0x486000;c.edx=0x485000;
 net1_address_corrected::Methods::sub_4f6570(a,c);
 assert(a->getMemory<uint32_t>(0x485004)==0);
 a->getMemory<uint32_t>(0x484038)=0;
 std::vector<uint8_t> frame(126);frame[1]=124;frame[2]=1;
 net1::fixture::event({net1::Data,stream,0,0,frame});
 a->getMemory<uint16_t>(0x7a2296)=a->getMemory<uint16_t>(0x7a22dc)=0;
 a->getMemory<uint32_t>(0x7a2210)=a->getMemory<uint32_t>(0x7a22e4)=0;
 a->getMemory<uint32_t>(0x55e71c)=2;a->getMemory<uint32_t>(0x7a22e0)=3;
 a->getMemory<uint32_t>(0x56466c)=a->getMemory<uint32_t>(0x564674)=a->getMemory<uint32_t>(0x79c1a0)=0;
 readerEntered=false;
 a->setExecutionRelease(retirementHook);const unsigned beforeRetirements=retirements;
 // Prior owner readmission can also signal this observer. Drain completed-case
 // notifications before creating the next contender; never accept a stale cue.
 for(auto stale=SDL_GetSemaphoreValue(queuedObserver);stale>0;--stale)assert(SDL_TryWaitSemaphore(queuedObserver));
 std::thread reader([&]{x86::CPU worker{};a->runThread(worker,0x600001,h);});
 assert(SDL_WaitSemaphoreTimeout(queuedObserver,5000)); // explicit FIFO queue signal, no scheduling sleep
 assert(!readerEntered&&a->executionContextHeld(c));
 assert(a->getMemory<win32::Mutex*>(c.efs+8).operator win32::Mutex*()->waitingCount()>0);
 // Wrong transport/phase must not admit this contender or alter the CPU.
 const auto guardCpu=c;a->getMemory<uint32_t>(0x55e71c)=1;net1::joinAdmission(a,c);
 a->getMemory<uint32_t>(0x55e71c)=2;a->getMemory<uint32_t>(0x7a22e0)=0;net1::joinAdmission(a,c);
 assert(!readerEntered&&retirements==beforeRetirements&&c.flags.eflags==guardCpu.flags.eflags&&c.esp==guardCpu.esp);
 a->getMemory<uint32_t>(0x7a22e0)=3;
 if(!adapted){
  for(unsigned i=0;i<500;++i){c.esp=0x480000;assert(net1_address_original::Methods::joinPollIteration(a,c)==net1_address_original::PollResult::Pending);assert(c.esp==0x480000);}
  assert(!readerEntered&&a->getMemory<uint16_t>(0x7a2296)==0);
  assert(retirements==beforeRetirements);
  std::puts("NET1-JOIN-RETENTION-BEFORE: native 49e91f poll repeated 500 times while a signalled FIFO contender and real queued frame cannot progress; latch remains zero");
  // Baseline teardown only: not part of the extracted native poll or production.
  a->unlockContext(c);a->lockContext(c);
 }else{
  c.esp=0x480000;const auto before=c;
  assert(net1_address_corrected::Methods::joinPollIteration(a,c)==net1_address_corrected::PollResult::Pending);
  assert(c.esp==before.esp&&c.ebp==before.ebp&&c.ebx==before.ebx&&c.ecx==before.ecx&&c.edx==before.edx&&c.esi==before.esi&&c.edi==before.edi);
  assert(c.efs==before.efs&&c.flags.zf==1&&c.eax==0);
  assert(std::memcmp(&c.fpu,&before.fpu,sizeof c.fpu)==0&&std::memcmp(&c.mmx,&before.mmx,sizeof c.mmx)==0);
  assert(readerEntered&&a->executionContextHeld(c));
  assert(net1_address_corrected::Methods::joinPollIteration(a,c)==net1_address_corrected::PollResult::Advanced);
 }
 reader.join();
 assert(readerEntered&&a->getMemory<uint16_t>(0x7a2296)==1);
 assert(retirements==beforeRetirements+2); // caller handoff and reader's normal exit
 unsigned char cpuBytes[sizeof c];std::memcpy(cpuBytes,&c,sizeof c);
 net1::joinAdmission(a,c); // no queued contender: no retirement or CPU mutation
 assert(retirements==beforeRetirements+2&&std::memcmp(cpuBytes,&c,sizeof c)==0);
 std::puts(adapted?"NET1-JOIN-ADMISSION-AFTER: exact native poll boundary admits queued receiver through existing FIFO; original fd-set/select/recv/EA callback publish latch; next poll advances, registers/stack preserved, no teardown handoff needed":"NET1-JOIN-RETENTION-CONTROL: one teardown VM release lets native fd-set builder include the socket, real select/recv and original EA state callback complete");
}
static void exercise(win32::WinApplication* a,x86::CPU& c){
 for(unsigned i=0;i<25;++i)a->registerMethod(0x400a83+i,{"fixture placeholder",missing});
 a->registerMethod(0x400ab5,{"unused metrics",missing});net1::install(*a);net1::fixture::ready();
 net1_address_corrected::installIat(a);
 c.esp=0x480000;c.eax=0;c.ebx=0x22222222;c.ecx=0x33333333;c.edx=0x44444444;c.esi=0x55555555;
 const auto before=c;
 net1_address_corrected::Methods::sub_4f6490(a,c);
 const uint32_t h=c.eax;
 std::printf("NET1-NATIVE-BIND0: result=0x%x ESP=0x%x\n",h,c.esp);
 assert(c.esp==before.esp+4&&c.ebx==before.ebx&&c.ecx==before.ecx&&c.edx==before.edx&&c.esi==before.esi);
 assert(h!=0xffffffffu); // Regression: port zero must allocate a real virtual local endpoint.
 auto call=[&](unsigned index,std::initializer_list<uint32_t> args){c.esp=0x481000;unsigned i=0;for(auto v:args)a->getMemory<uint32_t>(c.esp+4+4*i++)=v;auto saved=c;a->dynamic_call(0x400a83+index,c);assert(c.esp==saved.esp+4+4*args.size());assert(c.ebx==saved.ebx&&c.ecx==saved.ecx&&c.edx==saved.edx&&c.esi==saved.esi&&c.edi==saved.edi&&c.ebp==saved.ebp);return uint32_t(c.eax);};
 a->getMemory<uint32_t>(0x482000)=16;
 assert(call(15,{h,0x482010,0x482000})==0);
 const auto sourcePort=uint16_t((uint16_t(a->getMemory<uint8_t>(0x482012))<<8)|uint8_t(a->getMemory<uint8_t>(0x482013)));
 assert(sourcePort>=49152);
 // The reached native socket setup pushes three ioctl arguments. Its original
 // thunk resolves to one-argument inet_ntoa, leaving eight bytes on the stack.
 c.esp=0x480000;c.eax=h;c.ebx=0x22222222;c.ecx=0x33333333;c.edx=0x44444444;c.esi=0x55555555;
 const auto setupBefore=c;net1_address_original::Methods::sub_4f6510(a,c);
 assert(c.esp==setupBefore.esp+4-8);
 std::puts("NET1-SOCKET-SETUP-BEFORE: reproduced -8-byte ESP drift with actual inet_ntoa IAT");
 c=setupBefore;net1_address_corrected::Methods::sub_4f6510(a,c);
 assert(c.esp==setupBefore.esp+4&&c.ebx==setupBefore.ebx&&c.ecx==setupBefore.ecx&&c.edx==setupBefore.edx&&c.esi==setupBefore.esi);
 std::puts("NET1-SOCKET-SETUP-AFTER: real FIONBIO adapter preserves stack/registers; unsupported socket options still fail explicitly");
 a->getMemory<uint32_t>(0x482100)=1;assert(call(4,{h,0x8004667e,0x482100})==0);
 std::memset(&a->getMemory<char>(0x482200),0,16);a->getMemory<uint16_t>(0x482200)=2;
 a->getMemory<uint8_t>(0x482202)=9803>>8;a->getMemory<uint8_t>(0x482203)=9803&255;a->getMemory<uint32_t>(0x482204)=0x0100000a;
 assert(call(7,{h,0x482200,16})==0xffffffffu);assert(call(14,{})==10035);
 const auto request=net1::fixture::take();assert(request.op==net1::Connect&&request.a==9803&&request.b==0x0100000a);
 assert(request.bytes==std::vector<uint8_t>({uint8_t(sourcePort),uint8_t(sourcePort>>8)}));
 // Pending means pending: no writable readiness before the controlled relay event.
 a->getMemory<uint32_t>(0x482300)=1;a->getMemory<uint32_t>(0x482304)=h;
 a->getMemory<uint32_t>(0x482400)=a->getMemory<uint32_t>(0x482404)=0;
 assert(call(10,{0,0,0x482300,0,0x482400})==0);
 net1::fixture::event({net1::Connected,request.id,sourcePort,0,{}});
 a->getMemory<uint32_t>(0x482300)=1;a->getMemory<uint32_t>(0x482304)=h;
 assert(call(10,{0,0,0x482300,0,0x482400})==1);
 a->getMemory<uint32_t>(0x482000)=16;assert(call(15,{h,0x482010,0x482000})==0);
 assert(uint8_t(a->getMemory<uint8_t>(0x482012))==uint8_t(sourcePort>>8));
 assert(uint8_t(a->getMemory<uint8_t>(0x482013))==uint8_t(sourcePort));
 // Controlled framed bytes through the real adapters, then the actual original
 // EA callback and state handler. This is NOT a browser/peer handshake claim.
 std::vector<uint8_t> stateFrame(126);stateFrame[0]=0;stateFrame[1]=124;stateFrame[2]=1;
 for(unsigned i=3;i<stateFrame.size();++i)stateFrame[i]=uint8_t(i*3);
 net1::fixture::event({net1::Data,request.id,0,0,{stateFrame.begin(),stateFrame.begin()+19}});
 net1::fixture::event({net1::Data,request.id,0,0,{stateFrame.begin()+19,stateFrame.end()}});
 a->getMemory<uint32_t>(0x482300)=1;a->getMemory<uint32_t>(0x482304)=h;
 assert(call(10,{0,0x482300,0,0,0x482400})==1);
 assert(call(12,{h,0x483000,2,2})==2);
 assert(a->getMemory<uint8_t>(0x483000)==0&&a->getMemory<uint8_t>(0x483001)==124);
 assert(call(12,{h,0x483000,126,2})==126);
 assert(call(12,{h,0x483000,126,0})==126);assert(net1::fixture::take().a==126);
 assert(std::memcmp(&a->getMemory<uint8_t>(0x483000),stateFrame.data(),126)==0);
 a->registerMethod(0x4a68d0,{"actual extracted EA state callback",net1_address_corrected::Methods::sub_4a68d0});
 a->getMemory<uint32_t>(0x7a2210)=0;a->getMemory<uint32_t>(0x7a22e4)=0;
 a->getMemory<uint16_t>(0x7a22dc)=0;a->getMemory<uint16_t>(0x7a2296)=0;
 c.esp=0x480000;c.edx=0x483002;const auto stateBefore=c;
 net1_address_corrected::Methods::sub_4a6440(a,c);
 assert(c.esp==stateBefore.esp+4&&c.ecx==stateBefore.ecx&&c.esi==stateBefore.esi&&c.ebp==stateBefore.ebp);
 assert(a->getMemory<uint16_t>(0x7a2296)==1);
 assert(std::memcmp(&a->getMemory<uint8_t>(0x7a2214),stateFrame.data()+2,124)==0);
 // Cancellation and an out-of-range tag must not publish the state latch.
 a->getMemory<uint16_t>(0x7a2296)=0;a->getMemory<uint16_t>(0x7a22dc)=1;
 c=stateBefore;net1_address_corrected::Methods::sub_4a6440(a,c);assert(a->getMemory<uint16_t>(0x7a2296)==0);
 a->getMemory<uint16_t>(0x7a22dc)=0;a->getMemory<uint8_t>(0x483002)=19;
 c=stateBefore;net1_address_corrected::Methods::sub_4a6440(a,c);assert(a->getMemory<uint16_t>(0x7a2296)==0);
 std::puts("NET1-EA-STATE-CALLBACK-PASS: controlled select/peek/recv -> real extracted 4a6440 -> actual PE type-1 target 4a68d0 -> native 124-byte state copy and latch publication; cancellation/invalid tag excluded; no browser negotiation claim");
 a->registerMethod(0x600001,{"coordinated native receive worker",receiveWorker});
 joinRetentionCase(a,c,h,request.id,false);joinRetentionCase(a,c,h,request.id,true);
 assert(call(22,{h})==0);assert(net1::fixture::take().op==net1::Close);
 std::puts("NET1-CONNECT-ABI-PASS: native port-zero binding, bound nonblocking connect, pending/completed select, source endpoint retained, real adapters and preserved registers; controlled transport, not EA handshake");
}
int main(){assert(SDL_Init(SDL_INIT_EVENTS));queuedObserver=SDL_CreateSemaphore(0);assert(queuedObserver);{App a;a.enableFairExecutionAdmission(queuedObserver);a.registerMethod(0x600000,{"native bind regression",exercise});x86::CPU c{};a.runThread(c,0x600000);}SDL_DestroySemaphore(queuedObserver);SDL_Quit();}
