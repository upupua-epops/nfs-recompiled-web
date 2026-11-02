extern "C" int nfs_web_set_fog_level(unsigned);
// Standalone synthetic tests; never game entry or user preferences.
static unsigned driverFogProbe(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*library)[name].first,args);};
    auto state=[&](uint32_t key,uint32_t value){call(app,cpu,0x1002ab0,{key,value});};
    win32::MemMap memory(4096);const auto data=memory.getBlockStart(),vertices=data+256;
    std::array<uint8_t,64> table;for(unsigned i=0;i<64;++i)table[i]=uint8_t(4*i);
    unsigned samples=0;
    auto sample=[&](const char* tag,int x,int y,std::array<int,4> expected) {
        const auto actual=app.graphics->pixel(1,x,y);bool passed=glGetError()==GL_NO_ERROR;
        for(unsigned i=0;i<4;++i)passed=passed && std::abs(int(actual[i])-expected[i])<=2;
        std::fprintf(stderr,"[fog-gpu-sample] %s expected=%d,%d,%d,%d actual=%u,%u,%u,%u pass=%u\n",tag,expected[0],expected[1],expected[2],expected[3],actual[0],actual[1],actual[2],actual[3],unsigned(passed));
        NFS2_ASSERT(passed);++samples;
    };
    auto expected=[&](float q,std::array<int,4> color) {
        // Independent node search (does not invoke the shared lookup expression).
        auto node=[](int i){return float(8-(i&3))/std::ldexp(1.f,3+(i>>2));};
        float f=table[63]/255.f;
        if(q>=1)f=table[0]/255.f;
        else for(int i=0;i<63;++i)if(q>=node(i+1)) {const float a=(node(i)-q)/(node(i)-node(i+1));f=(table[i]*(1-a)+table[i+1]*a)/255;break;}
        const int fogRGB[]={32,64,128};for(int i=0;i<3;++i)color[i]=int(std::round(color[i]*(1-f)+fogRGB[i]*f));return color;
    };
    auto clear=[&](){glide("_grBufferClear@12",{0,0,65535});};
    // Direct backend test is labeled separately from translated DLL acceptance.
    const auto previous=app.drawState;auto direct=previous;
    for(const auto& p:std::vector<std::pair<const char*,std::vector<uint32_t>>>{{"grDepthBufferMode",{1}},{"grDepthMask",{1}},{"grDepthBufferFunction",{1}},{"grColorCombine",{1,0,0,2,0}},{"grAlphaCombine",{1,0,0,2,0}},{"grAlphaBlendFunction",{4,0,4,0}},{"grAlphaTestFunction",{7}},{"grCullMode",{0}},{"grFogMode",{2}},{"grFogColorValue",{0x00204080}}})NFS2_ASSERT(direct.set(p.first,p.second));
    NFS2_ASSERT(app.pipeline().clearBuffer(direct,0,0,65535));
    const std::array<GPUVertex,3> tri{{{400,16,16384,.001f,1,0,0,.5f,0,0},{560,16,16384,.002f,1,0,0,.5f,0,0},{400,176,16384,.00025f,1,0,0,.5f,0,0}}};
    direct.fogData.tableLoaded=false;
    NFS2_ASSERT(app.pipeline().draw(direct,tri));sample("direct-no-table-no-invented-fog",440,64,{255,0,0,128});
    NFS2_ASSERT(app.pipeline().clearBuffer(direct,0,0,65535));direct.fogData.upload(table.data());
    NFS2_ASSERT(app.pipeline().draw(direct,tri));
    const float b=40.5f/160,c=48.5f/160,a=1-b-c,q=a*.001f+b*.002f+c*.00025f;
    sample("direct-screen-linear-Q-not-perspective-Q",440,64,expected(q,{255,0,0,128}));
    // Deliberately mutate the table after submission and before reading again.
    direct.fogData.table.fill(255);direct.set("grFogColorValue",{0xff00ff00});
    sample("direct-pending-draw-owned-table-color",440,64,expected(q,{255,0,0,128}));
    app.drawState=previous;
    // All following state/table/upload/draw/presentation calls traverse THRASH.
    state(4,1);state(2,0);state(7,0);state(10,0);
    glide("_grDepthMask@4",{1});glide("_grAlphaBlendFunction@16",{4,0,4,0});
    glide("_grGet@12",{4,4,data});NFS2_ASSERT(cpu.eax==4 && app.getMemory<uint32_t>(data)==64);
    app.getMemory<uint32_t>(data)=0x12345678;
    glide("_grGet@12",{4,8,data});NFS2_ASSERT(!cpu.eax && app.getMemory<uint32_t>(data)==0x12345678);
    glide("_grGet@12",{4,4,0xfffffffe});NFS2_ASSERT(!cpu.eax);
    auto tableUpload=[&](){std::memcpy(&app.getMemory<char>(data),table.data(),64);state(105,data);NFS2_ASSERT(cpu.eax==1);std::memset(&app.getMemory<char>(data),0,64);};
    state(15,0x00204080);NFS2_ASSERT(cpu.eax==1);tableUpload();state(21,1);NFS2_ASSERT(cpu.eax==1);
    auto triangle=[&](float qValue,uint32_t color=0x80ff0000,float z=.25f,float x=16) {
        const DriverVertex a{x,16,z,qValue,color,0,0,0},b{x+128,16,z,qValue,color,0,1,0},c{x,144,z,qValue,color,0,0,1};
        const std::array<DriverVertex,3> input{a,b,c};std::memcpy(&app.getMemory<char>(vertices),input.data(),sizeof(input));
        call(app,cpu,0x10037a0,{vertices,vertices+32,vertices+64});
    };
    call(app,cpu,0x1002780,{0});clear();triangle(.001f);
    sample("DLL-table-interpolation-alpha-independent-of-fog-alpha",32,32,expected(.001f,{255,0,0,128}));
    triangle(1.f,0xffff0000,.2f,200);sample("DLL-near-endpoint",216,32,{255,0,0,255});
    triangle(1e-8f,0xffff0000,.2f,400);sample("DLL-far-endpoint",416,32,expected(1e-8f,{255,0,0,255}));
    const auto rampExpected=expected(.001f,{255,0,0,128});
    table.fill(128);tableUpload();state(15,0xff204080); // fog alpha changed, RGB fixed
    sample("DLL-table-update-does-not-retroactively-change-draw",32,32,rampExpected);
    clear();triangle(.001f);sample("DLL-new-table-next-draw-alpha-preserved",32,32,expected(.001f,{255,0,0,128}));
    state(21,0);clear();triangle(.001f);sample("DLL-off-retained-table",32,32,{255,0,0,128});
    state(21,1);clear();triangle(.001f);sample("DLL-on-again-no-accumulation",32,32,expected(.001f,{255,0,0,128}));
    // Native density path generates the actual table using x87, not probe math.
    state(14,1000);NFS2_ASSERT(cpu.eax==0 && app.drawState.fogData.mode==2);
    for(unsigned i=0;i<64;++i) {
        const double w=std::ldexp(1.,3+(i>>2))/double(8-(i&3));
        const double last=std::ldexp(1.,18)/5;
        const int byte=int(std::round(255*(1-std::exp(-w/1000))/(1-std::exp(-last/1000))));
        NFS2_ASSERT(std::abs(int(app.drawState.fogData.table[i])-byte)<=1);
    }
    table=app.drawState.fogData.table;clear();triangle(.001f);sample("DLL-generated-exp-table",32,32,expected(.001f,{255,0,0,128}));
    // Known ARGB1555 texture with alpha1, tint alpha128; then alpha0 test.
    call(app,cpu,0x10024e0,{2,2,3,0,0});const auto descriptor=cpu.eax;NFS2_ASSERT(descriptor);
    for(unsigned i=0;i<4;++i)app.getMemory<uint16_t>(data+2*i)=0xfc00;
    call(app,cpu,0x10026e0,{descriptor,data,0});NFS2_ASSERT(cpu.eax==descriptor);
    call(app,cpu,0x1002780,{descriptor});clear();triangle(.001f,0x80ffffff);
    sample("DLL-texture-combine-then-fog-alpha-preserved",32,32,expected(.001f,{255,0,0,128}));
    triangle(.001f,0xff00ff00,.75f);sample("DLL-fog-does-not-change-depth-occlusion",32,32,expected(.001f,{255,0,0,128}));
    glide("_grAlphaBlendFunction@16",{1,5,4,0});clear();triangle(.001f,0x80ffffff);
    auto blended=expected(.001f,{255,0,0,128});for(unsigned i=0;i<3;++i)blended[i]=int(std::round(blended[i]*128.f/255));
    sample("DLL-fog-before-framebuffer-blend",32,32,blended);
    glide("_grAlphaBlendFunction@16",{4,0,4,0});state(10,2);
    for(unsigned i=0;i<4;++i)app.getMemory<uint16_t>(data+2*i)=0x7c00;
    call(app,cpu,0x10026e0,{descriptor,data,0});clear();triangle(.001f,0xffffffff);
    sample("DLL-fog-does-not-revive-alpha-test-discard",32,32,{0,0,0,0});
    // Five confirmed port preferences, always transforming the independently
    // interpolated raw table opacity, never transforming/re-uploading the table.
    state(10,0);
    for(unsigned i=0;i<4;++i)app.getMemory<uint16_t>(data+2*i)=0xfc00;
    call(app,cpu,0x10026e0,{descriptor,data,0});NFS2_ASSERT(cpu.eax==descriptor);
    auto rawFactor=[&](float q) {
        auto node=[](int i){return float(8-(i&3))/std::ldexp(1.f,3+(i>>2));};
        if(q>=node(0))return table[0]/255.;if(q<=node(63))return table[63]/255.;
        for(int i=0;i<63;++i)if(q>=node(i+1)) {
            const double t=(node(i)-double(q))/(node(i)-node(i+1));
            return (table[i]*(1-t)+table[i+1]*t)/255.;
        }
        std::abort();
    };
    auto enhanced=[&](float q,unsigned level) {
        const double raw=rawFactor(q);const int powers[]={0,1,2,3,5};
        const double f=level==0?0:level==1?raw:1-std::pow(1-raw,powers[level]);
        std::array<int,4> color{255,0,0,128};const int fogRGB[]={32,64,128};
        for(unsigned i=0;i<3;++i)color[i]=int(std::round(color[i]*(1-f)+fogRGB[i]*f));
        return color;
    };
    unsigned levelSamples=0;
    for(unsigned variant=0;variant<2;++variant) {
        for(unsigned i=0;i<64;++i)table[i]=variant?uint8_t((i*37)%256):uint8_t(4*i);
        tableUpload();state(21,1);state(15,0x00204080);
        std::vector<uint8_t> originalImage;
        for(unsigned level:{1u,2u,3u,4u,0u,4u,1u}) {
            NFS2_ASSERT(nfs_web_set_fog_level(level)==1);clear();
            // Variable Q: tests gl_FragCoord.w rather than a smooth Q varying.
            const std::array<DriverVertex,3> input{{{16,16,.25f,.001f,0x80ffffff,0,0,0},
                {144,16,.25f,.002f,0x80ffffff,0,1,0},{16,144,.25f,.00025f,0x80ffffff,0,0,1}}};
            std::memcpy(&app.getMemory<char>(vertices),input.data(),sizeof(input));
            call(app,cpu,0x10037a0,{vertices,vertices+32,vertices+64});
            const float w=16.5f/128,qv=(1-2*w)*.001f+w*.002f+w*.00025f;
            sample(win32::fogLevelName(win32::FogLevel(level)),32,32,enhanced(qv,level));++levelSamples;
            if(level==1) {
                std::vector<uint8_t> image;NFS2_ASSERT(app.graphics->readSurface(1,image));
                if(originalImage.empty())originalImage=image;
                else {NFS2_ASSERT(image==originalImage);std::fprintf(stderr,"[fog-original-RGBA] tableVariant=%u bytes=%zu exact=1 afterFiveLevelCycle=1\n",variant,image.size());}
            }
            // Density must not enable a pass that the driver turns off.
            state(21,0);clear();triangle(.001f,0x80ffffff);
            sample("DLL-five-levels-native-Off-alpha-preserved",32,32,{255,0,0,128});++levelSamples;
            state(21,1);
        }
    }
    // Constant raw tables prove the table endpoints and interior, while
    // independently checking the unchanged five levels through real THRASH.
    for(unsigned byte:{0u,128u,255u}) {
        table.fill(uint8_t(byte));tableUpload();state(21,1);
        for(unsigned level=0;level<5;++level) {
            NFS2_ASSERT(nfs_web_set_fog_level(level)==1);clear();triangle(.001f,0x80ffffff);
            const char* tag="DLL-five-levels-constant-table";
            sample(tag,32,32,enhanced(.001f,level));++levelSamples;
        }
        state(21,0);clear();triangle(.001f,0x80ffffff);
        sample("DLL-Extreme-native-Off",32,32,{255,0,0,128});++levelSamples;
    }
    // One uninterrupted lease, different levels, no intervening clear/readback:
    // queued draws must retain their own level, even without native revision changes.
    table.fill(64);tableUpload();state(21,1);clear();
    app.pipeline().beginSerializedLease();
    for(unsigned level=0;level<5;++level) {
        NFS2_ASSERT(nfs_web_set_fog_level(level)==1);
        triangle(.001f,0x80ffffff,.25f,8+100*level);
    }
    app.pipeline().endSerializedLease();
    for(unsigned level=0;level<5;++level) {
        sample("DLL-queued-level-transition-owned",24+100*level,32,enhanced(.001f,level));++levelSamples;
    }
    // No table means no invented fog, even for the densest custom preference.
    auto missing=app.drawState;missing.fogData.tableLoaded=false;
    NFS2_ASSERT(app.pipeline().clearBuffer(missing,0,0,65535));
    const std::array<GPUVertex,3> flat{{{16,16,16384,.001f,1,0,0,.5f,0,0},{144,16,16384,.001f,1,0,0,.5f,0,0},{16,144,16384,.001f,1,0,0,.5f,0,0}}};
    // Use untextured combination for this separately labeled direct backend test.
    NFS2_ASSERT(missing.set("grColorCombine",{1,0,0,2,0}) && missing.set("grAlphaCombine",{1,0,0,2,0}));
    NFS2_ASSERT(app.pipeline().draw(missing,flat));sample("direct-Extreme-missing-table",32,32,{255,0,0,128});++levelSamples;
    NFS2_ASSERT(nfs_web_set_fog_level(1)==1);
    std::fprintf(stderr,"DRIVER-FOG-LEVELS-PASS: samples=%u five levels, two tables, variable Q, alpha, native Off, pending batches, no accumulation; preference reset to Original\n",levelSamples);
    state(10,0);state(21,0);call(app,cpu,0x1002780,{0});clear();triangle(.001f,0xffff0000);
    call(app,cpu,0x1002890,{});const auto front=app.graphics->pixel(0,32,32);NFS2_ASSERT(front[0]==255 && front[1]==0 && front[2]==0);call(app,cpu,0x1002890,{});
    call(app,cpu,0x1002740,{});
    std::fprintf(stderr,"DRIVER-FOG-PASS: samples=%u direct backend and real THRASH state105/14/15/21, talloc/tupdate/settexture/triangle/pageflip; GPU values, not Windows visual parity\n",samples);
    return samples;
}
