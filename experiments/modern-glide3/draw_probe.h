// Included in driver_probe after call(). All pixels are synthetic probe data.
static void normalModeOpen(DriverApp& app,x86::CPU& cpu) {
    call(app,cpu,0x1002ab0,{25,0x2001d});NFS2_ASSERT(cpu.eax==1);
    call(app,cpu,0x1002400,{1,2,1});
    std::fprintf(stderr,"[normal-mode] THRASH_setvideomode returned=%u context=0x%x ready=%u\n",cpu.eax,app.graphics->token(),unsigned(app.drawState.ready()));
    NFS2_ASSERT(cpu.eax==1 && app.graphics->token() && app.drawState.ready());
}
static void driverDrawProbe(DriverApp& app,x86::CPU& cpu,bool normalInitialization=true) {
    using namespace driver_glide3;
    const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*library)[name].first,args);};
    if(normalInitialization) {
        std::fputs("[normal-pattern] Real THRASH_setvideomode, no fixture context/layout injection\n",stderr);
        normalModeOpen(app,cpu);
    } else {
    std::fputs("[driver-pattern] Real THRASH_init completed. Context/layout fixture explicitly sets a Z-buffer, no dither/fog/mips. It does NOT assert completion of THRASH_setvideomode. Upload/bind/triangle calls below cross the actual translated DLL.\n",stderr);
    glide("_grSstWinOpen@28",{0x2001d,7,0,0,0,2,1});NFS2_ASSERT(cpu.eax);
    for(auto layout:std::array<std::array<uint32_t,2>,5>{{{1,0},{2,8},{4,12},{0x30,16},{0x40,24}}})glide("_grVertexLayout@12",{layout[0],layout[1],1});
    glide("_grCoordinateSpace@4",{0});glide("_grTexCombine@28",{0,1,0,1,0,0,0});glide("_grEnable@4",{2});
    glide("_grFogMode@4",{0});glide("_grChromakeyMode@4",{0});glide("_grDitherMode@4",{0});glide("_grDepthBiasLevel@4",{0});
    glide("_grAlphaTestFunction@4",{7});glide("_grAlphaTestReferenceValue@4",{0});
    glide("_grDepthBufferMode@4",{1});glide("_grDepthBufferFunction@4",{1});glide("_grDepthMask@4",{1});
    glide("_grCullMode@4",{0});glide("_grTexFilterMode@12",{0,0,0});glide("_grTexClampMode@12",{0,1,1});
    glide("_grAlphaBlendFunction@16",{4,0,4,0});
    call(app,cpu,0x1002830,{2});NFS2_ASSERT(cpu.eax==1); // THRASH_window -> back buffer
    call(app,cpu,0x10029d0,{0,0,640,480});NFS2_ASSERT(cpu.eax==1); // THRASH_clip
    call(app,cpu,0x1002ab0,{6,1});NFS2_ASSERT(cpu.eax==1); // iterated local color
    call(app,cpu,0x1002ab0,{11,0});NFS2_ASSERT(cpu.eax==1); // actual mip/primitive routing consumer
    NFS2_ASSERT(app.getMemory<uint32_t>(0x10114f8)==(*library)["_grDrawTriangle@12"].first);
    }
    const auto context=app.graphics->token();
    win32::MemMap storage(4096);const uint32_t data=storage.getBlockStart(),vertices=data+256;
    auto pixels=[&](std::array<uint16_t,4> input){std::memcpy(&app.getMemory<char>(data),input.data(),8);};
    pixels({0xf800,0x07e0,0x001f,0xffff});
    call(app,cpu,0x10024e0,{2,2,4,0,0});const auto descriptor=cpu.eax;NFS2_ASSERT(descriptor);
    const TexInfo allocated=app.getMemory<TexInfo>(descriptor);
    NFS2_ASSERT(allocated.format==10 && allocated.small==1);
    call(app,cpu,0x10026e0,{descriptor,data,0});NFS2_ASSERT(cpu.eax==descriptor);
    std::memset(&app.getMemory<char>(data),0,8); // upload must own its pixels
    call(app,cpu,0x1002780,{descriptor});NFS2_ASSERT(cpu.eax==1);
    unsigned samples=0;
    auto pixel=[&](const char* tag,int x,int y,std::array<int,4> expected,int tolerance=1) {
        const auto actual=app.graphics->pixel(1,x,y);bool passed=glGetError()==GL_NO_ERROR;
        for(unsigned i=0;i<4;++i)passed=passed && std::abs(int(actual[i])-expected[i])<=tolerance;
        std::fprintf(stderr,"[driver-gpu-sample] %s xy=%d,%d expected=%d,%d,%d,%d actual=%u,%u,%u,%u tolerance=%d pass=%u\n",tag,x,y,expected[0],expected[1],expected[2],expected[3],actual[0],actual[1],actual[2],actual[3],tolerance,unsigned(passed));
        NFS2_ASSERT(passed);++samples;
    };
    auto clear=[&](uint32_t color=0){glide("_grBufferClear@12",{color,0,65535});};
    auto triangle=[&](const std::array<DriverVertex,3>& input) {
        std::memcpy(&app.getMemory<char>(vertices),input.data(),sizeof(input));
        call(app,cpu,0x10037a0,{vertices,vertices+32,vertices+64});NFS2_ASSERT(!cpu.terminate);
    };
    auto quad=[&](uint32_t color=0xffffffff,float z=.25f,float scale=1,float x=16,float q=1) {
        const DriverVertex a{x,16,z,q,color,0,0,0},b{x+128,16,z,q,color,0,scale,0},c{x,144,z,q,color,0,0,scale},d{x+128,144,z,q,color,0,scale,scale};
        triangle({a,b,c});triangle({c,b,d});
    };
    if(normalInitialization) {
        NFS2_ASSERT(app.drawState.depthMode==2 && app.drawState.dither==2 && app.drawState.gamma);
        clear();quad(0xffff0000,.75f,1,16,.75f);quad(0xff00ff00,.25f,1,16,.25f);
        pixel("normal-W-occlusion-opposite-Z",128,128,{255,0,0,255});
        NFS2_ASSERT(glIsEnabled(GL_DITHER));
        call(app,cpu,0x1002890,{}); // THRASH_pageflip -> query + actual BufferSwap
        const auto front=app.graphics->pixel(0,128,128),screen=app.graphics->presentedPixel(128,128);
        NFS2_ASSERT(front[0]==255 && front[1]==0 && screen[0]==255 && screen[1]==0 && screen[3]==255 && glGetError()==GL_NO_ERROR);
        std::fprintf(stderr,"[normal-presentation] real THRASH_pageflip: front=%u,%u,%u,%u default=%u,%u,%u,%u PASS; GPU copy, not compositor/monitor validation\n",front[0],front[1],front[2],front[3],screen[0],screen[1],screen[2],screen[3]);
        clear();quad(0xffff0000,.25f,1,16,65536);
        pixel("W-sentinel",128,128,{255,0,0,255});
        call(app,cpu,0x1002ab0,{4,1});glide("_grDepthBufferFunction@4",{2});
        quad(0xff0000ff,65535.f/65536.f);
        pixel("Z-equals-W-sentinel-65536-normalization",128,128,{0,0,255,255});
        call(app,cpu,0x1002ab0,{4,2});clear();quad(0xffff0000,.75f,1,16,.75f);
        call(app,cpu,0x1002ab0,{4,1});quad(0xff00ff00,.13890f);
        pixel("W-depth-above-independent-Z-plane",128,128,{255,0,0,255});
        quad(0xff0000ff,.13888f);pixel("W-depth-below-independent-Z-plane",128,128,{0,0,255,255});
        // Independently calculated mixed-Q depth at(240.5,64.5):
        // a=.44375,b=.253125,c=.303125, S=4 -> depth about.25520834.
        call(app,cpu,0x1002780,{0});call(app,cpu,0x1002ab0,{4,2});clear();
        triangle({DriverVertex{200,16,.25f,1,0xffff0000,0,0,0},DriverVertex{360,16,.25f,2,0xffff0000,0,0,0},DriverVertex{200,176,.25f,4,0xffff0000,0,0,0}});
        pixel("W-mixed-Q-draw",240,64,{255,0,0,255});
        call(app,cpu,0x1002ab0,{4,1});quad(0xff00ff00,.25522f,1,200);
        pixel("W-mixed-Q-above-Z-plane",240,64,{255,0,0,255});
        quad(0xff0000ff,.25520f,1,200);pixel("W-mixed-Q-below-Z-plane",240,64,{0,0,255,255});
        call(app,cpu,0x1002780,{descriptor});
        // These are scenario choices via actual THRASH setters, not initial
        // state injection: preserve the former29-sample Z/point/cull-off oracle.
        call(app,cpu,0x1002ab0,{4,1});NFS2_ASSERT(cpu.eax==1);
        call(app,cpu,0x1002ab0,{7,0});NFS2_ASSERT(cpu.eax==1);
        call(app,cpu,0x1002ab0,{2,0});NFS2_ASSERT(cpu.eax==1);
    }
    clear();quad();
    pixel("texture-top-left-owned-upload",32,32,{255,0,0,255});pixel("texture-top-right",128,32,{0,255,0,255});
    pixel("texture-bottom-left",32,128,{0,0,255,255});pixel("texture-bottom-right",128,128,{255,255,255,255});
    glide("_grTexMipMapMode@12",{0,1,0});clear();quad();pixel("nearest-mip-single-level",32,32,{255,0,0,255});glide("_grTexMipMapMode@12",{0,0,0});
    clear();quad(0xff804020);pixel("texture-times-vertex",128,128,{128,64,32,255});
    clear(0x000000ff);glide("_grAlphaBlendFunction@16",{1,5,4,0});quad(0x80ffffff);
    pixel("alpha-blend-over-blue",128,128,{128,128,255,128});glide("_grAlphaBlendFunction@16",{4,0,4,0});
    clear(0x000000ff);glide("_grAlphaTestFunction@4",{4});glide("_grAlphaTestReferenceValue@4",{192});quad(0x80ffffff);pixel("alpha-test-discard",128,128,{0,0,255,0});glide("_grAlphaTestReferenceValue@4",{64});quad(0x80ffffff);pixel("alpha-test-pass",128,128,{255,255,255,128});glide("_grAlphaTestFunction@4",{7});
    clear();quad(0xffff0000,.25f);quad(0xff00ff00,.75f);pixel("Z-occlusion",128,128,{255,0,0,255});
    glide("_grDepthMask@4",{0});clear(0x000000ff);quad(0xff00ff00,.75f);pixel("clear-preserves-masked-depth",128,128,{0,0,255,0});
    glide("_grDepthMask@4",{1});clear();quad(0xff00ff00,.75f);pixel("clear-writes-enabled-depth",128,128,{0,255,0,255});
    clear();glide("_grDepthMask@4",{0});quad(0xffff0000,.25f);quad(0xff00ff00,.75f);pixel("depth-write-disabled",128,128,{0,255,0,255});glide("_grDepthMask@4",{1});
    clear();glide("_grDepthBufferMode@4",{0});
    call(app,cpu,0x10029d0,{16,16,80,144});quad();pixel("clip-kept",32,32,{255,0,0,255});pixel("clip-rejected",128,128,{0,0,0,0});clear(0x000000ff);pixel("clipped-clear-kept",32,32,{0,0,255,0});pixel("clipped-clear-outside-unchanged",128,128,{0,0,0,0});call(app,cpu,0x10029d0,{0,0,640,480});
    const DriverVertex a{16,16,.25f,1,0xffffffff,0,0,0},b{144,16,.25f,1,0xffffffff,0,1,0},c{16,144,.25f,1,0xffffffff,0,0,1};
    clear();glide("_grCullMode@4",{2});triangle({a,b,c});pixel("positive-area-culled",32,32,{0,0,0,0});triangle({a,c,b});pixel("negative-area-kept",32,32,{255,0,0,255});glide("_grCullMode@4",{0});
    clear();glide("_grTexClampMode@12",{0,0,0});quad(0xffffffff,.25f,2);pixel("wrap",96,32,{255,0,0,255});
    glide("_grTexClampMode@12",{0,1,1});quad(0xffffffff,.25f,2);pixel("clamp-state-transition",96,32,{0,255,0,255});
    clear();glide("_grTexFilterMode@12",{0,1,1});quad();pixel("bilinear",80,80,{128,129,129,255},2);glide("_grTexFilterMode@12",{0,0,0});
    std::array<DriverVertex,3> varying{{{200,16,.25f,1,0xffffffff,0,0,0},{360,16,.25f,2,0xffffffff,0,1,0},{200,176,.25f,4,0xffffffff,0,0,1}}};
    clear();triangle(varying);pixel("Q-perspective-texture-not-affine",240,64,{0,0,255,255});
    call(app,cpu,0x1002780,{0});varying[0].argb=0xffff0000;varying[1].argb=0xff00ff00;varying[2].argb=0xff0000ff;
    triangle(varying);pixel("color-affine-despite-Q",240,64,{113,65,77,255});
    call(app,cpu,0x1002780,{descriptor});
    clear();quad(); // leave this draw unread until AFTER the image replacement
    pixels({0xffff,0xffff,0xffff,0xffff});call(app,cpu,0x10026e0,{descriptor,data,0});
    std::memset(&app.getMemory<char>(data),0,8);quad(0xffffffff,.25f,1,200);
    pixel("prior-draw-survives-upload",32,32,{255,0,0,255});pixel("same-address-new-image",216,32,{255,255,255,255});
    NFS2_ASSERT(app.pipeline().textureCount()==1 && app.textures.allocations()==1);
    // Invalid transfers must fail without replacing the valid image.
    glide("_grTexDownloadMipMapLevelPartial@40",{0,1,1,1,0,10,3,data,0,1});NFS2_ASSERT(!cpu.eax);
    glide("_grTexDownloadMipMapLevelPartial@40",{0,0,1,1,0,10,3,0xfffffffe,0,1});NFS2_ASSERT(!cpu.eax);
    glide("_grTexDownloadMipMapLevelPartial@40",{0,0,1,1,0,10,3,data,1,1});NFS2_ASSERT(!cpu.eax);
    quad(0xffffffff,.25f,1,200);pixel("rejected-uploads-preserve-image",216,32,{255,255,255,255});
    glide("_grTexDownloadMipMapLevelPartial@40",{0,16,1,1,0,10,3,data,0,1});NFS2_ASSERT(cpu.eax && app.textures.allocations()==2);
    // An unsupported format must not invalidate either resident view. Legal
    // larger overlapping writes are exercised by the native treset fixture.
    glide("_grTexDownloadMipMapLevelPartial@40",{0,0,2,2,0,14,3,data,0,3});NFS2_ASSERT(!cpu.eax && app.textures.allocations()==2);
    glide("_grTexDownloadMipMapLevelPartial@40",{0,0xfffffff0,1,1,0,10,3,data,0,1});NFS2_ASSERT(!cpu.eax);
    quad(0xffffffff,.25f,1,200);pixel("unsupported-replacement-and-overflow-preserve-image",216,32,{255,255,255,255});
    if(normalInitialization) {
        for(uint32_t level:{0u,1u,2u}) {
            glide("_grDitherMode@4",{level});clear();quad(0xff804020,.25f,1,200);
            pixel("RGB8-dither-transition",216,32,{128,64,32,255});
            NFS2_ASSERT(bool(glIsEnabled(GL_DITHER))==(level!=0));
        }
        // Pixel with fractional vertex alpha also crosses the normal swap path.
        clear(0xff);glide("_grAlphaBlendFunction@16",{1,5,4,0});quad(0x80ffffff,.25f,1,200);
        call(app,cpu,0x1002890,{});
        const auto alphaFront=app.graphics->pixel(0,312,128),alphaScreen=app.graphics->presentedPixel(312,128);
        NFS2_ASSERT(alphaFront[0]==128 && alphaFront[1]==128 && alphaFront[2]==255 && alphaFront[3]==128);
        NFS2_ASSERT(alphaScreen[0]==128 && alphaScreen[1]==128 && alphaScreen[2]==255 && alphaScreen[3]==255);
        std::fputs("[normal-presentation] alpha blend front128,128,255,128 -> opaque default128,128,255,255 PASS\n",stderr);
    }
    call(app,cpu,0x1002740,{});NFS2_ASSERT(cpu.eax==1); // driver frees CPU descriptors; raw TMU image persists
    call(app,cpu,0x10024e0,{2,2,4,0,0});const auto reused=cpu.eax;NFS2_ASSERT(reused);
    pixels({0x07e0,0x07e0,0x07e0,0x07e0});call(app,cpu,0x10026e0,{reused,data,0});call(app,cpu,0x1002780,{reused});quad(0xffffffff,.25f,1,200);
    pixel("driver-treset-address-reuse",216,32,{0,255,0,255});call(app,cpu,0x1002740,{});
    if(normalInitialization) {
        NFS2_ASSERT(driverARGB1555Probe(app,cpu)>0);
        NFS2_ASSERT(driverFogProbe(app,cpu)>0);
        realDriverSurfaceProbe(app,cpu);
        call(app,cpu,0x1002400,{0,0,0});
        NFS2_ASSERT(cpu.eax==0 && !app.graphics->token() && !app.raster && !app.textures.allocations() && app.glide.initialized());
        std::fputs("[normal-close] zero-buffer video request returned0; video closed, Glide remains initialized\n",stderr);
        normalModeOpen(app,cpu);
        NFS2_ASSERT(app.graphics->token()!=context);
        call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token());
        NFS2_ASSERT(!app.glide.initialized());
        // Restore is FULL driver shutdown, not just a video close. Reinitializing
        // through the actual export is required before opening again.
        call(app,cpu,0x1001eb0,{});NFS2_ASSERT(cpu.eax==1 && app.glide.initialized());
        std::fputs("[normal-reinit] actual THRASH_init after full restore returned1\n",stderr);
        normalModeOpen(app,cpu);NFS2_ASSERT(driverARGB4444Probe(app,cpu)>0);NFS2_ASSERT(driverLineProbe(app,cpu)>0);
        driverRasterContractProbe(app,cpu);
#ifdef GLIDE3_RASTER_WITNESS
        recordedSkyProbe(app,cpu);
#endif
        call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token());
    } else {glide("_grSstWinClose@4",{context});NFS2_ASSERT(cpu.eax && !app.raster && !app.textures.allocations());}
    std::fprintf(stderr,"%s: samples=%u real THRASH DLL to GPU; %s; NOT a game frame or Windows visual parity\n",normalInitialization?"DRIVER-NORMAL-PATTERN-PASS":"DRIVER-TEXTURED-PATTERN-PASS",samples,normalInitialization?"normal mode initialization, retained29-sample oracle, native presentation and reopen":"separate historical fixture");
}
