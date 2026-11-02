// Native THRASH quad, not an equivalent pair injected directly at Glide.
static void driverRasterContractProbe(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
#ifdef GLIDE3_FRAME_CAPTURE_TEST
    frame_capture::reset();frame_capture::phase=2;
#endif
    const auto* gl=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(gl);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*gl)[name].first,args);};
    auto state=[&](uint32_t key,uint32_t value){call(app,cpu,0x1002ab0,{key,value});NFS2_ASSERT(cpu.eax==1);};
    win32::MemMap memory(4096);const auto data=memory.getBlockStart(),v=data+256;
    state(4,1);state(2,0);state(7,0);state(10,0);state(21,0);
    glide("_grFogMode@4",{0});glide("_grDepthMask@4",{1});glide("_grDepthBufferFunction@4",{1});
    glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grAlphaTestReferenceValue@4",{0});
    call(app,cpu,0x10024e0,{2,2,7,0,0});const auto texture=cpu.eax;NFS2_ASSERT(texture);
    const uint16_t pixels[]={0xff00,0xf00f,0xff00,0xf00f};std::memcpy(&app.getMemory<char>(data),pixels,8);
    call(app,cpu,0x10026e0,{texture,data,0});NFS2_ASSERT(cpu.eax==texture);
    auto quad=[&](uint32_t left,uint32_t right,float qLeft=1,float qRight=.25f){
        const std::array<DriverVertex,4> a{{{16,16,.25f,qLeft,left,0,0,0},{144,16,.25f,qRight,right,0,1,0},{144,144,.25f,qRight,right,0,1,1},{16,144,.25f,qLeft,left,0,0,1}}};
        std::memcpy(&app.getMemory<char>(v),a.data(),sizeof(a));call(app,cpu,0x1003480,{v,v+32,v+64,v+96});
    };
    auto clear=[&](){glide("_grBufferClear@12",{0,0,65535});};
    unsigned samples=0;
    auto sample=[&](const char* tag,std::array<int,4> expected){
        call(app,cpu,0x1002890,{});const auto front=app.graphics->pixel(0,80,80),canvas=app.graphics->presentedPixel(80,80);
        bool pass=glGetError()==GL_NO_ERROR;
        for(unsigned i=0;i<4;++i)pass=pass && std::abs(int(front[i])-expected[i])<=2;
        for(unsigned i=0;i<3;++i)pass=pass && std::abs(int(canvas[i])-expected[i])<=2;
        pass=pass && canvas[3]==255;
        std::fprintf(stderr,"[native-quad-gpu] %s expected=%d,%d,%d,%d front=%u,%u,%u,%u canvas=%u,%u,%u,%u pass=%u\n",tag,expected[0],expected[1],expected[2],expected[3],front[0],front[1],front[2],front[3],canvas[0],canvas[1],canvas[2],canvas[3],unsigned(pass));
        NFS2_ASSERT(pass);++samples;call(app,cpu,0x1002890,{});
    };
    call(app,cpu,0x1002780,{texture});clear();quad(0xffffffff,0xffffffff);sample("variable-Q-perspective-texture",{255,0,0,255});
    call(app,cpu,0x1002780,{0});clear();quad(0xffff0000,0xff0000ff);sample("variable-Q-screen-affine-color",{126,0,129,255});
    clear();quad(0x00ff0000,0xffff0000);sample("variable-Q-screen-affine-alpha",{255,0,0,129});
    // Equal far/sentinel Z must obey the actual comparison, not a special sky
    // discard or a stronger clear. Test both contracts on the same image.
    state(4,2);glide("_grDepthBufferFunction@4",{3});clear();quad(0xff0000ff,0xff0000ff,65536,65536);sample("W-sentinel-LEQUAL-clear",{0,0,255,255});
    glide("_grDepthBufferFunction@4",{1});clear();quad(0xff0000ff,0xff0000ff,65536,65536);sample("W-sentinel-LESS-clear",{0,0,0,0});
    call(app,cpu,0x1002740,{});
#ifdef GLIDE3_FRAME_CAPTURE_TEST
    NFS2_ASSERT(frame_capture::nativeCall==5 && frame_capture::primitive==10 && frame_capture::culled==0);
    frame_capture::phase=0;
    std::puts("NATIVE-CAPTURE-PACKET-PASS: five real THRASH_drawquad exports, ten padded triangle uploads, exact shader stride/pixel oracles retained");
#endif
    // Real THRASH_clearwindow hard-codes alpha0; it is not a request for a
    // transparent desktop window. Reproduce the captured sky-clear contract
    // through the DLL and pageflip without changing the guest surface alpha.
    const uint32_t savedColor=app.getMemory<uint32_t>(0x100fcac),savedDepth=app.getMemory<uint32_t>(0x100fcb0);
    app.getMemory<uint32_t>(0x100fcac)=0x78b6ef;app.getMemory<uint32_t>(0x100fcb0)=65535;
    call(app,cpu,0x1002860,{});call(app,cpu,0x1002890,{});
    const auto sky=app.graphics->pixel(0,330,88),skyCanvas=app.graphics->presentedPixel(330,88);
    NFS2_ASSERT((sky==std::array<uint8_t,4>{120,182,239,0}));
    NFS2_ASSERT((skyCanvas==std::array<uint8_t,4>{120,182,239,255}));
    NFS2_ASSERT(glGetError()==GL_NO_ERROR);
    call(app,cpu,0x1002890,{});app.getMemory<uint32_t>(0x100fcac)=savedColor;app.getMemory<uint32_t>(0x100fcb0)=savedDepth;
    std::puts("DRIVER-OPAQUE-SKY-PASS: real THRASH_clearwindow/pageflip, guest RGB120,182,239 alpha0 retained, opaque canvas RGB120,182,239 alpha255; no extra clear or shader override");
    std::fprintf(stderr,"DRIVER-RASTER-CONTRACT-PASS: samples=%u actual THRASH_drawquad; independent pixel oracles; NOT actual race scene validation\n",samples);
}
