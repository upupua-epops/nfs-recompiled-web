#ifdef NFS_GLIDE3_RACE_PERFORMANCE
#include "race-performance/serialized_bridge.h"
#else
// Included within driver_probe. No ownership survives a guest VM unlock.
#ifdef NFS_GLIDE3_GAME_PREVIEW
void DriverApp::beginRenderEpoch(const x86::CPU& cpu){
    NFS2_ASSERT(executionOwnerHeld(cpu) && graphics && graphics->borrowed());
    const auto host=SDL_GetCurrentThreadID();
    if(renderOwner.load()==host){NFS2_ASSERT(renderFS==cpu.efs && graphics->onOwnerThread());return;}
    win32::webperf::OwnerScope work(win32::webperf::OwnerWork::GlideAcquire);
    lockGraphicsGate();NFS2_ASSERT(!renderOwner.load());
    NFS2_ASSERT(graphics->acquireSerializedSDL());renderFS=cpu.efs;renderCPU=&cpu;renderOwner=host;
    pipeline().beginSerializedLease();driver_glide3::diagnostics::add(driver_glide3::diagnostics::RenderEpochs);
}
void DriverApp::endRenderEpoch(){
    if(!renderOwner.load())return;
    win32::webperf::OwnerScope work(win32::webperf::OwnerWork::GlideRelease);
    NFS2_ASSERT(renderOwner.load()==SDL_GetCurrentThreadID());
    x86::CPU owner{};owner.efs=renderFS;NFS2_ASSERT(executionContextHeld(owner));
    // Validate queued errors before a host renderer can query the shared GL
    // error state. This is one check per completed epoch, never per primitive.
    if(raster){NFS2_ASSERT(renderCPU);auto context=*renderCPU;checkPendingDraw(this,context,"VM render epoch release");raster->endSerializedLease();}
    NFS2_ASSERT(graphics && graphics->borrowed() && graphics->releaseSerializedSDL());
    renderOwner=0;renderFS=0;renderCPU=nullptr;SDL_UnlockMutex(graphicsGate);
}
static void beforeExecutionRelease(win32::WinApplication& base,const x86::CPU& cpu){
    auto& app=static_cast<DriverApp&>(base);NFS2_ASSERT(!app.nativeDrawDepth);
    if(app.renderOwner.load()){NFS2_ASSERT(app.renderFS==cpu.efs);driver_glide3::diagnostics::add(driver_glide3::diagnostics::EpochYields);app.endRenderEpoch();}
}
static void hostGraphicsInterop(win32::WinApplication& base,bool begin){
    auto& app=static_cast<DriverApp&>(base);
    if(begin){
        // A same-thread host renderer invalidates our session before taking
        // the gate. A foreign renderer waits WITHOUT the guest VM lock; its
        // clearCurrent releases the gate before it reacquires that VM lock.
        if(app.renderOwner.load()==SDL_GetCurrentThreadID())app.endRenderEpoch();
        app.lockGraphicsGate();driver_glide3::diagnostics::add(driver_glide3::diagnostics::HostInterop);
    }else SDL_UnlockMutex(app.graphicsGate);
}
void installSerializedBridge(DriverApp& app){NFS2_ASSERT(app.graphicsGate);app.setExecutionRelease(beforeExecutionRelease);app.setGraphicsInterop(hostGraphicsInterop);}
#else
void installSerializedBridge(DriverApp&){}
#endif
#endif
