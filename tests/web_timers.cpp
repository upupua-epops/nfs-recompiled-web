#include <lib/winapp.h>
#include <winapi/winmm.h>
#include <winapi/kernel32.h>
#include <SDL3/SDL.h>
#include <atomic>
#include <cstdio>

class TimerTest : public win32::WinApplication
{
public:
    TimerTest() : WinApplication("timer-test", 0x400000, {{nullptr, 0x400000, 4096}})
    {
        registerMethod(0x401000, {"timer test blocked caller", &scenario});
        registerMethod(0x401100, {"timer test callback", &tick});
        registerMethod(0x401200, {"timer test canceled callback", &canceledTick});
    }
    ~TimerTest() = default;
    std::atomic<unsigned> callbacks{0};
    std::atomic<unsigned> canceled{0};
    SDL_ThreadID caller = 0;

private:
    static void tick(win32::WinApplication* base, x86::CPU& cpu)
    {
        auto& test = *static_cast<TimerTest*>(base);
        NFS2_ASSERT(SDL_GetCurrentThreadID() != test.caller);
        if (++test.callbacks < 4)
            NFS2_ASSERT(win32::winmm::timeSetEvent(base, cpu, 5, 1, 0x401100, 0, 0));
        cpu.esp += 4;
    }

    static void canceledTick(win32::WinApplication* base, x86::CPU& cpu)
    {
        ++static_cast<TimerTest*>(base)->canceled;
        cpu.esp += 4;
    }

    static void scenario(win32::WinApplication* base, x86::CPU& cpu)
    {
        auto& test = *static_cast<TimerTest*>(base);
        test.caller = SDL_GetCurrentThreadID();
        NFS2_ASSERT(win32::winmm::timeSetEvent(base, cpu, 5, 1, 0x401100, 0, 0));
        auto canceled = win32::winmm::timeSetEvent(base, cpu, 25, 1, 0x401200, 0, 0);
        NFS2_ASSERT(canceled);
        win32::winmm::timeKillEvent(base, cpu, canceled);
        const auto deadline = SDL_GetTicks() + 500;
        // This is a blocking C++ game loop. It never returns to a JS event loop.
        // SleepEx releases the VM lock so the actual timer callback can enter.
        while (test.callbacks.load() < 4 && SDL_GetTicks() < deadline)
            win32::kernel32::SleepEx(base, cpu, 1, false);
        NFS2_ASSERT(test.callbacks == 4);
        NFS2_ASSERT(test.canceled == 0);
        // App destruction must cancel and join without waiting five seconds.
        NFS2_ASSERT(win32::winmm::timeSetEvent(base, cpu, 5000, 1, 0x401200, 0, 0));
        cpu.esp += 4;
    }
};

int main()
{
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    for (int pass = 0; pass < 2; ++pass)
    {
        const auto begin = SDL_GetTicks();
        {
            TimerTest test;
            x86::CPU cpu{};
            test.runThread(cpu, 0x401000);
        }
        NFS2_ASSERT(SDL_GetTicks() - begin < 1000);
    }
    std::puts("TIMER-TEST-PASS: blocked caller, chained callbacks, cancellation, shutdown and restart");
    SDL_Quit();
    return 0;
}
