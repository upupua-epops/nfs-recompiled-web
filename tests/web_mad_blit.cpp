#include <lib/winapp.h>
#include <SDL3/SDL.h>
#include <native_mad_blit.h>
#include <cstdio>
class App:public win32::WinApplication {public:App():WinApplication("mad-blit-test",0x400000,{{nullptr,0x400000,0x600000}}) {}};
int main(int argc,char** argv) {
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        App app;mad_fixture::constants(app);win32::MemMap pixels(640*480*2),source(320*240*2),tables(8192),stack(16384);
        auto u=[&](uint32_t p){return app.getMemory<uint32_t>(p);};
        auto set=[&](uint32_t p,uint32_t v){app.getMemory<uint32_t>(p)=v;};
        set(0x565000,0);set(0x565004,0);set(0x565008,640);set(0x56500c,480);
        set(0x565010,16);set(0x565014,pixels.getBlockStart());set(0x56501c,1280);
        set(0x565020,tables.getBlockStart());set(0x565024,tables.getBlockStart()+4096);
        for(unsigned i=0;i<640;++i)set(tables.getBlockStart()+4096+4*i,i*2);
        for(unsigned i=0;i<480;++i)set(tables.getBlockStart()+4*i,i*1280);
        for(unsigned i=0;i<320*240/2;++i)set(source.getBlockStart()+i*4,0xffff8080);
        x86::CPU cpu{};cpu.eax=0;cpu.edx=0;cpu.ebx=source.getBlockStart();cpu.ecx=320;cpu.esp=stack.getBlockStart()+8192;
        set(cpu.esp+4,240);set(cpu.esp+8,1);const auto sp=cpu.esp;
        if(argc>1)compiled_mad_fixture::Methods::sub_4fdc90(&app,cpu);else mad_fixture::Methods::sub_4fdc90(&app,cpu);
        unsigned nonzero=0;for(unsigned i=0;i<640*480;++i)nonzero+=uint16_t(app.getMemory<uint16_t>(pixels.getBlockStart()+i*2))!=0;
        std::fprintf(stderr,"[mad-native-blit] return=0x%x stackDelta=%u nonblack=%u first=0x%x LUTbits=%u\n",cpu.eax,cpu.esp-sp,nonzero,unsigned(app.getMemory<uint16_t>(pixels.getBlockStart())),uint32_t(u(0x9f6418)));
        NFS2_ASSERT(cpu.eax==0 && cpu.esp==sp+12 && nonzero>0);
    }
    NFS2_USE(argv);SDL_Quit();std::puts("MAD-NATIVE-BLIT-PASS: real native YUV conversion and scaling, no game main or graphics; no color-fidelity claim");return 0;
}
