// Whole original EA lobby routines. Fatal boundaries are NOT successful stubs.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <fstream>
#include <memory>
#include <map>
#include <condition_variable>
#include <lib/thread.h>
#include "../experiments/net1/guest.cpp"
#include <net2h_fixture.h>
namespace net2h {
using U=uint32_t;
static std::map<U,std::unique_ptr<win32::MemMap>> allocated;
static unsigned observations=0;
static std::array<unsigned,19> dispatches{};
static unsigned sessionsApplied=0,joinsReturned=0,disconnects=0;
void boundary(WinApplication* app,x86::CPU& cpu,U pc){
 if(pc==0x4e1620){assert(app->executionContextHeld(cpu)&&cpu.edx>0&&cpu.edx<=0x200000);auto block=std::make_unique<win32::MemMap>(cpu.edx);const U base=block->getBlockStart();assert(!allocated.count(base));allocated.emplace(base,std::move(block));cpu.eax=base;cpu.esp+=4;return;}
 if(pc==0x4e1890){assert(allocated.erase(cpu.eax)==1);cpu.eax=0;cpu.esp+=4;return;}
 std::fprintf(stderr,"NET4B-UNAVAILABLE pc=0x%x eax=0x%x edx=0x%x ebx=0x%x\n",pc,U(cpu.eax),U(cpu.edx),U(cpu.ebx));std::abort();
}
void observe(WinApplication* app,x86::CPU& cpu,U pc){
 if(pc==0x49e6e8||pc==0x49e800||pc==0x49ef95)net1::nativeRoleCheckpoint(app,cpu,pc);
 if(pc==0x49e91f||pc==0x49e970)net1::joinCheckpoint(app,cpu,pc);
 if(pc==0x4f6746||pc==0x4a6440||pc==0x4a645e||pc==0x4a68d0)net1::receiveCheckpoint(app,cpu,pc);
 if(pc==0x49e929)net1::joinAdmission(app,cpu);
 if(pc==0x4a645e&&cpu.ecx<dispatches.size())++dispatches[cpu.ecx];
 if(pc==0x4a69be){assert(app->getMemory<uint16_t>(0x7a2296)==1);++sessionsApplied;}
 if(pc==0x49e970)++joinsReturned;
 if(pc==0x49ecf0)++disconnects;
 if(observations++<40){std::fprintf(stderr,"NET4B-NATIVE pc=0x%x tid=%u machines=%u host=%u\n",pc,win32::Thread::currentThreadId(),uint16_t(app->getMemory<uint16_t>(0x7a2276)),uint16_t(app->getMemory<uint16_t>(0x7a22da)));}
}
}
namespace lobbytest {
using U=uint32_t;struct Command{U id,op;};static std::mutex mutex;static std::condition_variable changed;static std::deque<Command> commands;
class App:public win32::WinApplication{public:App(const std::vector<x86::reg8>& image):WinApplication("NET4B original lobby",0x400000,{{image.data(),0x400000,U(image.size())}}){}};
static const char* player;
static void exercise(win32::WinApplication* app,x86::CPU& cpu){
 net2h::installNative(app);net1::install(*app);
 auto invoke=[&](U fn,U eax=0,U edx=0,U ecx=0,U ebx=0){const auto before=cpu;cpu.eax=eax;cpu.edx=edx;cpu.ecx=ecx;cpu.ebx=ebx;cpu.esp-=4;app->dynamic_call(fn,cpu);assert(cpu.esp==before.esp);const U value=cpu.eax;cpu=before;return value;};
 // Explicit frontend inputs only; no machine/player/session/ACK construction.
 std::strcpy(&app->getMemory<char>(0x6fd2fc),player);std::strcpy(&app->getMemory<char>(0x6fbb7e),"10.0.0.1");
 std::fprintf(stderr,"NET4B-INIT original clock (native caller 4b5ccf, EAX128), then provider registration\n");invoke(0x4f1c70);invoke(0x48eff0,128);assert(U(app->getMemory<U>(0x5643d8))==128);invoke(0x49f150);
 std::puts("NET4B-READY");std::fflush(stdout);
 for(;;){Command cmd;app->unlockContext(cpu);{std::unique_lock<std::mutex> l(mutex);changed.wait(l,[]{return !commands.empty();});cmd=commands.front();commands.pop_front();}app->lockContext(cpu);
  U result=0;
  switch(cmd.op){
  case 0:invoke(0x4a65e0);invoke(0x48ef50);return;
  case 1:result=invoke(0x49e5f0,0x6fd2fc,2);break;
  case 2:result=invoke(0x49e9d0,0x6fbb7e);break;
  case 3:result=invoke(0x49ea70,0x6fbb7e,0x804000);break;
  case 4:result=invoke(0x49e800,0x804000);break;
  case 5:result=invoke(0x49eae0);break;
  case 6:result=invoke(0x4a65e0);break;
  default:assert(false);
  }
  std::printf("NET4B-EVENTS {\"id\":%u,\"sessionsApplied\":%u,\"joinsAdvanced\":%u,\"disconnects\":%u,\"dispatches\":[",cmd.id,net2h::sessionsApplied,net2h::joinsReturned,net2h::disconnects);
  for(unsigned i=0;i<net2h::dispatches.size();++i)std::printf("%s%u",i?",":"",net2h::dispatches[i]);std::puts("]}");
  net1::lobby::Snapshot s;assert(net1::lobby::capture([&](U p,void* data,size_t n){if(!win32::MemMap::containsRange(p,n))return false;std::memcpy(data,&app->getMemory<uint8_t>(p),n);return true;},s));
  std::printf("NET4B-RESULT {\"id\":%u,\"result\":%u,\"state\":%s,\"transport\":%s}\n",cmd.id,result,net1::lobby::json(s).c_str(),net1::receiveSnapshot());std::fflush(stdout);
 }
}
}
extern "C" EMSCRIPTEN_KEEPALIVE void net4b_command(unsigned id,unsigned op){std::lock_guard<std::mutex> l(lobbytest::mutex);lobbytest::commands.push_back({id,op});lobbytest::changed.notify_one();}
int main(int argc,char** argv){assert(argc==3);assert(std::strcmp(argv[1],"host")==0||std::strcmp(argv[1],"client")==0);lobbytest::player=argv[2];assert(std::strlen(lobbytest::player)<=10);assert(SDL_Init(SDL_INIT_EVENTS));std::ifstream input("/guest-image.bin",std::ios::binary);assert(input.good());std::vector<x86::reg8> image((std::istreambuf_iterator<char>(input)),{});{lobbytest::App app(image);app.enableFairExecutionAdmission();app.registerMethod(0x600000,{"original lobby control",lobbytest::exercise});x86::CPU cpu{};app.runThread(cpu,0x600000);}SDL_Quit();}
