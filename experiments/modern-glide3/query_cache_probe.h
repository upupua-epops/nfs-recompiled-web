// Separate technical fixture; all renderer draws and swaps cross THRASH.
static void driverQueryCacheProbe(DriverApp& app,x86::CPU& cpu,bool injectFault=false) {
    using namespace driver_glide3;
    if(injectFault)diagnostics::primitiveChecks=false;
    const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*library)[name].first,args);};
    win32::MemMap memory(4096);const auto v=memory.getBlockStart();
    const std::array<DriverVertex,3> tri{{{16,16,.25f,1,0xffff0000,0,0,0},{144,16,.25f,1,0xffff0000,0,1,0},{16,144,.25f,1,0xffff0000,0,0,1}}};
    std::memcpy(&app.getMemory<char>(v),tri.data(),sizeof(tri));
    for(unsigned context=0;context<2;++context) {
        if(context){call(app,cpu,0x1001eb0,{});NFS2_ASSERT(cpu.eax);}
        normalModeOpen(app,cpu);
        glide("_grDepthBufferMode@4",{0});glide("_grFogMode@4",{0});glide("_grCullMode@4",{0});
        glide("_grDepthMask@4",{1});glide("_grAlphaBlendFunction@16",{4,0,4,0});
        call(app,cpu,0x1002780,{0});glide("_grBufferClear@12",{0,0,65535});
        const auto before=diagnostics::counters[diagnostics::UniformQueries].load();
        call(app,cpu,0x10037a0,{v,v+32,v+64});
        NFS2_ASSERT(diagnostics::counters[diagnostics::UniformQueries].load()==before+ProgramUniforms::Count);
        if(injectFault){
            std::fputs("[intentional-GL-error] GL_INVALID_ENUM injected after valid THRASH draw, before pageflip; expected fatal checkpoint, NOT real game failure\n",stderr);
            glEnable(0xffffffffu);
            call(app,cpu,0x1002890,{});
            std::fputs("ERROR: returned after injected draw error\n",stderr);std::abort();
        }
        const auto checked=diagnostics::counters[diagnostics::ErrorQueries].load();
        for(unsigned i=0;i<128;++i)call(app,cpu,0x10037a0,{v,v+32,v+64});
        call(app,cpu,0x1003f20,{v,v+32});
        const auto perPrimitive=diagnostics::counters[diagnostics::ErrorQueries].load()-checked;
        NFS2_ASSERT(perPrimitive==((diagnostics::primitiveChecks||diagnostics::verbose)?129:0));
        NFS2_ASSERT(diagnostics::counters[diagnostics::UniformQueries].load()==before+ProgramUniforms::Count);
        call(app,cpu,0x1002890,{});
        const auto pixel=app.graphics->pixel(0,32,32);
        NFS2_ASSERT(pixel[0]==255 && pixel[1]==0 && pixel[2]==0 && pixel[3]==255 && glGetError()==GL_NO_ERROR);
        std::fprintf(stderr,"[query-cache-gpu] context=%u uniformQueries=9 repeatedTriangles=128 realLine=1 perPrimitiveErrorQueries=%llu pixel=255,0,0,255 pass=1\n",context,(unsigned long long)perPrimitive);
        if(context==0){
            // A valid GL program may legitimately omit a required backend
            // uniform. Verify the negative path with a real linked program,
            // not only a CPU resolver double; it must not partially commit.
            const char* vs="#version 300 es\nuniform vec2 viewport;void main(){gl_Position=vec4(viewport,0,1);}";
            const char* fs="#version 300 es\nprecision highp float;out vec4 c;void main(){c=vec4(1);}";
            GLuint vshader=glCreateShader(GL_VERTEX_SHADER),fshader=glCreateShader(GL_FRAGMENT_SHADER),p=glCreateProgram();
            glShaderSource(vshader,1,&vs,nullptr);glCompileShader(vshader);glShaderSource(fshader,1,&fs,nullptr);glCompileShader(fshader);
            glAttachShader(p,vshader);glAttachShader(p,fshader);glLinkProgram(p);GLint linked=0;glGetProgramiv(p,GL_LINK_STATUS,&linked);NFS2_ASSERT(linked);
            ProgramUniforms incomplete;
            NFS2_ASSERT(!incomplete.link(p,app.graphics->token(),[&](const char* name){return glGetUniformLocation(p,name);}));
            NFS2_ASSERT(!incomplete.matches(p,app.graphics->token()));
            for(unsigned i=0;i<ProgramUniforms::Count;++i)NFS2_ASSERT(incomplete[ProgramUniforms::Slot(i)]==-1);
            glDeleteProgram(p);glDeleteShader(vshader);glDeleteShader(fshader);NFS2_ASSERT(glGetError()==GL_NO_ERROR);
            std::puts("QUERY-MISSING-UNIFORM-PASS: valid incomplete GPU program rejected; all cached locations remain invalid");
        }
        call(app,cpu,0x1002090,{});NFS2_ASSERT(!app.graphics->token() && !app.raster);
    }
    std::puts("DRIVER-QUERY-CACHE-PASS: new context resolves nine fresh locations; draws/line reuse them; both error policies preserve pixels");
}
