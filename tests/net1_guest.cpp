// Real stdcall adapters with controlled transport events, not a real EA lobby.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../experiments/net1/guest.h"
#include "../experiments/net1/stream.h"
#include <SDL3/SDL.h>
#include <cassert>
#include <cstring>
#include <iostream>
#include <lib/mutex.h>
#include <thread>
#include <future>
#include <winapi/user32.h>
#include <winapi/wrapper.h>
namespace net1::fixture {void ready();net1::Message take();void event(const net1::Message&);void withTransportLock(const std::function<void()>&);}
class App:public win32::WinApplication{public:App():WinApplication("net1-test",0x400000,{{nullptr,0x400000,0x500000}}){}};
static void missing(win32::WinApplication*,x86::CPU&){assert(false);}
static void exercise(win32::WinApplication* base,x86::CPU& cpu){
 auto& a=*static_cast<App*>(base);for(unsigned i=0;i<25;++i)a.registerMethod(0x400a83+i,{"fixture placeholder",missing});
 a.registerMethod(0x400ab5,{"original metrics",&win32::Wrapper<decltype(&win32::user32::GetSystemMetrics),&win32::user32::GetSystemMetrics>::stdcall});net1::install(a);net1::fixture::ready();
 cpu.ebx=1;cpu.ecx=2;cpu.edx=3;cpu.esi=4;cpu.edi=5;cpu.ebp=6;
 auto call=[&](unsigned index,std::initializer_list<uint32_t> args){cpu.esp=0x401000;unsigned i=0;for(auto v:args)a.getMemory<uint32_t>(cpu.esp+4+4*i++)=v;const auto before=cpu;a.dynamic_call(0x400a83+index,cpu);assert(cpu.esp==before.esp+4+4*args.size());assert(cpu.ebx==before.ebx&&cpu.ecx==before.ecx&&cpu.edx==before.edx&&cpu.esi==before.esi&&cpu.edi==before.edi&&cpu.ebp==before.ebp);return uint32_t(cpu.eax);};
 assert(call(0x400ab5-0x400a83,{0})==800);assert(call(0x400ab5-0x400a83,{1})==600);assert(call(0x400ab5-0x400a83,{63})==1);
 assert(call(23,{6,2,1000})==0xffffffffu);assert(call(14,{})==10047);
 uint32_t h=call(23,{2,1,6});assert(h!=0xffffffffu);
 a.getMemory<uint32_t>(0x402000)=1;assert(call(4,{h,0x8004667e,0x402000})==0);
 std::memset(&a.getMemory<char>(0x402100),0,16);a.getMemory<uint16_t>(0x402100)=2;a.getMemory<uint8_t>(0x402102)=9803>>8;a.getMemory<uint8_t>(0x402103)=9803&255;a.getMemory<uint32_t>(0x402104)=0x0100000a;
 assert(call(7,{h,0x402100,16})==0xffffffffu);assert(call(14,{})==10035);auto connect=net1::fixture::take();assert(connect.op==net1::Connect);
 assert(connect.bytes.size()==2);const uint16_t localPort=connect.bytes[0]|uint16_t(connect.bytes[1])<<8;assert(localPort>=49152);
 net1::fixture::event({net1::Connected,connect.id,localPort,0,{}});
 std::memcpy(&a.getMemory<char>(0x402200),"abcdefgh",8);assert(call(11,{h,0x402200,8,0})==8);auto sent=net1::fixture::take();assert(sent.bytes==std::vector<uint8_t>({'a','b','c','d','e','f','g','h'}));
 net1::fixture::event({net1::Data,connect.id,0,0,{1,2,3,4,5}});
 assert(call(12,{h,0x402300,2,2})==2);assert(call(12,{h,0x402300,2,0})==2);assert(net1::fixture::take().a==2);
 assert(a.getMemory<uint8_t>(0x402300)==1&&a.getMemory<uint8_t>(0x402301)==2);
 assert(call(12,{h,0x402300,8,0})==3);assert(net1::fixture::take().a==3);
 assert(call(12,{h,0x402300,8,0})==0xffffffffu);assert(call(14,{})==10035);
 assert(call(12,{h,0xfffffff0,8,0})==0xffffffffu);assert(call(14,{})==10014);
 a.getMemory<uint32_t>(0x402400)=1;a.getMemory<uint32_t>(0x402404)=h;a.getMemory<uint32_t>(0x402500)=a.getMemory<uint32_t>(0x402504)=0;
 assert(call(10,{0,0,0x402400,0,0x402500})==1);
 // Native receive pattern: two-byte big-endian length peek, whole-frame peek,
 // then consume. Deliver 351 controlled bytes with different transport splits.
 std::vector<uint8_t> frames;for(unsigned size:{43u,126u,42u,98u,42u}){
  frames.push_back(uint8_t((size-2)>>8));frames.push_back(uint8_t(size-2));
  for(unsigned i=2;i<size;++i)frames.push_back(uint8_t(i+size));}
 assert(frames.size()==351);
 assert(a.executionContextHeld(cpu));
 std::thread browserDelivery([&]{
  // Like the browser callback, this thread only accesses Transport, not guest/VM.
  net1::fixture::event({net1::Data,connect.id,0,0,{frames.begin(),frames.begin()+17}});
  net1::fixture::event({net1::Data,connect.id,0,0,{frames.begin()+17,frames.end()}});
 });browserDelivery.join();assert(a.executionContextHeld(cpu));
 a.getMemory<uint32_t>(0x402400)=1;a.getMemory<uint32_t>(0x402404)=h;
 assert(call(10,{0,0x402400,0,0,0x402500})==1);assert(a.getMemory<uint32_t>(0x402404)==h);
 unsigned offset=0;for(unsigned size:{43u,126u,42u,98u,42u}){
  assert(call(12,{h,0x403000,2,2})==2);
  assert((unsigned(a.getMemory<uint8_t>(0x403000))<<8|unsigned(a.getMemory<uint8_t>(0x403001)))==size-2);
  assert(call(12,{h,0x403000,size,2})==size);
  assert(call(12,{h,0x403000,size,0})==size);
  assert(std::memcmp(&a.getMemory<uint8_t>(0x403000),frames.data()+offset,size)==0);
  assert(net1::fixture::take().a==size);offset+=size;
 }
 assert(offset==351);a.getMemory<uint32_t>(0x402400)=1;a.getMemory<uint32_t>(0x402404)=h;
 assert(call(10,{0,0x402400,0,0,0x402500})==0);
 const std::string snapshot=net1::receiveSnapshot();assert(snapshot.find("\"consumed\":356")!=std::string::npos);
 assert(snapshot.find("\"rxBytes\":356")!=std::string::npos);
 const uint8_t firstBytes[]={1,2,3,4,5};
 const auto expectedHash=net1::byteHash(net1::byteHash(2166136261u,firstBytes,5),frames.data(),frames.size());
 assert(snapshot.find("\"rxHash\":"+std::to_string(expectedHash))!=std::string::npos);
 std::promise<void> snapshotBusy,snapshotRelease;auto busyEntered=snapshotBusy.get_future();auto canRelease=snapshotRelease.get_future();
 std::thread lockHolder([&]{net1::fixture::withTransportLock([&]{snapshotBusy.set_value();canRelease.wait();});});
 busyEntered.get();assert(std::string(net1::receiveSnapshot())=="{\"busy\":true}");
 snapshotRelease.set_value();lockHolder.join();assert(a.executionContextHeld(cpu));
 std::cout<<"NET1-RECEIVE-351-PASS: read select, length/whole-frame peeks, guest bytes, ordered consume and credit; controlled payload, no EA callback claim\n";
 // Explicitly coordinate a contending event thread. It can produce data only
 // after the blocking recv has relinquished the real FIFO VM mutex.
 a.getMemory<uint32_t>(0x402000)=0;assert(call(4,{h,0x8004667e,0x402000})==0);
 auto* vm=static_cast<win32::Mutex*>(a.getMemory<win32::Mutex*>(cpu.efs+8));assert(a.executionContextHeld(cpu));
 std::promise<void> attempted;auto entered=attempted.get_future();
 std::thread event([&]{attempted.set_value();vm->lock();net1::fixture::event({net1::Data,connect.id,0,0,{42}});vm->unlock();});
 entered.get();assert(call(12,{h,0x402300,1,0})==1);assert(a.getMemory<uint8_t>(0x402300)==42);assert(a.executionContextHeld(cpu));event.join();assert(net1::fixture::take().a==1);
 assert(call(6,{h,1})==0);assert(net1::fixture::take().op==net1::Fin);
 assert(call(11,{h,0x402200,1,0})==0xffffffffu);assert(call(14,{})==10058);
 net1::fixture::event({net1::Fin,connect.id,0,0,{}});assert(call(12,{h,0x402300,8,0})==0);
 assert(call(22,{h})==0);assert(net1::fixture::take().op==net1::Close);assert(call(22,{h})==0xffffffffu);assert(call(14,{})==10038);
 uint32_t listener=call(23,{2,1,6});a.getMemory<uint32_t>(0x402104)=0;assert(call(16,{listener,0x402100,16})==0);
 std::promise<void> listenerAttempt;auto listenerEntered=listenerAttempt.get_future();
 std::thread listening([&]{listenerAttempt.set_value();vm->lock();const auto command=net1::fixture::take();assert(command.op==net1::Listen&&command.a==9803);net1::fixture::event({net1::Listening,command.id,0,0,{}});net1::fixture::event({net1::Accepted,command.id,0x10000,0x0100000a,{0x41,0x9c}});vm->unlock();});
 listenerEntered.get();assert(call(5,{listener,7})==0);listening.join();a.getMemory<uint32_t>(0x402600)=16;
 const uint32_t child=call(8,{listener,0x402610,0x402600});assert(child!=0xffffffffu);assert(a.getMemory<uint32_t>(0x402614)==0x0100000a);assert(a.getMemory<uint8_t>(0x402612)==0x9c&&a.getMemory<uint8_t>(0x402613)==0x41);
 a.getMemory<uint32_t>(0x402600)=16;assert(call(15,{child,0x402610,0x402600})==0);assert(a.getMemory<uint8_t>(0x402612)==(9803>>8)&&a.getMemory<uint8_t>(0x402613)==(9803&255));
 assert(call(22,{child})==0);assert(net1::fixture::take().op==net1::Close);assert(call(22,{listener})==0);assert(net1::fixture::take().op==net1::Close);
 std::cout<<"NET1-GUEST-ABI-PASS: real stdcall dispatch, stack/register preservation, AF rejection, connect/readiness, partial/peek, owned bytes, invalid ranges, EOF/shutdown/close, blocking recv releases/reacquires FIFO VM with coordinated event thread; synthetic transport only\n";
}
int main(){assert(SDL_Init(SDL_INIT_EVENTS));{App a;a.enableFairExecutionAdmission();a.registerMethod(0x600000,{"coordinated NET-1 guest test",exercise});x86::CPU cpu{};a.runThread(cpu,0x600000);}SDL_Quit();}
