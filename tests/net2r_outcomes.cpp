#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <SDL3/SDL.h>
#include <winapi/kernel32.h>
#include <winapi/wrapper.h>
#include "outcome_fixture.h"
class App:public win32::WinApplication {
public: App():WinApplication("outcome branches",0x400000,{{nullptr,0x400000,0x500000}}){}
};
int main(){
 assert(SDL_Init(SDL_INIT_EVENTS));
 {
  App app;app.registerMethod(0x600000,{"outcome fixture",[](win32::WinApplication* a,x86::CPU& c){
   using namespace net1::barriers;
   constexpr uint32_t critical=0x803000,connection=0x804000,frame=0x805000;
   a->registerMethod(0x600001,{"real LeaveCriticalSection",win32::Wrapper<decltype(&win32::kernel32::LeaveCriticalSection),&win32::kernel32::LeaveCriticalSection>::stdcall});
   win32::kernel32::InitializeCriticalSection(a,c,&a->getMemory<win32::Mutex*>(critical));
   a->getMemory<uint32_t>(0x55ecb8)=critical;a->getMemory<uint32_t>(0x534588)=0x600001;
   a->getMemory<uint16_t>(0x7a22da)=1; // These are original HOST outcome branches.
   a->getMemory<uint32_t>(0x7a21f4)=connection;
   const auto before=c;c.ebp=frame;c.esi=1;c.esp=frame-64;
   a->getMemory<uint32_t>(frame-4)=7;
   auto tail=[&]{
    win32::kernel32::EnterCriticalSection(a,c,&a->getMemory<win32::Mutex*>(critical));
    outcome_fixture::tail(a,c);
   };
   // Explicit branch fixtures, not paired messages or simulated successful callbacks.
   checkpoint(a,c,0x4a6a10);a->getMemory<uint16_t>(0x7a22bc)=7;tail();
   assert(ackMatches==1&&a->getMemory<uint16_t>(0x7a22bc)==0);
   checkpoint(a,c,0x4a6a10);c.edi=100;a->getMemory<uint32_t>(0x79c1a4)=101;c.edx=2;
   outcome_fixture::deadline(a,c);assert(timeoutExits==1);
   assert(a->getMemory<uint16_t>(frame-6)==12);tail();assert(ackMatches==1);
   checkpoint(a,c,0x4a6a10);a->getMemory<uint32_t>(connection+36)=0;
   outcome_fixture::inactive(a,c);assert(inactiveExits==1);tail();assert(ackMatches==1);
   const std::string s=snapshot();
   assert(s.find("native-timeout")!=std::string::npos&&s.find("peer-inactive")!=std::string::npos);
   assert(s.find("peer-wait-exit")!=std::string::npos);
   c=before;win32::kernel32::DeleteCriticalSection(a,c,&a->getMemory<win32::Mutex*>(critical));
   std::puts("NET2R-OUTCOMES-PASS: original ACK compare/clear, expired-deadline identifier12 construction and inactive-peer branches distinguished; synthetic branch preconditions, no network or live clock modification");
  }});x86::CPU c{};app.runThread(c,0x600000);
 }
 SDL_Quit();return 0;
}
