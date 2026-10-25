#ifndef LIB_WEBSTACKTRACE_H
#define LIB_WEBSTACKTRACE_H
#if defined(__EMSCRIPTEN__) && defined(NFS_WEB_STACK_TRACE)
#include <lib/winapp.h>
namespace win32 {
// Diagnostics only. No guest values are written and no callbacks are replaced.
class RaceLoopScope {
public:
    RaceLoopScope(WinApplication& app, x86::CPU& cpu, unsigned entry);
    ~RaceLoopScope();
    void checkpoint(WinApplication& app, x86::CPU& cpu, unsigned pc);
};
unsigned stackTracePresentationDelay(unsigned normalDelay);
}
#endif
#endif
