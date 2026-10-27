#include "web_video_modes.h"
#include <lib/videolayout.h>
#include <lib/library.h>
#include <voodoo2a.h>

namespace nfs3hp {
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
    if (masked) SDL_Log("[video] THRASH excluded=%u modes outside capacity/format; max=800x600 formats=8/16; indices unchanged",masked);
    return true;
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
