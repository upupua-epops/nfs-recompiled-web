#include <lib/winapp.h>
#include <winapi/com.h>
#include <winapi/dinput.h>
#include <winapi/dinput/idirectinput2.h>
#include <winapi/ddraw.h>
#include <winapi/dsound.h>
#include <winapi/dsound/idirectsound.h>
#include <winapi/kernel32.h>
#include <winapi/wrapper.h>
#include <SDL3/SDL.h>
#include <native_input_init.h>
#include <array>
#include <cstdio>
#include <cstring>

static unsigned initEntries=0,acquireEntries=0,creates=0,boundaries=0;
static bool expectBroken=false;
namespace input_fixture {
void observe(win32::WinApplication* app,x86::CPU& cpu,uint32_t pc) {
    if(pc==0x434f20)++initEntries;
    if(pc==0x4350a0)++acquireEntries;
    if(pc==0x4350c8)++boundaries;
    std::fprintf(stderr,"[input-flow] pc=0x%x state=0x%x esp=0x%x init=%u acquire=%u boundary=%u\n",pc,uint32_t(app->getMemory<uint32_t>(0x554ee4)),cpu.esp,initEntries,acquireEntries,boundaries);
    // Test observer stops the intentionally broken reproduction after two real
    // NULL-success cycles; this is never installed in the game or its fix.
    if(expectBroken && pc==0x434f20 && initEntries==3)cpu.terminate=true;
}
}
static void create(win32::WinApplication* app,x86::CPU& cpu) {
    const uint32_t sp=cpu.esp,out=app->getMemory<uint32_t>(sp+12);
    std::fprintf(stderr,"[input-create] hinst=%u version=0x%x output=0x%x outer=%u before=0x%x\n",uint32_t(app->getMemory<uint32_t>(sp+4)),uint32_t(app->getMemory<uint32_t>(sp+8)),out,uint32_t(app->getMemory<uint32_t>(sp+16)),uint32_t(app->getMemory<uint32_t>(out)));
    win32::Wrapper<decltype(&win32::dinput::DirectInputCreateA),&win32::dinput::DirectInputCreateA>::stdcall(app,cpu);++creates;
    NFS2_ASSERT(cpu.esp==sp+20);
    std::fprintf(stderr,"[input-created] HRESULT=0x%x output=0x%x popped=20\n",cpu.eax,uint32_t(app->getMemory<uint32_t>(out)));
}
class App:public win32::WinApplication {
public:App():WinApplication("input-init-probe.exe",0x400000,{{nullptr,0x400000,0x240000}}) {
    registerMethod(0x70000000,{"actual GetModuleHandleA",win32::Wrapper<decltype(&win32::kernel32::GetModuleHandleA),&win32::kernel32::GetModuleHandleA>::stdcall});
    registerMethod(0x70000004,{"actual traced DirectInputCreateA",create});
    getMemory<uint32_t>(0x53454c)=0x70000000;getMemory<uint32_t>(0x5347b8)=0x70000004;
}};
int main(int argc,char** argv) {
    expectBroken=argc>1 && !std::strcmp(argv[1],"--expect-missing-pool");
    const bool ddrawFirst=argc>1 && !std::strcmp(argv[1],"--ddraw-first");
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        App app;x86::CPU cpu{};win32::MemMap stack(16384);const uint32_t sp=stack.getBlockStart()+8192;
        cpu.eax=0x11;cpu.ebx=0x22;cpu.ecx=0x33;cpu.edx=0x44;cpu.esi=0x55;cpu.edi=0x66;cpu.ebp=0x77;cpu.esp=sp;
        const std::array<uint32_t,6> saved{cpu.ebx,cpu.ecx,cpu.edx,cpu.esi,cpu.edi,cpu.ebp};
        uint32_t draw=0;
        if(ddrawFirst)NFS2_ASSERT(win32::ddraw::DirectDrawCreate(&app,cpu,nullptr,&draw,nullptr)==0 && draw);
        if(argc>1 && !std::strcmp(argv[1],"--dsound-first")) {
            win32::Packed<win32::dsound::IDirectSound> sound;
            NFS2_ASSERT(win32::dsound::DirectSoundCreate(&app,cpu,nullptr,&sound,nullptr)==0 && uint32_t(sound));
        }
        input_fixture::Methods::sub_434f20(&app,cpu);
        if(expectBroken) {
            NFS2_ASSERT(cpu.terminate && initEntries==3 && acquireEntries==2 && creates==2 && !boundaries && app.getMemory<uint32_t>(0x554ee4)==0);
            std::puts("INPUT-INIT-BROKEN-REPRODUCED: two real NULL-success creates -> native acquire -> recursive initializer; observer stopped before host stack overflow");
        } else {
            const auto input=app.getMemory<uint32_t>(0x554ee4);
            NFS2_ASSERT(!cpu.terminate && input && app.getMemory<uint32_t>(input) && creates==1 && initEntries==1 && acquireEntries==1 && boundaries==1 && cpu.esp==sp+4);
            NFS2_ASSERT((saved==std::array<uint32_t,6>{cpu.ebx,cpu.ecx,cpu.edx,cpu.esi,cpu.edi,cpu.ebp}));
            // Repeated native initialization must preserve the published object.
            cpu.esp=sp;input_fixture::Methods::sub_434f20(&app,cpu);NFS2_ASSERT(creates==1 && app.getMemory<uint32_t>(0x554ee4)==input && cpu.esp==sp+4);
            const auto vtable=app.getMemory<uint32_t>(input);
            NFS2_ASSERT(win32::com::InitialiseComMemory(&app)); // cannot invalidate the live object
            uint32_t laterDraw=0;NFS2_ASSERT(win32::ddraw::DirectDrawCreate(&app,cpu,nullptr,&laterDraw,nullptr)==0 && laterDraw && laterDraw!=input);
            NFS2_ASSERT(app.getMemory<uint32_t>(input)==vtable && app.getMemory<uint32_t>(0x554ee4)==input);
            // Release then allocate again proves free-list reuse without pool reset.
            cpu.esp=sp;app.getMemory<uint32_t>(sp+4)=input;app.dynamic_call(app.getMemory<uint32_t>(vtable+8),cpu);NFS2_ASSERT(!cpu.eax && cpu.esp==sp+8);
            win32::Packed<win32::dinput::IDirectInput2> again;
            NFS2_ASSERT(win32::dinput::DirectInputCreateA(&app,cpu,1,0x500,&again,nullptr)==0 && uint32_t(again)==input);
            std::puts("INPUT-INIT-PASS: native bytes, real stdcall imports, published DirectInput object, no recursive reentry, preserved registers/stack, repeated initialization, late DirectDraw and free-list reuse");
        }
    }
    SDL_Quit();return 0;
}
