#include "web_video_modes.h"
#include <lib/videolayout.h>
#include <lib/library.h>
#include <winapi/glide2x.h>
#include <voodoo2a.h>
#if defined(NFS_GLIDE3_GAME_PREVIEW) || defined(NFS_GLIDE3_VIDEO_MODE_PROBE)
#include "../../experiments/modern-glide3/open_contract.h"
#endif
#ifdef __EMSCRIPTEN__
#include <emscripten/threading.h>
#endif

namespace nfs3hp {
namespace {
constexpr unsigned EntryBytes=40,TableBytes=18*EntryBytes,EnumBytes=18*4;
class ExtendedModes : public win32::GenericResource {
public:
    ExtendedModes(win32::WinApplication& a,win32::MemMap* m,unsigned info,unsigned source,unsigned count)
        :app(a),memory(m),about(info),sourceTable(source),sourceCount(count) {}
    ~ExtendedModes() {
        app.getMemory<x86::reg32>(about+0x3c)=sourceCount;
        app.getMemory<x86::reg32>(about+0x40)=sourceTable;
        app.videoModesHandle=0;
        delete memory;
    }
    unsigned table() const {return memory->getBlockStart();}
    win32::WinApplication& app;
    win32::MemMap* memory;
    unsigned about,sourceTable,sourceCount;
    unsigned char snapshot[17*EntryBytes]={};
    bool published=false;
};
ExtendedModes* modes(win32::WinApplication& app) {
    if (!app.videoModesHandle) return nullptr;
    auto* result=dynamic_cast<ExtendedModes*>(app.getResource(app.videoModesHandle));
    NFS2_ASSERT(result);return result;
}
}

bool extendWebVideoModes(win32::WinApplication& app,x86::reg32 about)
{
    if (!win32::MemMap::containsRange(about,0x44)) return false;
    const x86::reg32 count=app.getMemory<x86::reg32>(about+0x3c),table=app.getMemory<x86::reg32>(about+0x40);
    auto* state=modes(app);
    if (!state) {
        if (!count || count>16 || !win32::MemMap::containsRange(table,(count+1)*EntryBytes)) return false;
        auto* memory=win32::MemMap::tryAllocate(TableBytes+EnumBytes);
        if (!memory) {SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[video] extended mode table allocation failed");return false;}
        state=new ExtendedModes(app,memory,about,table,count);
        app.videoModesHandle=app.allocateResource(state);
        SDL_Log("[video] private mode extension THRASH id=%u -> enum=0x%x ->1280x720x16; original ids/enums unchanged",Web720ModeId,win32::glide2x::WebResolution1280x720);
    } else if (state->about!=about || !((count==17 && table==state->table()) ||
        (count==state->sourceCount && table==state->sourceTable))) return false;
    // The original driver still owns/recomputes its sixteen physical rows.
    // Publish a separate copy plus row 17; never overwrite neighboring DLL data.
    const auto sourceBytes=(state->sourceCount+1)*EntryBytes;
    const bool refresh=!state->published || std::memcmp(state->snapshot,&app.getMemory<void>(state->sourceTable),sourceBytes)!=0;
    if (refresh) {
        std::memcpy(state->snapshot,&app.getMemory<void>(state->sourceTable),sourceBytes);
        std::memset(&app.getMemory<void>(state->table()),0,TableBytes+EnumBytes);
        std::memcpy(&app.getMemory<void>(state->table()),state->snapshot,sourceBytes);
        const auto row=state->table()+Web720ModeId*EntryBytes;
        app.getMemory<x86::reg32>(row)=1280;app.getMemory<x86::reg32>(row+4)=720;
        app.getMemory<x86::reg32>(row+8)=16;app.getMemory<x86::reg32>(row+16)=1;
        app.getMemory<x86::reg32>(row+20)=2;app.getMemory<x86::reg32>(row+24)=1;
        app.getMemory<x86::reg32>(state->table()+TableBytes+Web720ModeId*4)=win32::glide2x::WebResolution1280x720;
        state->published=true;
    }
    app.getMemory<x86::reg32>(about+0x3c)=17;app.getMemory<x86::reg32>(about+0x40)=state->table();
    return true;
}

x86::reg32 webDriverReadBase(win32::WinApplication& app,const x86::CPU& cpu,unsigned pc,x86::reg32 legacy)
{
    unsigned index=0,offset=0;
    switch(pc) {
    case 0xaa51c9:index=cpu.eax/5;offset=24;NFS2_ASSERT(legacy==0xab3030 && cpu.eax%5==0);break;
    case 0xaa5200:index=cpu.eax;offset=TableBytes;NFS2_ASSERT(legacy==0xab32e8);break;
    case 0xaa5239:index=cpu.eax/5;NFS2_ASSERT(legacy==0xab3018 && cpu.eax%5==0);break;
    case 0xaa5240:index=cpu.eax/5;offset=4;NFS2_ASSERT(legacy==0xab301c && cpu.eax%5==0);break;
    case 0xaa5338:index=cpu.edi;offset=TableBytes;NFS2_ASSERT(legacy==0xab32e8);break;
    default:NFS2_ASSERT(false);
    }
    if (index<=16) return legacy;
    auto* state=modes(app);
    if (index!=Web720ModeId || !state) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[video] invalid extended driver id=%u pc=0x%x",index,pc);
        NFS2_ASSERT(false);
    }
    return state->table()+offset;
}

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
#if defined(NFS_GLIDE3_GAME_PREVIEW) || defined(NFS_GLIDE3_VIDEO_MODE_PROBE)
        driver_glide3::SurfaceLayout layout;
        NFS2_ASSERT(bits==16 && driver_glide3::SurfaceLayout::checked(width,height,layout) && width<=0xffff && height<=0xffff);
#else
        win32::VideoLayout layout;
        NFS2_ASSERT(win32::VideoLayout::checked(width,height,bits,layout) && width<=0xffff && height<=0xffff);
#endif
        app.getMemory<x86::reg32>(0x6fbc18)=width|(height<<16);
        SDL_Log("[video selection] Done last row: native maximum-area sentinel replaced by explicit %ux%ux%u; menuIndex=%u nativeId=%u",width,height,bits,index,id);
    }
    const char* event=pc==0x448342 ? "enumeration" : pc==0x4483ee ? "reopen-resolved" : pc==0x448508 ? "Done-selected" : pc==0x448524 ? "Done-explicit-last" : "Graphics-return";
#if defined(NFS_WEB_VISIBILITY_TRACE) || defined(NFS_GLIDE3_GAME_PREVIEW)
    SDL_Log("[visibility menu] event=%s pc=0x%x ViewDistanceIndex=%u backupIndex=%u (menu field only; effective ranges logged separately)",
        event,pc,unsigned(app.getMemory<x86::reg32>(0x6fbc28)),unsigned(app.getMemory<x86::reg32>(0x6627c8)));
#endif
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
    const auto* state=modes(app);
    if (!count || count>17 || (count==17 && (!state || table!=state->table())) ||
        !win32::MemMap::containsRange(table,(count+1)*40)) return false;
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
    if (masked) SDL_Log("[video] THRASH excluded=%u modes outside capacity/format; legacy/856x480/1280x720 formats=8/16; indices unchanged",masked);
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
    if (win32::MemMap::containsRange(0x6fd4ac,0x24) && win32::MemMap::containsRange(0x6fd1d4,8) &&
        win32::MemMap::containsRange(0x6fbc1c,0x14) && win32::MemMap::containsRange(0x55d26c,12) &&
        win32::MemMap::containsRange(0x678b40,8) && win32::MemMap::containsRange(0x554e68,8)) {
        SDL_Log("[fog context] snapshot trackIndex=%u night=%u weather=%u fogOption=%u carDetail=%u mirrorDetail=%u viewLevel=%u horizonLevel=%u baseDensityPercent=%u regions=%u cachedPercent=%d cachedColor=0x%08x thrashDensityArgument=%d (may be horizon/mirror/menu state)",
            u(0x6fd4ac),u(0x6fd4c8),u(0x6fd4cc),u(0x6fd1d4),u(0x6fbc1c),u(0x6fd1d8),u(0x6fbc28),u(0x6fbc2c),
            u(0x55d270),u(0x55d274),i(0x678b40),u(0x678b44),i(0x554e68));
    }
}

static void boundedAbout(win32::WinApplication* app,x86::CPU& cpu)
{
    // Native call replaces precisely this stdcall no-argument guest method.
    // The original performs its own RET; do not alter ESP or the returned CPU.
    voodoo2a::sub_aa4c60(app,cpu);
    if (!cpu.terminate && cpu.eax && (!extendWebVideoModes(*app,cpu.eax) || !constrainWebVideoModes(*app,cpu.eax))) {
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
