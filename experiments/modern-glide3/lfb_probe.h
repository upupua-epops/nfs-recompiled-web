static void surfaceContractTests(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    auto invoke=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*library)[name].first,args);};
    win32::MemMap output(4096);const auto info=output.getBlockStart(),other=info+32;
    NFS2_ASSERT(app.graphics->bindTarget(0));glDisable(GL_SCISSOR_TEST);glDisable(GL_DITHER);
    glColorMask(1,1,1,1);glDepthMask(1);glClearDepthf(.25f);glClearColor(.5f,.25f,.125f,.25f);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    cpu.eax=0x56781234;invoke("_grFinish@0",{});NFS2_ASSERT(cpu.eax==0x56781234);
    app.getMemory<uint32_t>(info)=20;app.getMemory<uint32_t>(other)=20;app.getMemory<uint32_t>(other+4)=0xfeed1234;
    invoke("_grLfbLock@24",{0,0,255,0,0,info});NFS2_ASSERT(cpu.eax==1);
    const LfbInfo read=app.getMemory<LfbInfo>(info);
    NFS2_ASSERT(read.pitch==1280 && read.format==0 && read.origin==0 && win32::MemMap::containsRange(read.pointer,1280*480));
    NFS2_ASSERT(app.getMemory<uint16_t>(read.pointer)==0x8204);
    invoke("_grLfbLock@24",{0,0,255,0,0,other});NFS2_ASSERT(!cpu.eax && app.getMemory<uint32_t>(other+4)==0xfeed1234);
    invoke("_grLfbLock@24",{1,0,255,0,0,other});NFS2_ASSERT(cpu.eax==1 && app.getMemory<uint32_t>(other+4)==read.pointer);
    app.getMemory<uint16_t>(read.pointer)=0xf800;app.getMemory<uint16_t>(read.pointer+read.pitch*479+639*2)=0x001f;
    invoke("_grLfbUnlock@8",{0,1});NFS2_ASSERT(!cpu.eax); // wrong buffer, mapping retained
    invoke("_grLfbUnlock@8",{0,0});NFS2_ASSERT(cpu.eax==1 && win32::MemMap::containsRange(read.pointer,2));
    invoke("_grLfbUnlock@8",{1,0});NFS2_ASSERT(cpu.eax==1 && !win32::MemMap::containsRange(read.pointer,2));
    NFS2_ASSERT((app.graphics->pixel(0,0,0)==std::array<uint8_t,4>{255,0,0,255}));
    NFS2_ASSERT((app.graphics->pixel(0,639,479)==std::array<uint8_t,4>{0,0,255,255}));
    NFS2_ASSERT((app.graphics->pixel(0,300,200)==std::array<uint8_t,4>{128,64,32,64})); // unchanged precision/alpha
    NFS2_ASSERT((app.graphics->presentedPixel(0,0)==std::array<uint8_t,4>{255,0,0,255})); // front write, no swap
    invoke("_grLfbLock@24",{0,0,255,0,0,info});NFS2_ASSERT(cpu.eax==1);
    const uint32_t pointer=app.getMemory<uint32_t>(info+4);app.getMemory<uint16_t>(pointer+1280*200+300*2)=0x07e0;
    invoke("_grLfbUnlock@8",{0,0});NFS2_ASSERT(cpu.eax==1);
    NFS2_ASSERT((app.graphics->pixel(0,300,200)==std::array<uint8_t,4>{128,64,32,64})); // read-only never publishes
    for(auto invalid:std::vector<std::array<uint32_t,6>>{{0x10,0,255,0,0,other},{0,2,255,0,0,other},{0,0,5,0,0,other},{0,0,255,1,0,other},{0,0,255,0,1,other},{0,0,255,0,0,0xfffffffc}}) {
        invoke("_grLfbLock@24",{invalid[0],invalid[1],invalid[2],invalid[3],invalid[4],invalid[5]});NFS2_ASSERT(!cpu.eax);
    }
    invoke("_grLfbUnlock@8",{1,0});NFS2_ASSERT(!cpu.eax);
    // Independent GPU oracle: LFB color publication must leave the prior .25
    // depth intact. A farther green triangle fails; a nearer one passes.
    NFS2_ASSERT(app.graphics->bindTarget(0));
    const char* vs="#version 300 es\nuniform float z;void main(){vec2 p[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3));gl_Position=vec4(p[gl_VertexID],z,1);}";
    const char* fs="#version 300 es\nprecision highp float;out vec4 color;void main(){color=vec4(0,1,0,1);}";
    const auto vertex=glCreateShader(GL_VERTEX_SHADER),fragment=glCreateShader(GL_FRAGMENT_SHADER),program=glCreateProgram();
    glShaderSource(vertex,1,&vs,nullptr);glCompileShader(vertex);glShaderSource(fragment,1,&fs,nullptr);glCompileShader(fragment);
    glAttachShader(program,vertex);glAttachShader(program,fragment);glLinkProgram(program);
    GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);NFS2_ASSERT(linked);
    GLuint vao=0;glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
    glUniform1f(glGetUniformLocation(program,"z"),.5f);glDrawArrays(GL_TRIANGLES,0,3);
    NFS2_ASSERT((app.graphics->pixel(0,300,200)==std::array<uint8_t,4>{128,64,32,64}));
    glUniform1f(glGetUniformLocation(program,"z"),-.75f);glDrawArrays(GL_TRIANGLES,0,3);
    NFS2_ASSERT((app.graphics->pixel(0,300,200)==std::array<uint8_t,4>{0,255,0,255}));
    glUseProgram(0);glBindVertexArray(0);glDeleteVertexArrays(1,&vao);glDeleteProgram(program);glDeleteShader(vertex);glDeleteShader(fragment);NFS2_ASSERT(glGetError()==GL_NO_ERROR);
    std::puts("DRIVER-LFB-CONTRACT-PASS: real GPU read/write, shared read/write pointer, dirty publication, orientation, untouched RGBA precision/alpha, read-only no-write, conflicts/invalids, lifetime, finish and front presentation; direct backend tests");
}
static void realDriverSurfaceProbe(DriverApp& app,x86::CPU& cpu) {
    NFS2_ASSERT(app.graphics->bindTarget(0));glDisable(GL_SCISSOR_TEST);glColorMask(1,1,1,1);
    glClearColor(.5f,.25f,.125f,.25f);glClear(GL_COLOR_BUFFER_BIT);
    call(app,cpu,0x1002830,{1});NFS2_ASSERT(cpu.eax==1); // actual front-window selection
    call(app,cpu,0x1003270,{});const uint32_t descriptor=cpu.eax;NFS2_ASSERT(descriptor && win32::MemMap::containsRange(descriptor,24));
    const uint32_t pointer=app.getMemory<uint32_t>(descriptor),pitch=app.getMemory<uint32_t>(descriptor+4);
    NFS2_ASSERT(pitch==1280 && app.getMemory<uint32_t>(descriptor+8)==4 && app.getMemory<uint32_t>(descriptor+12)==640 && app.getMemory<uint32_t>(descriptor+16)==480);
    app.getMemory<uint16_t>(pointer)=0xf800;
    call(app,cpu,0x1003350,{descriptor});NFS2_ASSERT(cpu.eax==1 && !win32::MemMap::containsRange(pointer,2));
    NFS2_ASSERT((app.graphics->pixel(0,0,0)==std::array<uint8_t,4>{255,0,0,255}));
    NFS2_ASSERT((app.graphics->presentedPixel(0,0)==std::array<uint8_t,4>{255,0,0,255}));
    NFS2_ASSERT((app.graphics->pixel(0,300,200)==std::array<uint8_t,4>{128,64,32,64}));
    call(app,cpu,0x1002830,{2});NFS2_ASSERT(cpu.eax==1);
    std::puts("DRIVER-LFB-DLL-PASS: actual THRASH_window/lockwindow/unlockwindow, shared staging, pitch/dimensions/THRASH-format4, guest write and GPU/front presentation; no game frame");
}
