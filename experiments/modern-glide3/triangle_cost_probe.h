// Isolated measurement only. No game hook, renderer shortcut or optimization.
// Lower-layer replays are controls, never replacements for the real DLL path.
namespace triangle_cost_probe {
using namespace driver_glide3;
struct Replay {
    std::array<uint8_t,96> raw{};
    std::array<GPUVertex,3> decoded{};
};
static Replay* captureDestination=nullptr;
static uint32_t captureAddress=0;
static unsigned captured=0;
static volatile uint64_t checksum=0;
static void capture(win32::WinApplication* base,x86::CPU&,win32::Packed<const void> a,
                    win32::Packed<const void> b,win32::Packed<const void> c) {
    auto& app=*static_cast<DriverApp*>(base);
    NFS2_ASSERT(captureDestination && uint32_t(b)==uint32_t(a)+32 && uint32_t(c)==uint32_t(a)+64);
    NFS2_ASSERT(app.drawState.vertexBytes()==32 && win32::MemMap::containsRange(a,96));
    if(captureAddress)NFS2_ASSERT(captureAddress==uint32_t(a));else captureAddress=a;
    std::memcpy(captureDestination->raw.data(),&app.getMemory<char>(a),96);
    for(unsigned i=0;i<3;++i){auto v=app.drawState.decode(captureDestination->raw.data()+32*i);NFS2_ASSERT(v);captureDestination->decoded[i]=*v;}
    ++captured;
}
// Keep the isolated CPU loops from being hoisted/constant-folded. Each helper
// uses the exact production primitive; no inner-loop timer or logging.
__attribute__((noinline)) static uint32_t ranges(DriverApp& app,uint32_t address) {
    NFS2_USE(app);const std::array<x86::reg32,3> p{{address,address+32,address+64}};
    return win32::MemMap::containsRanges(p.data(),3,32);
}
__attribute__((noinline)) static uint32_t decode(DriverApp& app,uint32_t address) {
    uint32_t sum=0;for(unsigned i=0;i<3;++i){auto v=app.drawState.decode(reinterpret_cast<const uint8_t*>(&app.getMemory<char>(address+32*i)));NFS2_ASSERT(v);sum+=uint32_t(v->r*255)+uint32_t(v->x)+uint32_t(v->s);}
    return sum;
}
__attribute__((noinline)) static uint32_t access(DriverApp& app,uint32_t address) {
    uint32_t sum=0;for(unsigned i=0;i<24;++i)sum^=app.getMemory<uint32_t>(address+4*i);return sum;
}
__attribute__((noinline)) static uint32_t copy(DriverApp& app,uint32_t address,const Replay& r) {
    std::memcpy(&app.getMemory<char>(address),r.raw.data(),96);return r.raw[16];
}
static uint64_t imageHash(const std::vector<uint8_t>& data){uint64_t h=1469598103934665603ull;for(auto b:data)h=(h^b)*1099511628211ull;return h;}
// Probe-only causal control. Exactly the existing typed contract/ABI and cost
// hook, omitting only diagnostics::Scope(Dispatch). Never installed by the game.
static void withoutDispatchTimer(win32::WinApplication* base,x86::CPU& cpu){
    cost::Sample attributed(cost::Contract);
    win32::Wrapper<decltype(&draw_grDrawTriangle),&draw_grDrawTriangle>::stdcall(base,cpu);
}
}

static void driverTriangleCostProbe(DriverApp& app,x86::CPU& cpu,bool dispatchComparison=false,bool unitComparison=false,bool drawComparison=false,bool drawSamplingComparison=false){
    using namespace driver_glide3;
    using namespace triangle_cost_probe;
    auto* lib=win32::Library::findLibrary("glide3x.dll");
    auto* native=win32::Library::findLibrary("modern_glide3_thrash.dll");NFS2_ASSERT(lib && native);
    auto glide=[&](const char* n,std::initializer_list<uint32_t> a){call(app,cpu,(*lib)[n].first,a);};
    call(app,cpu,0x1001bb0,{});const uint32_t about=cpu.eax;NFS2_ASSERT(about);
    const auto count=app.getMemory<uint32_t>(about+0x3c),table=app.getMemory<uint32_t>(about+0x40);
    uint32_t hd=0;for(unsigned i=1;i<count;++i)if(app.getMemory<uint32_t>(table+i*40)==1280 && app.getMemory<uint32_t>(table+i*40+4)==720)hd=i;
    NFS2_ASSERT(hd);call(app,cpu,0x1002ab0,{25,0x2001d});call(app,cpu,0x1002400,{hd,2,1});
    NFS2_ASSERT(cpu.eax==1 && app.graphics->width()==1280 && app.graphics->height()==720);
    const bool oldCost=cost::enabled,oldChecks=diagnostics::primitiveChecks,oldDispatchSampling=diagnostics::dispatchSampling;
    NFS2_ASSERT(diagnostics::batching && diagnostics::groupRanges && diagnostics::deltaState && diagnostics::samplerReuse);
    cost::enabled=false;diagnostics::primitiveChecks=false;
    win32::MemMap storage(2*1024*1024);const auto data=storage.getBlockStart(),terrain=data+4096,vehicles=data+8192;
    std::array<uint32_t,3> textures{};
    for(unsigned i=0;i<3;++i){
        call(app,cpu,0x10024e0,{2,2,4,0,0});textures[i]=cpu.eax;NFS2_ASSERT(textures[i]);
        const std::array<std::array<uint16_t,4>,3> pixels{{{{0x3a46,0x7c8a,0x3a46,0x7c8a}},{{0x4b08,0x8d4c,0x4b08,0x8d4c}},{{0xf800,0x07e0,0x001f,0xffff}}}};
        std::memcpy(&app.getMemory<char>(data),pixels[i].data(),8);call(app,cpu,0x10026e0,{textures[i],data,0});NFS2_ASSERT(cpu.eax==textures[i]);
    }
    auto bind=[&](unsigned i){call(app,cpu,0x1002780,{textures[i]});NFS2_ASSERT(cpu.eax==1);};
    glide("_grRenderBuffer@4",{1});glide("_grDepthBufferMode@4",{1});glide("_grDepthBufferFunction@4",{3});glide("_grDepthMask@4",{1});
    glide("_grAlphaBlendFunction@16",{1,5,4,0});glide("_grAlphaTestFunction@4",{4});glide("_grAlphaTestReferenceValue@4",{0});
    glide("_grCullMode@4",{0});glide("_grTexFilterMode@12",{0,1,1});glide("_grTexClampMode@12",{0,1,1});
    // Known synthetic table; Original Glide calculation, no port density level.
    for(unsigned i=0;i<64;++i)app.getMemory<uint8_t>(data+64+i)=uint8_t(std::min(255u,i*4));
    glide("_grFogTable@4",{data+64});glide("_grFogColorValue@4",{0x86868c});glide("_grFogMode@4",{2});
    const uint32_t tri=(*native)["_THRASH_drawtri@12"].first,import=(*lib)["_grDrawTriangle@12"].first;
    NFS2_ASSERT(tri && import && app.getMemory<uint32_t>(0x10114f8)==import);
    std::vector<Replay> replay(3000);
    for(unsigned i=0;i<replay.size();++i){
        const float x=20+float(i%48)*25,y=180+float((i/48)%20)*25;
        const uint32_t color=0xff000000u|((64+i%192)<<16)|((128+i%128)<<8)|uint32_t(128+i%128);
        const std::array<DriverVertex,3> v{{{x,y,.25f,.0007f,color,0,0,0},{x+18,y,.25f,.0008f,color,0,1,0},{x,y+18,.25f,.0009f,color,0,0,1}}};
        std::memcpy(&app.getMemory<char>(vehicles+i*96),v.data(),96);
    }
    // Outside measurement only: inspect exact bytes produced by the DLL.
    // Restore the real imported handler before any measured draw/replay.
    captured=0;captureAddress=0;
    const auto recorder=&win32::Wrapper<decltype(&capture),&capture>::stdcall;
    const auto original=app.replaceMethod(import,{"isolated converted-vertex capture ONLY",recorder});NFS2_ASSERT(original);
    for(unsigned i=0;i<replay.size();++i){captureDestination=&replay[i];call(app,cpu,tri,{vehicles+i*96,vehicles+i*96+32,vehicles+i*96+64});}
    NFS2_ASSERT(app.replaceMethod(import,{"restored real grDrawTriangle",original})==recorder);
    captureDestination=nullptr;NFS2_ASSERT(captured==3000 && captureAddress+96<=cpu.esp-16);
    std::printf("[triangle-cost-fixture] converted=%u realExport=0x%x import=0x%x guestStackVertices=0x%x format=RGB565 target=1280x720 fixedTerrain=4096 fog=Original-synthetic-table observer=disabled timing=elapsed-not-GPU no-game no-shared-saves\n",captured,tri,import,captureAddress);
    auto background=[&](bool mirror){
        cost::Current category(mirror?cost::TrackMirror:cost::TrackMain);
        glide("_grClipWindow@16",mirror?std::initializer_list<uint32_t>{448,2,832,134}:std::initializer_list<uint32_t>{0,0,1280,720});
        for(unsigned i=0;i<1024;++i){
            if(!(i%4))bind((i/4)%2);
            const float x=mirror?448+float(i%32)*12:float(i%32)*40;
            const float y=mirror?2+float((i/32)%11)*12:150+float((i/32)%24)*24;
            const float width=mirror?12:40,height=mirror?12:24;
            const std::array<DriverVertex,4> v{{{x,y,.75f,.0005f,0xffffffff,0,0,0},{x+width,y,.75f,.0005f,0xffffffff,0,1,0},
                {x+width,y+height,.75f,.0005f,0xffffffff,0,1,1},{x,y+height,.75f,.0005f,0xffffffff,0,0,1}}};
            std::memcpy(&app.getMemory<char>(terrain),v.data(),sizeof(v));call(app,cpu,0x1003480,{terrain,terrain+32,terrain+64,terrain+96});
        }
    };
    struct Phases {double clear=0,terrain=0,vehicle=0,flush=0,present=0;};
    auto frame=[&](unsigned variant,unsigned n,bool phaseTiming=true){
        auto stamp=[&]{return phaseTiming?emscripten_get_now():0.;};
        Phases p;double t=stamp();glide("_grClipWindow@16",{0,0,1280,720});glide("_grBufferClear@12",{0x284868,255,65535});
        double next=stamp();p.clear=next-t;t=next;
        app.pipeline().beginSerializedLease();background(false);background(true);
        glide("_grClipWindow@16",{0,0,1280,720});bind(2);
        next=stamp();p.terrain=next-t;t=next;
        {cost::Current category(cost::VehicleMain);
        for(unsigned i=0;i<n;++i){
            if(variant==0)call(app,cpu,tri,{vehicles+i*96,vehicles+i*96+32,vehicles+i*96+64});
            else if(variant<3){
                std::memcpy(&app.getMemory<char>(captureAddress),replay[i].raw.data(),96);
                if(variant==1)call(app,cpu,import,{captureAddress,captureAddress+32,captureAddress+64});
                else draw_grDrawTriangle(&app,cpu,win32::Packed<const void>(captureAddress),win32::Packed<const void>(captureAddress+32),win32::Packed<const void>(captureAddress+64));
            }else NFS2_ASSERT(app.pipeline().draw(app.drawState,replay[i].decoded));
        }}
        next=stamp();p.vehicle=next-t;t=next;
        app.pipeline().endSerializedLease();next=stamp();p.flush=next-t;t=next;
        call(app,cpu,0x1002890,{});next=stamp();p.present=next-t;return p;
    };
    const char* names[]={"real-THRASH-export","Glide-import-replay","typed-contract-replay","decoded-pipeline-replay"};
    // Prime setup/compiler paths before timing. Every control must reproduce
    // the full front image and actual GL draw/transfer counts for its load.
    std::array<std::vector<uint8_t>,2> oracle;
    for(unsigned load=0;load<2;++load){const unsigned n=load?3000:500;
        for(unsigned variant=0;variant<4;++variant){frame(variant,n);std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result));
            if(!variant)oracle[load]=result;else NFS2_ASSERT(result==oracle[load]);}
    }
    NFS2_ASSERT(oracle[0]!=oracle[1]); // additional real triangles affect pixels
#ifdef GLIDE3_DRAW_TIMING_AB
    if(drawComparison){
        NFS2_ASSERT(!diagnostics::verbose && diagnostics::dispatchSampling && diagnostics::textureUnitReuse);
        const auto saved=draw_timing::mode.load();
        constexpr unsigned frames=96;
        for(unsigned round=0;round<8;++round)for(unsigned load=0;load<2;++load)for(unsigned index=0;index<3;++index){
            // Latin rotation plus reversal: Full, Sampled and count-only are
            // not tied to a fixed warm/cold position. Only the diagnostic differs.
            const unsigned selected=(round%2?2-index:index)+round;
            const auto policy=static_cast<draw_timing::Mode>(selected%3);const unsigned n=load?3000:500;
            draw_timing::mode=policy;frame(0,n,false);draw_timing::snapshot();
#ifdef NFS_WEB_PERFORMANCE
            nfs_web_perf_snapshot();
#endif
            const auto began=emscripten_get_now();
            for(unsigned f=0;f<frames;++f)frame(0,n,false);
            const auto elapsed=emscripten_get_now()-began;const auto metrics=draw_timing::snapshot();
#ifdef NFS_WEB_PERFORMANCE
            const auto runtime=std::string(nfs_web_perf_snapshot());
#else
            const std::string runtime="{}";
#endif
            std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result) && result==oracle[load] && glGetError()==GL_NO_ERROR);
            std::printf("[draw-timing-AB] round=%u load=%u policy=%u frames=%u elapsedMs=%.6f perFramePhaseClocks=0 rgbaBytes=%zu hash=%016llx entireRGBAEqual=1 metrics=%s runtime=%s\n",
                round,n,unsigned(policy),frames,elapsed,result.size(),static_cast<unsigned long long>(imageHash(result)),metrics.c_str(),runtime.c_str());
        }
        // Separate empty-scope measurement: no THRASH/GL/vertex work, exactly
        // the same wrapper/counters. Do not add it to the complete-frame cost.
        for(unsigned round=0;round<6;++round)for(unsigned index=0;index<4;++index){
            const auto policy=(round%2?3-index+round:index+round)%4;
            draw_timing::mode=policy==3?draw_timing::Mode::Full:static_cast<draw_timing::Mode>(policy);draw_timing::snapshot();
            constexpr unsigned iterations=262144;
            const auto began=emscripten_get_now();
            for(unsigned i=0;i<iterations;++i){
                if(policy==3){diagnostics::Scope scope(diagnostics::Draw,true);}
                else {draw_timing::Scope scope;}
            }
            const auto elapsed=emscripten_get_now()-began;const auto metrics=draw_timing::snapshot();
            std::printf("[draw-timing-component] round=%u policy=%u iterations=%u elapsedMs=%.6f metrics=%s\n",round,unsigned(policy),iterations,elapsed,metrics.c_str());
        }
        draw_timing::mode=saved;cost::enabled=oldCost;diagnostics::primitiveChecks=oldChecks;
        NFS2_ASSERT(diagnostics::dispatchSampling==oldDispatchSampling);
        call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token());
        std::puts("DRIVER-DRAW-TIMING-PASS: isolated-only Full(original Scope)/Sampled/CountOnly, exact counts and full GPU RGBA, real THRASH500/3000 plus fixed terrain/mirror; no game, Dispatch unchanged; elapsed NOT GPU/race time");return;
    }
#else
    NFS2_ASSERT(!drawComparison);
#endif
    if(drawSamplingComparison){
#ifdef GLIDE3_DRAW_TIMING_AB
        NFS2_ASSERT(false); // This scenario must exercise production Scope.
#endif
        NFS2_ASSERT(!diagnostics::verbose && diagnostics::dispatchSampling && diagnostics::textureUnitReuse);
        const bool oldDrawSampling=diagnostics::drawSampling;
        constexpr unsigned frames=96;
        for(unsigned round=0;round<8;++round)for(unsigned load=0;load<2;++load)for(unsigned index=0;index<2;++index){
            const bool sampled=((index+round)&1)!=0;const unsigned n=load?3000:500;
            diagnostics::drawSampling=sampled;frame(0,n,false);diagnostics::snapshot();
#ifdef NFS_WEB_PERFORMANCE
            nfs_web_perf_snapshot();
#endif
            const auto began=emscripten_get_now();for(unsigned f=0;f<frames;++f)frame(0,n,false);
            const auto elapsed=emscripten_get_now()-began;const auto metrics=diagnostics::snapshot();
#ifdef NFS_WEB_PERFORMANCE
            const auto runtime=std::string(nfs_web_perf_snapshot());
#else
            const std::string runtime="{}";
#endif
            std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result) && result==oracle[load] && glGetError()==GL_NO_ERROR);
            std::printf("[draw-sampling-AB] round=%u load=%u sampled=%u frames=%u elapsedMs=%.6f rgbaBytes=%zu hash=%016llx entireRGBAEqual=1 productionScope=1 metrics=%s runtime=%s\n",
                round,n,unsigned(sampled),frames,elapsed,result.size(),static_cast<unsigned long long>(imageHash(result)),metrics.c_str(),runtime.c_str());
        }
        diagnostics::drawSampling=oldDrawSampling;cost::enabled=oldCost;diagnostics::primitiveChecks=oldChecks;
        NFS2_ASSERT(diagnostics::dispatchSampling==oldDispatchSampling);
        call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token());
        std::puts("DRIVER-DRAW-SAMPLING-PASS: production Scope Full/Sampled, exact counters, full GPU RGBA, real THRASH500/3000, main/mirror, Dispatch unchanged; NOT race/GPU timing");return;
    }
    if(unitComparison){
        NFS2_ASSERT(!diagnostics::verbose && diagnostics::dispatchSampling);
        const bool oldUnit=diagnostics::textureUnitReuse;
        constexpr unsigned frames=96;
        // Same real THRASH path, only active-unit command suppression differs.
        // Reverse order between pairs; readback is always outside timing.
        for(unsigned round=0;round<8;++round)for(unsigned load=0;load<2;++load)for(unsigned index=0;index<2;++index){
            const bool reuse=((index+round)&1)!=0;const unsigned n=load?3000:500;
            diagnostics::textureUnitReuse=reuse;frame(0,n);diagnostics::snapshot();
#ifdef NFS_WEB_PERFORMANCE
            nfs_web_perf_snapshot();
#endif
            Phases total;const auto began=emscripten_get_now();
            for(unsigned f=0;f<frames;++f){const auto p=frame(0,n);total.vehicle+=p.vehicle;total.terrain+=p.terrain;total.flush+=p.flush;total.present+=p.present;}
            const auto elapsed=emscripten_get_now()-began;const auto metrics=diagnostics::snapshot();
#ifdef NFS_WEB_PERFORMANCE
            const auto runtime=std::string(nfs_web_perf_snapshot());
#else
            const std::string runtime="{}";
#endif
            std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result) && result==oracle[load] && glGetError()==GL_NO_ERROR);
            std::printf("[active-texture-AB] round=%u load=%u reuse=%u frames=%u elapsedMs=%.6f vehicleMs=%.6f fixedTerrainMs=%.6f finalBatchFlushMs=%.6f pageflipMs=%.6f rgbaBytes=%zu hash=%016llx entireRGBAEqual=1 metrics=%s runtime=%s\n",
                round,n,unsigned(reuse),frames,elapsed,total.vehicle,total.terrain,total.flush,total.present,result.size(),static_cast<unsigned long long>(imageHash(result)),metrics.c_str(),runtime.c_str());
        }
        diagnostics::textureUnitReuse=oldUnit;cost::enabled=oldCost;diagnostics::primitiveChecks=oldChecks;
        call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token());
        std::puts("DRIVER-ACTIVE-TEXTURE-PASS: real THRASH500/3000, same full GPU RGBA, draws/resources/synchronization, only redundant TMU0 selects differ; elapsed submission NOT race/GPU-time");
        return;
    }
    if(dispatchComparison){
        // Same executable/real operational handlers: change only Dispatch's
        // timing policy, without verbose logging, probes or removed contracts.
        NFS2_ASSERT(!diagnostics::verbose);
        constexpr unsigned frames=96;
        for(unsigned round=0;round<4;++round)for(unsigned load=0;load<2;++load)for(unsigned index=0;index<2;++index){
            const bool sampled=((index+round)&1)!=0;const unsigned n=load?3000:500;
            diagnostics::dispatchSampling=sampled;frame(0,n);diagnostics::snapshot();
#ifdef NFS_WEB_PERFORMANCE
            nfs_web_perf_snapshot();
#endif
            Phases total;const auto began=emscripten_get_now();
            for(unsigned f=0;f<frames;++f){const auto p=frame(0,n);total.vehicle+=p.vehicle;total.terrain+=p.terrain;total.flush+=p.flush;total.present+=p.present;}
            const auto elapsed=emscripten_get_now()-began;const auto metrics=diagnostics::snapshot();
#ifdef NFS_WEB_PERFORMANCE
            const auto runtime=std::string(nfs_web_perf_snapshot());
#else
            const std::string runtime="{}";
#endif
            std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result) && result==oracle[load] && glGetError()==GL_NO_ERROR);
            std::printf("[dispatch-sampling-AB] round=%u load=%u sampled=%u frames=%u elapsedMs=%.6f vehicleMs=%.6f fixedTerrainMs=%.6f finalBatchFlushMs=%.6f pageflipMs=%.6f rgbaBytes=%zu hash=%016llx entireRGBAEqual=1 metrics=%s runtime=%s\n",
                round,n,unsigned(sampled),frames,elapsed,total.vehicle,total.terrain,total.flush,total.present,result.size(),static_cast<unsigned long long>(imageHash(result)),metrics.c_str(),runtime.c_str());
        }
        diagnostics::dispatchSampling=oldDispatchSampling;cost::enabled=oldCost;diagnostics::primitiveChecks=oldChecks;
        call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token());
        std::puts("DRIVER-DISPATCH-SAMPLING-PASS: exact dispatch/GL counts, full GPU RGBA equality, real THRASH500/3000; only Dispatch duration sampling differs; not race speed or GPU execution time");
        return;
    }
    constexpr unsigned frames=48;
    for(unsigned round=0;round<4;++round)for(unsigned index=0;index<8;++index){
        // Rotate load and layer ordering; do not always warm the full path first.
        const unsigned entry=(index+round*3)%8,load=entry/4,variant=entry%4,n=load?3000:500;
        frame(variant,n);diagnostics::snapshot();
#ifdef NFS_WEB_PERFORMANCE
        nfs_web_perf_snapshot();
#endif
        cost::reset(emscripten_get_now());Phases total;const auto began=emscripten_get_now();
        for(unsigned f=0;f<frames;++f){const auto p=frame(variant,n);total.clear+=p.clear;total.terrain+=p.terrain;total.vehicle+=p.vehicle;total.flush+=p.flush;total.present+=p.present;}
        const auto elapsed=emscripten_get_now()-began;const auto metrics=diagnostics::snapshot();
#ifdef NFS_WEB_PERFORMANCE
        const auto runtime=std::string(nfs_web_perf_snapshot());
#else
        const std::string runtime="{}";
#endif
        std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result) && result==oracle[load] && glGetError()==GL_NO_ERROR);
        std::printf("[triangle-cost-round] round=%u load=%u variant=%u name=%s frames=%u elapsedMs=%.6f clearMs=%.6f fixedTerrainMs=%.6f vehicleMs=%.6f finalBatchFlushMs=%.6f pageflipMs=%.6f rgbaBytes=%zu hash=%016llx entireRGBAEqual=1 metrics=%s runtime=%s\n",
            round,n,variant,names[variant],frames,elapsed,total.clear,total.terrain,total.vehicle,total.flush,total.present,result.size(),static_cast<unsigned long long>(imageHash(result)),metrics.c_str(),runtime.c_str());
    }
    // Existing bounded nested observer, separate from unobserved elapsed A/B.
    cost::enabled=true;
    for(unsigned n:{500u,3000u}){
        const unsigned samples=n==500?256:128;frame(0,n);cost::reset(emscripten_get_now());
        const double began=emscripten_get_now();for(unsigned f=0;f<samples;++f)frame(0,n);const double elapsed=emscripten_get_now()-began;
        const auto costs=cost::snapshot(emscripten_get_now());
        std::printf("[triangle-cost-sampled] load=%u frames=%u elapsedMs=%.6f costs=%s\n",n,samples,elapsed,costs.c_str());
        std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result) && result==oracle[n==3000]);
    }
    cost::enabled=false;
    // Explicit observer A/B: identical frame count, workload and full image.
    // Instrumented raw samples above are never substituted for unobserved cost.
    for(unsigned repeat=0;repeat<2;++repeat)for(unsigned n:{500u,3000u})for(unsigned index=0;index<2;++index){
        const bool observed=(index+repeat)%2;cost::enabled=observed;frame(0,n);
        cost::reset(emscripten_get_now());diagnostics::snapshot();
        const auto began=emscripten_get_now();for(unsigned f=0;f<48;++f)frame(0,n);const auto elapsed=emscripten_get_now()-began;
        const auto metrics=diagnostics::snapshot();std::vector<uint8_t> result;
        NFS2_ASSERT(app.graphics->readSurface(0,result) && result==oracle[n==3000]);
        std::printf("[triangle-cost-observer] repeat=%u load=%u enabled=%u frames=48 elapsedMs=%.6f entireRGBAEqual=1 metrics=%s\n",repeat,n,unsigned(observed),elapsed,metrics.c_str());
    }
    cost::enabled=false;
    // These are isolated component loops, not additive estimates of a frame.
    win32::Mutex instrumentedMutex("isolated-triangle-cost-component");
    auto* bareMutex=SDL_CreateMutex();NFS2_ASSERT(bareMutex);
    for(unsigned repeat=0;repeat<4;++repeat)for(unsigned op=0;op<7;++op){
        constexpr unsigned iterations=200000;uint64_t sum=0;
#ifdef NFS_WEB_PERFORMANCE
        nfs_web_perf_snapshot();
#endif
        std::memcpy(&app.getMemory<char>(captureAddress),replay[0].raw.data(),96);
        const auto began=emscripten_get_now();
        for(unsigned i=0;i<iterations;++i){const auto& r=replay[i%replay.size()];
            if(op==0)sum+=ranges(app,captureAddress);
            else if(op==1)sum+=decode(app,captureAddress);
            else if(op==2)sum+=access(app,captureAddress);
            else if(op==3)sum+=copy(app,captureAddress,r);
            else if(op==4){diagnostics::Scope timerOnly(diagnostics::Dispatch);++sum;}
            else if(op==5){instrumentedMutex.lock();instrumentedMutex.unlock();++sum;}
            else {SDL_LockMutex(bareMutex);SDL_UnlockMutex(bareMutex);++sum;}
        }
        const auto elapsed=emscripten_get_now()-began;checksum=sum;
#ifdef NFS_WEB_PERFORMANCE
        const auto runtime=std::string(nfs_web_perf_snapshot());
#else
        const std::string runtime="{}";
#endif
        std::printf("[triangle-cost-component] repeat=%u operation=%u iterations=%u elapsedMs=%.6f checksum=%llu runtime=%s\n",repeat,op,iterations,elapsed,static_cast<unsigned long long>(sum),runtime.c_str());
    }
    SDL_DestroyMutex(bareMutex);
    for(unsigned repeat=0;repeat<2;++repeat)for(unsigned n:{500u,3000u})for(unsigned index=0;index<2;++index){
        const bool timer=(index+repeat)%2;
        const auto chosen=timer?original:&withoutDispatchTimer;
        NFS2_ASSERT(app.replaceMethod(import,{"probe-only dispatch timer A/B",chosen})==original);
        frame(0,n);diagnostics::snapshot();Phases total;const auto began=emscripten_get_now();
        for(unsigned f=0;f<48;++f){const auto p=frame(0,n);total.vehicle+=p.vehicle;}
        const auto elapsed=emscripten_get_now()-began;const auto metrics=diagnostics::snapshot();
        NFS2_ASSERT(app.replaceMethod(import,{"restored operational handler",original})==chosen);
        std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result) && result==oracle[n==3000]);
        std::printf("[triangle-cost-dispatch-timer] repeat=%u load=%u timer=%u frames=48 elapsedMs=%.6f vehicleMs=%.6f entireRGBAEqual=1 metrics=%s\n",repeat,n,unsigned(timer),elapsed,total.vehicle,metrics.c_str());
    }
    // Isolate the production range resolver's dependence on unrelated live
    // mappings. Relocate ONLY this single-threaded probe's guest stack to a
    // fresh real mapping after padding. Never claim this is the game's map count.
    const uint32_t originalStack=cpu.esp;
    for(unsigned padding:{0u,128u,1024u}){
        std::vector<std::unique_ptr<win32::MemMap>> mappings;
        for(unsigned i=0;i<padding;++i)mappings.emplace_back(std::make_unique<win32::MemMap>(4096));
        auto stack=std::make_unique<win32::MemMap>(65536);cpu.esp=stack->getBlockStart()+stack->getBlockSize()-64;
        captureAddress=0;captured=0;
        NFS2_ASSERT(app.replaceMethod(import,{"isolated relocated-stack capture ONLY",recorder})==original);
        for(unsigned i=0;i<replay.size();++i){captureDestination=&replay[i];call(app,cpu,tri,{vehicles+i*96,vehicles+i*96+32,vehicles+i*96+64});}
        NFS2_ASSERT(app.replaceMethod(import,{"restored real grDrawTriangle",original})==recorder);
        captureDestination=nullptr;NFS2_ASSERT(captured==3000);
        for(unsigned repeat=0;repeat<2;++repeat)for(unsigned n:{500u,3000u}){
            frame(0,n);diagnostics::snapshot();Phases total;
            const auto began=emscripten_get_now();for(unsigned f=0;f<24;++f){const auto p=frame(0,n);total.vehicle+=p.vehicle;total.terrain+=p.terrain;}
            const auto elapsed=emscripten_get_now()-began;const auto metrics=diagnostics::snapshot();
            std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result) && result==oracle[n==3000]);
            std::printf("[triangle-cost-map-scaling] padding=%u repeat=%u load=%u frames=24 elapsedMs=%.6f vehicleMs=%.6f terrainMs=%.6f entireRGBAEqual=1 metrics=%s\n",padding,repeat,n,elapsed,total.vehicle,total.terrain,metrics.c_str());
        }
        constexpr unsigned iterations=100000;uint64_t sum=0;const auto began=emscripten_get_now();
        for(unsigned i=0;i<iterations;++i)sum+=ranges(app,captureAddress);
        const auto elapsed=emscripten_get_now()-began;checksum=sum;NFS2_ASSERT(sum==uint64_t(iterations)*7);
        std::printf("[triangle-cost-map-ranges] padding=%u iterations=%u elapsedMs=%.6f checksum=%llu\n",padding,iterations,elapsed,static_cast<unsigned long long>(sum));
        cpu.esp=originalStack; // restore before destroying the mapped stack
    }
    cost::enabled=oldCost;diagnostics::primitiveChecks=oldChecks;
    call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token());
    std::puts("DRIVER-TRIANGLE-COST-PASS: real THRASH500/3000, fixed4096 terrain/mirror, exact full GPU RGBA per load, ordered lower-layer controls, isolated range/decode/access/copy and sampled nested stages; NOT a race/GPU-time result");
}
