// Included inside driver_probe. Scope boundaries are real native exports,
// verified against the exact input DLL by glide3_draw_scope_reference.py.
// Every reachable call is grDrawTriangle or grDrawLine: no callbacks, yield,
// Windows API, upload, surface operation or present occurs within a scope.
inline constexpr uint32_t nativeDrawAddresses[]={0x1003480,0x10035f0,0x10037a0,0x10038a0,0x10039d0,0x1003d90,0x1003f20,0x1003fd0,0x10040b0};
inline constexpr const char* nativeDrawNames[]={"_THRASH_drawquad@16","_THRASH_drawquadmesh@12","_THRASH_drawtri@12","_THRASH_drawtrimesh@12","_THRASH_drawtristrip@8","_THRASH_drawtrifan@8","_THRASH_drawline@8","_THRASH_drawlinemesh@12","_THRASH_drawlinestrip@8"};
inline constexpr unsigned nativeDrawPops[]={16,12,12,12,8,8,8,12,8};
template<unsigned I> void nativeDrawScope(win32::WinApplication* base,x86::CPU& cpu) {
    driver_glide3::cost::Sample attributed(driver_glide3::cost::NativeDraw);
    auto& app=*static_cast<DriverApp*>(base);
    if(!driver_glide3::diagnostics::bridgeReuse || !app.graphics || !app.graphics->token()) {app.nativeDrawOriginals[I](base,cpu);return;}
    NFS2_ASSERT(!app.nativeDrawDepth); // verified exports cannot reenter
#ifdef NFS_GLIDE3_GAME_PREVIEW
    NFS2_ASSERT(app.executionOwnerHeld(cpu));
#endif
    const auto mode=glide_batch::active;
    auto expected=app.registeredDrawTokens;
    if(!mode || (mode&8)) {
        const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
        const std::array<x86::reg32,2> lookedUp{(*library)["_grDrawTriangle@12"].first,(*library)["_grDrawLine@8"].first};
        if(mode&8) {
            ++glide_batch::metrics.tokenChecks;
            if(expected!=lookedUp) {
                ++glide_batch::metrics.tokenMismatches;
                std::fputs("[glide-batch-mismatch] registered draw tokens diverged\n",stderr);
                std::abort();
            }
        }
        expected=lookedUp;
    } else ++glide_batch::metrics.tokenHits;
    NFS2_ASSERT(expected[0] && expected[1]);
    NFS2_ASSERT(app.getMemory<uint32_t>(0x10114f8)==expected[0]);
    NFS2_ASSERT(app.getMemory<uint32_t>(0x10114e8)==expected[1]);
    const auto stack=cpu.esp;const auto registers=preserved(cpu);
    bool epoch=false;
#ifdef NFS_GLIDE3_GAME_PREVIEW
    epoch=driver_glide3::diagnostics::serializedReuse && app.graphics->borrowed();
    if(epoch)app.beginRenderEpoch(cpu);else app.lockGraphicsGate();
#endif
    if(!epoch && app.graphics->borrowed())NFS2_ASSERT(app.graphics->acquireSerializedSDL());
    NFS2_ASSERT(app.graphics->onOwnerThread());
    app.nativeDrawDepth=1;app.nativeDrawFS=cpu.efs;app.nativeDrawHost=std::this_thread::get_id();
    if(!(final_perf::active&final_perf::SlimTelemetry)) {
        driver_glide3::diagnostics::add(driver_glide3::diagnostics::NativeScopes);
        driver_glide3::diagnostics::add(static_cast<driver_glide3::diagnostics::Counter>(driver_glide3::diagnostics::NativeQuad+I));
    }
    app.pipeline().beginNativeScope();
#if defined(NFS_GLIDE3_GAME_PREVIEW) || defined(GLIDE3_FRAME_CAPTURE_TEST)
    driver_glide3::frame_capture::native(nativeDrawAddresses[I]);
#endif
#ifdef NFS_GLIDE3_GAME_PREVIEW
    glide3_race::native(nativeDrawAddresses[I]);
#endif
    app.nativeDrawOriginals[I](base,cpu);
#if defined(NFS_GLIDE3_GAME_PREVIEW) || defined(GLIDE3_FRAME_CAPTURE_TEST)
    driver_glide3::frame_capture::native(0);
#endif
#ifdef NFS_GLIDE3_GAME_PREVIEW
    glide3_race::native(0);
#endif
    NFS2_ASSERT(cpu.esp==stack+4+nativeDrawPops[I] && preserved(cpu)==registers && cpu.efs==app.nativeDrawFS && std::this_thread::get_id()==app.nativeDrawHost);
#ifdef NFS_GLIDE3_GAME_PREVIEW
    NFS2_ASSERT(app.executionOwnerHeld(cpu));
#endif
    app.pipeline().endNativeScope();app.nativeDrawDepth=0;
    if(!epoch && app.graphics->borrowed())NFS2_ASSERT(app.graphics->releaseSerializedSDL());
#ifdef NFS_GLIDE3_GAME_PREVIEW
    if(!epoch)SDL_UnlockMutex(app.graphicsGate);
#endif
}
template<size_t... I> void installNativeDrawScopesImpl(DriverApp& app,std::index_sequence<I...>) {
    ((app.nativeDrawOriginals[I]=app.replaceMethod(nativeDrawAddresses[I],{"verified native draw ownership scope",&nativeDrawScope<I>})),...);
    for(auto original:app.nativeDrawOriginals)NFS2_ASSERT(original);
    // Export tokens allocated by Library are separate from relocated native
    // entry addresses. The game uses GetProcAddress tokens; harnesses can call
    // literal entries. Both must preserve the same bounded ownership contract.
    auto* library=win32::Library::findLibrary("modern_glide3_thrash.dll");NFS2_ASSERT(library);
    auto alias=[&](unsigned i,uint32_t address,win32::MethodPtr wrapper){NFS2_ASSERT(address && address!=nativeDrawAddresses[i]);const auto old=app.replaceMethod(address,{"verified native exported draw ownership scope",wrapper});NFS2_ASSERT(old==app.nativeDrawOriginals[i]);};
    (alias(I,(*library)[nativeDrawNames[I]].first,&nativeDrawScope<I>),...);
}
void installNativeDrawScopes(DriverApp& app){installNativeDrawScopesImpl(app,std::make_index_sequence<9>{});}
