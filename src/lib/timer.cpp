#include <lib/webperformance.h>
#include <lib/timer.h>
#include <time.h>
#ifdef __EMSCRIPTEN__
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <vector>
#endif
#ifdef _WIN32
# define localtime_r(a,b)  localtime_s(b,a)
#endif

#ifdef NFS_NETIPX_MC1_WIRE
#include <lib/mc2_trace.h>
#endif

namespace win32
{
#ifdef __EMSCRIPTEN__
struct WebTimerState
{
    WinApplication* app;
    x86::reg32 callback;
    x86::reg32 parameter;
    std::chrono::steady_clock::time_point deadline;
    std::atomic<bool> canceled{false};
};

// SDL3's Emscripten timers use setTimeout in the calling JS worker. A blocking
// translated game never returns to that event loop. Keep deadlines and callbacks
// on one dedicated pthread instead; callbacks still enter the original VM code.
class WebTimerScheduler
{
public:
    std::shared_ptr<WebTimerState> add(x86::reg32 delay, WinApplication* app,
                                      x86::reg32 callback, x86::reg32 parameter)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_thread)
        {
            m_stopping = false;
            m_thread = SDL_CreateThread(&run, "nfs-timers", this);
            if (!m_thread) return nullptr;
        }
        if (m_stopping)
        {
            SDL_SetError("NFS timer scheduler is stopping");
            return nullptr;
        }
        auto timer = std::make_shared<WebTimerState>();
        timer->app = app;
        timer->callback = callback;
        timer->parameter = parameter;
        timer->deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(delay);
        m_timers.push_back(timer);
        m_changed.notify_one();
        return timer;
    }

    void wake()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_changed.notify_one();
    }

    void shutdown()
    {
        SDL_Thread* thread;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            thread = m_thread;
            if (!thread) return;
            m_stopping = true;
            for (auto& timer : m_timers) timer->canceled.store(true);
            m_changed.notify_one();
        }
        // WinApplication calls this before freeing resources and while it does
        // not hold the VM execution lock. No callback may outlive the app.
        SDL_WaitThread(thread, nullptr);
        std::lock_guard<std::mutex> lock(m_mutex);
        m_thread = nullptr;
        m_timers.clear();
    }

private:
    static int run(void* data)
    {
        auto& self = *static_cast<WebTimerScheduler*>(data);
        std::unique_lock<std::mutex> lock(self.m_mutex);
        unsigned reports = 0;
        while (!self.m_stopping)
        {
            self.m_timers.erase(std::remove_if(self.m_timers.begin(), self.m_timers.end(),
                [](const auto& timer) { return timer->canceled.load(); }), self.m_timers.end());
            if (self.m_timers.empty())
            {
                self.m_changed.wait(lock);
                continue;
            }
            auto next = std::min_element(self.m_timers.begin(), self.m_timers.end(),
                [](const auto& a, const auto& b) { return a->deadline < b->deadline; });
            if ((*next)->deadline > std::chrono::steady_clock::now())
            {
                const auto deadline = (*next)->deadline;
                self.m_changed.wait_until(lock, deadline);
                continue;
            }
            auto timer = *next;
            self.m_timers.erase(next);
            lock.unlock();
            if (!timer->canceled.load())
            {
                webperf::Scope measured(webperf::TimerCallback);
                webperf::add(webperf::TimerDispatches);
                const double lateness = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now()-timer->deadline).count();
                webperf::sample(webperf::TimerLate, lateness);
                const double dispatchedAt = webperf::now();
                webperf::timerDue(dispatchedAt, lateness);
#ifdef NFS_NETIPX_MC1_WIRE
                if (timer->callback == 0x48ed30)
                    mc2trace::observe(mc2trace::timerDispatch, dispatchedAt, SDL_GetCurrentThreadID(),
                                      timer->callback, lateness);
#endif
                x86::CPU cpu{};
#ifdef NFS_WEB_DIAGNOSTICS
                if (reports++ < 12) SDL_Log("[timer] pthread callback address=0x%08x thread=%llu",
                    unsigned(timer->callback), static_cast<unsigned long long>(SDL_GetCurrentThreadID()));
#else
                NFS2_USE(reports);
#endif
                timer->app->runThread(cpu, timer->callback, timer->parameter);
            }
            lock.lock();
        }
        return 0;
    }

    std::mutex m_mutex;
    std::condition_variable m_changed;
    SDL_Thread* m_thread = nullptr;
    bool m_stopping = false;
    std::vector<std::shared_ptr<WebTimerState>> m_timers;
};

static WebTimerScheduler s_webTimers;
#endif

void getSystemTime(SYSTEMTIME* systemTime)
{
    time_t now;
    struct tm localTime;
    time(&now);
    localtime_r(&now, &localTime);
    systemTime->wYear = localTime.tm_year;
    systemTime->wMonth = localTime.tm_mon+1;
    systemTime->wDayOfWeek = localTime.tm_wday;
    systemTime->wDay = localTime.tm_mday;
    systemTime->wHour = localTime.tm_hour;
    systemTime->wMinute = localTime.tm_min;
    systemTime->wSecond = localTime.tm_sec;
    systemTime->wMilliseconds = 0;
}

x86::reg32 timeGetTickCount()
{
    x86::reg32 result = (x86::reg32)SDL_GetTicks();
    return result;
}

Timer::Timer(x86::reg32 delay, WinApplication* app, x86::reg32 proc, x86::reg32 param)
    :   m_app(app)
    ,   m_callback(proc)
    ,   m_parameter(param)
#ifndef __EMSCRIPTEN__
    ,   m_id(0)
#endif
{
#ifdef __EMSCRIPTEN__
    m_webState = s_webTimers.add(delay, app, proc, param);
#else
    m_id = SDL_AddTimer(delay, &timerCallback, this);
#endif
#if defined(__EMSCRIPTEN__) && defined(NFS_WEB_DIAGNOSTICS)
    static thread_local unsigned reports = 0;
    if (reports++ < 12 || !valid()) SDL_Log("[timer] schedule delay=%u callback=0x%08x valid=%d thread=%llu error=\"%s\"",
            unsigned(delay), unsigned(proc), valid(),
            static_cast<unsigned long long>(SDL_GetCurrentThreadID()), valid() ? "" : SDL_GetError());
#endif
}

Timer::~Timer()
{
    cancel();
}

void Timer::cancel()
{
#ifdef __EMSCRIPTEN__
    if (m_webState)
    {
        m_webState->canceled.store(true);
        s_webTimers.wake();
    }
#else
    SDL_RemoveTimer(m_id);
#endif
}

bool Timer::valid() const
{
#ifdef __EMSCRIPTEN__
    return m_webState != nullptr;
#else
    return m_id != 0;
#endif
}

#ifdef __EMSCRIPTEN__
void Timer::shutdown() { s_webTimers.shutdown(); }
#endif

Uint32 Timer::timerCallback(void* data, SDL_TimerID /*timerID*/, Uint32 interval)
{
    NFS2_USE(interval);
    Timer* t = (Timer*)data;
    x86::CPU cpu;
#if defined(__EMSCRIPTEN__) && defined(NFS_WEB_DIAGNOSTICS)
    static thread_local unsigned reports = 0;
    bool report = reports++ < 12;
    if (report) SDL_Log("[timer] callback begin address=0x%08x interval=%u thread=%llu",
                       unsigned(t->m_callback), unsigned(interval),
                       static_cast<unsigned long long>(SDL_GetCurrentThreadID()));
#endif
    t->m_app->runThread(cpu, t->m_callback, t->m_parameter);
#if defined(__EMSCRIPTEN__) && defined(NFS_WEB_DIAGNOSTICS)
    if (report) SDL_Log("[timer] callback returned address=0x%08x terminate=%d", unsigned(t->m_callback), cpu.terminate);
#endif
    return 0;
}

}
