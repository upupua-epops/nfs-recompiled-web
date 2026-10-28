#include "web_video_modes.h"
#include <lib/videolayout.h>
#include <lib/library.h>
#include <voodoo2a.h>

namespace nfs3hp {
void videoMenuEvent(win32::WinApplication& app,const x86::CPU& cpu,unsigned pc)
{
    const x86::reg32 count=app.getMemory<x86::reg32>(0xa18260);
    if (!count || count>101 || !win32::MemMap::containsRange(0xa18330,count*0x114)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[video selection] pc=0x%x invalid/unavailable menu table count=%u",pc,count);
        NFS2_ASSERT(pc!=0x448524); // Never claim the last-row correction succeeded.
        return;
    }
    const x86::reg32 index=pc==0x448342 ? 0 : pc==0x4483ee ? cpu.ecx : x86::reg32(app.getMemory<x86::reg32>(0xa1825c));
    if (index>=count && pc!=0x448524) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[video selection] pc=0x%x pending native index validation: index=%u count=%u",pc,index,count);
        return;
    }
    NFS2_ASSERT(index<count);
    const auto row=0xa18330+index*0x114;
    const x86::reg32 id=app.getMemory<x86::reg32>(row);
    const x86::reg32 width=app.getMemory<x86::reg32>(row+4),height=app.getMemory<x86::reg32>(row+8),bits=app.getMemory<x86::reg32>(row+12);
    if (pc==0x448524) {
        // The native last-row branch encodes 'largest pixel area'. A width-sorted
        // filtered list can end in 856x480 while 800x600 has greater area.
        // This menu choice is explicit: keep its actual dimensions, never replace
        // them with a different native mode through the implicit maximum request.
        NFS2_ASSERT(index==count-1 && cpu.esi==row && app.getMemory<x86::reg32>(0x6fbc18)==0x7fff7fff);
        win32::VideoLayout layout;
        NFS2_ASSERT(win32::VideoLayout::checked(width,height,bits,layout) && width<=0xffff && height<=0xffff);
        app.getMemory<x86::reg32>(0x6fbc18)=width|(height<<16);
        SDL_Log("[video selection] Done last row: native maximum-area sentinel replaced by explicit %ux%ux%u; menuIndex=%u nativeId=%u",width,height,bits,index,id);
    }
    const char* event=pc==0x448342 ? "enumeration" : pc==0x4483ee ? "reopen-resolved" : pc==0x448508 ? "Done-selected" : pc==0x448524 ? "Done-explicit-last" : "Graphics-return";
    SDL_Log("[video selection] event=%s pc=0x%x menuIndex=%u count=%u nativeId=%u selected=%ux%ux%u preference=%ux%u preferenceFlags=0x%x config=%ux%ux%u",
        event,pc,index,count,id,width,height,bits,unsigned(app.getMemory<x86::reg16>(0x6fbc18)),unsigned(app.getMemory<x86::reg16>(0x6fbc1a)),
        unsigned(app.getMemory<x86::reg32>(0x6fbc14)),unsigned(app.getMemory<x86::reg32>(0x6fd1e4)),unsigned(app.getMemory<x86::reg32>(0x6fd1e8)),unsigned(app.getMemory<x86::reg32>(0x6fd1ec)));
    if (pc==0x448342) for (unsigned i=0;i<count;++i) {
        const auto entry=0xa18330+i*0x114;
        SDL_Log("[video selection] enumerated menuIndex=%u nativeId=%u mode=%ux%ux%u",i,
            unsigned(app.getMemory<x86::reg32>(entry)),unsigned(app.getMemory<x86::reg32>(entry+4)),
            unsigned(app.getMemory<x86::reg32>(entry+8)),unsigned(app.getMemory<x86::reg32>(entry+12)));
    }
}

bool constrainWebVideoModes(win32::WinApplication& app, x86::reg32 about)
{
    // Verified THRASH info layout: count +0x3c, table +0x40. Entry 0 is unused;
    // the original driver owns indices, native availability and buffer counts.
    if (!win32::MemMap::containsRange(about,0x44)) return false;
    const x86::reg32 count=app.getMemory<x86::reg32>(about+0x3c);
    const x86::reg32 table=app.getMemory<x86::reg32>(about+0x40);
    if (!count || count>16 || !win32::MemMap::containsRange(table,(count+1)*40)) return false;
    unsigned masked=0;
    for (unsigned i=1;i<=count;++i) {
        const auto row=table+i*40;
        const x86::reg32 flags=app.getMemory<x86::reg32>(row+0x10);
        win32::VideoLayout layout;
        if ((flags&1) && !(flags&2) && !win32::VideoLayout::checked(
                app.getMemory<x86::reg32>(row),app.getMemory<x86::reg32>(row+4),app.getMemory<x86::reg32>(row+8),layout)) {
            app.getMemory<x86::reg32>(row+0x10)=flags|2;
            ++masked; // Hide unsupported real modes, never enable a mode.
        }
    }
    if (masked) SDL_Log("[video] THRASH excluded=%u modes outside capacity/format; modes<=800x600 or 856x480 formats=8/16; indices unchanged",masked);
    return true;
}

void reportModernVideoMode(win32::WinApplication& app,x86::reg32 width,x86::reg32 height)
{
    // Read-only, pinned Modern layout. The last global projection may belong to
    // a mirror/menu: report it as a snapshot, never as proven main-camera state.
    for (auto range : {std::pair<unsigned,unsigned>{0x6fd1e4,12},{0x6fbc40,16},
            {0x55fecc,4},{0x7cdb88,32},{0x56009c,24},{0x7a2740,16},{0x7cda70,16}}) {
        if (!win32::MemMap::containsRange(range.first,range.second)) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[video projection] snapshot unavailable: unmapped Modern state=0x%x",range.first);
            return;
        }
    }
    auto u=[&](unsigned address)->unsigned {return app.getMemory<x86::reg32>(address);};
    auto i=[&](unsigned address)->int {return app.getMemory<x86::sreg32>(address);};
    auto f=[&](unsigned address)->double {return app.getMemory<float>(address);};
    SDL_Log("[video projection] snapshot source=%ux%u aspect=%.9f config=%ux%ux%u viewAngle=%u frameSize=0x%x autoHorizontalDegrees=%.6f",
        width,height,double(width)/height,u(0x6fd1e4),u(0x6fd1e8),u(0x6fd1ec),u(0x6fbc40),u(0x6fbc4c),f(0x55fecc));
    SDL_Log("[video projection] mainVirtual x/y/w/h=%d,%d,%d,%d mainClip x/y/w/h=%d,%d,%d,%d UI x/y/w/h=%d,%d,%d,%d",
        i(0x7cdb88),i(0x7cdb8c),i(0x7cdb90),i(0x7cdb94),i(0x7cdb98),i(0x7cdb9c),i(0x7cdba0),i(0x7cdba4),
        i(0x7a2740),i(0x7a2744),i(0x7a2748),i(0x7a274c));
    SDL_Log("[video projection] lastGlobal focalX/Y=%.6f,%.6f centerX/Y=%.6f,%.6f lastClip x/y/w/h=%d,%d,%d,%d (may be mirror/menu; not camera identity)",
        f(0x56009c),f(0x5600a0),f(0x5600a4),f(0x5600a8),i(0x7cda70),i(0x7cda74),i(0x7cda78),i(0x7cda7c));
}

static void boundedAbout(win32::WinApplication* app,x86::CPU& cpu)
{
    // Native call replaces precisely this stdcall no-argument guest method.
    // The original performs its own RET; do not alter ESP or the returned CPU.
    voodoo2a::sub_aa4c60(app,cpu);
    if (!cpu.terminate && cpu.eax && !constrainWebVideoModes(*app,cpu.eax)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[video] Invalid THRASH capability table returned at 0x%x",cpu.eax);
        NFS2_ASSERT(false);
    }
}

void installWebVideoModes(win32::WinApplication& app)
{
    // Address and callee are pinned by modern-layout.json/generation-info.json.
    const auto previous=app.replaceMethod(0xaa4c60,{"Modern bounded THRASH_about",&boundedAbout});
    NFS2_ASSERT(previous==&voodoo2a::sub_aa4c60);
    // GetProcAddress returns the Library's synthetic thunk, not the PE address.
    // Cover that real export path as well as raw guest function pointers.
    auto* library=win32::Library::findLibrary("voodoo2a.dll");
    NFS2_ASSERT(library);
    const auto symbol=(*library)["_THRASH_about@0"];
    NFS2_ASSERT(symbol.first && symbol.second==&voodoo2a::sub_aa4c60);
    NFS2_ASSERT(app.replaceMethod(symbol.first,{"Modern bounded THRASH_about export",&boundedAbout})==symbol.second);
}
}
