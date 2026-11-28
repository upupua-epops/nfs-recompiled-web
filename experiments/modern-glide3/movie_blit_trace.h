#pragma once
#include <lib/winapp.h>
#include <emscripten.h>
#include <cstdio>
#include "diagnostics.h"
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
#include "touch_preview_bridge.h"
#endif
// Read-only scoped observer inserted reproducibly in this preview's native
// movie blit. Does not replace its code, alter CPU state or publish pixels.
struct Glide3MovieBlitTrace {
    win32::WinApplication* app;x86::CPU& cpu;uint32_t source,destination,pitch,width,height,scale;bool report=false;
    Glide3MovieBlitTrace(win32::WinApplication* a,x86::CPU& c):app(a),cpu(c) {
        if(!driver_glide3::diagnostics::imageDetail)return;
        static unsigned calls=0,reports=0;static double previous=0;
        const double now=emscripten_get_now();report=reports<16 && (++calls<=3 || now-previous>=5000);
        source=c.ebx;destination=u(0x565014);pitch=u(0x56501c);width=c.ecx;height=u(c.esp+4);scale=u(c.esp+8);
        if(!report)return;++reports;previous=now;
        std::fprintf(stderr,"[startup-native-blit-enter] calls=%u source=0x%x destination=0x%x sourceSize=%ux%u scale=%u xy=%d,%d bits=%u pitch=%u clip=%u,%u,%u,%u rowTables=0x%x,0x%x head=",calls,source,destination,width,height,scale,int(c.eax),int(c.edx),unsigned(app->getMemory<uint8_t>(0x565010)),pitch,u(0x565000),u(0x565004),u(0x565008),u(0x56500c),u(0x565020),u(0x565024));
        for(unsigned i=0;i<16 && win32::MemMap::containsRange(source+i,1);++i)std::fprintf(stderr,"%02x",unsigned(app->getMemory<uint8_t>(source+i)));std::fputc('\n',stderr);
    }
    uint32_t u(uint32_t p)const{return app->getMemory<uint32_t>(p);}
    ~Glide3MovieBlitTrace() {
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
        glide3_touch::introFrame();
#endif
        if(!report)return;uint32_t hash=2166136261u,nonblack=0;const uint32_t bytes=pitch*480;
        if(destination && bytes<=1280*720*2 && win32::MemMap::containsRange(destination,bytes))
            for(unsigned i=0;i<bytes;++i){const uint8_t b=app->getMemory<uint8_t>(destination+i);hash=(hash^b)*16777619u;nonblack+=b!=0;}
        std::fprintf(stderr,"[startup-native-blit-return] eax=0x%x source=0x%x destination=0x%x bytes=%u hash=0x%08x nonzeroBytes=%u currentDestination=0x%x LUTbits=%u LUTsamples=0x%x,0x%x,0x%x\n",cpu.eax,source,destination,bytes,hash,nonblack,u(0x565014),u(0x9f6418),u(0x9f5e18+128*4),u(0x9f6218+128*4),u(0x9f6018+128*4));
    }
};
