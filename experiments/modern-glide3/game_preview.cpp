#include <lib/diagnostic_logging.h>
#ifdef NFS_NET4E12P_PASSIVE
#include "net4e12p/observe.h"
#endif
// First combined NFS/Modern THRASH preview. Session-only files, not the main route.
#include <SDL3/SDL_main.h>
#include <lib/file.h>
#include <lib/registry.h>
#include <web_build_info.h>
#include "web_fog_menu.h"
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
#include "race-performance/stable.h"
#include "race-performance/split_runtime.h"
#else
#include "runtime_api.h"
#endif
#include "game_image_sections.h"
#include "startup_image_trace.h"
#include "race_clock_observer.h"

#if NFS_CONVERSION_ROOM
#include "../netipx1/ipx17a_race_roster.h"
#include "conversion_room_ticks.h"
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_room_conversion_open(uint32_t attempt) {
    conversion::roomTicks.open(attempt);
    ipx17a::conversionPlanAccepted.store(attempt != 0, std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_room_conversion_step(
    uint32_t attempt, uint32_t tick, unsigned count, uint32_t a, uint32_t b, uint32_t c, uint32_t d,
    uint32_t departed) {
    return conversion::roomTicks.accept(attempt, tick, count, {a, b, c, d}, departed);
}
#endif

#if defined(NFS_CONVERSION_ASSET_TRIAL) && NFS_DIAGNOSTICS
#if NFS_CONVERSION_ROOM
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_conversion_trial_at(unsigned tick, unsigned encoded) {
    return conversion_asset_trial::scheduleRoomFines(tick, encoded);
}
#endif
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_conversion_trial_fine(unsigned officer, unsigned runner) {
    return conversion_asset_trial::requestFines(officer, runner);
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_conversion_trial_fines(unsigned officer, unsigned runner,
                                                                  unsigned secondOfficer, unsigned secondRunner) {
    if (secondOfficer == secondRunner) return 0;
    return conversion_asset_trial::requestFines(officer, runner, secondOfficer, secondRunner);
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_conversion_trial_enable() {
    conversion_asset_trial::conversionEnabled.store(true);
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_conversion_trial_initial_officer(unsigned ordinal) {
    if (ordinal >= ipx17d::capacity) return 0;
    conversion_asset_trial::ruleInitialOrdinal.store(ordinal);
    return 1;
}
#endif

#ifdef NFS_GLIDE3_TOUCH_PREVIEW
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_music_state() { return custom_music::state.load(std::memory_order_relaxed); }
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_music_draft() { return custom_music::draft.load(std::memory_order_relaxed); }
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_music_saved() { return custom_music::saved.load(std::memory_order_relaxed); }
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_music_soundtrack() { return custom_music::soundtrack.load(std::memory_order_relaxed); }
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_music_replace(unsigned phase)
{
    custom_music::silentPhase.store(phase <= custom_music::Race ? phase : 0, std::memory_order_relaxed);
}
#endif
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
#include "touch_preview.h"
#endif
#include "frame_capture_impl.h"
#include <lib/pauseaudit.h>
#ifdef NFS_NEW_CAR_CATALOGUE
#include <lib/car_catalogue.h>
#endif
#ifdef NFS_NET1
#include "guest.h"
#elif defined(NFS_NETIPX1)
#include "netipx1/guest.h"
#endif
#ifdef NFS_NET4D3_READINESS
#include "net4d3/admission.h"
#endif
#ifdef NFS_NETIPX16B
#include "netipx1/ipx16b_layout.h"
#endif

#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
#include "netipx1/ipx17d_traffic_layout.h"
#endif

std::vector<win32::Section> glide3GameSections(std::vector<win32::Section> original) {
    const auto addSection = [&original](const win32::Section& section) {
        for(const auto& prior:original)NFS2_ASSERT(uint64_t(section.baseAddress)+section.size<=prior.baseAddress || uint64_t(prior.baseAddress)+prior.size<=section.baseAddress);
        original.push_back(section);
    };
#ifdef NFS_NETIPX16B
    addSection({nullptr, ipx16b::sectionBase, ipx16b::sectionSize});
#endif
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
    addSection({nullptr, ipx17d::arenaBase, ipx17d::arenaSize});
#endif
#ifdef NFS_NEW_CAR_CATALOGUE
    addSection({nullptr, car_catalogue::sectionBase, car_catalogue::sectionSize});
#endif
    for(const auto& section:driver_probe::sections()) {
        if(section.baseAddress<0x1000000)continue; // guards replaced by actual game images
        addSection(section);
    }
    NFS_DIAGNOSTIC(std::fprintf(stderr,"[glide3-game-map] combined sections=%zu end=0x%llx, mapped before guest heap\n",original.size(),(unsigned long long)(uint64_t(original.back().baseAddress)+original.back().size)));
    return original;
}

static std::optional<driver_glide3::BackendCatalog> measuredGameCatalog;
extern "C" EMSCRIPTEN_KEEPALIVE int nfs_glide3_preview_capabilities() {
    driver_glide3::WebGLDevice device;
    if(!device.probe())return 0;
    measuredGameCatalog=driver_glide3::BackendCatalog::discovery(device,driver_glide3::TextureArena::DefaultBudget);
    device.destroy();
    NFS_DIAGNOSTIC(std::fprintf(stderr,"[glide3-game-discovery] scratch context verified and retired; physical SDL game context deferred until grSstWinOpen; catalog=%u\n",unsigned(bool(measuredGameCatalog))));
    return measuredGameCatalog?1:0;
}
namespace driver_probe {
static win32::MethodPtr originalEntry;
static uint32_t moduleHandle;
static uint32_t mainGuestFS;
static win32::MethodPtr originalInputCreate;
static void traceInputCreate(win32::WinApplication* app,x86::CPU& cpu) {
    static unsigned reports=0;
    const bool report=reports++<4;
    const auto sp=cpu.esp;const auto registers=preserved(cpu);
    const uint32_t output=app->getMemory<uint32_t>(sp+12);
    const bool mapped=output && win32::MemMap::containsRange(output,4);
    if(report)NFS_DIAGNOSTIC(std::fprintf(stderr,"[glide3-input-create] FS=0x%x hinst=0x%x version=0x%x output=0x%x outer=0x%x before=0x%x esp=0x%x\n",cpu.efs,uint32_t(app->getMemory<uint32_t>(sp+4)),uint32_t(app->getMemory<uint32_t>(sp+8)),output,uint32_t(app->getMemory<uint32_t>(sp+16)),mapped?uint32_t(app->getMemory<uint32_t>(output)):0,sp));
    originalInputCreate(app,cpu);
    NFS2_ASSERT(cpu.esp==sp+20 && preserved(cpu)==registers);
    const uint32_t object=mapped?uint32_t(app->getMemory<uint32_t>(output)):0;
    const bool objectMapped=object && win32::MemMap::containsRange(object,4);
    if(report)NFS_DIAGNOSTIC(std::fprintf(stderr,"[glide3-input-created] HRESULT=0x%x object=0x%x vtable=0x%x mapped=%u popped=20 preserved=1\n",cpu.eax,object,objectMapped?uint32_t(app->getMemory<uint32_t>(object)):0,unsigned(objectMapped)));
}
[[noreturn]] static void forbiddenLegacy(win32::WinApplication*,x86::CPU& cpu) {
    std::fprintf(stderr,"[glide3-game-route-error] original Glide2 THRASH initialization requested ip=0x%x; profile refuses fallback/mixed rendering\n",cpu.ip);
    std::fflush(stderr);std::abort();
}
static void guestCall(win32::WinApplication& app,x86::CPU& cpu,uint32_t entry,std::initializer_list<uint32_t> args) {
    const auto stack=cpu.esp;const auto regs=preserved(cpu);
    for(auto i=args.end();i!=args.begin();) {cpu.esp-=4;app.getMemory<uint32_t>(cpu.esp)=*--i;}
    cpu.esp-=4;app.getMemory<uint32_t>(cpu.esp)=0xdecafbad;cpu.ip=entry;
    app.dynamic_call(entry,cpu);NFS2_ASSERT(!cpu.terminate && cpu.esp==stack && preserved(cpu)==regs);
}
static void threadLife(win32::WinApplication& base,x86::CPU& cpu,bool start) {
    auto& app=static_cast<DriverApp&>(base);
    if(!start)app.endRenderEpoch();
    if(!start && cpu.efs==mainGuestFS && app.graphics && app.graphics->borrowed()) {
        app.lockGraphicsGate();
        NFS2_ASSERT(app.executionContextHeld(cpu) && app.graphics->acquireSerializedSDL());
        app.lfb.reset();app.raster.reset();app.graphics->destroy();app.textures.clear();app.glide.shutdown();SDL_UnlockMutex(app.graphicsGate);
        NFS_DIAGNOSTIC(std::fputs("[glide3-game-stop] normal primary guest exit retired its graphics\n",stderr));
    }
    if(start)app.tls.start(cpu.efs);else app.tls.finish(cpu.efs);
    if(driver_glide3::diagnostics::report(driver_glide3::diagnostics::Threads))NFS_DIAGNOSTIC(std::fprintf(stderr,"[glide3-game-thread] %s FS=0x%x guestId=%u host=%llu runtimeMain=%d registered=%zu\n",start?"enter":"leave",cpu.efs,uint32_t(app.getMemory<uint32_t>(cpu.efs+4)),(unsigned long long)SDL_GetCurrentThreadID(),emscripten_is_main_runtime_thread(),app.tls.contextCount()));
}
static void entryWithAttach(win32::WinApplication* base,x86::CPU& cpu) {
    mainGuestFS=cpu.efs;
    const auto saved=cpu;
    NFS_DIAGNOSTIC(std::fprintf(stderr,"[glide3-game-load] DllMain PROCESS_ATTACH module=0x%x entry=0x1004342\n",moduleHandle));
    guestCall(*base,cpu,0x1004342,{moduleHandle,1,0});NFS2_ASSERT(cpu.eax==1);
    NFS_DIAGNOSTIC(std::fputs("[glide3-game-load] DllMain returned1; entering real NFS entry 0x4f7fa0\n",stderr));
    cpu=saved;
#ifdef NFS_NET4D3_READINESS
    NFS2_ASSERT(net4d3::activate(base,cpu));
#endif
    originalEntry(base,cpu);
}
static void maskUnavailableDisplayModes(DriverApp& app,driver_glide3::ModeMask rejected) {
    if(!rejected)return;
    // Pinned Modern THRASH_about publishes its cached table at info+0x40.
    // EA's mode predicate at 0x4bee60 skips rows with bit 1 set at +0x10.
    // Keep the driver IDs and count so its setvideomode ABI stays intact.
    constexpr uint32_t info=0x100fd10,entrySize=40,tableBase=0x1013000;
    NFS2_ASSERT(win32::MemMap::containsRange(info,0x44));
    const auto count=uint32_t(app.getMemory<uint32_t>(info+0x3c));
    const auto table=uint32_t(app.getMemory<uint32_t>(info+0x40));
    NFS2_ASSERT(table==tableBase && count<=101 && win32::MemMap::containsRange(table,(count+1)*entrySize));
    for(uint32_t i=1;i<count;++i) {
        const auto row=table+i*entrySize;
        const auto width=app.getMemory<uint32_t>(row),height=app.getMemory<uint32_t>(row+4);
        for(size_t mode=0;mode<std::size(driver_glide3::Modes);++mode) {
            const auto& candidate=driver_glide3::Modes[mode];
            if((rejected&driver_glide3::modeBit(mode)) && width==uint32_t(candidate.width) && height==uint32_t(candidate.height))
                app.getMemory<uint32_t>(row+0x10)|=2;
        }
    }
}
void prepareGameGraphics(DriverApp& app,x86::CPU& cpu) {
    if(app.graphics && app.graphics->verified())return;
    const uint32_t handle=app.getMemory<uint32_t>(0x100fcb8); // pinned state25 store
    auto* window=dynamic_cast<win32::Window*>(app.getResource(handle));
    const auto discovered=app.glide.catalog().availableModes();
    if(!window || !app.graphics || !app.graphics->attachSDL(handle,window->nativeWindow(),window->acquireWebContext(),discovered)) {
        std::fprintf(stderr,"[glide3-game-context-failed] window=0x%x SDL=\"%s\"\n",handle,SDL_GetError());
        unsupportedDraw("grGlideInit",&app,cpu,"could not attach/verify the real SDL owner context");
    }
    NFS2_ASSERT(app.graphics->verified() && app.graphics->maxTexture>=256);
    auto actual=driver_glide3::BackendCatalog::measured(*app.graphics,app.textures.budget());
    maskUnavailableDisplayModes(app,discovered&~app.graphics->availableModes());
    NFS2_ASSERT(actual && app.glide.attachVerifiedCatalog(std::move(*actual)));
    NFS_DIAGNOSTIC(std::fputs("[glide3-game-context] actual SDL/FBO provider meets previously verified discovery profile; lifecycle and callback retained\n",stderr));
}
}

int main(int argc,char** argv) {
    driver_glide3::graphics_audit::applyRequest();
    driver_glide3::cost::initialize();
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
    final_perf::requested.store(final_perf::Quiet | final_perf::Overlap | final_perf::CadenceTrial |
        final_perf::SlimTelemetry | final_perf::ThreadStamp | final_perf::CalibratedBudget,
        std::memory_order_relaxed);
    const auto logicalCores=emscripten_num_logical_cores();
    final_perf::reviewLanes=logicalCores>=8 ? 4 : logicalCores>=4 ? 2 : 1;
#endif
    NFS2_USE(argc);NFS2_USE(argv);
    win32::File::setDataDirectory("/game");win32::File::setCdDirectory("/game");
    unsigned subsystems = SDL_INIT_EVENTS | SDL_INIT_VIDEO | SDL_INIT_AUDIO;
#ifndef NFS_GLIDE3_TOUCH_PREVIEW
    subsystems |= SDL_INIT_JOYSTICK;
#endif
    if(!SDL_Init(subsystems))return 1;
    // The translated game presents an opaque desktop window. SDL3 defaults to
    // an alpha-bearing canvas; exposing guest framebuffer alpha to the page
    // compositor makes the untouched sky-clear region transparent. Request
    // opacity before ANY DirectDraw/Glide shared window context is created.
    // RGBA8 guest render targets and texture alpha remain unchanged.
    if(!SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,0)) {
        std::fprintf(stderr,"[glide3-game-context-failed] requesting opaque SDL canvas: %s\n",SDL_GetError());
        return 1;
    }
    NFS_DIAGNOSTIC(std::fputs("[glide3-game-context-request] SDL_GL_ALPHA_SIZE=0 before shared context creation; guest RGBA8/texture alpha unchanged\n",stderr));
    NFS_DIAGNOSTIC(std::fprintf(stderr,"[build] %s integrated Modern Glide3; TEMPORARY MEMFS, no IDBFS; main route untouched\n",NFS_WEB_BUILD_ID));
    win32::Library glide3("glide3x.dll");driver_probe::registerGlideContracts(glide3);
    driver_glide3::WebGLDevice graphics;
    graphics.startupImageTrace=driver_glide3::diagnostics::imageDetail;
    {
        NFS2_ASSERT(measuredGameCatalog);driver_probe::DriverApp app(*measuredGameCatalog);app.graphics=&graphics;glide3.registerSymbols(&app);
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
        app.registeredDrawTokens={glide3["_grDrawTriangle@12"].first,glide3["_grDrawLine@8"].first};
        NFS2_ASSERT(app.registeredDrawTokens[0] && app.registeredDrawTokens[1]);
#endif
#ifdef NFS_NET4E12P_PASSIVE
        net4e12p::Session net4e12p_diagnostics(&app);
#endif
        // Preserve recursive execution and pre-unlock graphics retirement.
        // Queued input/timer entrants precede the pause renderer's next turn.
        app.enableFairExecutionAdmission();win32::pauseaudit::enable();
        NFS_DIAGNOSTIC(std::fputs("[vm-admission] FIFO outer acquisitions; recursive ownership retained; no sleep/FPS/timer change; bounded pause audit enabled\n",stderr));
        NFS2_ASSERT(app.bindLibraryPath("eacsnd.dll","eacsnd.dll"));
        NFS2_ASSERT(app.bindLibraryPath("drivers\\softtri\\softtria.dll","softtria.dll"));
        NFS2_ASSERT(app.bindLibraryPath("drivers\\nglide\\voodoo2a.dll","modern_glide3_thrash.dll"));
        // The preserved game image still registers the old DLL. Its startup
        // exports are forbidden in this profile, rather than allowing fallback.
        const auto* legacy=win32::Library::findLibrary("voodoo2a.dll");NFS2_ASSERT(legacy);
        for(const char* name:{"_THRASH_about@0","_THRASH_init@0","_THRASH_setvideomode@12"}) {
            const auto symbol=(*legacy)[name];NFS2_ASSERT(symbol.first);
            app.replaceMethod(symbol.first,{"preview forbids original Glide2 driver",driver_probe::forbiddenLegacy});
        }
        app.setThreadLifecycle(driver_probe::threadLife);
        driver_probe::moduleHandle=app.findLoadedModule("drivers\\nglide\\voodoo2a.dll");
        if(!driver_probe::moduleHandle) {
            auto* module=app.resolveLibrary("drivers\\nglide\\voodoo2a.dll");NFS2_ASSERT(module);
            driver_probe::moduleHandle=app.allocateResource(new win32::LibraryHandle(module,app.libraryPath("drivers\\nglide\\voodoo2a.dll",module)));
        }
        NFS2_ASSERT(driver_probe::moduleHandle);
        for(unsigned i=0;i<4;++i) {
            const win32::MethodPtr methods[]={&win32::Wrapper<decltype(&driver_probe::runtimeTlsAlloc),&driver_probe::runtimeTlsAlloc>::stdcall,&win32::Wrapper<decltype(&driver_probe::runtimeTlsFree),&driver_probe::runtimeTlsFree>::stdcall,&win32::Wrapper<decltype(&driver_probe::runtimeTlsGetValue),&driver_probe::runtimeTlsGetValue>::stdcall,&win32::Wrapper<decltype(&driver_probe::runtimeTlsSetValue),&driver_probe::runtimeTlsSetValue>::stdcall};
            app.replaceMethod(0x400b73+i,{"preview shared TLS",methods[i]});
        }
        driver_probe::originalEntry=app.replaceMethod(0x4f7fa0,{"preview DllMain then real game",driver_probe::entryWithAttach});
        // Pinned Modern IAT: no replacement of the API's implementation or ABI.
        const uint32_t inputCreate=app.getMemory<uint32_t>(0x5347b8);NFS2_ASSERT(inputCreate==0x400ace);
        driver_probe::originalInputCreate=app.replaceMethod(inputCreate,{"preview bounded input initialization trace",driver_probe::traceInputCreate});
        nfs3hp::installWebFogMenu(app);
#ifdef NFS_NET1
        net1::install(app);
#elif defined(NFS_NETIPX1)
        netipx1::install(app);
#endif
        driver_probe::installStartupImageTrace(app);
        app.addRegistryKey(win32::HKEY_LOCAL_MACHINE,"SOFTWARE\\Electronic Arts\\Need For Speed III","Thrash Driver",new win32::RegistryValue("voodoo2"));
        app.execute();
        app.raster.reset();graphics.destroy();
    }
    SDL_Quit();return 0;
}

#if NFS_DIAGNOSTICS
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_glide3_diagnostics_detail(int enabled) {driver_glide3::diagnostics::verbose=(enabled&1)!=0;driver_glide3::diagnostics::imageDetail=(enabled&2)!=0;driver_glide3::diagnostics::primitiveChecks=(enabled&4)!=0;driver_glide3::diagnostics::clearTrace=(enabled&8)!=0;driver_glide3::diagnostics::bridgeReuse=(enabled&16)==0;driver_glide3::diagnostics::serializedReuse=(enabled&32)==0;driver_glide3::diagnostics::batching=(enabled&64)==0;driver_glide3::diagnostics::deltaState=(enabled&128)==0;driver_glide3::diagnostics::ownershipReuse=(enabled&256)==0;driver_glide3::diagnostics::drawSampling=(enabled&512)==0;}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_glide3_diagnostics_snapshot() {static std::string result;result=driver_glide3::diagnostics::snapshot();return result.c_str();}
#endif
