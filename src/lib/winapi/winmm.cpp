#include <winapi/winmm.h>
#include <lib/timer.h>
#include <lib/gamepad.h>
#include <x86.h>
#include <atomic>

namespace win32 { namespace winmm
{

DWORD timeGetTime(WinApplication* app, x86::CPU& cpu)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    return timeGetTickCount();
}

BOOL PlaySoundA(WinApplication* app, x86::CPU& cpu, Packed<const void> sound, HMODULE module, DWORD flags)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    // The Modern wrapper at 0x4f1fb0 requests SND_ASYNC | SND_NODEFAULT |
    // SND_MEMORY (7) for embedded UI WAVE resources. No PlaySound-owned stream
    // exists yet. Report real failure; do not claim those samples were played.
    if (!sound) return true; // Stopping our empty set of streams is complete.
    static std::atomic<unsigned> reports{0};
    if (reports.fetch_add(1, std::memory_order_relaxed) < 8)
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
            "[modern audio] PlaySoundA unsupported: sound=0x%x module=0x%x flags=0x%x; returning FALSE",
            x86::reg32(sound), module, flags);
    return false;
}

UINT joyGetNumDevs(WinApplication* app, x86::CPU& cpu)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    return Gamepad::getCount();
}

MMRESULT timeBeginPeriod(WinApplication* app, x86::CPU& cpu,
                         UINT uPeriod)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(uPeriod);
    return 0;
}

MMRESULT timeEndPeriod(WinApplication* app, x86::CPU& cpu,
                       UINT uPeriod)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(uPeriod);
    return 0;
}

MMRESULT timeGetDevCaps(WinApplication* app, x86::CPU& cpu,
                        LPTIMECAPS ptc, UINT cbtc)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_ASSERT(cbtc == sizeof(*ptc));
    ptc->wPeriodMin = 1;
    ptc->wPeriodMax = 1000;
    return 0;
}

MMRESULT timeKillEvent(WinApplication* app, x86::CPU& cpu,
                       UINT uTimerID)
{
    NFS2_USE(cpu);
    win32::Timer* timer = dynamic_cast<win32::Timer*>(app->getResource(uTimerID));
    if (timer)
    {
        timer->cancel();
        app->freeResource(uTimerID);
    }
    return 0;
}

MMRESULT timeSetEvent(WinApplication* app, x86::CPU& cpu,
                      UINT uDelay, UINT uResolution, LPTIMECALLBACK lpTimeProc,
                      x86::reg32 dwUser, UINT fuEvent)
{
    NFS2_USE(cpu);
    NFS2_ASSERT(fuEvent == 0);
    NFS2_USE(uResolution);
    if (!cpu.terminate)
    {
        win32::Timer* timer = new win32::Timer(uDelay, app, lpTimeProc, dwUser);
        if (!timer->valid())
        {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "timeSetEvent failed: %s", SDL_GetError());
            delete timer;
            return 0;
        }
        return app->allocateResource(timer);
    }
    else
        return 0;
}

}}
