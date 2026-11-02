// A controlled backend lease with REAL exported native draw/state/upload calls.
// This tests reuse correctness, not borrowed SDL ownership between guest threads.
static void driverSerializedStateProbe(DriverApp& app,x86::CPU& cpu){
    using namespace driver_glide3;
    normalModeOpen(app,cpu);
    auto* gl=win32::Library::findLibrary("glide3x.dll");auto* native=win32::Library::findLibrary("modern_glide3_thrash.dll");NFS2_ASSERT(gl && native);
    auto glide=[&](const char* n,std::initializer_list<uint32_t> args){call(app,cpu,(*gl)[n].first,args);};
    glide("_grDepthBufferMode@4",{0});glide("_grDepthMask@4",{1});glide("_grFogMode@4",{0});glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grBufferClear@12",{0,0,65535});
    win32::MemMap memory(4096);const auto data=memory.getBlockStart(),v=data+256;
    call(app,cpu,0x10024e0,{2,2,4,0,0});auto texture=cpu.eax;NFS2_ASSERT(texture);
    auto upload=[&](uint16_t color){std::array<uint16_t,4> p{color,color,color,color};std::memcpy(&app.getMemory<char>(data),p.data(),8);call(app,cpu,0x10026e0,{texture,data,0});NFS2_ASSERT(cpu.eax);call(app,cpu,0x1002780,{texture});};
    upload(0xf800);
    auto triangle=[&](float x){std::array<DriverVertex,3> p={DriverVertex{x,16,.25f,1,0xffffffff,0,0,0},DriverVertex{x+128,16,.25f,1,0xffffffff,0,1,0},DriverVertex{x,144,.25f,1,0xffffffff,0,0,1}};std::memcpy(&app.getMemory<char>(v),p.data(),sizeof(p));call(app,cpu,(*native)["_THRASH_drawtri@12"].first,{v,v+32,v+64});};
    auto read=[](diagnostics::Counter c){return diagnostics::counters[c].load();};
    const auto applies=read(diagnostics::StateApplications),hits=read(diagnostics::StateReuses);
    app.pipeline().beginSerializedLease();
    for(unsigned i=0;i<32;++i){glide("_grDepthBufferMode@4",{0});triangle(16);}
    NFS2_ASSERT(read(diagnostics::StateApplications)-applies==1 && read(diagnostics::StateReuses)-hits==31);
    upload(0x001f);triangle(200); // prior red draw consumes the OLD GPU image
    glide("_grClipWindow@16",{280,0,640,480});triangle(384);
    app.pipeline().endSerializedLease();
    call(app,cpu,0x1002890,{});
    const auto red=app.graphics->pixel(0,32,32),blue=app.graphics->pixel(0,216,32),last=app.graphics->pixel(0,400,32);
    NFS2_ASSERT(red[0]==255 && red[2]==0 && blue[0]==0 && blue[2]==255 && last[2]==255);
    NFS2_ASSERT(read(diagnostics::StateApplications)-applies==3 && glGetError()==GL_NO_ERROR);
    std::puts("DRIVER-SERIALIZED-STATE-PASS: 34 real exported native draws, 32 separate calls plus identical setters give 1 apply/31 hits; texture replacement and clip changes invalidate, old red/new blue GPU pixels preserved; synthetic lease, not integrated thread ownership");
    call(app,cpu,0x1002090,{});
}
