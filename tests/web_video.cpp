// Synthetic capacity/surface/mode-provider tests only: no window, GL or game.
#include <lib/videolayout.h>
#include <lib/surface.h>
#include <lib/library.h>
#include <lib/videomemory.h>
#include <winapi/ddraw/videodesc.h>
#include <web_video_modes.h>
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>
#include <vector>

class VideoApp : public win32::WinApplication {
public: VideoApp() : WinApplication("video-contract",0x400000,{{nullptr,0x400000,0x800000}}) {}
};
namespace voodoo2a {
// The test target links no translated game/DLL code. This is its isolated callee.
void sub_aa4c60(win32::WinApplication*,x86::CPU& cpu) { cpu.eax=0x400000; cpu.esp+=4; }
}

int main()
{
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        using namespace win32;
        VideoApp app;
        Library driver("voodoo2a.dll");
        driver.registerSymbol("_THRASH_about@0",&voodoo2a::sub_aa4c60);
        driver.registerSymbols(&app);
        for (unsigned bits : {8u,16u}) {
            for (auto dims : {std::pair<unsigned,unsigned>{640,480},{800,600},{856,480},{1280,720}}) {
                VideoLayout l;
                NFS2_ASSERT(VideoLayout::checked(dims.first,dims.second,bits,l));
                NFS2_ASSERT(l.pitch==dims.first*(bits/8) && l.frameBytes==l.pitch*dims.second);
                std::vector<unsigned char> allocation(VideoLayout::Capacity+32,0xa5);
                unsigned front=99,back=99;
                NFS2_ASSERT(l.buffer(0,VideoLayout::Capacity,front) && l.buffer(1,VideoLayout::Capacity,back));
                NFS2_ASSERT(front==0 && back==dims.first*dims.second*2 && back>=l.frameBytes);
                std::memset(allocation.data()+front,0x12,l.frameBytes);
                std::memset(allocation.data()+back,0x34,l.frameBytes);
                NFS2_ASSERT(copyVideoSurface(allocation.data()+front,l.frameBytes,l,allocation.data()+back,l.frameBytes,l));
                NFS2_ASSERT(allocation.front()==0x34 && allocation[front+l.frameBytes-1]==0x34);
                for (unsigned i=VideoLayout::Capacity;i<allocation.size();++i) NFS2_ASSERT(allocation[i]==0xa5);
                NFS2_ASSERT(!l.buffer(2,VideoLayout::Capacity,front) && !l.buffer(1,back+l.frameBytes-1,front));
                ddraw::DDSURFACEDESC desc;desc.dwSize=sizeof(desc);
                NFS2_ASSERT(ddraw::describeVideoSurface(l,desc));
                NFS2_ASSERT(desc.dwWidth==dims.first && desc.dwHeight==dims.second && desc.lPitch==LONG(l.pitch));
                NFS2_ASSERT(desc.ddpfPixelFormat.dwRGBBitCount==bits);
                NFS2_ASSERT(ddraw::supportedVideoFormat(desc.ddpfPixelFormat,bits));
                auto badFormat=desc.ddpfPixelFormat;badFormat.dwFlags|=1;
                NFS2_ASSERT(!ddraw::supportedVideoFormat(badFormat,bits));
                badFormat=desc.ddpfPixelFormat;badFormat.dwRGBBitCount=32;
                NFS2_ASSERT(!ddraw::supportedVideoFormat(badFormat,bits));
                if (bits==16) {badFormat=desc.ddpfPixelFormat;badFormat.dwRBitMask=0x7c00;
                    NFS2_ASSERT(!ddraw::supportedVideoFormat(badFormat,bits));}
                auto before=allocation;
                NFS2_ASSERT(!copyVideoSurface(allocation.data(),l.frameBytes-1,l,allocation.data()+back,l.frameBytes,l));
                NFS2_ASSERT(before==allocation);
                desc.dwSize=4;auto old=desc;
                NFS2_ASSERT(!ddraw::describeVideoSurface(l,desc) && !std::memcmp(&old,&desc,sizeof(desc)));
            }
        }
        VideoLayout invalid{},valid;
        NFS2_ASSERT(VideoLayout::checked(800,600,16,valid));
        for (auto dims : {std::pair<unsigned,unsigned>{1024,768},{1024,720},{1280,600},{1280,719},{1920,1080},{960,720},{856,481},{856,600},{852,480},{UINT32_MAX,600},{800,UINT32_MAX},{0,480}})
            NFS2_ASSERT(!VideoLayout::checked(dims.first,dims.second,16,invalid) && !invalid.frameBytes);
        for (unsigned bpp : {0u,15u,24u,32u,UINT32_MAX}) NFS2_ASSERT(!VideoLayout::checked(800,600,bpp,invalid));
        auto* s=Surface::createOffscreen(nullptr,valid);NFS2_ASSERT(s && s->isOffscreen());
        const auto address=s->lock();NFS2_ASSERT(MemMap::containsRange(address,valid.frameBytes));
        app.getMemory<x86::reg8>(address+valid.frameBytes-1)=0x55;
        s->unlock();delete s;NFS2_ASSERT(!MemMap::containsRange(address,1));
        // Repeated max-size allocation/free checks ownership without sleeps.
        for (unsigned i=0;i<80;++i) {auto* surface=Surface::createOffscreen(nullptr,valid);NFS2_ASSERT(surface);delete surface;}
        // Representable CPU transitions only; actual SDL/GL mode cycles are manual.
        for (auto dims : {std::pair<unsigned,unsigned>{640,480},{856,480},{1280,720},{640,480},{800,600},{1280,720},{856,480},{800,600},{640,480}}) {
            VideoLayout next;NFS2_ASSERT(VideoLayout::checked(dims.first,dims.second,16,next));
            auto* surface=Surface::createOffscreen(nullptr,next);NFS2_ASSERT(surface);
            const auto p=surface->lock();app.getMemory<x86::reg8>(p+next.frameBytes-1)=0x7c;
            NFS2_ASSERT(surface->layout().pitch==dims.first*2);delete surface;
            NFS2_ASSERT(!MemMap::containsRange(p,1));
        }
        VideoLayout wide;NFS2_ASSERT(VideoLayout::checked(856,480,16,wide));
        NFS2_ASSERT(wide.pitch==1712 && wide.frameBytes==821760 && wide.bankBytes*2==1643520);
        std::vector<unsigned char> beforeCopy(VideoLayout::Capacity,0x6a),other(VideoLayout::Capacity,0x3a);
        NFS2_ASSERT(!copyVideoSurface(beforeCopy.data(),beforeCopy.size(),wide,other.data(),other.size(),valid));
        NFS2_ASSERT(beforeCopy.front()==0x6a && beforeCopy.back()==0x6a);
        VideoLayout hd;NFS2_ASSERT(VideoLayout::checked(1280,720,16,hd));
        NFS2_ASSERT(hd.pitch==2560 && hd.frameBytes==1843200 && hd.bankBytes*2==3686400);
        auto* active=new MemMap(VideoLayout::LegacyCapacity);const auto oldAddress=active->getBlockStart();
        app.getMemory<x86::reg8>(oldAddress)=0x67;
        {VideoReservation staged;NFS2_ASSERT(staged.prepare(hd,active->getBlockSize()));}
        NFS2_ASSERT(active->getBlockStart()==oldAddress && app.getMemory<x86::reg8>(oldAddress)==0x67);
        {
            std::vector<std::unique_ptr<MemMap>> fill;
            while (auto* block=MemMap::tryAllocate(1024*1024)) fill.emplace_back(block);
            VideoReservation denied;NFS2_ASSERT(!denied.prepare(hd,active->getBlockSize()));
            NFS2_ASSERT(active->getBlockStart()==oldAddress && app.getMemory<x86::reg8>(oldAddress)==0x67);
        }
        {VideoReservation grown;NFS2_ASSERT(grown.prepare(hd,active->getBlockSize()));grown.commit(active);}
        NFS2_ASSERT(active->getBlockSize()==3686400 && !MemMap::containsRange(oldAddress,1));
        const auto hdAddress=active->getBlockStart();
        {VideoReservation smaller;NFS2_ASSERT(smaller.prepare(wide,active->getBlockSize()));smaller.commit(active);}
        NFS2_ASSERT(active->getBlockStart()==hdAddress && active->getBlockSize()==3686400);
        {VideoReservation denied;NFS2_ASSERT(!denied.prepare(invalid,active->getBlockSize()));}
        NFS2_ASSERT(active->getBlockStart()==hdAddress);
        delete active;NFS2_ASSERT(!MemMap::containsRange(hdAddress,1));

        const unsigned info=0x400000,table=0x401000;
        app.getMemory<x86::reg32>(info+0x3c)=4;app.getMemory<x86::reg32>(info+0x40)=table;
        unsigned index=0;
        for (auto dims : {std::pair<unsigned,unsigned>{640,480},{800,600},{1024,768},{856,480}}) {
            const unsigned row=table+(++index)*40;
            app.getMemory<x86::reg32>(row)=dims.first;app.getMemory<x86::reg32>(row+4)=dims.second;
            app.getMemory<x86::reg32>(row+8)=16;app.getMemory<x86::reg32>(row+0x10)=1;
        }
        app.registerMethod(0xaa4c60,{"synthetic about",&voodoo2a::sub_aa4c60});
        nfs3hp::installWebVideoModes(app);
        x86::CPU cpu{};cpu.init(0,0);cpu.esp=0x405000;cpu.ecx=123;cpu.flags.eflags=0x203;
        x86::CPU expected=cpu;voodoo2a::sub_aa4c60(&app,expected);
        app.dynamic_call(0xaa4c60,cpu);
        NFS2_ASSERT(!std::memcmp(&cpu,&expected,sizeof(cpu)));
        NFS2_ASSERT(app.getMemory<x86::reg32>(table+40+0x10)==1);
        NFS2_ASSERT(app.getMemory<x86::reg32>(table+80+0x10)==1);
        NFS2_ASSERT(app.getMemory<x86::reg32>(table+120+0x10)==1);
        NFS2_ASSERT(app.getMemory<x86::reg32>(table+160+0x10)==1);
        const x86::reg32 extended=app.getMemory<x86::reg32>(info+0x40);
        NFS2_ASSERT(app.getMemory<x86::reg32>(info+0x3c)==17 && extended!=table);
        NFS2_ASSERT(app.getMemory<x86::reg32>(extended+17*40)==1280 && app.getMemory<x86::reg32>(extended+17*40+4)==720);
        app.getMemory<x86::reg32>(table+120+0x10)=1;
        cpu=expected;auto exportExpected=cpu;voodoo2a::sub_aa4c60(&app,exportExpected);
        app.dynamic_call(driver["_THRASH_about@0"].first,cpu);
        NFS2_ASSERT(!std::memcmp(&cpu,&exportExpected,sizeof(cpu)));
        NFS2_ASSERT(app.getMemory<x86::reg32>(table+120+0x10)==1); // Source table is preserved.
        NFS2_ASSERT(app.getMemory<x86::reg32>(extended+120+0x10)==3);
        NFS2_ASSERT(nfs3hp::constrainWebVideoModes(app,info)); // Idempotent, does not re-enable modes.
        app.getMemory<x86::reg32>(info+0x3c)=UINT32_MAX;
        NFS2_ASSERT(!nfs3hp::constrainWebVideoModes(app,info));
        NFS2_ASSERT(!nfs3hp::constrainWebVideoModes(app,UINT32_MAX-8));
        app.setVideoDiagnostic(&nfs3hp::reportModernVideoMode);
        app.getMemory<x86::reg32>(0x6fd1e4)=856;app.getMemory<x86::reg32>(0x6fd1e8)=480;
        app.traceVideoMode(856,480); // Synthetic read-only snapshot, not game state.
        NFS2_ASSERT(app.getMemory<x86::reg32>(0x6fd1e4)==856 && app.getMemory<x86::reg32>(0x6fd1e8)==480);
        app.freeResource(app.videoModesHandle);
        NFS2_ASSERT(!app.videoModesHandle && !MemMap::containsRange(extended,1));
        NFS2_ASSERT(app.getMemory<x86::reg32>(info+0x3c)==4 && app.getMemory<x86::reg32>(info+0x40)==table);
        std::puts("VIDEO-CONTRACT-PASS: legacy/856/720 layouts, staged growth/rollback/exhaustion, canaries/copies, resource lifetime, extended mode and original ABI");
    }
    SDL_Quit();return 0;
}
