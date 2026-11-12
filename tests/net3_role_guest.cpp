#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../experiments/net1/guest.h"
#include "../experiments/net1/role_selection.h"
#include "../experiments/net1/stream.h"
#include <lib/mutex.h>
#include <SDL3/SDL.h>
#include <cassert>
#include <cstring>
#include <thread>
#include <cstdio>
namespace net1::fixture {
void roleSetup(const std::function<void(const Message&)>&,int);
void roleEvent(const Message&);
RoleSelection roleState();
}
class App:public win32::WinApplication {
public:App():WinApplication("NET-3 role adapter",0x400000,{{nullptr,0x400000,0x500000}}){}
};
static void exercise(win32::WinApplication* a,x86::CPU& cpu){
 using namespace net1;
 unsigned requests=0;int reject=0;
 fixture::roleSetup([&](const Message& m){
  assert(m.op==Role&&m.id==0&&m.bytes.empty());++requests;
  fixture::roleEvent({reject?Failure:RoleReady,0,reject?unsigned(reject):m.a,m.b,{}});
 },0);
 cpu.ebp=0x803000;a->getMemory<uint32_t>(cpu.ebp-8)=2;
 a->getMemory<uint32_t>(0x55e71c)=2;
 auto hook=[&](uint32_t pc){const auto before=cpu;nativeRoleCheckpoint(a,cpu,pc);assert(!std::memcmp(&cpu,&before,sizeof cpu));assert(a->executionContextHeld(cpu));};
 hook(0x49e6e8);assert(fixture::roleState().confirmed==1&&requests==1);
 hook(0x49e6e8);assert(requests==1); // No repeated request for an unchanged role.
 hook(0x49ef95);assert(fixture::roleState().confirmed==0&&requests==2);
 hook(0x49e800);assert(fixture::roleState().confirmed==2);
 hook(0x49ef95);reject=10048;hook(0x49e6e8);
 assert(fixture::roleState().confirmed==0&&fixture::roleState().error==10048);
 reject=0;hook(0x49e6e8);assert(fixture::roleState().confirmed==1);
 hook(0x49ef95);auto count=requests;
 a->getMemory<uint32_t>(cpu.ebp-8)=1;hook(0x49e6e8);
 a->getMemory<uint32_t>(0x55e71c)=1;hook(0x49e800);hook(0x49e6e9);assert(requests==count);
 a->getMemory<uint32_t>(cpu.ebp-8)=2;a->getMemory<uint32_t>(0x55e71c)=2;
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(cpu.efs+8);vm->lock();hook(0x49e6e8);vm->unlock();
 assert(requests==count&&fixture::roleState().error==10045);
 // Actual wait/reacquisition: response producer must acquire this same VM.
 std::thread responder;
 fixture::roleSetup([&](const Message& m){responder=std::thread([&,m]{vm->lock();fixture::roleEvent({RoleReady,0,m.a,m.b,{}});vm->unlock();});},0);
 hook(0x49e800);responder.join();assert(fixture::roleState().confirmed==2);
 // Explicit diagnostic overrides do not issue role mutations.
 for(int fixed:{1,2}){
  fixture::roleSetup([&](const Message&){assert(false);},fixed);
  hook(0x49e6e8);hook(0x49e800);hook(0x49ef95);
 }
 std::puts("NET3-ROLE-GUEST-PASS: exact native checkpoints, CPU/VM ownership, confirmation, release/retry, errors, invalid PC/protocol, recursion and actual FIFO VM release; controlled transport, not native menus");
}
int main(){assert(SDL_Init(SDL_INIT_EVENTS));{App a;a.enableFairExecutionAdmission();a.registerMethod(0x600000,{"role fixture",exercise});x86::CPU c{};a.runThread(c,0x600000);}SDL_Quit();}
