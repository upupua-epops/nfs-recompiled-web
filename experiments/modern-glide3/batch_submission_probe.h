#ifdef NFS_WEB_PERFORMANCE
extern "C" const char* nfs_web_perf_snapshot();
#endif
// Real THRASH calls with a controlled lease, not a race or borrowed-thread test.
static void driverBatchSubmissionProbe(DriverApp& app,x86::CPU& cpu,bool deltaComparison=false,bool samplerComparison=false,bool costComparison=false,bool rangeComparison=false,bool unitComparison=false,bool drawComparison=false,bool drawSamplingComparison=false){
    using namespace driver_glide3;
#ifndef GLIDE3_DRAW_TIMING_AB
    NFS2_ASSERT(!drawComparison);
#endif
#ifdef GLIDE3_DRAW_TIMING_AB
    NFS2_ASSERT(!drawSamplingComparison);
#endif
    normalModeOpen(app,cpu);
    auto* lib=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(lib);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> a){call(app,cpu,(*lib)[name].first,a);};
    win32::MemMap memory(4096);const auto data=memory.getBlockStart(),v=data+256,table=data+1024,info=data+1200;
    call(app,cpu,0x10024e0,{2,2,4,0,0});const auto rgb=cpu.eax;NFS2_ASSERT(rgb);
    call(app,cpu,0x10024e0,{2,2,7,0,0});const auto alpha=cpu.eax;NFS2_ASSERT(alpha);
    call(app,cpu,0x10024e0,{2,2,4,0,0});const auto alternate=cpu.eax;NFS2_ASSERT(alternate);
    auto upload=[&](uint32_t descriptor,std::array<uint16_t,4> p){std::memcpy(&app.getMemory<char>(data),p.data(),8);call(app,cpu,0x10026e0,{descriptor,data,0});NFS2_ASSERT(cpu.eax==descriptor);};
    auto bind=[&](uint32_t t){call(app,cpu,0x1002780,{t});NFS2_ASSERT(cpu.eax==1);};
    auto quad=[&](float x,float y,uint32_t color,float z=.25f){
        const std::array<DriverVertex,4> a{{{x,y,z,1,color,0,0,0},{x+120,y,z,.8f,color,0,1,0},
                                          {x+120,y+100,z,.8f,color,0,1,1},{x,y+100,z,1,color,0,0,1}}};
        std::memcpy(&app.getMemory<char>(v),a.data(),sizeof(a));call(app,cpu,0x1003480,{v,v+32,v+64,v+96});
        std::memset(&app.getMemory<char>(v),0,sizeof(a)); // queued vertices must be owned
    };
    upload(alternate,{0x07e0,0x001f,0xffff,0xf800});
    const bool oldChecks=diagnostics::primitiveChecks,oldBatching=diagnostics::batching,oldDelta=diagnostics::deltaState,oldSampler=diagnostics::samplerReuse;
    const bool oldCost=cost::enabled,oldRanges=diagnostics::groupRanges,oldUnit=diagnostics::textureUnitReuse,oldDrawSampling=diagnostics::drawSampling;
    diagnostics::primitiveChecks=false;
#ifdef GLIDE3_DRAW_TIMING_AB
    const auto oldDraw=draw_timing::mode.load();
#endif
    auto measuredSnapshot=[&](){
#ifdef GLIDE3_DRAW_TIMING_AB
        if(drawComparison)return draw_timing::snapshot();
#endif
        return diagnostics::snapshot();
    };
    auto chooseDraw=[&](unsigned variant){
        if(drawSamplingComparison)diagnostics::drawSampling=variant!=0;
#ifdef GLIDE3_DRAW_TIMING_AB
        if(drawComparison)draw_timing::mode=variant?draw_timing::Mode::Sampled:draw_timing::Mode::Full;
#else
        NFS2_USE(variant);
#endif
    };
    auto frame=[&](bool contracts){
        // Each A/B image must start with identical guest states, including
        // those deliberately changed by the preceding contract frame.
        glide("_grRenderBuffer@4",{1});
        glide("_grTexFilterMode@12",{0,1,1});glide("_grTexClampMode@12",{0,1,1});
        glide("_grClipWindow@16",{0,0,640,480});glide("_grFogMode@4",{0});glide("_grCullMode@4",{0});
        glide("_grDepthBufferMode@4",{1});glide("_grDepthBufferFunction@4",{3});glide("_grDepthMask@4",{1});
        glide("_grAlphaTestFunction@4",{4});glide("_grAlphaTestReferenceValue@4",{0});
        glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grBufferClear@12",{0x102030,0,65535});
        upload(rgb,{0xf800,0x07e0,0x001f,0xffff});bind(rgb);
        app.pipeline().beginSerializedLease();
        auto drawRange=[&](unsigned first,unsigned end){for(unsigned i=first;i<end;++i){
            if(costComparison){cost::queue(0x200000+i*32);cost::Emission node(0x200000+i*32);quad(16+float(i%4)*96,16+float(i%3)*80,0xffffffff);}
            else {if(deltaComparison || samplerComparison || unitComparison || drawComparison || drawSamplingComparison)bind((i&1)?alternate:rgb);quad(16+float(i%4)*96,16+float(i%3)*80,0xffffffff);}
        }};
        if(costComparison){
            // Controlled provenance IDs only, NOT actual game car/track nodes.
            // Include tag/lookup/producer overhead and a mixed batch without
            // introducing a GL boundary or changing any vertex/state/order.
            {cost::Producer p(1,0x5dd0e0);drawRange(0,1023);}
            {cost::Producer p(2,0x5dd134);drawRange(1023,2048);}
        }else drawRange(0,rangeComparison?2048u:contracts?384u:128u);
        // CPU-only setters must not change the queued draw's state.
        for(unsigned i=0;i<64;++i)app.getMemory<uint8_t>(table+i)=uint8_t(i*4);
        glide("_grFogTable@4",{table});glide("_grFogColorValue@4",{0x2080c0});glide("_grFogMode@4",{2});
        glide("_grClipWindow@16",{224,2,416,90});quad(224,2,0xff808080);
        glide("_grClipWindow@16",{0,0,640,480});glide("_grFogMode@4",{0});
        // A write evicts the old GPU object only AFTER prior triangles consume it.
        upload(rgb,{0x001f,0x001f,0x001f,0x001f});bind(rgb);quad(16,300,0xffffffff);
        upload(alpha,{0x0fff,0x5f00,0xa0f0,0xf00f});bind(alpha);
        glide("_grDepthMask@4",{0});glide("_grAlphaBlendFunction@16",{1,5,4,0});
        quad(160,300,0xc0ffffff);quad(176,316,0x80ffffff);
        glide("_grDepthMask@4",{1});glide("_grAlphaTestReferenceValue@4",{128});quad(320,300,0xffffffff,.2f);
        bind(0);glide("_grAlphaTestReferenceValue@4",{0});
        const std::array<DriverVertex,2> line{{{16,280.5f,.1f,1,0xffff00ff,0,0,0},{400,280.5f,.1f,1,0xffff00ff,0,1,0}}};
        std::memcpy(&app.getMemory<char>(v),line.data(),sizeof(line));call(app,cpu,0x1003f20,{v,v+32});
        if(contracts){
            if(deltaComparison || samplerComparison || unitComparison || drawComparison || drawSamplingComparison){
                glide("_grDepthBufferFunction@4",{1});quad(16,300,0xffff0000,.25f);
                glide("_grDepthBufferMode@4",{0});quad(16,300,0xff00ffff,.7f);
                glide("_grDepthBufferMode@4",{1});glide("_grAlphaTestFunction@4",{0});quad(16,300,0xffffff00,.1f);
                glide("_grAlphaTestFunction@4",{4});glide("_grDepthBufferFunction@4",{3});
                glide("_grTexFilterMode@12",{0,0,0});glide("_grTexClampMode@12",{0,0,1});bind(alternate);quad(400,300,0x80ffffff,.15f);
                glide("_grTexFilterMode@12",{0,1,1});glide("_grTexClampMode@12",{0,1,0});quad(400,300,0x40ffffff,.1f);
                // Target changes in the live lease, no intervening clear.
                call(app,cpu,0x1002830,{1});NFS2_ASSERT(cpu.eax==1);quad(450,16,0xff804020);
                call(app,cpu,0x1002830,{2});NFS2_ASSERT(cpu.eax==1);
            }
            quad(450,300,0xff00ffff);
            glide("_grFinish@0",{}); // completion barrier, not replaced with flush
            quad(450,16,0xffff00ff);
            app.getMemory<uint32_t>(info)=20;
            glide("_grLfbLock@24",{0,1,255,0,0,info});NFS2_ASSERT(cpu.eax==1);
            const LfbInfo surface=app.getMemory<LfbInfo>(info);
            NFS2_ASSERT(surface.pointer && surface.pitch>=1280);
            glide("_grLfbUnlock@8",{0,1});NFS2_ASSERT(cpu.eax==1);
            quad(450,150,0xffffff00);
        }
        if(samplerComparison && contracts){
            // Return to an object whose parameters differ from the most recent
            // global state, then switch back with identical requested state.
            glide("_grTexFilterMode@12",{0,0,0});glide("_grTexClampMode@12",{0,0,1});
            bind(alternate);quad(450,150,0xffffffff,.1f);
            bind(rgb);quad(450,150,0x80ffffff,.05f);
            bind(alternate);quad(450,150,0x40ffffff,.02f);
        }
        app.pipeline().endSerializedLease();
        if(unitComparison && contracts){
            // Foreign GL may select a different unit ONLY after retirement.
            // The next owned draw must establish TMU0 again, with no upload.
            glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,0);
            app.pipeline().beginSerializedLease();bind(rgb);quad(450,150,0xff40c080,.01f);
            app.pipeline().endSerializedLease();
            GLint active=0;glGetIntegerv(GL_ACTIVE_TEXTURE,&active);NFS2_ASSERT(active==GL_TEXTURE0);
            // Also test a standalone native scope, not a retained batch lease.
            glActiveTexture(GL_TEXTURE1);bind(alternate);quad(450,16,0xff8040c0,.001f);
            glGetIntegerv(GL_ACTIVE_TEXTURE,&active);NFS2_ASSERT(active==GL_TEXTURE0);
            NFS2_ASSERT(glGetError()==GL_NO_ERROR);
            std::puts("[active-texture-retirement] unit1 foreign mutation; next serialized and standalone THRASH draws restore TMU0; no upload PASS");
        }
        if(samplerComparison && contracts){
            // Deliberate foreign mutation only AFTER ownership retirement.
            // The next epoch must initialize this object's real GL state.
            // Outside every timed benchmark loop.
            GLint object=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&object);NFS2_ASSERT(object);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
            std::fputs("[sampler-epoch-contract] foreign sampler mutation after retirement; next lease must reinitialize\n",stderr);
        }
        call(app,cpu,0x1002890,{});
    };
    std::vector<uint8_t> oracle;
    for(unsigned variant=0;variant<2;++variant){
        chooseDraw(variant);
        if(drawComparison || drawSamplingComparison){NFS2_ASSERT(diagnostics::batching);} // Preserve batching.
        else if(unitComparison){diagnostics::textureUnitReuse=variant!=0;}
        else if(rangeComparison){diagnostics::batching=true;cost::enabled=false;diagnostics::groupRanges=variant!=0;}
        else if(costComparison){diagnostics::batching=true;cost::enabled=variant!=0;}
        else if(samplerComparison){diagnostics::batching=true;diagnostics::deltaState=true;diagnostics::samplerReuse=variant!=0;}
        else if(deltaComparison){diagnostics::batching=true;diagnostics::deltaState=variant!=0;}
        else diagnostics::batching=variant!=0;
        frame(true);
        std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result));
        if(!variant)oracle=result;else NFS2_ASSERT(result==oracle);
    }
    if(!deltaComparison && !samplerComparison && !costComparison && !unitComparison && !drawComparison && !drawSamplingComparison)NFS2_ASSERT(diagnostics::counters[diagnostics::BatchCapacityBreaks].load()>0);
    // Same workload, no GPU readback or completion wait INSIDE the timed loop.
    // The subsequent full readback is excluded and checks all front RGBA bytes.
    for(unsigned round=0;round<4;++round){
        chooseDraw(round&1);
        if(drawComparison || drawSamplingComparison){NFS2_ASSERT(diagnostics::batching);} // Only Draw timing varies.
        else if(unitComparison){diagnostics::textureUnitReuse=(round&1)!=0;}
        else if(rangeComparison){diagnostics::batching=true;cost::enabled=false;diagnostics::groupRanges=(round&1)!=0;}
        else if(costComparison){diagnostics::batching=true;cost::enabled=(round&1)!=0;}
        else if(samplerComparison){diagnostics::batching=true;diagnostics::deltaState=true;diagnostics::samplerReuse=(round&1)!=0;}
        else if(deltaComparison){diagnostics::batching=true;diagnostics::deltaState=(round&1)!=0;}
        else diagnostics::batching=(round&1)!=0;
        frame(false);measuredSnapshot();
        cost::reset(emscripten_get_now());
        const unsigned frames=(costComparison || rangeComparison)?64:16;
#ifdef NFS_WEB_PERFORMANCE
        if(rangeComparison)nfs_web_perf_snapshot();
#endif
        const auto began=emscripten_get_now();for(unsigned i=0;i<frames;++i)frame(false);
        const auto elapsed=emscripten_get_now()-began;const auto metrics=measuredSnapshot();
        if(rangeComparison){
#ifdef NFS_WEB_PERFORMANCE
            const auto runtime=std::string(nfs_web_perf_snapshot());
#else
            const std::string runtime="{}";
#endif
            std::fprintf(stderr,"[range-validation-GPU-AB] round=%u grouped=%u frames=%u cpuWallMs=%.3f metrics=%s runtime=%s\n",round,round&1,frames,elapsed,metrics.c_str(),runtime.c_str());
        }
        if(costComparison)std::fprintf(stderr,"[cost-audit-AB] round=%u enabled=%u frames=%u cpuWallMs=%.3f metrics=%s costs=%s\n",round,round&1,frames,elapsed,metrics.c_str(),cost::snapshot(emscripten_get_now()).c_str());
        std::vector<uint8_t> result;NFS2_ASSERT(app.graphics->readSurface(0,result));
        if(!round)oracle=result;else NFS2_ASSERT(result==oracle);
        NFS2_ASSERT(glGetError()==GL_NO_ERROR);
        if(!costComparison && !rangeComparison)std::fprintf(stderr,"[%s] round=%u %s=%u frames=16 cpuWallMs=%.3f entireRGBAEqual=1 rgbaBytes=%zu workload=synthetic-real-THRASH NOT-race NOT-GPU-time metrics=%s\n",drawSamplingComparison?"draw-sampling-contract-AB":drawComparison?"draw-timing-contract-AB":unitComparison?"active-texture-contract-AB":samplerComparison?"sampler-state-AB":deltaComparison?"state-delta-AB":"batch-submission-AB",round,drawSamplingComparison?"sampledDraw":drawComparison?"sampledDraw":unitComparison?"textureUnitReuse":samplerComparison?"samplerReuse":deltaComparison?"deltaState":"batching",round&1,elapsed,result.size(),metrics.c_str());
    }
#ifdef GLIDE3_DRAW_TIMING_AB
    draw_timing::mode=oldDraw;
#endif
    cost::enabled=oldCost;diagnostics::groupRanges=oldRanges;diagnostics::textureUnitReuse=oldUnit;diagnostics::drawSampling=oldDrawSampling;
    if(rangeComparison)std::puts("DRIVER-RANGE-VALIDATION-PASS: scalar/grouped live range validation, same entire RGBA and THRASH order/GL workload; no cache or race speed claim");
    if(costComparison)std::puts("DRIVER-COST-AUDIT-PASS: enabled/disabled observer, identical full RGBA and THRASH workload; synthetic overhead, not race/GPU time");
    diagnostics::primitiveChecks=oldChecks;diagnostics::batching=oldBatching;diagnostics::deltaState=oldDelta;diagnostics::samplerReuse=oldSampler;
    call(app,cpu,0x1002090,{});
    if(!costComparison && !rangeComparison)std::puts(drawSamplingComparison?"DRIVER-DRAW-SAMPLING-CONTRACT-PASS: production Draw duration policy only; exact RGBA and counters, transparency/depth/occlusion, fog, mirror, texture replacement, LFB/finish; no game":drawComparison?"DRIVER-DRAW-TIMING-CONTRACT-PASS: full/sampled timing only, exact full RGBA; real THRASH states, textures, alpha, depth/occlusion, fog, mirror clip, LFB/finish; no game":unitComparison?"DRIVER-ACTIVE-TEXTURE-CONTRACT-PASS: exact whole RGBA, real THRASH, alpha/depth/occlusion, fog/clip/target, texture replacement, LFB/finish, retired leases and foreign active-unit mutation":samplerComparison?"DRIVER-SAMPLER-STATE-PASS: per-owned-object parameters vs per-bind, exact whole GPU RGBA, same THRASH order/batching/draws/vertex bytes; transitions/replacement/lease/LFB/finish; synthetic timing only":deltaComparison?"DRIVER-STATE-DELTA-PASS: full vs delta state, exact whole GPU RGBA, 128 alternating real THRASH texture selections/frame, same batching/vertices/order, sampler/fog/alpha/depth/target changes and LFB/finish; not a race":"DRIVER-BATCH-SUBMISSION-PASS: exact full GPU RGBA A/B, real THRASH quads/line, owned vertices, texture replacement/formats, fog/clip, alpha-test/blend/depth, LFB/finish/swap/lease boundaries; no race performance claim");
}
