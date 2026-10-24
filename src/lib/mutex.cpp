#include <lib/webperformance.h>
#include <lib/mutex.h>
#include <lib/thread.h>
#include <SDL3/SDL.h>

namespace win32
{

Mutex::Mutex(const char* name)
    :   m_mutex(SDL_CreateMutex())
    ,   m_name(name)
    ,   m_owner(0)
    ,   m_count(0)
{
}

Mutex::~Mutex()
{
    SDL_DestroyMutex(m_mutex);
}

void Mutex::lock()
{
    const double began = webperf::now();
    SDL_LockMutex(m_mutex);
    webperf::sample(m_name == "ExecutionContext" ? webperf::VmWait : webperf::OtherWait, webperf::now()-began);
    NFS2_ASSERT(m_owner == 0 || m_owner == Thread::currentThreadId());
    if (m_owner == 0)
    {
        NFS2_ASSERT(m_count == 0);
        m_count = 1;
#ifdef NFS_WEB_PERFORMANCE
        if (m_name == "ExecutionContext") m_holdStart = webperf::now();
#endif
        m_owner = Thread::currentThreadId();
    }
    else
    {
        m_count++;
    }
}

void Mutex::unlock()
{
    NFS2_ASSERT(m_owner == Thread::currentThreadId());
    if (--m_count == 0)
    {
        m_owner = 0;
#ifdef NFS_WEB_PERFORMANCE
        if (m_name == "ExecutionContext") webperf::sample(webperf::VmHold, webperf::now()-m_holdStart);
#endif
    }
    SDL_UnlockMutex(m_mutex);
}

}
