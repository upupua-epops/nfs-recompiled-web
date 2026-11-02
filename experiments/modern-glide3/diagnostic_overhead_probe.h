// Controlled identical synthetic workload; no NFS entry, game input or pacing.
static void driverDiagnosticBenchmark(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    normalModeOpen(app,cpu);
    auto state=[&](uint32_t key,uint32_t value){call(app,cpu,0x1002ab0,{key,value});NFS2_ASSERT(cpu.eax);};
    const auto* lib=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(lib);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*lib)[name].first,args);};
    state(4,1);state(2,0);state(7,0);state(10,0);state(21,0);
    glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grDepthMask@4",{1});
    win32::MemMap memory(4096);const auto data=memory.getBlockStart(),v=data+256;
    const uint16_t pixels[]={0xf800,0xf800,0xf800,0xf800};std::memcpy(&app.getMemory<char>(data),pixels,8);
    call(app,cpu,0x10024e0,{2,2,4,0,0});const auto texture=cpu.eax;NFS2_ASSERT(texture);
    call(app,cpu,0x10026e0,{texture,data,0});NFS2_ASSERT(cpu.eax==texture);
    const std::array<DriverVertex,3> tri{{{16,16,.25f,1,0xffffffff,0,0,0},{144,16,.25f,1,0xffffffff,0,1,0},{16,144,.25f,1,0xffffffff,0,0,1}}};
    std::memcpy(&app.getMemory<char>(v),tri.data(),sizeof(tri));
    // Warm shader/driver lookup before timing either policy.
    call(app,cpu,0x1002780,{texture});call(app,cpu,0x10037a0,{v,v+32,v+64});
    for(unsigned round=0;round<4;++round) {
        diagnostics::verbose=(round&1)!=0;diagnostics::snapshot();
        const double begin=emscripten_get_now();
        for(unsigned frame=0;frame<8;++frame){
            glide("_grBufferClear@12",{0,0,65535});
            for(unsigned i=0;i<128;++i){call(app,cpu,0x1002780,{texture});call(app,cpu,0x10037a0,{v,v+32,v+64});}
            call(app,cpu,0x1002890,{});
        }
        const double elapsed=emscripten_get_now()-begin;
        const auto metrics=diagnostics::snapshot();diagnostics::verbose=false;
        const auto actual=app.graphics->pixel(0,32,32);NFS2_ASSERT(actual[0]==255 && actual[1]==0 && actual[2]==0 && actual[3]==255 && glGetError()==GL_NO_ERROR);
        std::fprintf(stderr,"[controlled-diagnostic-benchmark] round=%u detail=%u frames=8 triangles=1024 THRASHsourceSelections=1024 cpuWallMs=%.3f pixel=255,0,0,255 GPUverified=1 metrics=%s\n",round,round&1,elapsed,metrics.c_str());
    }
    call(app,cpu,0x1002090,{});
    std::puts("DRIVER-DIAGNOSTIC-BENCHMARK-PASS: identical THRASH workload, strict per-draw GL checks retained; direct browser context, NOT proxied game FPS");
}
