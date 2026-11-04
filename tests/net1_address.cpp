// Actual translated address conversion + actual PE IAT + NET-1 Winsock ABI.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <SDL3/SDL.h>
#include <lib/winapp.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../experiments/net1/guest.h"
#include <net1_address_fixture.h>
namespace net1::fixture {void ready();}
static void stopBeforeFault(win32::WinApplication*, x86::CPU& c, uint32_t pc) {
    assert(pc==0x43f6f0);c.terminate=true;
}
namespace net1_address_original {void observe(WinApplication* a,x86::CPU& c,uint32_t pc){stopBeforeFault(a,c,pc);}}
namespace net1_address_corrected {void observe(WinApplication* a,x86::CPU& c,uint32_t pc){stopBeforeFault(a,c,pc);}}
class App:public win32::WinApplication {public:App():WinApplication("NET-1 address ABI",0x400000,{{nullptr,0x400000,0x500000}}){}};
static void missing(win32::WinApplication*,x86::CPU&){std::abort();}
static void exercise(win32::WinApplication* a,x86::CPU& c) {
    for(unsigned i=0;i<25;++i)a->registerMethod(0x400a83+i,{"fixture placeholder",missing});
    a->registerMethod(0x400ab5,{"unused metrics",missing});net1::install(*a);net1::fixture::ready();
    net1_address_original::installIat(a);
    // These actual IAT entries must never be reassigned to disguise a call ABI.
    assert(a->getMemory<uint32_t>(0x53468c)==0x400a85);
    assert(a->getMemory<uint32_t>(0x534694)==0x400a87);
    a->getMemory<uint32_t>(0x55e71c)=2;a->getMemory<uint16_t>(0x6fd1dc)=9803;
    a->getMemory<uint32_t>(0x7a0398)=0x440000;a->getMemory<uint32_t>(0x7a039c)=0;
    a->getMemory<uint32_t>(0x440038)=0x4f7670;
    a->registerMethod(0x4f7670,{"fixture converter placeholder",missing});
    for(bool corrected:{false,true}) {
        a->replaceMethod(0x4f7670,{"real translated converter",corrected?
            net1_address_corrected::Methods::sub_4f7670:net1_address_original::Methods::sub_4f7670});
        std::memcpy(&a->getMemory<char>(0x558b58),"10.0.0.1",9);
        c.terminate=false;c.esp=0x480000;c.eax=1;c.edx=0x480080;c.ecx=0;
        c.ebx=2;c.ebp=0x450000;c.esi=0;c.edi=0x6fd2fc;
        // Realistic nonzero stale callback locals expose the shifted POPs.
        a->getMemory<uint32_t>(c.esp-44)=0x407f3c00;
        a->getMemory<uint32_t>(c.esp-40)=0x007f4053;
        if(corrected)net1_address_corrected::Methods::sub_43f680(a,c);
        else net1_address_original::Methods::sub_43f680(a,c);
        assert(c.terminate); // Deliberately before the faulting write / next UI subsystem.
        if(!corrected) {
            assert(c.esp==0x480000-44+8);assert(c.ebx==0x407f3c00);
            assert(!win32::MemMap::containsRange(c.ebx,1));
            std::puts("NET1-ADDRESS-BEFORE: reproduced +8-byte ESP drift and invalid EBX at 43f6f0 with real IAT");
        } else {
            assert(c.esp==0x480000-44);assert(c.ebx==0x480080);assert(c.ebp==0x480000-20);
            assert(c.ecx==0x558b58&&c.esi==0x558b60&&c.edi==0x6fbb7e);
            assert(a->getMemory<uint16_t>(c.ebp-24)==2);
            assert(a->getMemory<uint16_t>(c.ebp-22)==0x4b26);
            assert(a->getMemory<uint32_t>(c.ebp-20)==0x0100000a);
            assert(a->getMemory<uint32_t>(0x534694)==0x400a87);
            std::puts("NET1-ADDRESS-AFTER: original stack/frame/output pointer preserved; AF_INET, port9803 and IP10.0.0.1 correct; ioctl IAT unchanged");
        }
    }
}
int main(){assert(SDL_Init(SDL_INIT_EVENTS));{App a;a.enableFairExecutionAdmission();a.registerMethod(0x600000,{"address ABI regression",exercise});x86::CPU c{};a.runThread(c,0x600000);}SDL_Quit();}
