// Native driver descriptor construction/upload forwarding only. No graphics,
// game main, audio, resource loader, timers, or browser is executed.
#include <native_mipmap.h>
#include <SDL3/SDL.h>
#include <array>
#include <cstdio>
#include <cstring>

class MipApp:public win32::WinApplication {
public:
    MipApp():WinApplication("mipmap-descriptor-probe",0x400000,{{nullptr,0x400000,0x800000}}){}
    unsigned descriptor=0,allocations=0,uploads=0;
    std::array<unsigned,4> calculated{};
    std::array<unsigned,5> uploaded{};
    unsigned word(unsigned p) {return getMemory<x86::reg32>(p);}
    static void calc(WinApplication* base,x86::CPU& cpu) {
        auto& app=*static_cast<MipApp*>(base);
        for(unsigned n=0;n<4;++n)app.calculated[n]=app.word(cpu.esp+4+n*4);
        // Model the CURRENT bridge's four-byte virtual token, not texture bytes
        // or successful GPU allocation. The real driver constructs the metadata.
        cpu.eax=4;cpu.esp+=20;
    }
    static void min(WinApplication* app,x86::CPU& cpu) {NFS2_USE(app);cpu.eax=4;cpu.esp+=8;}
    static void max(WinApplication* app,x86::CPU& cpu) {NFS2_USE(app);cpu.eax=16*1024*1024;cpu.esp+=8;}
    static void allocate(WinApplication* base,x86::CPU& cpu) {
        auto& app=*static_cast<MipApp*>(base);NFS2_ASSERT(cpu.eax==32);
        ++app.allocations;cpu.eax=app.descriptor;cpu.esp+=4; // Native register-call allocator convention.
    }
    static void download(WinApplication* base,x86::CPU& cpu) {
        auto& app=*static_cast<MipApp*>(base);++app.uploads;
        NFS2_ASSERT(app.word(cpu.esp+4)==0 && app.word(cpu.esp+12)==3);
        const auto info=app.word(cpu.esp+16);
        for(unsigned n=0;n<5;++n)app.uploaded[n]=app.word(info+n*4);
        NFS2_ASSERT(app.word(cpu.esp+8)==app.word(info+20));
        cpu.esp+=20;
    }
};

int main() {
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        MipApp app;win32::MemMap stack(8192),descriptor(4096),pixels(4096);
        app.descriptor=descriptor.getBlockStart();
        auto set=[&](unsigned p,unsigned v){app.getMemory<x86::reg32>(p)=v;};
        std::memcpy(&app.getMemory<unsigned char>(0xab3338),mipmap_fixture::tables,32);
        for(const auto& item:std::array<std::pair<unsigned,win32::Method>,5>{{
            {0x400100,{"modeled token size",&MipApp::calc}}, {0x400104,{"modeled TMU min",&MipApp::min}},
            {0x400108,{"modeled TMU max",&MipApp::max}}, {0xaa7cb0,{"modeled descriptor allocation",&MipApp::allocate}},
            {0x40010c,{"captured download, no GPU",&MipApp::download}}}})app.registerMethod(item.first,item.second);
        set(0xab46c4,0x400100);set(0xab46cc,0x400104);set(0xab46d0,0x400108);set(0xab46c8,0x40010c);
        unsigned cases=0;
        for(unsigned power=0;power<=8;++power)for(unsigned smaller=0;smaller<=power;++smaller)for(unsigned format:{3u,4u,7u}) {
            x86::CPU cpu{};cpu.init(0,0);const unsigned sp=stack.getBlockStart()+4096;cpu.esp=sp;
            set(0xab47a8,4);set(0xab2f28,0);
            for(unsigned i=0;i<5;++i)set(sp+4+i*4,std::array<unsigned,5>{1u<<power,1u<<power,format,0,smaller}[i]);
            mipmap_fixture::sub_aa54b0(&app,cpu);
            NFS2_ASSERT(!cpu.terminate && cpu.esp==sp+24 && cpu.eax==app.descriptor);
            const unsigned large=8-power,small=large+smaller,nativeFormat=format==3 ? 11 : format==4 ? 10 : 12;
            // grTexCalcMemRequired receives smallest enum first; source info
            // uses the same small/large field order, opposite numeric magnitude.
            if(app.calculated!=std::array<unsigned,4>{small,large,3,nativeFormat})
                std::printf("DESCRIPTOR-MISMATCH power=%u smaller=%u format=%u calc=%u,%u,%u,%u expected=%u,%u,3,%u\n",power,smaller,format,
                    app.calculated[0],app.calculated[1],app.calculated[2],app.calculated[3],small,large,nativeFormat);
            NFS2_ASSERT((app.calculated==std::array<unsigned,4>{small,large,3,nativeFormat}));
            NFS2_ASSERT(app.word(app.descriptor)==small && app.word(app.descriptor+4)==large);
            NFS2_ASSERT(app.word(app.descriptor+8)==3 && app.word(app.descriptor+12)==nativeFormat && app.word(app.descriptor+24)==3);
            // The real upload fragment forwards all supplied LODs/mask/data. It
            // does not synthesize mip levels; the mocked endpoint never reads pixels.
            cpu.init(0,0);cpu.esp=sp;
            set(sp+4,app.descriptor);set(sp+8,pixels.getBlockStart());set(sp+12,0);
            mipmap_fixture::sub_aa5630(&app,cpu);
            NFS2_ASSERT(cpu.esp==sp+16 && (app.uploaded==std::array<unsigned,5>{small,large,3,nativeFormat,pixels.getBlockStart()}));
            ++cases;
        }
        const auto before=app.allocations;
        x86::CPU cpu{};cpu.init(0,0);cpu.esp=stack.getBlockStart()+4096;
        for(unsigned i=0;i<5;++i)set(cpu.esp+4+i*4,std::array<unsigned,5>{64,64,4,0,7}[i]);
        mipmap_fixture::sub_aa54b0(&app,cpu);
        // Requests beyond the final size clamp to the 1x1 endpoint in the
        // real driver (aa54fe -> aa55af -> aa5504); they are not rejected.
        NFS2_ASSERT(cpu.eax==app.descriptor && app.allocations==before+1);
        NFS2_ASSERT(app.word(app.descriptor)==8 && app.word(app.descriptor+4)==2);
        NFS2_ASSERT(app.uploads==cases);
        std::printf("MIPMAP-DESCRIPTOR-PASS: %u native talloc/tupdate cases, 1..256 square, 0..8 smaller levels, RGB565/ARGB1555/ARGB4444, BOTH mask, exact pointer forwarding and oversized level count clamp to 1x1. Modeled dependencies, no GPU/game/browser.\n",cases);
    }
    SDL_Quit();return 0;
}
