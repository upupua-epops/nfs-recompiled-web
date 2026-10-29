#include <lib/glidetexturetrace.h>
#include <atomic>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif
namespace {std::atomic<unsigned> request{0};}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_web_arm_wall_capture()
{
    return request.fetch_add(1,std::memory_order_relaxed)+1;
}
namespace win32 {
unsigned wallCaptureRequest() {return request.load(std::memory_order_relaxed);}
}
