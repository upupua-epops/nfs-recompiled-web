static void driverTMUReuseProbe(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    normalModeOpen(app,cpu);
    const auto* gl=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(gl);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*gl)[name].first,args);};
    glide("_grDepthBufferMode@4",{0});glide("_grDepthMask@4",{1});glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grFogMode@4",{0});
    win32::MemMap memory(131072+4096);const auto data=memory.getBlockStart(),v=data+131072;
    auto alloc=[&](unsigned edge,uint16_t color){
        call(app,cpu,0x10024e0,{edge,edge,3,0,0});const auto d=cpu.eax;NFS2_ASSERT(d);
        std::vector<uint16_t> pixels(edge*edge,color);std::memcpy(&app.getMemory<char>(data),pixels.data(),pixels.size()*2);
        call(app,cpu,0x10026e0,{d,data,0});NFS2_ASSERT(cpu.eax==d);
        std::memset(&app.getMemory<char>(data),0,pixels.size()*2); // source lifetime ends
        return d;
    };
    auto prefix=[&](){for(unsigned edge:{256u,256u,256u,128u,128u,128u,32u})alloc(edge,0xfc00);};
    auto quad=[&](float x){
        const DriverVertex a{x,16,.25f,1,0xffffffff,0,0,0},b{x+128,16,.25f,1,0xffffffff,0,1,0},c{x,144,.25f,1,0xffffffff,0,0,1},d{x+128,144,.25f,1,0xffffffff,0,1,1};
        for(auto triangle:{std::array<DriverVertex,3>{a,b,c},std::array<DriverVertex,3>{c,b,d}}){std::memcpy(&app.getMemory<char>(v),triangle.data(),sizeof(triangle));call(app,cpu,0x10037a0,{v,v+32,v+64});}
    };
    prefix();const auto oldSmall=alloc(2,0xfc00);NFS2_ASSERT(app.getMemory<uint32_t>(oldSmall+20)==0x78800);
    const auto oldLarge=alloc(256,0xfc00);const auto overwrittenStart=app.getMemory<uint32_t>(oldLarge+20);
    const TexInfo overwrittenInfo=app.getMemory<TexInfo>(oldLarge);
    NFS2_ASSERT(overwrittenStart==0x78810);
    glide("_grBufferClear@12",{0,0,65535});call(app,cpu,0x1002780,{oldSmall});quad(16);
    // REAL native reset frees descriptors and rewinds its cursor; it makes no
    // Glide texture-free call and does not erase raw TMU storage.
    call(app,cpu,0x1002740,{});NFS2_ASSERT(cpu.eax==1);
    prefix();const auto replacement=alloc(256,0x801f);
    NFS2_ASSERT(app.getMemory<uint32_t>(replacement+20)==0x78800);
    call(app,cpu,0x1002780,{replacement});NFS2_ASSERT(cpu.eax==1);quad(200);call(app,cpu,0x1002890,{});
    const auto oldPixel=app.graphics->pixel(0,32,32),newPixel=app.graphics->pixel(0,216,32);
    NFS2_ASSERT(oldPixel[0]==255 && oldPixel[2]==0 && newPixel[0]==0 && newPixel[2]==255 && glGetError()==GL_NO_ERROR);
    NFS2_ASSERT(!app.pipeline().bind(overwrittenStart,overwrittenInfo));
    NFS2_ASSERT(std::strstr(app.pipeline().lastBindingError(),"overwritten"));
    TexInfo wrong=app.getMemory<TexInfo>(replacement);wrong.format=14;NFS2_ASSERT(!app.pipeline().bind(0x78800,wrong));
    NFS2_ASSERT(std::strstr(app.pipeline().lastBindingError(),"format not implemented"));
    NFS2_ASSERT(app.pipeline().textureCount()==8 && app.textures.allocations()==8);
    std::puts("DRIVER-TMU-REUSE-PASS: exact0x78800 native reset/reallocate/upload/source/draw/swap, ARGB1555 256-square, pending red survives, new blue owned after guest data retirement; overwritten old view explicit, no dummy texture");
    call(app,cpu,0x1002090,{});
}
