// Acceptance data cross actual translated THRASH exports, including pageflip.
static unsigned driverARGB4444Probe(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*library)[name].first,args);};
    auto state=[&](uint32_t key,uint32_t value){call(app,cpu,0x1002ab0,{key,value});NFS2_ASSERT(cpu.eax==1);};
    win32::MemMap storage(131072+4096);const uint32_t data=storage.getBlockStart(),vertices=data+131072;
    unsigned samples=0;
    auto allocate=[&](unsigned edge,unsigned thrashFormat=7) {
        call(app,cpu,0x10024e0,{edge,edge,thrashFormat,0,0});const auto descriptor=cpu.eax;NFS2_ASSERT(descriptor);
        const TexInfo info=app.getMemory<TexInfo>(descriptor);
        NFS2_ASSERT(info.format==int(thrashFormat==7?12:thrashFormat==3?11:10) && info.small==info.large && info.aspect==0);
        return descriptor;
    };
    auto upload=[&](uint32_t descriptor,const std::vector<uint16_t>& pixels) {
        auto* bytes=reinterpret_cast<uint8_t*>(&app.getMemory<char>(data));
        for(size_t i=0;i<pixels.size();++i){bytes[2*i]=uint8_t(pixels[i]);bytes[2*i+1]=uint8_t(pixels[i]>>8);}
        call(app,cpu,0x10026e0,{descriptor,data,0});NFS2_ASSERT(cpu.eax==descriptor);
        std::memset(bytes,0,pixels.size()*2); // native caller may retire its source
        call(app,cpu,0x1002780,{descriptor});NFS2_ASSERT(cpu.eax==1);
    };
    auto quad=[&](uint32_t color=0xffffffff,float z=.25f,float scale=1,float x=16) {
        const DriverVertex a{x,16,z,1,color,0,0,0},b{x+128,16,z,1,color,0,scale,0},c{x,144,z,1,color,0,0,scale},d{x+128,144,z,1,color,0,scale,scale};
        // Perimeter order; execute the actual native quad converter and its
        // two Glide draws. Other format/pattern probes retain native triangles.
        const std::array<DriverVertex,4> perimeter{a,b,d,c};
        std::memcpy(&app.getMemory<char>(vertices),perimeter.data(),sizeof(perimeter));
        call(app,cpu,0x1003480,{vertices,vertices+32,vertices+64,vertices+96});NFS2_ASSERT(!cpu.terminate);
    };
    auto clear=[&](uint32_t color=0){glide("_grBufferClear@12",{color,0,65535});};
    auto sample=[&](const char* tag,int x,int y,std::array<int,4> expected,int tolerance=1) {
        call(app,cpu,0x1002890,{});
        const auto front=app.graphics->pixel(0,x,y),canvas=app.graphics->presentedPixel(x,y);bool ok=glGetError()==GL_NO_ERROR;
        for(unsigned i=0;i<4;++i)ok=ok && std::abs(int(front[i])-expected[i])<=tolerance;
        for(unsigned i=0;i<3;++i)ok=ok && std::abs(int(canvas[i])-expected[i])<=tolerance;
        ok=ok && canvas[3]==255;
        std::fprintf(stderr,"[argb4444-gpu-sample] %s expected=%d,%d,%d,%d front=%u,%u,%u,%u canvas=%u,%u,%u,%u pass=%u\n",tag,expected[0],expected[1],expected[2],expected[3],front[0],front[1],front[2],front[3],canvas[0],canvas[1],canvas[2],canvas[3],unsigned(ok));
        NFS2_ASSERT(ok);++samples;call(app,cpu,0x1002890,{});
    };
    state(4,1);state(2,0);state(7,0);state(10,0);state(21,0);
    glide("_grAlphaTestReferenceValue@4",{0});glide("_grDepthMask@4",{1});glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grTexClampMode@12",{0,1,1});
    const auto large=allocate(256);const auto start=uint32_t(app.getMemory<uint32_t>(large+20));
    std::vector<uint16_t> image(256*256);
    for(unsigned y=0;y<256;++y)for(unsigned x=0;x<256;++x)image[y*256+x]=y<128?(x<128?0xff00:0x40f0):(x<128?0x800f:0xffff);
    upload(large,image);clear();quad();
    sample("256x256-red-alpha15",32,32,{255,0,0,255});sample("256x256-green-alpha4",128,32,{0,255,0,68});
    sample("256x256-blue-alpha8-orientation",32,128,{0,0,255,136});sample("256x256-white-alpha15",128,128,{255,255,255,255});
    clear();quad();std::fill(image.begin(),image.end(),0xf00f);upload(large,image);quad(0xffffffff,.25f,1,200);
    sample("pending-draw-survives-4444-update",32,32,{255,0,0,255});sample("full-update-owned-data",216,32,{0,0,255,255});
    // Unaligned addresses/ranges/rows do not replace the valid image. Aligned
    // overlap is legal TMU replacement and has its own native-reset fixture.
    glide("_grTexDownloadMipMapLevelPartial@40",{0,start+1,1,1,0,12,3,data,0,1});NFS2_ASSERT(!cpu.eax);
    glide("_grTexDownloadMipMapLevelPartial@40",{0,0xfffffff0,8,8,0,12,3,data,0,255});NFS2_ASSERT(!cpu.eax);
    glide("_grTexDownloadMipMapLevelPartial@40",{0,start,8,8,0,12,3,data,1,255});NFS2_ASSERT(!cpu.eax);
    glide("_grTexDownloadMipMapLevelPartial@40",{0,start,8,8,0,12,3,0xfffffffe,0,255});NFS2_ASSERT(!cpu.eax);
    clear();quad();sample("failed-upload-retains-4444",32,32,{0,0,255,255});
    call(app,cpu,0x1002740,{});const auto tiny=allocate(2);NFS2_ASSERT(app.getMemory<uint32_t>(tiny+20)==start);
    upload(tiny,{0x0123,0xf123,0x0000,0xffff});clear();quad();
    sample("transparent-independent-RGB-retained",32,32,{17,34,51,0});sample("opaque-independent-RGB",128,32,{17,34,51,255});
    for(unsigned alpha=0;alpha<16;++alpha) {
        upload(tiny,std::vector<uint16_t>(4,uint16_t((alpha<<12)|0x123)));clear();quad();
        sample("all-16-alpha-levels",32,32,{17,34,51,int(alpha*17)});
    }
    upload(tiny,std::vector<uint16_t>(4,0x8f00));state(10,2);glide("_grAlphaTestReferenceValue@4",{128});clear(0xff);quad(0xffffffff,.2f);
    call(app,cpu,0x1002780,{0});quad(0xff00ff00,.7f);sample("alpha136-passes-writes-Z",32,32,{255,0,0,136});
    call(app,cpu,0x1002780,{tiny});glide("_grAlphaTestReferenceValue@4",{136});clear(0xff);quad(0xffffffff,.2f);
    call(app,cpu,0x1002780,{0});quad(0xff00ff00,.7f);sample("equal-alpha-discards-no-Z-write",32,32,{0,255,0,255});
    call(app,cpu,0x1002780,{tiny});state(10,0);glide("_grAlphaBlendFunction@16",{1,5,4,0});clear(0xff);quad(0xffffffff,.2f);
    call(app,cpu,0x1002780,{0});quad(0xff00ff00,.7f);sample("alpha8-of15-blend-writes-Z",32,32,{136,0,119,136});
    call(app,cpu,0x1002780,{tiny});clear(0xff);quad(0x80ffffff);sample("four-bit-times-vertex-alpha",32,32,{68,0,187,68});
    upload(tiny,std::vector<uint16_t>(4,0x0f00));clear(0xff);quad(0xffffffff,.2f);
    call(app,cpu,0x1002780,{0});quad(0xff00ff00,.7f);sample("zero-alpha-blend-still-writes-Z",32,32,{0,0,255,0});
    call(app,cpu,0x1002780,{tiny});glide("_grDepthMask@4",{1});clear(0xff);glide("_grDepthMask@4",{0});quad(0xffffffff,.2f);
    call(app,cpu,0x1002780,{0});quad(0xff00ff00,.7f);sample("depth-mask-off-reveals-behind",32,32,{0,255,0,255});
    glide("_grDepthMask@4",{1});glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grDepthBufferMode@4",{0});
    upload(tiny,{0xff00,0x00f0,0xf00f,0x0888});clear();glide("_grTexClampMode@12",{0,0,0});quad(0xffffffff,.25f,2);
    sample("point-wrap",96,32,{255,0,0,255});glide("_grTexClampMode@12",{0,1,1});quad(0xffffffff,.25f,2);sample("point-clamp",96,32,{0,255,0,0});
    glide("_grTexFilterMode@12",{0,1,1});clear();quad();sample("linear-straight-RGB-alpha",80,32,{126,129,0,126},2);
    glide("_grAlphaBlendFunction@16",{1,5,4,0});clear(0xff);quad();sample("linear-alpha-blend-edge",80,32,{62,64,129,126},2);
    glide("_grAlphaBlendFunction@16",{4,0,4,0});state(10,2);glide("_grAlphaTestReferenceValue@4",{128});clear(0xff);quad();sample("linear-alpha-test-discard",80,32,{0,0,255,0});
    glide("_grAlphaTestReferenceValue@4",{124});quad();sample("linear-alpha-test-pass",80,32,{126,129,0,126},2);
    state(10,0);clear();quad(0xffffffff,.25f,2);sample("linear-clamp-outer-edge",128,32,{2,253,2,0},2);
    glide("_grTexClampMode@12",{0,0,0});clear();quad(0xffffffff,.25f,2);sample("linear-wrap-outer-edge",128,32,{6,249,2,4},2);
    state(7,0);glide("_grTexClampMode@12",{0,1,1});
    for(unsigned format:{4u,3u,7u}) {
        call(app,cpu,0x1002740,{});const auto next=allocate(1,format);NFS2_ASSERT(app.getMemory<uint32_t>(next+20)==start);
        upload(next,{uint16_t(format==4?0x001f:format==3?0xfc00:0x80f0)});clear();quad();
        sample("same-address-format-change-tight-one-pixel",32,32,format==4?std::array<int,4>{0,0,255,255}:format==3?std::array<int,4>{255,0,0,255}:std::array<int,4>{0,255,0,136});
        TexInfo wrong=app.getMemory<TexInfo>(next);wrong.format=14;NFS2_ASSERT(!app.pipeline().bind(start,wrong));
    }
    NFS2_ASSERT(app.pipeline().textureCount()==1);call(app,cpu,0x1002740,{});
    std::fprintf(stderr,"DRIVER-ARGB4444-PASS: samples=%u real talloc7/tupdate/settexture/draw/pageflip; RGBA4 storage, hidden RGB and alpha preserved; NOT Windows visual parity\n",samples);return samples;
}
