// Isolated native menu fragments + real translated THRASH + real GPU. No game
// main, menu input or race. Only UI/string/HUD services in the fragments double.
static void driverVideoModeProbe(DriverApp& app,x86::CPU& cpu){
    using namespace driver_glide3;
    using video_fixture::Methods;
    auto u=[&](uint32_t a){return uint32_t(app.getMemory<uint32_t>(a));};
    auto put=[&](uint32_t a,uint32_t v){app.getMemory<uint32_t>(a)=v;};
    auto fragment=[&](win32::MethodPtr method){const auto sp=cpu.esp;cpu.esp-=4;method(&app,cpu);NFS2_ASSERT(!cpu.terminate && cpu.esp==sp);};
    call(app,cpu,0x1001bb0,{});const uint32_t about=cpu.eax;
    std::printf("[video-native-about] info=0x%x count=%u table=0x%x (native count includes unused index0)\n",about,about?u(about+0x3c):0,about?u(about+0x40):0);
    constexpr unsigned modeCount=sizeof(Modes)/sizeof(Modes[0]);
    NFS2_ASSERT(about && u(about+0x3c)==modeCount+1);
    const uint32_t table=u(about+0x40),menu=0x442000;
    put(0x7a3a5c,about);put(0x604ee0,5);
    app.getMemory<uint16_t>(menu+0x18)=0;app.getMemory<uint16_t>(menu+0x1a)=0;
    app.registerMethod(0x448210,{"isolated native menu row insertion",&Methods::sub_448210});
    video_fixture::adapted=true;video_fixture::cancel=false;
    fragment(&Methods::sub_448320);NFS2_ASSERT(u(0xa18260)==modeCount);
    unsigned hdIndex=~0u,fullIndex=~0u,qhdIndex=~0u,uhdIndex=~0u,lowIndex=~0u;
    for(unsigned i=0;i<modeCount;++i){
        const auto row=0xa18330+i*0x114,id=u(row),w=u(row+4),h=u(row+8);
        NFS2_ASSERT(id>=1 && id<=modeCount && u(table+id*40)==w && u(table+id*40+4)==h);
        if(w==1280 && h==720)hdIndex=i;
        if(w==1920 && h==1080)fullIndex=i;
        if(w==2560 && h==1440)qhdIndex=i;
        if(w==3840 && h==2160)uhdIndex=i;
        if(w==640 && h==480)lowIndex=i;
        for(unsigned repeat=0;repeat<2;++repeat){
            put(0xa1825c,i);cpu.eax=menu;fragment(&Methods::sub_4484bc);
            fragment(&Methods::sub_448394);NFS2_ASSERT(u(0xa1825c)==i && u(0x6fd1e4)==w && u(0x6fd1e8)==h);
            fragment(&Methods::sub_448374);NFS2_ASSERT(cpu.eax==id);
        }
        std::printf("[video-menu-roundtrip] nativeId=%u %ux%u Done/reopen/native-getter twice PASS; UI services doubled, real DLL table\n",id,w,h);
    }
    NFS2_ASSERT(hdIndex!=~0u && fullIndex!=~0u && qhdIndex!=~0u && uhdIndex!=~0u && lowIndex!=~0u);
    put(0xa1825c,lowIndex);cpu.eax=menu;fragment(&Methods::sub_4484bc);
    const auto confirmed=u(0x6fbc18);
    for(unsigned i=0;i<16;++i)put(0x6627b0+4*i,u(0x6fbc10+4*i));
    for(unsigned index:{hdIndex,fullIndex,qhdIndex,uhdIndex}){
        put(0xa1825c,index);video_fixture::cancel=true;cpu.eax=menu;fragment(&Methods::sub_4484bc);
        NFS2_ASSERT(u(0x6fbc18)==confirmed && u(0x6fd1e4)==640 && !app.graphics->token());
        fragment(&Methods::sub_448394);NFS2_ASSERT(u(0xa1825c)==lowIndex);
    }
    video_fixture::cancel=false;
    std::puts("[video-menu-cancel] changed pending720/1080/1440/2160, native cancellation restores confirmed640; no context opened PASS");

    auto* lib=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(lib);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*lib)[name].first,args);};
    win32::MemMap storage(4096);const auto data=storage.getBlockStart(),v=data+256,info=data+512;
    glide("_grGet@12",{0x0c,4,info});NFS2_ASSERT(cpu.eax==4 && u(info)==FramebufferBudgetBytes);
    call(app,cpu,0x1002ab0,{25,0x2001d});NFS2_ASSERT(cpu.eax==1);
    uint32_t priorToken=0;
    for(unsigned index:{lowIndex,hdIndex,fullIndex,qhdIndex,uhdIndex,hdIndex,lowIndex}){
        put(0xa1825c,index);cpu.eax=menu;fragment(&Methods::sub_4484bc);fragment(&Methods::sub_448394);
        fragment(&Methods::sub_448374);const auto id=cpu.eax;
        const uint32_t w=u(0x6fd1e4),h=u(0x6fd1e8);
        call(app,cpu,0x1002400,{id,2,1});NFS2_ASSERT(cpu.eax==1);
        const auto token=app.graphics->token();NFS2_ASSERT(token && token!=priorToken);priorToken=token;
        NFS2_ASSERT(app.graphics->width()==int(w) && app.graphics->height()==int(h));
        call(app,cpu,0x1002ab0,{4,1});call(app,cpu,0x1002ab0,{7,0});call(app,cpu,0x1002ab0,{2,0});
        glide("_grAlphaBlendFunction@16",{4,0,4,0});glide("_grDepthBufferFunction@4",{1});glide("_grFogMode@4",{0});
        glide("_grBufferClear@12",{0,0,65535});
        auto quad=[&](uint32_t color,float z){
            const std::array<DriverVertex,4> q{{{0,0,z,1,color,0,0,0},{float(w),0,z,1,color,0,1,0},
                {float(w),float(h),z,1,color,0,1,1},{0,float(h),z,1,color,0,0,1}}};
            std::memcpy(&app.getMemory<char>(v),q.data(),sizeof(q));call(app,cpu,0x1003480,{v,v+32,v+64,v+96});
        };
        const std::array<uint16_t,4> colors{{0xf800,0x07e0,0x001f,0xffff}};
        std::memcpy(&app.getMemory<char>(data),colors.data(),8);
        call(app,cpu,0x10024e0,{2,2,4,0,0});const auto texture=cpu.eax;NFS2_ASSERT(texture);
        call(app,cpu,0x10026e0,{texture,data,0});NFS2_ASSERT(cpu.eax==texture);call(app,cpu,0x1002780,{texture});
        quad(0xffffffff,.25f);
        auto pixel=[&](unsigned buffer,int x,int y,std::array<uint8_t,4> expected){NFS2_ASSERT(app.graphics->pixel(buffer,x,y)==expected && glGetError()==GL_NO_ERROR);};
        pixel(1,0,0,{255,0,0,255});pixel(1,w-1,0,{0,255,0,255});pixel(1,0,h-1,{0,0,255,255});pixel(1,w-1,h-1,{255,255,255,255});
        call(app,cpu,0x1002780,{0});quad(0xff00ff00,.75f);pixel(1,0,0,{255,0,0,255});
        // Same native subrectangle/scissor contract as rear-view passes; the
        // viewport and full target remain at the requested internal dimensions.
        call(app,cpu,0x10029d0,{w/3,2,2*w/3,h/6});quad(0xff00ffff,.1f);
        pixel(1,w/2,h/12,{0,255,255,255});pixel(1,0,0,{255,0,0,255});
        GLint viewport[4]{};glGetIntegerv(GL_VIEWPORT,viewport);NFS2_ASSERT(viewport[2]==int(w) && viewport[3]==int(h));
        GLint depth=0,depthWidth=0,depthHeight=0;
        glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&depth);
        glBindRenderbuffer(GL_RENDERBUFFER,GLuint(depth));
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&depthWidth);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,&depthHeight);
        NFS2_ASSERT(depthWidth==int(w) && depthHeight==int(h) && glGetError()==GL_NO_ERROR);
        call(app,cpu,0x10029d0,{0,0,w,h});call(app,cpu,0x1002890,{});
        pixel(0,0,0,{255,0,0,255});NFS2_ASSERT((app.graphics->presentedPixel(w-1,h-1)==std::array<uint8_t,4>{255,255,255,255}));

        if(w>=1280){
            // Real guest-pool exhaustion: LFB output must remain untouched and
            // the live GPU mode/token must survive a failed staging reservation.
            std::vector<std::unique_ptr<win32::MemMap>> filled;
            for(uint32_t bytes:{1048576u,4096u})while(auto* memory=win32::MemMap::tryAllocate(bytes))filled.emplace_back(memory);
            put(info,20);put(info+4,0xfeed1234);glide("_grLfbLock@24",{0,0,255,0,0,info});
            NFS2_ASSERT(!cpu.eax && u(info+4)==0xfeed1234 && app.graphics->token()==token);filled.clear();
            std::puts("[video-lfb-reservation-failure] real guest pool exhausted; FALSE, output/token retained; mappings released PASS");
        }
        call(app,cpu,0x1002830,{1});call(app,cpu,0x1003270,{});const auto descriptor=cpu.eax;NFS2_ASSERT(descriptor);
        const auto pointer=u(descriptor),pitch=u(descriptor+4);
        NFS2_ASSERT(pitch==w*2 && u(descriptor+8)==4 && u(descriptor+12)==w && u(descriptor+16)==h);
        NFS2_ASSERT(win32::MemMap::containsRange(pointer,pitch*h) && !win32::MemMap::containsRange(pointer,pitch*h+4096));
        glide("_grSstWinClose@4",{token});NFS2_ASSERT(!cpu.eax && app.graphics->token()==token && win32::MemMap::containsRange(pointer,pitch*h));
        app.getMemory<uint16_t>(pointer)=0x07e0;app.getMemory<uint16_t>(pointer+pitch*(h-1)+2*(w-1))=0x001f;
        call(app,cpu,0x1003350,{descriptor});NFS2_ASSERT(cpu.eax && !win32::MemMap::containsRange(pointer,2));
        pixel(0,0,0,{0,255,0,255});pixel(0,w-1,h-1,{0,0,255,255});
        NFS2_ASSERT((app.graphics->presentedPixel(w-1,h-1)==std::array<uint8_t,4>{0,0,255,255}));
        // A read-only lock never publishes edits.
        put(info,20);glide("_grLfbLock@24",{0,0,255,0,0,info});NFS2_ASSERT(cpu.eax);
        const auto read=u(info+4);app.getMemory<uint16_t>(read)=0xf800;glide("_grLfbUnlock@8",{0,0});NFS2_ASSERT(cpu.eax && !win32::MemMap::containsRange(read,2));pixel(0,0,0,{0,255,0,255});
        call(app,cpu,0x1002830,{1});quad(0xffff00ff,.75f);pixel(0,0,0,{0,255,0,255}); // LFB did not erase near Z
        call(app,cpu,0x1002830,{2});
        std::printf("[video-mode-gpu] %ux%u nativeId=%u token=0x%x RGB565-texture/depth/subrect/full-target/LFB-edge-pitch-lifetime/presentation PASS\n",w,h,id,token);
    }
    // The real driver closes its former mode before opening the new one. A
    // failed candidate must stay explicitly closed, without resizing/fallback.
    app.graphics->failNextOpenForTest();const auto oldWidth=app.graphics->width(),oldHeight=app.graphics->height();
    const auto hdId=u(0xa18330+fullIndex*0x114);
    call(app,cpu,0x1002400,{hdId,2,1});NFS2_ASSERT(!cpu.eax && !app.graphics->token() && !app.graphics->width());
    int bw=0,bh=0;NFS2_ASSERT(emscripten_webgl_get_drawing_buffer_size(app.graphics->diagnosticContext(),&bw,&bh)==EMSCRIPTEN_RESULT_SUCCESS && bw==oldWidth && bh==oldHeight);
    call(app,cpu,0x1002400,{u(0xa18330+lowIndex*0x114),2,1});NFS2_ASSERT(cpu.eax==1 && app.graphics->width()==640);
    call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token() && !app.graphics->width() && !app.textures.allocations());
    std::puts("DRIVER-VIDEO-MODES-PASS: real THRASH table + native menu fragments Done/reopen/cancel; real THRASH640->720->1080->1440->2160->720->640 GPU/LFB/depth/presentation; allocation rollback and cleanup; no game or native-input validation");
}
