// Included inside driver_probe, after DriverApp is defined.
[[noreturn]] static void unsupportedDraw(const char* name,win32::WinApplication* app,x86::CPU& cpu,const char* reason) {
    std::fprintf(stderr,"[glide3-subset-boundary] %s: %s\n",name,reason);
    for(const auto& contract:contracts) if(std::string(contract.name).rfind(std::string("_")+name+"@",0)==0)missingGlide(contract,app,cpu);
    std::abort();
}
static uint32_t floatBits(float value) {uint32_t result;std::memcpy(&result,&value,4);return result;}
void checkPendingDraw(win32::WinApplication* base,x86::CPU& cpu,const char* boundary) {
    auto& app=*static_cast<DriverApp*>(base);
    if(app.raster && !app.raster->checkDrawErrors(boundary))unsupportedDraw(boundary,base,cpu,"queued GL draw failed; no publication or subsequent operation performed");
}
static void applyDrawState(win32::WinApplication* base,x86::CPU& cpu,const char* name,std::vector<uint32_t> args) {
    auto& app=*static_cast<DriverApp*>(base);
    if(driver_glide3::diagnostics::report(driver_glide3::diagnostics::States)) {
        std::fprintf(stderr,"[glide3-state] %s args=",name);
        for(auto arg:args)std::fprintf(stderr,"0x%x,",arg);std::fputc('\n',stderr);
    }
    if(!app.graphics || !app.graphics->token() || !app.drawState.set(name,args))unsupportedDraw(name,base,cpu,"not supported in current context/subset; no state committed");
}
void draw_grChromakeyValue(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 value) {applyDrawState(base,cpu,"grChromakeyValue",{value});}
void draw_grFogColorValue(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 value) {applyDrawState(base,cpu,"grFogColorValue",{value});}
void draw_grFogTable(win32::WinApplication* base,x86::CPU& cpu,win32::Packed<const void> pointer) {
    auto& app=*static_cast<DriverApp*>(base);
    if(!app.graphics || !app.graphics->token() || !pointer || !win32::MemMap::containsRange(pointer,64))
        unsupportedDraw("grFogTable",base,cpu,"requires live context and mapped 64-byte table; previous state retained");
    app.drawState.fogData.upload(reinterpret_cast<const uint8_t*>(&app.getMemory<char>(pointer)));
    ++app.drawState.revision;
    // Upload copies bytes immediately; GL submissions already own their uniforms.
    static unsigned reports=0;
    if(reports++<8)std::fprintf(stderr,"[glide3-fog-table] guest=0x%x entries=64 hash=0x%08x first=%u last=%u policy=Original ownedCopy=1\n",uint32_t(pointer),app.drawState.fogData.tableHash(),app.drawState.fogData.table.front(),app.drawState.fogData.table.back());
}
void draw_guGammaCorrectionRGB(win32::WinApplication* base,x86::CPU& cpu,float r,float g,float b) {applyDrawState(base,cpu,"guGammaCorrectionRGB",{floatBits(r),floatBits(g),floatBits(b)});}
void draw_grBufferSwap(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 interval) {
#ifdef NFS_GLIDE3_GAME_PREVIEW
    win32::webperf::OwnerScope ownerWork(win32::webperf::OwnerWork::Swap,glide3_race::activeRace());
    glide3_race::beginSwap();
#endif
    checkPendingDraw(base,cpu,"grBufferSwap");
    auto& app=*static_cast<DriverApp*>(base);
    if(app.lfb && app.lfb->active())unsupportedDraw("grBufferSwap",base,cpu,"active LFB lock; no swap performed");
    if (!race_scope::worldView(*base)) stable::resetImages();
    stable::pauseSwap(race_scope::worldView(*base) && (scene_split::read(*base,0x7d36a0) || scene_split::read(*base,0x7d36a8)));
    const bool completesPublication=stable::mayPublish(1);
#ifdef NFS_GLIDE3_GAME_PREVIEW
    if(completesPublication && app.graphics)driver_glide3::frame_capture::boundary(app.graphics->diagnosticContext(),app.graphics->width(),app.graphics->height(),glide3_race::activeRace());
#endif
    if(!app.graphics || !app.graphics->present(interval))unsupportedDraw("grBufferSwap",base,cpu,"no owned context, unsupported interval or presentation failed");
#ifdef NFS_GLIDE3_GAME_PREVIEW
    glide3_race::sample(base,false,completesPublication);
#endif
}
void draw_grAlphaTestReferenceValue(win32::WinApplication* base,x86::CPU& cpu,x86::reg8 p0) {applyDrawState(base,cpu,"grAlphaTestReferenceValue",{x86::reg32(p0)});}
void draw_grRenderBuffer(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0) {applyDrawState(base,cpu,"grRenderBuffer",{x86::reg32(p0)});}
void draw_grClipWindow(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0,x86::reg32 p1,x86::reg32 p2,x86::reg32 p3) {
    applyDrawState(base,cpu,"grClipWindow",{x86::reg32(p0),x86::reg32(p1),x86::reg32(p2),x86::reg32(p3)});
    static_cast<DriverApp*>(base)->graphics->reportClip({p0,p1,p2,p3});
}
void draw_grColorCombine(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2,x86::sreg32 p3,x86::reg32 p4) {applyDrawState(base,cpu,"grColorCombine",{x86::reg32(p0),x86::reg32(p1),x86::reg32(p2),x86::reg32(p3),x86::reg32(p4)});}
void draw_grAlphaCombine(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2,x86::sreg32 p3,x86::reg32 p4) {applyDrawState(base,cpu,"grAlphaCombine",{x86::reg32(p0),x86::reg32(p1),x86::reg32(p2),x86::reg32(p3),x86::reg32(p4)});}
void draw_grAlphaBlendFunction(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2,x86::sreg32 p3) {applyDrawState(base,cpu,"grAlphaBlendFunction",{x86::reg32(p0),x86::reg32(p1),x86::reg32(p2),x86::reg32(p3)});}
void draw_grCullMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0) {applyDrawState(base,cpu,"grCullMode",{x86::reg32(p0)});}
void draw_grTexFilterMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2) {applyDrawState(base,cpu,"grTexFilterMode",{x86::reg32(p0),x86::reg32(p1),x86::reg32(p2)});}
void draw_grDitherMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0) {applyDrawState(base,cpu,"grDitherMode",{x86::reg32(p0)});}
void draw_grChromakeyMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0) {applyDrawState(base,cpu,"grChromakeyMode",{x86::reg32(p0)});}
void draw_grAlphaTestFunction(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0) {applyDrawState(base,cpu,"grAlphaTestFunction",{x86::reg32(p0)});}
void draw_grDepthBufferMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0) {applyDrawState(base,cpu,"grDepthBufferMode",{x86::reg32(p0)});}
void draw_grDepthBufferFunction(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0) {applyDrawState(base,cpu,"grDepthBufferFunction",{x86::reg32(p0)});}
void draw_grDepthMask(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0) {applyDrawState(base,cpu,"grDepthMask",{x86::reg32(p0)});}
void draw_grFogMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0) {applyDrawState(base,cpu,"grFogMode",{x86::reg32(p0)});}
void draw_grDepthBiasLevel(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0) {applyDrawState(base,cpu,"grDepthBiasLevel",{x86::reg32(p0)});}
void draw_grTexMipMapMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::reg32 p2) {applyDrawState(base,cpu,"grTexMipMapMode",{x86::reg32(p0),x86::reg32(p1),x86::reg32(p2)});}
void draw_grTexCombine(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2,x86::sreg32 p3,x86::sreg32 p4,x86::reg32 p5,x86::reg32 p6) {applyDrawState(base,cpu,"grTexCombine",{x86::reg32(p0),x86::reg32(p1),x86::reg32(p2),x86::reg32(p3),x86::reg32(p4),x86::reg32(p5),x86::reg32(p6)});}
void draw_grTexClampMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2) {applyDrawState(base,cpu,"grTexClampMode",{x86::reg32(p0),x86::reg32(p1),x86::reg32(p2)});}
void draw_grTexLodBiasValue(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,float p1) {applyDrawState(base,cpu,"grTexLodBiasValue",{x86::reg32(p0),floatBits(p1)});}
void draw_grEnable(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0) {applyDrawState(base,cpu,"grEnable",{x86::reg32(p0)});}
void draw_grDisable(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0) {
    if(p0==4) {
        auto& app=*static_cast<DriverApp*>(base);
        if(!app.glide.disableLogo())unsupportedDraw("grDisable",base,cpu,"SHAMELESS_PLUG disable requires initialized library");
        std::fputs("[glide3-library-state] SHAMELESS_PLUG disabled; retained before context; own backend has no manufacturer overlay; enable unsupported\n",stderr);return;
    }
    applyDrawState(base,cpu,"grDisable",{x86::reg32(p0)});
}
void draw_grCoordinateSpace(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0) {applyDrawState(base,cpu,"grCoordinateSpace",{x86::reg32(p0)});}

void draw_grVertexLayout(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 parameter,x86::sreg32 offset,x86::reg32 enabled) {
    auto& app=*static_cast<DriverApp*>(base);
    if(!app.graphics || !app.graphics->token() || !app.drawState.layout(parameter,uint32_t(offset),enabled))unsupportedDraw("grVertexLayout",base,cpu,"unsupported parameter, offset or enable");
    if(driver_glide3::diagnostics::verbose)std::fprintf(stderr,"[glide3-layout] parameter=0x%x offset=%d enabled=%u extent=%u\n",parameter,offset,enabled,app.drawState.vertexBytes());
}
void draw_grBufferClear(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 color,x86::reg8 alpha,x86::reg32 depth) {
    checkPendingDraw(base,cpu,"grBufferClear");
    auto& app=*static_cast<DriverApp*>(base);
    if(app.lfb && app.lfb->active())unsupportedDraw("grBufferClear",base,cpu,"active LFB lock");
    if(!app.drawState.renderBuffer || !app.pipeline().clearBuffer(app.drawState,color,alpha,depth))unsupportedDraw("grBufferClear",base,cpu,"missing target/clip/depth-write state or invalid clear/depth");
    stable::written(*app.drawState.renderBuffer);
}
void draw_grTexSource(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 tmu,x86::reg32 start,x86::reg32 mask,win32::Packed<const void> pointer) {
    auto& app=*static_cast<DriverApp*>(base);
    if(app.graphics && app.graphics->startupImageTrace && pointer && win32::MemMap::containsRange(pointer,20)) {
        const driver_glide3::TexInfo info=app.getMemory<driver_glide3::TexInfo>(pointer);
        static unsigned reports=0;if(reports++<8)std::fprintf(stderr,"[startup-texture-source] tmu=%d start=%u mask=%u pointer=0x%x small=%d large=%d aspect=%d format=%d data=0x%x\n",tmu,start,mask,uint32_t(pointer),info.small,info.large,info.aspect,info.format,info.data);
    }
    const bool mapped=pointer && win32::MemMap::containsRange(pointer,20);
    const char* reason=tmu!=0?"TMU not supported":mask!=3?"LOD mask not supported":!mapped?"unmapped/null guest TexInfo":nullptr;
    if(!reason && !app.pipeline().bind(start,app.getMemory<driver_glide3::TexInfo>(pointer)))reason=app.pipeline().lastBindingError();
    if(reason){
        std::fprintf(stderr,"[glide3-source-rejected] reason=%s tmu=%d start=0x%x mask=%u guest=0x%x mapped=%u",reason,tmu,start,mask,uint32_t(pointer),unsigned(mapped));
        if(mapped){const driver_glide3::TexInfo info=app.getMemory<driver_glide3::TexInfo>(pointer);std::fprintf(stderr," small=%d large=%d aspect=%d format=%d data=0x%x",info.small,info.large,info.aspect,info.format,info.data);}
        std::fputc('\n',stderr);unsupportedDraw("grTexSource",base,cpu,reason);
    }
    if(driver_glide3::diagnostics::report(driver_glide3::diagnostics::Sources))std::fprintf(stderr,"[glide3-source] TMU0 start=%u info=0x%x\n",start,x86::reg32(pointer));
}
x86::reg32 draw_grTexDownloadMipMapLevelPartial(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 tmu,x86::reg32 start,x86::sreg32 lod,x86::sreg32 large,x86::sreg32 aspect,x86::sreg32 format,x86::reg32 mask,win32::Packed<const void> data,x86::sreg32 first,x86::sreg32 last) {
    checkPendingDraw(base,cpu,"grTexDownloadMipMapLevelPartial");
    auto& app=*static_cast<DriverApp*>(base);
    const char* reason=driver_glide3::textureUploadShapeError(tmu,lod,large,aspect,format,mask,first,last);
    const bool descriptor=!reason;
    const size_t bytes=descriptor?size_t(2*(1<<lod)*(1<<lod)):0;
    if(!descriptor || !data || !win32::MemMap::containsRange(data,bytes) || !app.graphics || !app.graphics->token()) {
        if(app.graphics && app.graphics->startupImageTrace) {
            static unsigned reports=0;if(reports++<8)std::fprintf(stderr,"[startup-texture-rejected] tmu=%d start=%u lod=%d large=%d aspect=%d format=%d mask=%u data=0x%x first=%d last=%d descriptorSupported=%u\n",tmu,start,lod,large,aspect,format,mask,uint32_t(data),first,last,unsigned(descriptor));
        }
        if(!reason)reason=(!data || !win32::MemMap::containsRange(data,bytes))?"unmapped/null guest source":"no live context";
        std::fprintf(stderr,"[glide3-upload-rejected] reason=%s tmu=%d start=%u lod=%d large=%d aspect=%d format=%d mask=%u data=0x%x rows=%d..%d FALSE noWrite=1\n",reason,tmu,start,lod,large,aspect,format,mask,uint32_t(data),first,last);return 0;
    }
    std::vector<uint16_t> copy(bytes/2);
    const auto* source=reinterpret_cast<const uint8_t*>(&app.getMemory<char>(data));
    for(size_t i=0;i<copy.size();++i)copy[i]=uint16_t(source[2*i])|(uint16_t(source[2*i+1])<<8);
    const bool result=app.pipeline().upload(start,lod,copy,format);
    if(!result)std::fprintf(stderr,"[glide3-upload-rejected] reason=%s tmu=%d start=%u lod=%d large=%d aspect=%d format=%d mask=%u data=0x%x rows=%d..%d FALSE previousImageRetained=1\n",app.pipeline().lastUploadError(),tmu,start,lod,large,aspect,format,mask,uint32_t(data),first,last);
    return result?1:0;
}
void draw_grDrawTriangle(win32::WinApplication* base,x86::CPU& cpu,win32::Packed<const void> a,win32::Packed<const void> b,win32::Packed<const void> c) {
    auto& app=*static_cast<DriverApp*>(base);
    if(app.lfb && app.lfb->active())unsupportedDraw("grDrawTriangle",base,cpu,"active LFB lock");
    if(!app.drawState.ready())unsupportedDraw("grDrawTriangle",base,cpu,"explicit state/layout initialization incomplete");
    stable::triangle(driver_glide3::cost::current,*app.drawState.renderBuffer);
    std::array<driver_glide3::GPUVertex,3> vertices;unsigned i=0;
    const bool grouped=driver_glide3::diagnostics::groupRanges.load(std::memory_order_relaxed);
    uint32_t mapped=0;
    if(grouped){
        driver_glide3::cost::Sample attributed(driver_glide3::cost::Ranges);
        const std::array<x86::reg32,3> addresses={a,b,c};
        auto timing=win32::MemMap::RangeLockTiming::Always;
#ifdef NFS_GLIDE3_HOST_RANGE_TIMING
        if(!cpu.terminate && glide3_race::sampleHostRangeTiming(app))
            timing=win32::MemMap::RangeLockTiming::Sampled;
#endif
        mapped=win32::MemMap::containsRanges(addresses.data(),3,app.drawState.vertexBytes(),timing);
    }
    if(glide_batch::active && glide_batch::active!=5 && grouped && mapped==7 && a && b && c) {
        const std::array<const uint8_t*,3> raw{
            reinterpret_cast<const uint8_t*>(&app.getMemory<char>(a)),
            reinterpret_cast<const uint8_t*>(&app.getMemory<char>(b)),
            reinterpret_cast<const uint8_t*>(&app.getMemory<char>(c))};
        const auto result=app.pipeline().queueTriangle(app.drawState,raw);
        if(result==driver_glide3::DrawPipeline::QueueResult::Queued)return;
        if(result==driver_glide3::DrawPipeline::QueueResult::Failed)
            unsupportedDraw("grDrawTriangle",base,cpu,"packed draw failed");
    }
    for(auto pointer:{a,b,c}) {
        if(!grouped){
            driver_glide3::cost::Sample attributed(driver_glide3::cost::Ranges);
            if(!pointer || !win32::MemMap::containsRange(pointer,app.drawState.vertexBytes()))unsupportedDraw("grDrawTriangle",base,cpu,"unmapped vertex");
        }else if(!pointer || !(mapped&(1u<<i)))unsupportedDraw("grDrawTriangle",base,cpu,"unmapped vertex");
        driver_glide3::cost::Sample attributed(driver_glide3::cost::Decode);
        const auto decoded=app.drawState.decode(reinterpret_cast<const uint8_t*>(&app.getMemory<char>(pointer)));
        if(!decoded)unsupportedDraw("grDrawTriangle",base,cpu,"nonfinite/unsupported Q or depth; no invented vertices");
        vertices[i++]=*decoded;
    }
    if(!app.pipeline().draw(app.drawState,vertices))unsupportedDraw("grDrawTriangle",base,cpu,"draw/backend state, source or GL failure");
}
void draw_grDrawLine(win32::WinApplication* base,x86::CPU& cpu,win32::Packed<const void> a,win32::Packed<const void> b) {
    auto& app=*static_cast<DriverApp*>(base);
    if(app.lfb && app.lfb->active())unsupportedDraw("grDrawLine",base,cpu,"active LFB lock");
    if(!app.drawState.ready())unsupportedDraw("grDrawLine",base,cpu,"explicit state/layout initialization incomplete");
    stable::written(*app.drawState.renderBuffer);
    std::array<driver_glide3::GPUVertex,2> vertices;unsigned i=0;
    for(auto pointer:{a,b}) {
        {
        driver_glide3::cost::Sample attributed(driver_glide3::cost::Ranges);
        if(!pointer || !win32::MemMap::containsRange(pointer,app.drawState.vertexBytes()))unsupportedDraw("grDrawLine",base,cpu,"unmapped vertex");
        }
        driver_glide3::cost::Sample attributed(driver_glide3::cost::Decode);
        const auto decoded=app.drawState.decode(reinterpret_cast<const uint8_t*>(&app.getMemory<char>(pointer)));
        if(!decoded)unsupportedDraw("grDrawLine",base,cpu,"nonfinite/unsupported Q or depth");
        vertices[i++]=*decoded;
    }
    if(*app.drawState.depthMode==2)for(const auto& vertex:vertices)
        if(vertex.q>1 && vertex.q!=65536.f)unsupportedDraw("grDrawLine",base,cpu,"WINDOW W-line Q>1 nonsentinel requires additional wrapper pair-dependent handling; not approximated");
    if(!app.pipeline().line(app.drawState,vertices[0],vertices[1]))unsupportedDraw("grDrawLine",base,cpu,"draw/backend state, source or GL failure");
}
x86::reg32 draw_grLfbLock(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 type,x86::sreg32 buffer,x86::sreg32 format,x86::sreg32 origin,x86::reg32 pipeline,win32::Packed<void> output) {
    checkPendingDraw(base,cpu,"grLfbLock");
    auto& app=*static_cast<DriverApp*>(base);
    if(driver_glide3::diagnostics::verbose)std::fprintf(stderr,"[glide3-lfb-request] type=0x%x buffer=%d format=0x%x origin=%d pixelPipeline=%u info=0x%x\n",type,buffer,format,origin,pipeline,uint32_t(output));
    if(!app.graphics || !app.graphics->token())return 0;
    if(!app.lfb)app.lfb=std::make_unique<driver_glide3::LfbSurface>(app,*app.graphics);
    const bool result=app.lfb->lock(type,buffer,format,origin,pipeline,output);
    if(!result)std::fputs("[glide3-lfb-rejected] unsupported/invalid request, lock conflict, guest mapping or GPU failure; FALSE, output not committed\n",stderr);
    return result?1:0;
}
x86::reg32 draw_grLfbUnlock(win32::WinApplication* base,x86::CPU&,x86::reg32 type,x86::sreg32 buffer) {
    auto& app=*static_cast<DriverApp*>(base);
    const bool result=app.lfb && app.lfb->unlock(type,buffer);
    if(!result)std::fprintf(stderr,"[glide3-lfb-unlock-rejected] type=0x%x buffer=%d; FALSE, active mappings retained\n",type,buffer);
    return result?1:0;
}
void draw_grFinish(win32::WinApplication* base,x86::CPU& cpu) {
    checkPendingDraw(base,cpu,"grFinish");
    auto& app=*static_cast<DriverApp*>(base);
    if(!app.graphics || !app.graphics->finish())unsupportedDraw("grFinish",base,cpu,"no owned live context or GPU completion failed");
}
