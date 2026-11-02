#ifdef GLIDE3_RASTER_WITNESS
#include "recorded_sky.h" // ignored generated data; never a source resource replacement
static void recordedSkyProbe(DriverApp& app,x86::CPU& cpu) {
    using namespace driver_glide3;
    const auto* library=win32::Library::findLibrary("glide3x.dll");NFS2_ASSERT(library);
    auto glide=[&](const char* name,std::initializer_list<uint32_t> args){call(app,cpu,(*library)[name].first,args);};
    call(app,cpu,0x1002780,{0});NFS2_ASSERT(cpu.eax==1);
    glide("_grDepthBufferMode@4",{1});glide("_grDepthBufferFunction@4",{7});glide("_grCullMode@4",{0});
    glide("_grFogMode@4",{0});glide("_grAlphaTestFunction@4",{4});glide("_grAlphaTestReferenceValue@4",{0});
    glide("_grAlphaBlendFunction@16",{1,5,4,0});
    NFS2_ASSERT(app.drawState.colorCombine==0 && app.drawState.alphaCombine==0);
    win32::MemMap memory(4096);const auto vertices=memory.getBlockStart();
    for(const auto& row:recordedSky) {
        glide("_grClipWindow@16",{0,0,640,480});glide("_grDepthMask@4",{1});glide("_grBufferClear@12",{0,0,65535});
        glide("_grDepthMask@4",{0});call(app,cpu,0x10029d0,{row.clip[0],row.clip[1],row.clip[2],row.clip[3]});NFS2_ASSERT(cpu.eax==1);
        std::memcpy(&app.getMemory<char>(vertices),row.vertices.data(),sizeof(row.vertices));
        call(app,cpu,0x10037a0,{vertices,vertices+32,vertices+64});call(app,cpu,0x1002890,{});
        const auto front=app.graphics->pixel(0,row.x,row.y),canvas=app.graphics->presentedPixel(row.x,row.y);
        bool pass=glGetError()==GL_NO_ERROR;
        for(unsigned i=0;i<4;++i)pass=pass && std::abs(int(front[i])-row.expected[i])<=2;
        for(unsigned i=0;i<3;++i)pass=pass && std::abs(int(canvas[i])-row.expected[i])<=2;
        pass=pass && canvas[3]==255;
        std::fprintf(stderr,"[recorded-sky-gpu] witness=%u xy=%d,%d expected=%d,%d,%d,%d front=%u,%u,%u,%u canvas=%u,%u,%u,%u pass=%u\n",row.id,row.x,row.y,row.expected[0],row.expected[1],row.expected[2],row.expected[3],front[0],front[1],front[2],front[3],canvas[0],canvas[1],canvas[2],canvas[3],unsigned(pass));
        NFS2_ASSERT(pass);call(app,cpu,0x1002890,{});
    }
    std::fprintf(stderr,"RECORDED-SKY-PASS: %zu log-derived triangles, captured Z/ALWAYS/no-write/no-cull/no-fog/local-combine, actual THRASH conversion/draw/pageflip; NOT a complete game frame\n",recordedSky.size());
}
#endif
