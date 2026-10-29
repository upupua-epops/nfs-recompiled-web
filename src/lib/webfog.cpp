#include <lib/webfog.h>
#include <atomic>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif
namespace {
std::atomic<unsigned> selected{unsigned(win32::FogLevel::Original)};
std::atomic<bool> fullTrace{false};
}
extern "C" EMSCRIPTEN_KEEPALIVE int nfs_web_set_fog_level(unsigned level)
{
    if (!win32::validFogLevel(level)) return 0;
    selected.store(level,std::memory_order_relaxed);return 1;
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_web_set_fog_trace(int enabled)
{
    fullTrace.store(enabled==1,std::memory_order_relaxed);
}
namespace win32 {
FogLevel webFogLevel() {return FogLevel(selected.load(std::memory_order_relaxed));}
bool webFogFullTrace() {return fullTrace.load(std::memory_order_relaxed);}
}
