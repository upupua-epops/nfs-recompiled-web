#ifndef LIB_TIMER_H_
#define LIB_TIMER_H_

#include <lib/winapp.h>
#include <winapi/types.h>
#include <SDL3/SDL.h>
#ifdef __EMSCRIPTEN__
#include <memory>
#endif

namespace win32
{
#ifdef __EMSCRIPTEN__
struct WebTimerState;
#endif

void getSystemTime(SYSTEMTIME* systemTime);
x86::reg32 timeGetTickCount();

class Timer : public GenericResource
{
public:
    Timer(x86::reg32 delay, WinApplication* app, x86::reg32 proc, x86::reg32 param);
    ~Timer();

    void cancel();
    bool valid() const;
#ifdef __EMSCRIPTEN__
    static void shutdown();
#endif
private:
    static Uint32 timerCallback(void* data, SDL_TimerID timerID, Uint32 interval);

private:
    WinApplication* m_app;
    x86::reg32      m_callback;
    x86::reg32      m_parameter;
#ifdef __EMSCRIPTEN__
    std::shared_ptr<WebTimerState> m_webState;
#else
    SDL_TimerID     m_id;
#endif
};

}

#endif

