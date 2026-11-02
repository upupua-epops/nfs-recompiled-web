// Included once per isolated executable. No game pacing or VM ownership changes.
#include "frame_capture_packet.h"
#include <emscripten.h>
#include <emscripten/threading.h>
namespace driver_glide3::frame_capture {
void boundary(int context,int width,int height,bool raceActive){
    const auto status=phase.load(std::memory_order_relaxed);
    if(status==1 && raceActive){
        reset();
        phase.store(4,std::memory_order_relaxed); // bounded browser-side region discovery
        MAIN_THREAD_EM_ASM({
            try{var c=GL.getContext($0);if(!c)throw Error('Missing real SDL WebGL context');
                Module.nfsPixelCapture.begin(c.GLctx,$1,$2);
            }catch(e){Module.nfsPixelCapture.fail(String(e));}
        },context,width,height);
    }else if(status==4){
        MAIN_THREAD_EM_ASM({Module.nfsPixelCapture.boundary($0,$1);},width,height);
    }else if(status==2){
        phase.store(3,std::memory_order_relaxed);
        MAIN_THREAD_EM_ASM({
            var rows=[];for(var i=0;i<$3;++i){var start=($2+i*160)>>2;
                rows.push({info:Array.from(HEAPU32.subarray(start,start+10)),vertices:Array.from(HEAPF32.subarray(start+10,start+40))});}
            Module.nfsPixelCapture.boundary($0,$1,{attempted:$4,culled:$5,stored:$3,truncated:$5>$3,rejected:rows});
        },width,height,rejected.data(),stored,primitive,culled);
    }
}
}
extern "C" EMSCRIPTEN_KEEPALIVE int nfs_glide3_capture_arm(){
    unsigned expected=0;return driver_glide3::frame_capture::phase.compare_exchange_strong(expected,1)?1:0;
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_glide3_capture_record(){driver_glide3::frame_capture::phase.store(2,std::memory_order_relaxed);}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_glide3_capture_disarm(){driver_glide3::frame_capture::phase.store(0,std::memory_order_relaxed);}
