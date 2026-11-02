// Synthetic acceptance through the actual translated THRASH exports. No game.
static unsigned driverARGB1555Probe(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*library)[name].first,args);};
    auto state=[&](uint32_t key,uint32_t value){call(app,cpu,0x1002ab0,{key,value});NFS2_ASSERT(cpu.eax==1);};
    win32::MemMap storage(4096);const uint32_t data=storage.getBlockStart(),vertices=data+512;
    unsigned samples=0;
    auto upload=[&](uint32_t descriptor,std::initializer_list<uint16_t> values) {
        auto* bytes=reinterpret_cast<uint8_t*>(&app.getMemory<char>(data));size_t i=0;
        for(auto value:values){bytes[i++]=uint8_t(value);bytes[i++]=uint8_t(value>>8);}
        call(app,cpu,0x10026e0,{descriptor,data,0});NFS2_ASSERT(cpu.eax==descriptor);
        std::memset(bytes,0,i); // guest source can retire immediately
        call(app,cpu,0x1002780,{descriptor});NFS2_ASSERT(cpu.eax==1);
    };
    auto allocate=[&](int edge) {
        call(app,cpu,0x10024e0,{uint32_t(edge),uint32_t(edge),3,0,0});const auto result=cpu.eax;NFS2_ASSERT(result);
        const TexInfo info=app.getMemory<TexInfo>(result);NFS2_ASSERT(info.format==11 && info.small==info.large && info.aspect==0);
        std::fprintf(stderr,"[argb1555-descriptor] guest=0x%x edge=%d lod=%d format=0x%x start=%u rows=tight pitch=%d\n",result,edge,info.large,info.format,uint32_t(app.getMemory<uint32_t>(result+20)),edge*2);
        return result;
    };
    auto quad=[&](uint32_t color=0xffffffff,float z=.25f,float scale=1) {
        const DriverVertex a{16,16,z,1,color,0,0,0},b{144,16,z,1,color,0,scale,0},c{16,144,z,1,color,0,0,scale},d{144,144,z,1,color,0,scale,scale};
        for(const auto& tri:{std::array<DriverVertex,3>{a,b,c},std::array<DriverVertex,3>{c,b,d}}) {
            std::memcpy(&app.getMemory<char>(vertices),tri.data(),sizeof(tri));
            call(app,cpu,0x10037a0,{vertices,vertices+32,vertices+64});NFS2_ASSERT(!cpu.terminate);
        }
    };
    auto clear=[&](uint32_t color=0){glide("_grBufferClear@12",{color,0,65535});};
    auto sample=[&](const char* tag,int x,int y,std::array<int,4> expected,int tolerance=1) {
        // Acceptance includes native pageflip, FRONT read and opaque canvas
        // read. Swap back only to continue inspecting this synthetic scene.
        call(app,cpu,0x1002890,{});
        const auto front=app.graphics->pixel(0,x,y),screen=app.graphics->presentedPixel(x,y);
        bool passed=glGetError()==GL_NO_ERROR;
        for(unsigned i=0;i<4;++i)passed=passed && std::abs(int(front[i])-expected[i])<=tolerance;
        for(unsigned i=0;i<3;++i)passed=passed && std::abs(int(screen[i])-expected[i])<=tolerance;
        passed=passed && screen[3]==255;
        std::fprintf(stderr,"[argb1555-gpu-sample] %s xy=%d,%d expected=%d,%d,%d,%d front=%u,%u,%u,%u canvas=%u,%u,%u,%u pass=%u\n",tag,x,y,expected[0],expected[1],expected[2],expected[3],front[0],front[1],front[2],front[3],screen[0],screen[1],screen[2],screen[3],unsigned(passed));
        NFS2_ASSERT(passed);++samples;call(app,cpu,0x1002890,{});
    };
    state(4,1);state(7,0);state(2,0);state(10,0); // Z, point, cull off, alpha ALWAYS
    glide("_grAlphaTestReferenceValue@4",{0}); // preceding RGB565 test changed it
    glide("_grDepthMask@4",{1});glide("_grAlphaBlendFunction@16",{4,0,4,0});
    glide("_grTexClampMode@12",{0,1,1});
    const uint32_t descriptor=allocate(2),start=app.getMemory<uint32_t>(descriptor+20);
    upload(descriptor,{0xfc00,0x03e0,0x801f,0x4210});clear();quad();
    sample("opaque-red",32,32,{255,0,0,255});sample("transparent-hidden-green",128,32,{0,255,0,0});
    sample("opaque-blue-next-row",32,128,{0,0,255,255});sample("transparent-mid-RGB",128,128,{132,132,132,0});
    upload(descriptor,{0x8000,0xffff,0x0000,0x7fff});clear();quad();
    sample("opaque-black",32,32,{0,0,0,255});sample("opaque-white",128,32,{255,255,255,255});
    sample("transparent-black",32,128,{0,0,0,0});sample("transparent-white",128,128,{255,255,255,0});
    upload(descriptor,{0x85fe,0x85fe,0x85fe,0x85fe});clear();quad();
    sample("independent-5bit-channels",32,32,{8,123,247,255}); // R1 G15 B30
    upload(descriptor,{0xfc00,0x03e0,0x801f,0x4210});
    state(10,2);NFS2_ASSERT(app.drawState.alphaFunc==4 && app.drawState.alphaRef==0 && app.drawState.chroma==0);
    clear(0xff);quad(0xffffffff,.2f);call(app,cpu,0x1002780,{0});quad(0xff00ff00,.7f);
    sample("alpha-test-discard-does-not-write-Z",128,32,{0,255,0,255});
    sample("alpha-test-opaque-writes-Z",32,32,{255,0,0,255});
    call(app,cpu,0x1002780,{descriptor});state(10,0);
    clear(0xff);glide("_grAlphaBlendFunction@16",{1,5,4,0});quad(0xffffffff,.2f);
    call(app,cpu,0x1002780,{0});quad(0xff00ff00,.7f);
    sample("blend-alpha-zero-still-writes-Z",128,32,{0,0,255,0});
    call(app,cpu,0x1002780,{descriptor});clear(0xff);glide("_grDepthMask@4",{0});quad(0xffffffff,.2f);
    call(app,cpu,0x1002780,{0});quad(0xff00ff00,.7f);
    sample("blend-with-depth-mask-off",128,32,{0,255,0,255});
    glide("_grDepthMask@4",{1});call(app,cpu,0x1002780,{descriptor});
    clear(0xff);quad(0x80ffffff);
    sample("one-bit-alpha-times-vertex-alpha",32,32,{128,0,127,128});
    sample("zero-bit-alpha-over-blue",128,32,{0,0,255,0});
    glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grDepthBufferMode@4",{0});
    clear();glide("_grTexClampMode@12",{0,0,0});quad(0xffffffff,.25f,2);
    sample("point-wrap",96,32,{255,0,0,255});
    glide("_grTexClampMode@12",{0,1,1});quad(0xffffffff,.25f,2);
    sample("point-clamp",96,32,{0,255,0,0});
    // At x80.5, u=.50390625; weights .4921875/.5078125 across R1/G0.
    // v32.5 lies within top row: straight RGB and alpha filter independently.
    glide("_grTexFilterMode@12",{0,1,1});clear();quad();
    sample("linear-straight-color-and-alpha",80,32,{126,129,0,126},2);
    glide("_grAlphaBlendFunction@16",{1,5,4,0});clear(0xff);quad();
    sample("linear-alpha-blend-edge",80,32,{62,64,129,126},2);
    glide("_grAlphaBlendFunction@16",{4,0,4,0});state(10,2);
    glide("_grAlphaTestReferenceValue@4",{128});clear(0xff);quad();
    sample("linear-alpha-test-edge-discards",80,32,{0,0,255,0});
    glide("_grAlphaTestReferenceValue@4",{124});quad();
    sample("linear-alpha-test-edge-passes",80,32,{126,129,0,126},2);
    state(10,0);clear();quad(0xffffffff,.25f,2);
    sample("linear-clamp-outer-edge",128,32,{2,253,2,0});
    glide("_grTexClampMode@12",{0,0,0});clear();quad(0xffffffff,.25f,2);
    sample("linear-wrap-outer-edge",128,32,{6,249,2,4},2);
    state(7,0);glide("_grTexClampMode@12",{0,1,1});clear();quad();
    upload(descriptor,{0x83e0,0x83e0,0x83e0,0x83e0});
    sample("prior-draw-survives-1555-replacement",32,32,{255,0,0,255});
    clear();quad();sample("1555-replacement-owned-pixels",32,32,{0,255,0,255});
    // Invalid format and row range cannot erase valid alpha/pixels/reservation.
    glide("_grTexDownloadMipMapLevelPartial@40",{0,start,1,1,0,14,3,data,0,1});NFS2_ASSERT(!cpu.eax);
    glide("_grTexDownloadMipMapLevelPartial@40",{0,start,1,1,0,11,3,data,1,1});NFS2_ASSERT(!cpu.eax);
    clear();quad();sample("rejected-update-preserves-1555",32,32,{0,255,0,255});
    // Resident type must match, including after same-address format reuse.
    TexInfo mismatch=app.getMemory<TexInfo>(descriptor);mismatch.format=10;
    NFS2_ASSERT(!app.pipeline().bind(start,mismatch));
    clear();quad();sample("rejected-bind-preserves-prior-source",32,32,{0,255,0,255});
    call(app,cpu,0x1002740,{});NFS2_ASSERT(cpu.eax==1);
    const auto tiny=allocate(1);NFS2_ASSERT(app.getMemory<uint32_t>(tiny+20)==start);
    upload(tiny,{0xfc00});clear();quad();sample("treset-reuse-1x1-tight-two-byte-row",128,128,{255,0,0,255});
    call(app,cpu,0x1002740,{});NFS2_ASSERT(cpu.eax==1);
    call(app,cpu,0x10024e0,{2,2,4,0,0});const auto rgb=cpu.eax;NFS2_ASSERT(rgb && app.getMemory<uint32_t>(rgb+20)==start);
    upload(rgb,{0x001f,0x001f,0x001f,0x001f});clear();quad();sample("same-address-return-to-RGB565",32,32,{0,0,255,255});
    call(app,cpu,0x1002740,{});NFS2_ASSERT(cpu.eax==1);
    std::fprintf(stderr,"DRIVER-ARGB1555-PASS: samples=%u real talloc/tupdate/settexture/triangle/pageflip; RGB5_A1 GPU storage, no premultiplied substitution; NOT Windows visual parity\n",samples);
    return samples;
}
