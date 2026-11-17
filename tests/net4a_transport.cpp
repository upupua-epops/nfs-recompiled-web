// Transport-only harness. Real Winsock ABI + relay events; no EA code/state.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <cstring>
#include <lib/mutex.h>
#include <winapi/user32.h>
#include "../experiments/net1/guest.cpp"
namespace probe {
using U=uint32_t;
struct Command{U id,op,a,b,c;std::vector<uint8_t> bytes;};
std::mutex commandsMutex,wireMutex;
std::condition_variable changed;
std::deque<Command> commands;
std::deque<std::vector<uint8_t>> outgoing;
void emit(const net1::Message& m){std::lock_guard<std::mutex> l(wireMutex);outgoing.push_back(m.encode());}
void missing(win32::WinApplication*,x86::CPU&){assert(false);}
class App:public win32::WinApplication{public:App():WinApplication("NET4A transport only",0x400000,{{nullptr,0x400000,0x500000}}){}};
constexpr U Address=0x402000,Length=0x402100,ReadSet=0x402200,Timeout=0x402400,Data=0x404000;
void exercise(win32::WinApplication* app,x86::CPU& cpu){
 for(unsigned i=0;i<25;++i)app->registerMethod(0x400a83+i,{"test placeholder",missing});
 app->registerMethod(0x400ab5,{"original metrics",&win32::Wrapper<decltype(&win32::user32::GetSystemMetrics),&win32::user32::GetSystemMetrics>::stdcall});net1::install(*app);net1::transport.wire=emit; // Test bridge only, after install selects its browser sender.
 auto call=[&](U index,std::initializer_list<U> args){
  cpu.esp=0x401000;unsigned i=0;for(U v:args)app->getMemory<U>(cpu.esp+4+4*i++)=v;
  const auto before=cpu;app->dynamic_call(0x400a83+index,cpu);
  assert(cpu.esp==before.esp+4+4*args.size());
  assert(cpu.ebx==before.ebx&&cpu.ecx==before.ecx&&cpu.edx==before.edx&&cpu.esi==before.esi&&cpu.edi==before.edi&&cpu.ebp==before.ebp);
  return U(cpu.eax);
 };
 auto address=[&](U ip,U port){std::memset(&app->getMemory<char>(Address),0,16);app->getMemory<uint16_t>(Address)=2;app->getMemory<uint8_t>(Address+2)=port>>8;app->getMemory<uint8_t>(Address+3)=port&255;app->getMemory<U>(Address+4)=ip;};
 std::puts("NET4A-READY");std::fflush(stdout);
 for(;;){
  Command cmd;
  app->unlockContext(cpu);
  {std::unique_lock<std::mutex> l(commandsMutex);changed.wait(l,[]{return !commands.empty();});cmd=std::move(commands.front());commands.pop_front();}
  app->lockContext(cpu);
  assert(app->executionContextHeld(cpu));U value=0;std::string bytes;std::vector<U> ready;
  if(cmd.op==0)break;
  switch(cmd.op){
  case 1: net1::selectNativeRole(app,cpu,cmd.a);value=net1::roleFailure();break;
  case 2: value=call(23,{2,1,6});break;
  case 3: address(cmd.b,cmd.c);value=call(16,{cmd.a,Address,16});break;
  case 4: value=call(5,{cmd.a,5});break;
  case 5: app->getMemory<U>(Length)=16;value=call(8,{cmd.a,Address,Length});break;
  case 6: address(cmd.b,cmd.c);value=call(7,{cmd.a,Address,16});break;
  case 7: assert(cmd.bytes.size()<=net1::Chunk);std::memcpy(&app->getMemory<uint8_t>(Data),cmd.bytes.data(),cmd.bytes.size());value=call(11,{cmd.a,Data,U(cmd.bytes.size()),0});break;
  case 8: assert(cmd.b<=net1::Chunk);value=call(12,{cmd.a,Data,cmd.b,cmd.c});if(value!=0xffffffffu)bytes=net1::lobby::hex(&app->getMemory<uint8_t>(Data),value);break;
  case 9: {
   assert(cmd.bytes.size()%4==0&&cmd.bytes.size()/4<=64);const U count=cmd.bytes.size()/4;
   app->getMemory<U>(ReadSet)=count;std::memcpy(&app->getMemory<uint8_t>(ReadSet+4),cmd.bytes.data(),cmd.bytes.size());
   app->getMemory<U>(Timeout)=app->getMemory<U>(Timeout+4)=0;
   value=call(10,{0,ReadSet,0,0,Timeout});if(value!=0xffffffffu)for(U i=0;i<U(app->getMemory<U>(ReadSet));++i)ready.push_back(app->getMemory<U>(ReadSet+4+4*i));break;
  }
  case 10: value=call(22,{cmd.a});break;
  case 11: value=call(6,{cmd.a,cmd.b});break;
  case 12: app->getMemory<U>(Length)=16;value=call(15,{cmd.a,Address,Length});break;
  case 13: app->getMemory<U>(Length)=cmd.b;value=call(4,{cmd.a,0x8004667e,Length});break;
  default: assert(false);
  }
  const U error=call(14,{});
  std::printf("NET4A-RESULT {\"id\":%u,\"op\":%u,\"value\":%u,\"error\":%u,\"ip\":%u,\"port\":%u,\"hex\":\"%s\",\"ready\":[",cmd.id,cmd.op,value,error,U(app->getMemory<U>(Address+4)),unsigned(app->getMemory<uint8_t>(Address+2))*256+unsigned(app->getMemory<uint8_t>(Address+3)),bytes.c_str());
  for(size_t i=0;i<ready.size();++i)std::printf("%s%u",i?",":"",ready[i]);std::puts("]}");std::fflush(stdout);
 }
 {std::lock_guard<std::mutex> l(net1::transport.mutex);assert(net1::transport.streams.empty());}
 assert(U(app->getMemory<U>(0x7a22e0))==0&&uint16_t(app->getMemory<uint16_t>(0x7a2276))==0&&uint16_t(app->getMemory<uint16_t>(0x7a22da))==0&&U(app->getMemory<U>(0x79c1a4))==0);
 // No participants or barrier state have been fabricated by this transport test.
 std::puts("NET4A-PASS transport commands completed; no EA lobby or race executed");std::fflush(stdout);
}
}
extern "C" {
EMSCRIPTEN_KEEPALIVE void net4a_init(unsigned fixed){net1::transport.wire=probe::emit;net1::roleOverride=int(fixed);}
EMSCRIPTEN_KEEPALIVE void net4a_receive(const uint8_t* p,unsigned n){net1::Message m;assert(net1::Message::decode(p,n,m));if(!net1::roleControl(m))net1::transport.receive(m);}
EMSCRIPTEN_KEEPALIVE const uint8_t* net4a_take(){static std::vector<uint8_t> result;std::lock_guard<std::mutex> l(probe::wireMutex);if(probe::outgoing.empty())return nullptr;auto data=std::move(probe::outgoing.front());probe::outgoing.pop_front();result.resize(data.size()+4);const uint32_t n=data.size();std::memcpy(result.data(),&n,4);std::memcpy(result.data()+4,data.data(),n);return result.data();}
EMSCRIPTEN_KEEPALIVE void net4a_command(unsigned id,unsigned op,unsigned a,unsigned b,unsigned c,const uint8_t* p,unsigned n){assert(n<=net1::Chunk);probe::Command cmd{id,op,a,b,c,{}};if(n)cmd.bytes.assign(p,p+n);{std::lock_guard<std::mutex> l(probe::commandsMutex);probe::commands.push_back(std::move(cmd));}probe::changed.notify_one();}
}
int main(){assert(SDL_Init(SDL_INIT_EVENTS));{probe::App app;app.enableFairExecutionAdmission();app.registerMethod(0x600000,{"transport-only commands",probe::exercise});x86::CPU cpu{};app.runThread(cpu,0x600000);}SDL_Quit();}
