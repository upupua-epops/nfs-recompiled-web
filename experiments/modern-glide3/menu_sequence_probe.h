static void driverMenuSequenceProbe(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    normalModeOpen(app,cpu);
    const auto* gl=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(gl);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*gl)[name].first,args);};
    glide("_grDepthBufferMode@4",{0});glide("_grDepthMask@4",{1});glide("_grAlphaBlendFunction@16",{1,5,4,0});glide("_grFogMode@4",{0});
    call(app,cpu,0x1002830,{2});NFS2_ASSERT(app.drawState.renderBuffer==1);
    win32::MemMap memory(4096);const auto data=memory.getBlockStart(),v=data+256,info=data+1024;
    call(app,cpu,0x10024e0,{2,2,7,0,0});const auto texture=cpu.eax;NFS2_ASSERT(texture);
    const uint16_t image[]={0xff00,0xff00,0xff00,0xff00};std::memcpy(&app.getMemory<char>(data),image,8);
    call(app,cpu,0x10026e0,{texture,data,0});call(app,cpu,0x1002780,{texture});
    const uint32_t background=app.getMemory<uint32_t>(0x100fcac);
    const std::array<int,4> bg{int((background>>16)&255),int((background>>8)&255),int(background&255),0};
    auto quad=[&](float x){
        const DriverVertex a{x,16,.25f,1,0x80ffffff,0,0,0},b{x+128,16,.25f,1,0x80ffffff,0,1,0},c{x,144,.25f,1,0x80ffffff,0,0,1},d{x+128,144,.25f,1,0x80ffffff,0,1,1};
        for(auto triangle:{std::array<DriverVertex,3>{a,b,c},std::array<DriverVertex,3>{c,b,d}}){std::memcpy(&app.getMemory<char>(v),triangle.data(),sizeof(triangle));call(app,cpu,0x10037a0,{v,v+32,v+64});}
    };
    auto sample=[&](int x,std::array<int,4> expected){const auto p=app.graphics->pixel(0,x,32);for(unsigned i=0;i<4;++i)NFS2_ASSERT(std::abs(int(p[i])-expected[i])<=1);};
    for(unsigned frame=0;frame<3;++frame){
        // Controlled hostile GL leftovers; no fabricated guest state. The
        // native window clear must apply the requested target/masks/scissor.
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);glDepthMask(GL_FALSE);glEnable(GL_SCISSOR_TEST);glScissor(0,0,1,1);glBindFramebuffer(GL_FRAMEBUFFER,0);
        call(app,cpu,0x1002860,{});quad(16+184*frame);call(app,cpu,0x1002890,{});
        auto blended=bg;blended[0]=int(std::round(128+bg[0]*127.f/255));blended[1]=int(std::round(bg[1]*127.f/255));blended[2]=int(std::round(bg[2]*127.f/255));blended[3]=128;
        sample(32+184*frame,blended);
        if(frame>0)sample(32,bg);if(frame>1)sample(216,bg);
        if(frame==0){
            app.getMemory<LfbInfo>(info)={20,0,0,0,0};glide("_grLfbLock@24",{1,0,0,0,0,info});NFS2_ASSERT(cpu.eax);
            const LfbInfo target=app.getMemory<LfbInfo>(info);app.getMemory<uint16_t>(target.pointer)=0x1f;
            glide("_grLfbUnlock@8",{1,0});NFS2_ASSERT(cpu.eax);
        }
    }
    NFS2_ASSERT(glGetError()==GL_NO_ERROR);
    std::puts("DRIVER-MENU-SEQUENCE-PASS: three actual THRASH window/clear/textured-alpha/swap frames, back reuse, hostile masks/scissor/FBO and front LFB interlude; old sprite regions cleared, no invented full-screen clear");
    call(app,cpu,0x1002090,{});
}
