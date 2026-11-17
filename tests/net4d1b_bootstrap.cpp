// Test-only execution of real native frontend asset initialization in MEMFS.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <fstream>
#include <map>
#include <memory>
#include <lib/thread.h>
#include <lib/file.h>
#include "../experiments/net1/guest.cpp"
#include <net2h_fixture.h>

namespace net2h {
using U=uint32_t;
static std::map<U,std::unique_ptr<win32::MemMap>> allocated;
static std::map<U,unsigned> visits;
void boundary(WinApplication* app,x86::CPU& cpu,U pc){
 if(pc==0x4e1620){
  assert(app->executionContextHeld(cpu)&&cpu.edx>0&&cpu.edx<=0x200000);
  auto block=std::make_unique<win32::MemMap>(cpu.edx);const U base=block->getBlockStart();
  assert(!allocated.count(base));allocated.emplace(base,std::move(block));cpu.eax=base;cpu.esp+=4;return;
 }
 if(pc==0x4e1890){assert(allocated.erase(cpu.eax)==1);cpu.eax=0;cpu.esp+=4;return;}
 std::fprintf(stderr,"NET4D1B-BOUNDARY {\"pc\":%u,\"eax\":%u,\"edx\":%u,\"ebx\":%u,\"esp\":%u,\"catalogHead\":%u}\n",pc,U(cpu.eax),U(cpu.edx),U(cpu.ebx),U(cpu.esp),U(app->getMemory<U>(0x554f70)));
 std::fflush(nullptr);std::exit(78);
}
void observe(WinApplication* app,x86::CPU& cpu,U pc){
 if(pc==0x49e6e8||pc==0x49e800||pc==0x49ef95)net1::nativeRoleCheckpoint(app,cpu,pc);
 if(pc==0x49e929)net1::joinAdmission(app,cpu);
 const unsigned count=++visits[pc];
 if(count<=2)std::fprintf(stderr,"NET4D1B-NATIVE {\"pc\":%u,\"visit\":%u,\"eax\":%u,\"edx\":%u,\"catalogHead\":%u}\n",pc,count,U(cpu.eax),U(cpu.edx),U(app->getMemory<U>(0x554f70)));
}
}

namespace bootstrap {
using U=uint32_t;
static bool menu=false;
class App:public win32::WinApplication{
public:App(const std::vector<x86::reg8>& image):WinApplication("nfs3.exe",0x400000,{{image.data(),0x400000,U(image.size())}}){}
};
static void run(win32::WinApplication* app,x86::CPU& cpu){
 net2h::installNative(app);net1::install(*app);
 net2h::enterOriginalCrt(app,cpu);
 std::printf("NET4D1B-CRT {\"threadData\":%u,\"esp\":%u,\"ebp\":%u}\n",U(app->getMemory<U>(0x9f642c)),U(cpu.esp),U(cpu.ebp));std::fflush(stdout);
 assert(U(app->getMemory<U>(0x9f642c))!=0);
 const auto invoke=[&](U fn,U eax=0,U edx=0){
  const auto before=cpu;cpu.eax=eax;cpu.edx=edx;cpu.esp-=4;app->dynamic_call(fn,cpu);
  assert(cpu.esp==before.esp);const U result=cpu.eax;cpu=before;
  std::printf("NET4D1B-RETURN {\"function\":%u,\"result\":%u,\"catalogHead\":%u,\"catalogCount\":%u}\n",fn,result,U(app->getMemory<U>(0x554f70)),U(app->getMemory<U>(0x5f3cc8)));std::fflush(stdout);
  return result;
 };
 invoke(0x4f1c70);
 // Original WinMain order 4a3e3f/44/49. These routines, not the harness,
 // derive paths, language and resource directories from the real INI/defaults.
 invoke(0x4a6e10);invoke(0x4a6e68);invoke(0x4a6ec4);
 const auto carRoot=net1::lobby::quoted(&app->getMemory<uint8_t>(0x7a28b4),128);
 std::printf("NET4D1B-PATHS {\"carRoot\":%s,\"languageIndex\":%u}\n",carRoot.c_str(),U(app->getMemory<U>(0x7a3a50)));std::fflush(stdout);
 // DirectInput initialization is a preceding startup sibling, not a catalog
 // replacement. The asset loader itself must execute all of its dependencies.
 invoke(0x43bcf0);invoke(0x439d90);
 const U count=invoke(0x438bd0),metadata=invoke(0x439a50);
 assert(count>0&&count<=50&&metadata!=0);
 std::printf("NET4D1B-CATALOG {\"count\":%u,\"firstMetadata\":%u,\"insertions\":%u}\n",count,metadata,net2h::visits[0x438b90]);
 for(U i=0;i<count;++i){
  const U car=invoke(0x439520,i);assert(win32::MemMap::containsRange(car,16));
  std::printf("NET4D1B-CAR {\"ordinal\":%u,\"identifierHex\":\"",i);
  for(unsigned j=0;j<16;++j)std::printf("%02x",unsigned(uint8_t(app->getMemory<uint8_t>(car+j))));std::puts("\"}");
 }
 if(menu){
  // Same native text loader and menu parser as 44b278/44b2cc. Both consume
  // authentic resources. No widget or resource-success flag is constructed.
  invoke(0x4d1750,app->getMemory<U>(0x6fbb4c));
  std::printf("NET4D1B-TEXT {\"table\":%u}\n",U(app->getMemory<U>(0x563a80)));std::fflush(stdout);
  const U parsed=invoke(0x449510,0x537944,1);
  const U button=invoke(0x442a40,0x6040d0,0x53a9cc);
  assert(parsed==1&&button!=0);
  std::printf("NET4D1B-MENU {\"parsed\":%u,\"menus\":%u,\"racenow\":%u}\n",parsed,U(app->getMemory<U>(0x660bb0)),button);std::fflush(stdout);
 }
 std::puts("NET4D1B-ASSET-PASS: original asset component returned; network Ready/Start covered only by the N-VM executable");std::fflush(stdout);
}
}

int main(int argc,char** argv){
 assert(argc==2);assert(std::strcmp(argv[1],"catalog")==0||std::strcmp(argv[1],"menu")==0);
 bootstrap::menu=std::strcmp(argv[1],"menu")==0;
 assert(SDL_Init(SDL_INIT_EVENTS));
 win32::File::setDataDirectory("/game");win32::File::setCdDirectory("/game");
 std::ifstream input("/guest-image.bin",std::ios::binary);assert(input.good());
 std::vector<x86::reg8> image((std::istreambuf_iterator<char>(input)),{});
 {bootstrap::App app(image);app.enableFairExecutionAdmission();
  app.registerMethod(0x600000,{"NET4D1B native frontend probe",bootstrap::run});
  x86::CPU cpu{};app.runThread(cpu,0x600000);
  // MemMap::fini in App's destructor also owns the global map registry. Release
  // harness unique_ptr owners while that registry is still alive, never twice.
  net2h::allocated.clear();}
 SDL_Quit();return 0;
}
