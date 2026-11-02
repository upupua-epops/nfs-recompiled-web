// Every line here calls translated THRASH_drawline, including its native
// Z*65536/ST*Q*256 conversion. No replacement of the native line export.
static unsigned driverLineProbe(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*library)[name].first,args);};
    auto state=[&](uint32_t key,uint32_t value){call(app,cpu,0x1002ab0,{key,value});NFS2_ASSERT(cpu.eax==1);};
    win32::MemMap memory(4096);const auto data=memory.getBlockStart(),v=data+256;
    auto clear=[&](uint32_t color=0){glide("_grDepthMask@4",{1});glide("_grBufferClear@12",{color,0,65535});};
    auto line=[&](DriverVertex a,DriverVertex b){
        std::memcpy(&app.getMemory<char>(v),&a,32);std::memcpy(&app.getMemory<char>(v+32),&b,32);
        call(app,cpu,0x1003f20,{v,v+32});NFS2_ASSERT(!cpu.terminate);
    };
    auto horizontal=[&](uint32_t color,float z=.25f,float q=1){line({16,32.5f,z,q,color,0,0,0},{144,32.5f,z,q,color,0,1,0});};
    unsigned samples=0;
    auto sample=[&](const char* name,int x,int y,std::array<int,4> expected,int tolerance=1){
        call(app,cpu,0x1002890,{});const auto pixel=app.graphics->pixel(0,x,y),canvas=app.graphics->presentedPixel(x,y);bool ok=glGetError()==GL_NO_ERROR;
        for(unsigned i=0;i<4;++i)ok=ok && std::abs(int(pixel[i])-expected[i])<=tolerance;
        for(unsigned i=0;i<3;++i)ok=ok && std::abs(int(canvas[i])-expected[i])<=tolerance;
        ok=ok && canvas[3]==255;
        std::fprintf(stderr,"[line-gpu-sample] %s expected=%d,%d,%d,%d GPU=%u,%u,%u,%u pass=%u\n",name,expected[0],expected[1],expected[2],expected[3],pixel[0],pixel[1],pixel[2],pixel[3],unsigned(ok));NFS2_ASSERT(ok);++samples;call(app,cpu,0x1002890,{});
    };
    state(4,1);state(2,0);state(7,0);state(10,0);state(21,0);call(app,cpu,0x1002780,{0});
    glide("_grDepthMask@4",{1});glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grCullMode@4",{2});
    clear();horizontal(0xffff0000);sample("horizontal-one-pixel",64,32,{255,0,0,255});sample("horizontal-no-row-above",64,31,{0,0,0,0});sample("horizontal-no-row-below",64,33,{0,0,0,0});sample("right-end-excluded",144,32,{0,0,0,0});sample("left-end-included",16,32,{255,0,0,255});
    clear();line({32.5f,144,.25f,1,0xff00ff00,0,0,0},{32.5f,16,.25f,1,0xff00ff00,0,0,0});sample("vertical-reversed-independent-of-cull",32,64,{0,255,0,255});sample("vertical-neighbor-empty",33,64,{0,0,0,0});
    clear();line({16.5f,16.5f,.25f,1,0xff0000ff,0,0,0},{144.5f,144.5f,.25f,1,0xff0000ff,0,0,0});sample("diagonal-major-axis-strip",80,80,{0,0,255,255});
    clear();line({16,32.5f,.25f,1,0xffff0000,0,0,0},{144,32.5f,.25f,.25f,0xff0000ff,0,0,0});sample("screen-affine-color-variable-Q",80,32,{126,0,129,255},2);
    clear();horizontal(0xffff0000,.2f);horizontal(0xff00ff00,.7f);sample("Z-less-occludes",64,32,{255,0,0,255});
    state(10,2);glide("_grAlphaTestReferenceValue@4",{128});clear(0xff);horizontal(0x40ff0000,.2f);horizontal(0xff00ff00,.7f);sample("alpha-discard-does-not-write-Z",64,32,{0,255,0,255});
    state(10,0);glide("_grAlphaBlendFunction@16",{1,5,4,0});clear(0xff);horizontal(0x80ff0000);sample("alpha-blend-not-alpha-test",64,32,{128,0,127,128});
    glide("_grAlphaBlendFunction@16",{4,0,4,0});clear();glide("_grClipWindow@16",{32,0,64,480});horizontal(0xffff0000);sample("scissor-inside",40,32,{255,0,0,255});sample("scissor-left",20,32,{0,0,0,0});sample("scissor-right",70,32,{0,0,0,0});glide("_grClipWindow@16",{0,0,640,480});
    clear();line({32,32,.25f,1,0xffffffff,0,0,0},{32,32,.25f,1,0xffffffff,0,0,0});sample("zero-length-Glide-no-coverage",32,32,{0,0,0,0});
    // Actual allocate/update/source chain, ARGB4444 nearest texture plus color.
    call(app,cpu,0x10024e0,{2,2,7,0,0});const auto texture=cpu.eax;NFS2_ASSERT(texture);
    const uint16_t pixels[]={0xff00,0xf00f,0xff00,0xf00f};std::memcpy(&app.getMemory<char>(data),pixels,8);
    call(app,cpu,0x10026e0,{texture,data,0});NFS2_ASSERT(cpu.eax==texture);call(app,cpu,0x1002780,{texture});NFS2_ASSERT(cpu.eax);
    clear();horizontal(0xff808080);sample("THRASH-texture-left-color-modulate",32,32,{128,0,0,255});sample("THRASH-texture-right",128,32,{0,0,128,255});
    // Restore line-specific W depth and then Z; retain triangle scale unchanged.
    call(app,cpu,0x1002780,{0});glide("_grDepthBufferMode@4",{2});clear();horizontal(0xffff0000,.25f,.8f);horizontal(0xff00ff00,.25f,.2f);sample("W-line-near-Q-occludes",64,32,{255,0,0,255});
    glide("_grDepthBufferMode@4",{1});glide("_grCullMode@4",{0});call(app,cpu,0x1002740,{});
    std::fprintf(stderr,"DRIVER-LINE-PASS: samples=%u real THRASH_drawline to GPU and pageflip; non-AA Glide strip; NOT Windows pixel parity\n",samples);return samples;
}
