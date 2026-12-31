#include <optional>
// Shared experimental Glide3 runtime. Harness and opt-in game preview use the same contracts.
#pragma once
#include "modern_glide3_thrash.h"
#ifdef NFS_GLIDE3_GAME_PREVIEW
#include <nfs3hp.h>
#include <lib/window.h>
#include "race_clock_bridge.h"
#ifdef NFS_ADDON_CAREER
#include <lib/custom_event.h>
#endif
#endif
#include <winapi/kernel32.h>
#include <winapi/user32.h>
#include <winapi/wrapper.h>
#include <lib/file.h>
#include <lib/library.h>
#include <lib/thread.h>
#include <emscripten.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#include <type_traits>
#include <thread>
#include "tls_runtime.h"
#include "glide3_environment.h"
#include "guest_identity_strings.h"
#include "cost_audit_runtime.h"
#include "draw_pipeline.h"
#include "lfb_surface.h"
#include "draw_api.h"
#include "epoch_ownership.h"

namespace driver_probe {
win32::DWORD runtimeTlsAlloc(win32::WinApplication*,x86::CPU&);
win32::BOOL runtimeTlsFree(win32::WinApplication*,x86::CPU&,win32::DWORD);
x86::reg32 runtimeTlsGetValue(win32::WinApplication*,x86::CPU&,win32::DWORD);
win32::BOOL runtimeTlsSetValue(win32::WinApplication*,x86::CPU&,win32::DWORD,win32::Packed<void>);
void glideInit(win32::WinApplication*,x86::CPU&);
void glideShutdown(win32::WinApplication*,x86::CPU&);
void glideErrorCallback(win32::WinApplication*,x86::CPU&,win32::Packed<const void>);
x86::reg32 glideGet(win32::WinApplication*,x86::CPU&,x86::reg32,x86::reg32,win32::Packed<x86::sreg32>);
x86::reg32 glideGetString(win32::WinApplication*,x86::CPU&,x86::reg32);
void glideSelect(win32::WinApplication*,x86::CPU&,x86::sreg32);
x86::reg32 glideTexMin(win32::WinApplication*,x86::CPU&,x86::sreg32);
x86::reg32 glideTexMax(win32::WinApplication*,x86::CPU&,x86::sreg32);
x86::reg32 glideTexSize(win32::WinApplication*,x86::CPU&,x86::sreg32,x86::sreg32,x86::sreg32,x86::sreg32);
x86::sreg32 glideResolutions(win32::WinApplication*,x86::CPU&,win32::Packed<const driver_glide3::Resolution>,win32::Packed<driver_glide3::Resolution>);
x86::reg32 glideOpen(win32::WinApplication*,x86::CPU&,x86::reg32,x86::sreg32,x86::sreg32,x86::sreg32,x86::sreg32,x86::sreg32,x86::sreg32);
x86::reg32 glideClose(win32::WinApplication*,x86::CPU&,x86::reg32);
void dispatchError(win32::WinApplication*,x86::CPU&,const char*,bool);
void retireGraphics(win32::WinApplication*,const x86::CPU&);
class DriverApp;
void installNativeDrawScopes(DriverApp&);
void installSerializedBridge(DriverApp&);
template<auto F> struct CPUContract : std::false_type {};
#define CPU_GLIDE(F) template<> struct CPUContract<&F> : std::true_type {};
CPU_GLIDE(glideInit) CPU_GLIDE(glideErrorCallback) CPU_GLIDE(glideGet) CPU_GLIDE(glideGetString)
CPU_GLIDE(glideSelect) CPU_GLIDE(glideTexMin) CPU_GLIDE(glideTexMax) CPU_GLIDE(glideTexSize) CPU_GLIDE(glideResolutions)
CPU_GLIDE(draw_grFogTable)
CPU_GLIDE(draw_grFogColorValue)
CPU_GLIDE(draw_guGammaCorrectionRGB)
CPU_GLIDE(draw_grChromakeyValue)
CPU_GLIDE(draw_grAlphaTestReferenceValue)
CPU_GLIDE(draw_grRenderBuffer)
CPU_GLIDE(draw_grClipWindow)
CPU_GLIDE(draw_grColorCombine)
CPU_GLIDE(draw_grAlphaCombine)
CPU_GLIDE(draw_grAlphaBlendFunction)
CPU_GLIDE(draw_grCullMode)
CPU_GLIDE(draw_grTexFilterMode)
CPU_GLIDE(draw_grDitherMode)
CPU_GLIDE(draw_grChromakeyMode)
CPU_GLIDE(draw_grAlphaTestFunction)
CPU_GLIDE(draw_grDepthBufferMode)
CPU_GLIDE(draw_grDepthBufferFunction)
CPU_GLIDE(draw_grDepthMask)
CPU_GLIDE(draw_grFogMode)
CPU_GLIDE(draw_grDepthBiasLevel)
CPU_GLIDE(draw_grTexMipMapMode)
CPU_GLIDE(draw_grTexCombine)
CPU_GLIDE(draw_grTexSource)
CPU_GLIDE(draw_grTexClampMode)
CPU_GLIDE(draw_grTexLodBiasValue)
CPU_GLIDE(draw_grEnable)
CPU_GLIDE(draw_grDisable)
CPU_GLIDE(draw_grVertexLayout)
CPU_GLIDE(draw_grCoordinateSpace)
#undef CPU_GLIDE
// Only CPU state is inspected/changed by the contracts above; unsupported
// combinations still reach the original explicit diagnostic/fatal path.
template<auto F> void glideDispatch(win32::WinApplication*,x86::CPU&);
template<class> struct Signature;
template<class R,class... A> struct Signature<R(*)(win32::WinApplication*,x86::CPU&,A...)> {
    static constexpr unsigned count=sizeof...(A);
};
static std::array<x86::reg32,4> preserved(const x86::CPU& cpu) { return {cpu.ebx,cpu.esi,cpu.edi,cpu.ebp}; }
template<auto F> void traceImport(win32::WinApplication* app,x86::CPU& cpu) {
    constexpr unsigned count=Signature<decltype(F)>::count;
    const auto stack=cpu.esp; const auto registers=preserved(cpu);
    const bool report=driver_glide3::diagnostics::report(driver_glide3::diagnostics::Imports);
    if(report) {std::fprintf(stderr,"[driver-import] %s esp=0x%x args=",__PRETTY_FUNCTION__,stack);
    for(unsigned i=0;i<count;++i) std::fprintf(stderr,"%s0x%x",i?",":"",x86::reg32(app->getMemory<x86::reg32>(stack+4+4*i)));
    std::fputc('\n',stderr); std::fflush(stderr);}
    win32::Wrapper<decltype(F),F>::stdcall(app,cpu);
    NFS2_ASSERT(cpu.esp==stack+4+count*4 && preserved(cpu)==registers);
    if(report)std::fprintf(stderr,"[driver-import-return] eax=0x%x esp=0x%x; ABI checked\n",cpu.eax,cpu.esp);
}
template<unsigned Index> [[noreturn]] void failGlide(win32::WinApplication*,x86::CPU&);
}
#include "harness_bindings.h"

namespace driver_probe {
[[noreturn]] void missingGlide(const Contract& contract,win32::WinApplication* app,x86::CPU& cpu) {
    std::fprintf(stderr,"[glide3-missing] %s parameters=%s esp=0x%x args=",contract.name,contract.parameters,cpu.esp);
    for(unsigned i=0;i<contract.count;++i)
        std::fprintf(stderr,"%s0x%x",i?",":"",x86::reg32(app->getMemory<x86::reg32>(cpu.esp+4+4*i)));
    std::vector<char> trace(65536);
    std::fprintf(stderr,"\n[driver-identity] native-class=%u routing-byte=%u compatibility-byte=%u memory-policy=%u\n",
        unsigned(app->getMemory<x86::reg8>(0x100fd7c)),unsigned(app->getMemory<x86::reg8>(0x100fca8)),
        unsigned(app->getMemory<x86::reg8>(0x100fcc0)),unsigned(app->getMemory<x86::reg32>(0x100fd84)));
    emscripten_get_callstack(EM_LOG_JS_STACK,trace.data(),trace.size());
    std::fprintf(stderr,"\n[translated-stack]\n%s\nUnsupported contract/subset not executed; no success returned; prior stages reported separately.\n",trace.data());
    retireGraphics(app,cpu);std::fflush(stderr); std::abort();
}
template<unsigned Index> [[noreturn]] void failGlide(win32::WinApplication* app,x86::CPU& cpu) {
    missingGlide(contracts[Index],app,cpu);
}

#ifdef NFS_GLIDE3_GAME_PREVIEW
using ApplicationBase=nfs3hp::Application;
#else
using ApplicationBase=win32::WinApplication;
#endif
class DriverApp : public ApplicationBase {
public:
    std::array<win32::MethodPtr,9> nativeDrawOriginals{};
#ifdef NFS_GLIDE3_GAME_PREVIEW
    SDL_Mutex* graphicsGate=SDL_CreateMutex();
    std::atomic<SDL_ThreadID> renderOwner{0};
    uint32_t renderFS=0;
    const x86::CPU* renderCPU=nullptr;
    bool executionOwnerHeld(const x86::CPU& cpu){
        bool reused=false;
        const bool held=driver_glide3::epochOwnershipHeld(driver_glide3::diagnostics::ownershipReuse,renderOwner.load(),final_perf::currentThread(),
            renderFS,cpu.efs,graphics && graphics->onOwnerThread(),[&]{return executionContextHeld(cpu);},reused);
        if(!reused || !(final_perf::active&final_perf::SlimTelemetry))
            driver_glide3::diagnostics::add(reused?driver_glide3::diagnostics::OwnershipReuses:driver_glide3::diagnostics::OwnershipFullChecks);
        return held;
    }
    void lockGraphicsGate(){driver_glide3::diagnostics::Scope waited(driver_glide3::diagnostics::GraphicsGateWait);SDL_LockMutex(graphicsGate);}
    void beginRenderEpoch(const x86::CPU&);
    void endRenderEpoch();
    ~DriverApp(){NFS2_ASSERT(!renderOwner);setExecutionRelease(nullptr);setGraphicsInterop(nullptr);SDL_DestroyMutex(graphicsGate);}
#endif
    std::array<x86::reg32,2> registeredDrawTokens{};
    unsigned nativeDrawDepth=0;
    x86::reg32 nativeDrawFS=0;
    std::thread::id nativeDrawHost;
    DriverTLS tls;
    driver_glide3::Environment glide;
    driver_glide3::GuestIdentityStrings identityStrings;
    bool errorCallbackActive=false;
    driver_glide3::WebGLDevice* graphics=nullptr;
    driver_glide3::TextureArena textures;
    driver_glide3::DrawState drawState;
    std::unique_ptr<driver_glide3::LfbSurface> lfb;
    std::unique_ptr<driver_glide3::DrawPipeline> raster;
    driver_glide3::DrawPipeline& pipeline() {NFS2_ASSERT(graphics && graphics->token());if(!raster)raster=std::make_unique<driver_glide3::DrawPipeline>(*graphics,textures);return *raster;}
    bool knownCallback(x86::reg32 address) const {
        const auto found=m_methods.find(address-0x400000);
        return address==0x1001880 && found!=m_methods.end() && found->second.method==&modern_glide3_thrash::sub_1001880;
    }
    explicit DriverApp(driver_glide3::BackendCatalog catalog={})
#ifdef NFS_GLIDE3_GAME_PREVIEW
        :ApplicationBase("nfs3.exe"),glide(std::move(catalog)) {
#else
        :ApplicationBase("nfs3-loader-harness.exe",0x400000,sections()),glide(std::move(catalog)) {
#endif
        registerDriver(*this);
        modern_glide3_thrash::s_registry->registerSymbols(this);
        installNativeDrawScopes(*this);
        installSerializedBridge(*this);
        checkImage(*this);
        for(unsigned i=0;i<0x3000;i+=4) NFS2_ASSERT(getMemory<x86::reg32>(0x1011000+i)==0);
        std::fputs("[driver-map] relocated image, 1607 HIGHLOW cells, 60 IAT tokens, zero BSS and 514 methods checked\n",stderr);
        std::fprintf(stderr,"[backend-profile] id=%s evidence=%s devices=%u operational=%u contextVerified=%u\n",
            driver_glide3::BackendIdentity::profile,glide.backendEvidence(),glide.exposedBoards(),unsigned(glide.catalog().operational()),unsigned(glide.catalog().contextVerified()));
    }
};
template<auto F> void glideDispatch(win32::WinApplication* base,x86::CPU& cpu) {
    driver_glide3::cost::Sample attributed(driver_glide3::cost::Contract);
    std::optional<driver_glide3::diagnostics::Scope> measured;
    if(!(final_perf::active&final_perf::SlimTelemetry) || driver_glide3::diagnostics::verbose)
        measured.emplace(driver_glide3::diagnostics::Dispatch);
#ifdef NFS_GLIDE3_GAME_PREVIEW
    auto& app=*static_cast<DriverApp*>(base);
    NFS2_ASSERT(app.executionOwnerHeld(cpu));
    const bool individual=!app.nativeDrawDepth && !(driver_glide3::diagnostics::bridgeReuse && CPUContract<F>::value);
    if(individual){app.endRenderEpoch();app.lockGraphicsGate();}
    if(app.nativeDrawDepth)NFS2_ASSERT(app.nativeDrawFS==cpu.efs && app.nativeDrawHost==std::this_thread::get_id() && app.graphics && app.graphics->onOwnerThread());
    if(individual && app.graphics && app.graphics->borrowed())NFS2_ASSERT(app.graphics->acquireSerializedSDL());
    // Open may attach a borrowed context inside this call, so inspect it on
    // exit as well; never leave newly-created ownership on the worker.
    struct Release {DriverApp& app;bool individual;~Release(){if(individual){if(app.graphics && app.graphics->borrowed())NFS2_ASSERT(app.graphics->releaseSerializedSDL());SDL_UnlockMutex(app.graphicsGate);}}} release{app,individual};
#endif
    win32::Wrapper<decltype(F),F>::stdcall(base,cpu);
}
#include "serialized_bridge.h"
#include "native_draw_scopes.h"
void retireGraphics(win32::WinApplication* base,const x86::CPU& cpu) {
    auto& app=*static_cast<DriverApp*>(base);
#ifdef NFS_GLIDE3_GAME_PREVIEW
    if(app.graphics && app.graphics->borrowed() && !app.graphics->onOwnerThread()) {
        NFS2_ASSERT(app.executionContextHeld(cpu) && app.graphics->acquireSerializedSDL());
    }
#else
    NFS2_USE(cpu);
#endif
    if(app.graphics) {app.lfb.reset();app.raster.reset();app.drawState={};app.graphics->destroy();app.textures.clear();app.glide.shutdown();
        std::fputs("[webgl-retire] unsupported contract: context and partial resources destroyed before fatal stop\n",stderr);}
}
void dispatchError(win32::WinApplication* base,x86::CPU& cpu,const char* message,bool fatal) {
    auto& app=*static_cast<DriverApp*>(base);
    const auto callback=app.glide.callback();
    std::fprintf(stderr,"[glide3-error] fatal=%u message=%s callback=0x%x\n",unsigned(fatal),message,callback);
    if(!callback) return;
    NFS2_ASSERT(app.knownCallback(callback) && !app.errorCallbackActive);
    const x86::CPU saved=cpu;
    win32::MemMap storage(x86::reg32(std::strlen(message)+1));
    std::strcpy(&app.getMemory<char>(storage.getBlockStart()),message);
    app.errorCallbackActive=true;
    cpu.eax=storage.getBlockStart();cpu.edx=fatal?1:0;
    cpu.esp-=4;app.getMemory<x86::reg32>(cpu.esp)=0xdecafbad;
    cpu.ip=callback;app.dynamic_call(callback,cpu);
    const bool terminated=cpu.terminate;
    if(!terminated) NFS2_ASSERT(cpu.esp==saved.esp && preserved(cpu)==preserved(saved));
    const auto exitCode=cpu.eax;
    cpu=saved;cpu.terminate=cpu.terminate || terminated;
    if(terminated) cpu.eax=exitCode;
    app.errorCallbackActive=false;
}
#ifdef NFS_GLIDE3_GAME_PREVIEW
void prepareGameGraphics(DriverApp&,x86::CPU&);
#endif
void glideInit(win32::WinApplication* base,x86::CPU& cpu) {
    NFS2_USE(cpu);
    auto& state=static_cast<DriverApp*>(base)->glide;
    state.initialize();
    std::fprintf(stderr,"[glide3-lifecycle] init generation=%u initialized=%u callback=0x%x boards=%u backend=%s; void\n",
        state.generation(),unsigned(state.initialized()),state.callback(),state.exposedBoards(),state.backendEvidence());
}
void glideShutdown(win32::WinApplication* base,x86::CPU& cpu) {
    checkPendingDraw(base,cpu,"grGlideShutdown");
    auto& state=static_cast<DriverApp*>(base)->glide;
    auto& app=*static_cast<DriverApp*>(base);
    app.lfb.reset();app.raster.reset();app.drawState={};
    if(app.graphics && app.graphics->token()) app.graphics->close(app.graphics->token());
    app.textures.clear();state.shutdown();
    std::fprintf(stderr,"[glide3-lifecycle] shutdown generation=%u initialized=0 callback=0x%x selected=-1; void\n",state.generation(),state.callback());
}
void glideErrorCallback(win32::WinApplication* base,x86::CPU& cpu,win32::Packed<const void> pointer) {
    auto& app=*static_cast<DriverApp*>(base);
    if(!app.glide.setCallback(pointer,app.knownCallback(pointer))) {
        dispatchError(base,cpu,"grErrorSetCallback: unknown guest callback ABI",false);return;
    }
    std::fprintf(stderr,"[glide3-lifecycle] error callback=0x%x ABI=%s; void\n",x86::reg32(pointer),pointer?"pinned-watcom-eax-edx":"disabled");
}
x86::reg32 glideGet(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 parameter,x86::reg32 length,win32::Packed<x86::sreg32> output) {
    auto& app=*static_cast<DriverApp*>(base);
    if(parameter==0x14 && app.graphics && app.graphics->token()) {
        if(length!=4 || !output || !win32::MemMap::containsRange(output,4)) {dispatchError(base,cpu,"grGet(PENDING_BUFFERSWAPS): invalid 4-byte output",false);return 0;}
        // No deferred Glide swap-command queue: present submits synchronously.
        // This is NOT a measurement of GPU completion or browser compositor lag.
        app.getMemory<int32_t>(output)=0;
        if(driver_glide3::diagnostics::report(driver_glide3::diagnostics::PendingQueries))std::fputs("[glide3-query] PENDING_BUFFERSWAPS=0 (no deferred Glide commands; browser display timing unqueried) returnedBytes=4\n",stderr);return 4;
    }
    if(parameter==0x26 && app.graphics && app.graphics->token()) {
        if(length!=16 || !output || !win32::MemMap::containsRange(output,16)) {dispatchError(base,cpu,"grGet(VIEWPORT): invalid 16-byte output",false);return 0;}
        const int32_t viewport[4]={0,0,app.graphics->width(),app.graphics->height()};
        std::memcpy(&app.getMemory<char>(output),viewport,16);std::fprintf(stderr,"[glide3-query] viewport=0,0,%d,%d returnedBytes=16\n",viewport[2],viewport[3]);return 16;
    }
    if(!driver_glide3::Environment::supportsQuery(parameter)) {
        if(parameter>=1 && parameter<=0x2a) {
            std::fprintf(stderr,"[glide3-query-unavailable] selector=0x%x length=%u backend=%s; known contract not implemented\n",parameter,length,app.glide.backendEvidence());
            for(const auto& contract:contracts) if(!std::strcmp(contract.name,"_grGet@12")) missingGlide(contract,base,cpu);
            NFS2_ASSERT(false);
        }
        dispatchError(base,cpu,"grGet: invalid selector; no output written",false);return 0;
    }
    if(length!=4 || !output || !win32::MemMap::containsRange(output,length)) {
        dispatchError(base,cpu,"grGet: invalid byte count or unmapped output buffer",false);return 0;
    }
    x86::sreg32 value=0;
    const auto status=app.glide.query(parameter,value);
    if(status!=driver_glide3::Environment::Query::Value) {
        std::fprintf(stderr,"[glide3-query] selector=0x%x returnedBytes=0 outputUnchanged=1 reason=%s evidence=%s\n",
            parameter,status==driver_glide3::Environment::Query::NoSelectedDevice?"no-selected-device":"capability-not-supplied",app.glide.backendEvidence());
        return 0;
    }
    app.getMemory<x86::sreg32>(output)=value;
    if(parameter==driver_glide3::Environment::NumBoards)
        std::fprintf(stderr,"[glide3-query] GR_NUM_BOARDS(0x0f) length=%u output=0x%x value=%d returnedBytes=4 evidence=%s initialized=%u\n",
            length,x86::reg32(output),value,app.glide.backendEvidence(),unsigned(app.glide.initialized()));
    else if(driver_glide3::diagnostics::report(driver_glide3::diagnostics::CapabilityQueries))std::fprintf(stderr,"[glide3-query] selector=0x%x value=%d returnedBytes=4 evidence=%s (provider evidence; memory numbers are backend policy)\n",parameter,value,app.glide.backendEvidence());
    return 4;
}
x86::reg32 glideGetString(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 selector) {
    auto& app=*static_cast<DriverApp*>(base);
    const auto pointer=app.identityStrings.get(app,selector);
    if(driver_glide3::BackendIdentity::stringIndex(selector)==5)
        dispatchError(base,cpu,"grGetString: invalid selector; returning guest ERROR string",false);
    std::fprintf(stderr,"[glide3-string] selector=0x%x guest=0x%x value=\"%s\" profile=%s evidence=%s\n",
        selector,pointer,&app.getMemory<char>(pointer),driver_glide3::BackendIdentity::profile,app.glide.backendEvidence());
    return pointer;
}
void glideSelect(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 device) {
    auto& app=*static_cast<DriverApp*>(base);
    if(!app.glide.select(device)) dispatchError(base,cpu,"grSstSelect: no exposed device at requested index",false);
    std::fprintf(stderr,"[glide3-select] requested=%d selected=%d evidence=%s; void\n",device,app.glide.selected(),app.glide.backendEvidence());
}

static bool textureDevice(const DriverApp& app,x86::sreg32 tmu) {
    return app.glide.initialized() && app.glide.selected()==0 && app.glide.catalog().resourceProfileVerified() && tmu==0;
}
x86::reg32 glideTexMin(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 tmu) {
    auto& app=*static_cast<DriverApp*>(base);
    if(!textureDevice(app,tmu)) {dispatchError(base,cpu,"grTexMinAddress: no verified selected TMU0",false);return 0;}
    if(driver_glide3::diagnostics::reportTMU(0))std::fprintf(stderr,"[glide3-tmu] minimum=0 TMU0 virtual offset; this query is not proof of a resident texture\n");return app.textures.minimum();
}
x86::reg32 glideTexMax(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 tmu) {
    auto& app=*static_cast<DriverApp*>(base);
    if(!textureDevice(app,tmu)) {
        std::fprintf(stderr,"[glide3-tmu-unavailable] TMU=%d evidence=%s; cannot provide a texture interval without verified provider\n",tmu,app.glide.backendEvidence());
        for(const auto& contract:contracts) if(!std::strcmp(contract.name,"_grTexMaxAddress@4"))missingGlide(contract,base,cpu);
    }
    auto maximum = app.textures.maximum();
#if defined(NFS_GLIDE3_GAME_PREVIEW) && defined(NFS_ADDON_CAREER)
    // Conversion also keeps the replacement shapes of its runners resident.
    // On the maximum local grid THRASH exhausted its virtual interval before
    // loading the HUD sprites. Leave the ordinary limit in place elsewhere.
    using Arena = driver_glide3::TextureArena;
    auto budget = Arena::DefaultBudget;
    if (custom_event::localConversionRace()) {
        budget = std::max(budget, 48u * 1024 * 1024);
        app.textures.extendTo(budget);
    }
    maximum = budget - Arena::Alignment;
#endif
    if (driver_glide3::diagnostics::reportTMU(1))
        std::fprintf(stderr, "[glide3-tmu] TMU0 budget=%u min=0 maxStart=%u endExclusive=%u alignment=16 policy=virtual-not-VRAM uploads=bounded-single-level-subset\n",
            maximum + driver_glide3::TextureArena::Alignment, maximum,
            maximum + driver_glide3::TextureArena::Alignment);
    return maximum;
}
x86::reg32 glideTexSize(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 small,x86::sreg32 large,x86::sreg32 aspect,x86::sreg32 format) {
    const auto result=driver_glide3::TextureArena::bytes(small,large,aspect,format);
    if(!result) {dispatchError(base,cpu,"grTexCalcMemRequired: unsupported/invalid LOD, aspect or format",false);return 0;}
    if(driver_glide3::diagnostics::reportTMU(2))std::fprintf(stderr,"[glide3-tmu-size] small=%d large=%d aspect=%d format=%d alignedBytes=%u; size contract only\n",small,large,aspect,format,*result);return *result;
}
x86::sreg32 glideResolutions(win32::WinApplication* base,x86::CPU& cpu,win32::Packed<const driver_glide3::Resolution> pattern,win32::Packed<driver_glide3::Resolution> output) {
    auto& app=*static_cast<DriverApp*>(base);
    if(!app.glide.initialized() || app.glide.selected()!=0 || !app.glide.catalog().resourceProfileVerified())return 0;
    if(!pattern || !win32::MemMap::containsRange(pattern,16)) {dispatchError(base,cpu,"grQueryResolutions: invalid template",false);return 0;}
    const auto available=app.glide.catalog().availableModes();
    const auto matches=driver_glide3::resolutions(app.getMemory<driver_glide3::Resolution>(pattern),available);
    const auto bytes=matches.size()*16;
    if(output && bytes) {
        if(!win32::MemMap::containsRange(output,bytes)) {dispatchError(base,cpu,"grQueryResolutions: output outside guest memory",false);return 0;}
        std::memcpy(&app.getMemory<char>(output),matches.data(),bytes);
    }
    std::fprintf(stderr,"[glide3-resolutions] bytes=%zu output=0x%x modeMask=0x%02x refresh=60Hz-enum0 colors=2 aux=0/1\n",bytes,x86::reg32(output),available);return x86::sreg32(bytes);
}
x86::reg32 glideOpen(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 window,x86::sreg32 resolution,x86::sreg32 refresh,x86::sreg32 color,x86::sreg32 origin,x86::sreg32 colors,x86::sreg32 aux) {
    checkPendingDraw(base,cpu,"grSstWinOpen");
    auto& app=*static_cast<DriverApp*>(base);
#ifdef NFS_GLIDE3_GAME_PREVIEW
    prepareGameGraphics(app,cpu);
#endif
    if(!textureDevice(app,0) || !app.graphics)return 0;
    const auto token=app.graphics->open(window,resolution,refresh,color,origin,colors,aux);
    std::fprintf(stderr,"[glide3-open] window=0x%x res=%d refresh=%d color=%d origin=%d colors=%d aux=%d token=0x%x\n",window,resolution,refresh,color,origin,colors,aux,token);
    if(token) {app.lfb.reset();app.raster.reset();app.drawState=driver_glide3::DrawState::opened(app.graphics->width(),app.graphics->height());}
    if(!token)dispatchError(base,cpu,"grSstWinOpen: invalid request, live context, lost provider or framebuffer allocation failure",false);return token;
}
x86::reg32 glideClose(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 token) {
    auto& app=*static_cast<DriverApp*>(base);
    if(app.graphics && !app.graphics->onOwnerThread()) {std::fputs("[glide3-close-rejected] foreign thread; owner state retained\n",stderr);return 0;}
    if(app.graphics && app.graphics->token()==token && app.lfb && app.lfb->active()) {
        std::fputs("[glide3-close-rejected] active LFB lock; token, staging and rendering state retained\n",stderr);return 0;
    }
    if(app.graphics && app.graphics->token()==token)checkPendingDraw(base,cpu,"grSstWinClose");
    if(app.graphics && app.graphics->token()==token) {app.lfb.reset();app.raster.reset();app.drawState={};}
    if(!app.graphics || !app.graphics->close(token)) {dispatchError(base,cpu,"grSstWinClose: invalid/stale context or wrong owner",false);return 0;}
    app.textures.clear();return 1;
}
#include "split_draw.h"

win32::DWORD runtimeTlsAlloc(win32::WinApplication* base,x86::CPU& cpu) {
    const auto index=static_cast<DriverApp*>(base)->tls.allocate();
    if(index==0xffffffff) win32::kernel32::SetLastError(base,cpu,8);return index;
}
win32::BOOL runtimeTlsFree(win32::WinApplication* base,x86::CPU& cpu,win32::DWORD index) {
    const bool result=static_cast<DriverApp*>(base)->tls.release(index);
    if(!result) win32::kernel32::SetLastError(base,cpu,87);return result;
}
x86::reg32 runtimeTlsGetValue(win32::WinApplication* base,x86::CPU& cpu,win32::DWORD index) {
    x86::reg32 value=0;const bool result=static_cast<DriverApp*>(base)->tls.get(cpu.efs,index,value);
    win32::kernel32::SetLastError(base,cpu,result?0:87);return value;
}
win32::BOOL runtimeTlsSetValue(win32::WinApplication* base,x86::CPU& cpu,win32::DWORD index,win32::Packed<void> value) {
    const bool result=static_cast<DriverApp*>(base)->tls.set(cpu.efs,index,x86::reg32(value));
    if(!result) win32::kernel32::SetLastError(base,cpu,87);return result;
}

} // namespace driver_probe
