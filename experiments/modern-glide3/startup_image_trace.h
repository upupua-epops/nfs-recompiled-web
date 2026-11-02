// Opt-in preview diagnostics; no game state, input or file results are changed.
#pragma once
#include <emscripten/emscripten.h>
#include <map>
namespace driver_probe {
struct StartupFile {std::string path;uint64_t bytes=0;unsigned reads=0;};
static std::map<uint32_t,StartupFile> startupFiles;
static unsigned startupFileReports=0;
static unsigned startupGenericReports=0;
static bool reportStartupFile(const std::string& path) {
    if(path.find(".mad")!=std::string::npos || path.find(".mnu")!=std::string::npos) {
        if(startupFileReports>=96)return false;++startupFileReports;return true;
    }
    if(startupGenericReports>=16)return false;++startupGenericReports;return true;
}
static win32::MethodPtr startupRead;
static void traceStartupRead(win32::WinApplication* app,x86::CPU& cpu) {
    const uint32_t sp=cpu.esp,h=app->getMemory<uint32_t>(sp+4),buffer=app->getMemory<uint32_t>(sp+8),requested=app->getMemory<uint32_t>(sp+12),count=app->getMemory<uint32_t>(sp+16);
    startupRead(app,cpu);
    auto found=startupFiles.find(h);if(found==startupFiles.end())return;
    const uint32_t read=count && win32::MemMap::containsRange(count,4)?uint32_t(app->getMemory<uint32_t>(count)):0;
    auto& f=found->second;f.bytes+=read;++f.reads;
    if((f.reads<=2 || !cpu.eax || (f.path.find(".mad")!=std::string::npos && (f.reads%128)==0)) && reportStartupFile(f.path)) {
        uint32_t hash=2166136261u,nonzero=0;const auto bytes=std::min(read,64u);
        if(win32::MemMap::containsRange(buffer,bytes))for(unsigned i=0;i<bytes;++i){const uint8_t b=app->getMemory<uint8_t>(buffer+i);hash=(hash^b)*16777619u;nonzero+=b!=0;}
        std::fprintf(stderr,"[startup-file-read] path=%s ok=%u requested=%u read=%u total=%llu calls=%u guest=0x%x prefixBytes=%u prefixHash=0x%08x nonzero=%u\n",f.path.c_str(),cpu.eax,requested,read,(unsigned long long)f.bytes,f.reads,buffer,bytes,hash,nonzero);
    }
}
template<unsigned Index> static void traceStartupOpen(win32::WinApplication*,x86::CPU&);
static std::array<win32::MethodPtr,4> startupOpen;
template<unsigned Index> static void traceStartupOpen(win32::WinApplication* app,x86::CPU& cpu) {
    const uint32_t p=app->getMemory<uint32_t>(cpu.esp+4);std::string path;
    for(unsigned i=0;i<260 && p && win32::MemMap::containsRange(p+i,1);++i){const char c=app->getMemory<char>(p+i);if(!c)break;path.push_back(c);}
    startupOpen[Index](app,cpu);
    if(reportStartupFile(path))std::fprintf(stderr,"[startup-file-open] path=%s handle=0x%x ok=%u\n",path.c_str(),cpu.eax,unsigned(cpu.eax!=0xffffffff));
    if(cpu.eax!=0xffffffff && startupFiles.size()<128)startupFiles[cpu.eax]={path,0,0};
}
static std::array<win32::MethodPtr,4> startupClose;
template<unsigned Index> static void traceStartupClose(win32::WinApplication* app,x86::CPU& cpu) {
    const uint32_t h=app->getMemory<uint32_t>(cpu.esp+4);auto found=startupFiles.find(h);
    if(found!=startupFiles.end()) {
        if(reportStartupFile(found->second.path))std::fprintf(stderr,"[startup-file-close] path=%s bytes=%llu reads=%u\n",found->second.path.c_str(),(unsigned long long)found->second.bytes,found->second.reads);
        startupFiles.erase(found);
    }
    startupClose[Index](app,cpu);
}
static std::array<win32::MethodPtr,2> startupLock;
template<unsigned Index> static void traceStartupLock(win32::WinApplication* app,x86::CPU& cpu) {
    static unsigned calls=0,reports=0;static double previous=0;const double now=emscripten_get_now();
    const bool report=reports<16 && (++calls<=3 || now-previous>=5000);
    if(report) {
        ++reports;previous=now;
        if(calls<=3){char stack[4096]{};emscripten_get_callstack(EM_LOG_C_STACK,stack,sizeof(stack));std::fprintf(stderr,"[startup-surface-caller] operation=%s FS=0x%x\n%s\n",Index?"unlock":"lock",cpu.efs,stack);}
        auto u=[&](uint32_t p){return uint32_t(app->getMemory<uint32_t>(p));};
        const uint32_t frame=u(0x79f294),width=u(0x79f324),height=u(0x79f31c);uint32_t hash=2166136261u,nonzero=0;
        if(width && height && width<=1280 && height<=720 && win32::MemMap::containsRange(frame,width*height*2)) {
            const uint32_t size=width*height*2;
            for(uint32_t base:{0u,size/2,size-std::min(size,64u)})for(uint32_t i=0;i<std::min(size-base,64u);++i){const uint8_t b=app->getMemory<uint8_t>(frame+base+i);hash=(hash^b)*16777619u;nonzero+=b!=0;}
        }
        std::fprintf(stderr,"[startup-mad-progress] operation=%s calls=%u framesPresented=%u queued=%u decodedSize=%ux%u frame=0x%x sampledHash=0x%08x sampledNonzero=%u blitMode=%u movieXY=%u,%u drawSize=%ux%u scaleMode=%u bitmapBits=%u bitmapPixels=0x%x bitmapPitch=%u clip=%u,%u,%u,%u LUTbits=%u\n",Index?"unlock":"lock",calls,u(0x79f340),u(0x79f354),width,height,frame,hash,nonzero,u(0x8ca2d4),u(0x8ca2e0),u(0x8ca2dc),u(0x8ca2d0),u(0x8ca2c4),u(0x8ca2cc),unsigned(app->getMemory<uint8_t>(0x565010)),u(0x565014),u(0x56501c),u(0x565000),u(0x565004),u(0x565008),u(0x56500c),u(0x9f6418));
    }
    startupLock[Index](app,cpu);
    if(report && !Index && cpu.eax && win32::MemMap::containsRange(cpu.eax,24)) {
        std::fprintf(stderr,"[startup-thrash-surface] record=0x%x pointer=0x%x pitch=%u format=%u size=%ux%u buffer=%u\n",cpu.eax,uint32_t(app->getMemory<uint32_t>(cpu.eax)),uint32_t(app->getMemory<uint32_t>(cpu.eax+4)),uint32_t(app->getMemory<uint32_t>(cpu.eax+8)),uint32_t(app->getMemory<uint32_t>(cpu.eax+12)),uint32_t(app->getMemory<uint32_t>(cpu.eax+16)),uint32_t(app->getMemory<uint32_t>(cpu.eax+20)));
    }
}
static void installStartupImageTrace(DriverApp& app) {
    const uint32_t opens[]={0x400a0c,0x400ad2,0x400b08,0x400b48};
    const win32::MethodPtr openMethods[]={traceStartupOpen<0>,traceStartupOpen<1>,traceStartupOpen<2>,traceStartupOpen<3>};
    const uint32_t closes[]={0x400a08,0x400ad0,0x400b06,0x400b46};
    const win32::MethodPtr closeMethods[]={traceStartupClose<0>,traceStartupClose<1>,traceStartupClose<2>,traceStartupClose<3>};
    for(unsigned i=0;i<4;++i){startupOpen[i]=app.replaceMethod(opens[i],{"bounded startup file open",openMethods[i]});startupClose[i]=app.replaceMethod(closes[i],{"bounded startup file close",closeMethods[i]});}
    startupRead=app.replaceMethod(0x400a52,{"bounded startup file read",traceStartupRead});
    const auto* driver=win32::Library::findLibrary("modern_glide3_thrash.dll");NFS2_ASSERT(driver);
    startupLock[0]=app.replaceMethod((*driver)["_THRASH_lockwindow@0"].first,{"bounded startup surface lock",traceStartupLock<0>});
    startupLock[1]=app.replaceMethod((*driver)["_THRASH_unlockwindow@4"].first,{"bounded startup surface unlock",traceStartupLock<1>});
}
}
