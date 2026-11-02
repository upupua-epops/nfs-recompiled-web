#pragma once
#include "cost_audit.h"
#include "diagnostics.h"
#include <lib/webperformance.h>
#include <emscripten/emscripten.h>
namespace driver_glide3::cost {
#ifdef NFS_WEB_PERFORMANCE
inline thread_local win32::webperf::WaitCapture capturedWait;
inline thread_local win32::webperf::WaitCapture* previousWait=nullptr;
#endif
inline void initialize(){
    hooks.now=[](){return emscripten_get_now();};
#ifdef NFS_WEB_PERFORMANCE
    hooks.waits=[](){return Waits{capturedWait.vm,capturedWait.other,capturedWait.proxy};};
    hooks.sampling=[](bool begin){if(begin){capturedWait={};previousWait=win32::webperf::exchangeWaitCapture(&capturedWait);}else win32::webperf::exchangeWaitCapture(previousWait);};
#endif
    calibrate(diagnostics::groupRanges.load(std::memory_order_relaxed));
}
}
