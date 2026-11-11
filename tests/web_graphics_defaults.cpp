#include <web_graphics_defaults.h>
#include <SDL3/SDL.h>
#include <array>
#include <cstring>
#include <cstdio>
#include "graphics_defaults_fixture.h"

namespace defaults_fixture {
static unsigned accepted=0, defaults=0;
void Methods::sub_472230(win32::WinApplication*,x86::CPU& cpu) {++accepted;cpu.esp+=4;}
void Methods::sub_472404(win32::WinApplication* app,x86::CPU& cpu) {
    std::memset(&app->getMemory<char>(0x6fbb40),0,0x20f0);cpu.esp+=4;
}
void Methods::sub_4723f0(win32::WinApplication* app,x86::CPU& cpu) {
    app->getMemory<uint32_t>(0x6fbb40)=0x20f0;
    app->getMemory<uint32_t>(0x6fbb44)=6;cpu.esp+=4;
}
void Methods::sub_472d10(win32::WinApplication* app,x86::CPU& cpu) {
    ++defaults;app->getMemory<uint32_t>(0x6fbc18)=640|(480<<16);cpu.esp+=4;
}
// Controls/audio services are outside this graphics decision fixture.
void Methods::sub_485880(win32::WinApplication*,x86::CPU& cpu) {cpu.esp+=4;}
void Methods::sub_472298(win32::WinApplication*,x86::CPU& cpu) {cpu.esp+=4;}
void Methods::sub_472248(win32::WinApplication*,x86::CPU& cpu) {cpu.esp+=4;}
}
class DefaultsApp: public win32::WinApplication {
public: DefaultsApp(): WinApplication("graphics-defaults",0x400000,{{nullptr,0x400000,0x300000}}) {}
};
int main() {
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        DefaultsApp app;win32::MemMap stack(4096);x86::CPU cpu{};cpu.init(0,0);
        cpu.esp=stack.getBlockStart()+2048;
        auto* config=&app.getMemory<unsigned char>(0x6fbb40);
        // Missing record: native fallback reaches all eight defaults.
        std::memset(config,0,0x20f0);
        defaults_fixture::Methods::load(&app,cpu);
        NFS2_ASSERT(defaults_fixture::defaults==1 && defaults_fixture::accepted==0);
        const uint32_t addresses[]={0x6fbc18,0x6fbc24,0x6fbc20,0x6fbc1c,0x6fbc30,0x6fbc2c,0x6fd1d8,0x6fbc28};
        const uint32_t expected[]={1920|(1080<<16),1,1,0,0,0,0,0};
        for(unsigned i=0;i<8;++i)NFS2_ASSERT(app.getMemory<uint32_t>(addresses[i])==expected[i]);
        // Helper writes exactly the eight words; CPU/stack are not arguments.
        std::array<unsigned char,0x20f0> before,after;
        std::memset(config,0xa5,0x20f0);std::memcpy(before.data(),config,before.size());
        auto savedCpu=cpu;nfs3hp::applyGlide3GraphicsDefaults(app);
        NFS2_ASSERT(!std::memcmp(&cpu,&savedCpu,sizeof(cpu)));
        std::memcpy(after.data(),config,after.size());
        for(unsigned i=0;i<8;++i)std::memcpy(before.data()+addresses[i]-0x6fbb40,&expected[i],4);
        NFS2_ASSERT(before==after);
        // Existing config is authoritative, including legitimate Off/Low/zero.
        app.getMemory<uint32_t>(0x6fbb40)=0x20f0;app.getMemory<uint32_t>(0x6fbb44)=6;
        for(unsigned i=0;i<8;++i)app.getMemory<uint32_t>(addresses[i])=i<3?0:2;
        app.getMemory<uint32_t>(0x6fbc18)=800|(600<<16);
        std::memcpy(before.data(),config,before.size());
        for(unsigned restart=0;restart<3;++restart){
            std::memcpy(config,before.data(),before.size());
            defaults_fixture::Methods::load(&app,cpu);
            NFS2_ASSERT(!std::memcmp(config,before.data(),before.size()));
        }
        NFS2_ASSERT(defaults_fixture::defaults==1 && defaults_fixture::accepted==3);
        // Native incompatible-version branch, not a value-based migration.
        app.getMemory<uint32_t>(0x6fbb44)=5;
        defaults_fixture::Methods::load(&app,cpu);
        NFS2_ASSERT(defaults_fixture::defaults==2);
        // Invalid block header uses the whole-record native fallback.
        app.getMemory<uint32_t>(0x6fbb40)=0x20ef;
        defaults_fixture::Methods::load(&app,cpu);
        NFS2_ASSERT(defaults_fixture::defaults==3);
        std::puts("GRAPHICS-DEFAULTS-PASS: native decision, eight fields, saved Low/Off, repeated restore, legacy/header fallback; I/O services doubled");
    }
    SDL_Quit();return 0;
}
