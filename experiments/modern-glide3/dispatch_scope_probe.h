// Actual native mesh export, not a direct backend batching surrogate.
static void driverDispatchScopeProbe(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    normalModeOpen(app,cpu);
    auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*library)[name].first,args);};
    glide("_grDepthBufferMode@4",{0});glide("_grDepthMask@4",{1});glide("_grFogMode@4",{0});
    glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grCullMode@4",{0});
    win32::MemMap memory(8192);auto data=memory.getBlockStart(),v=data+256,indices=data+1024;
    call(app,cpu,0x10024e0,{2,2,4,0,0});auto texture=cpu.eax;NFS2_ASSERT(texture);
    const uint16_t image[]={0xf800,0xf800,0xf800,0xf800};std::memcpy(&app.getMemory<char>(data),image,8);
    call(app,cpu,0x10026e0,{texture,data,0});call(app,cpu,0x1002780,{texture});
    std::array<DriverVertex,3> vertices={DriverVertex{16,16,.25f,1,0xffffffff,0,0,0},DriverVertex{144,16,.25f,1,0xffffffff,0,1,0},DriverVertex{16,144,.25f,1,0xffffffff,0,0,1}};
    std::memcpy(&app.getMemory<char>(v),vertices.data(),sizeof(vertices));
    for(unsigned i=0;i<128*3;++i)app.getMemory<uint32_t>(indices+4*i)=i%3;
    auto read=[](diagnostics::Counter c){return diagnostics::counters[c].load();};
    for(unsigned frame=0;frame<2;++frame){
        glide("_grBufferClear@12",{0,0,65535});
        if(frame)glide("_grClipWindow@16",{80,0,640,480});
        auto mesh=read(diagnostics::NativeTriMesh);
        auto draws=read(diagnostics::GLDraw),applies=read(diagnostics::StateApplications),reuses=read(diagnostics::StateReuses),scopes=read(diagnostics::NativeScopes);
        const auto* native=win32::Library::findLibrary("modern_glide3_thrash.dll");NFS2_ASSERT(native);
        call(app,cpu,frame?(*native)["_THRASH_drawtrimesh@12"].first:0x10038a0,{128,v,indices});
        NFS2_ASSERT(read(diagnostics::NativeTriMesh)-mesh==1);
        NFS2_ASSERT(read(diagnostics::GLDraw)-draws==128);
        NFS2_ASSERT(read(diagnostics::StateApplications)-applies==1);
        NFS2_ASSERT(read(diagnostics::StateReuses)-reuses==127);
        NFS2_ASSERT(read(diagnostics::NativeScopes)-scopes==1 && !app.nativeDrawDepth);
        call(app,cpu,0x1002890,{});
        auto left=app.graphics->pixel(0,32,32),right=app.graphics->pixel(0,96,32);
        NFS2_ASSERT(left[0]==(frame?0:255) && right[0]==255 && right[1]==0 && right[2]==0 && glGetError()==GL_NO_ERROR);
    }
    std::puts("DRIVER-DISPATCH-SCOPE-PASS: two real THRASH drawtrimesh(128), exact 256 ordered draws, 2 state applications/254 safe reuse hits, clip mutation respected across export boundary, GPU pixels correct");
    call(app,cpu,0x1002090,{});
}
