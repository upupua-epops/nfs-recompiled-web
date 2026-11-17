#include <lib/nativewaitaudit.h>
#include <lib/webperformance.h>
#include <lib/mutex.h>
#include <lib/thread.h>
#include <lib/pauseaudit.h>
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
    SDL_DestroyCondition(m_admission);
    SDL_DestroyMutex(m_mutex);
}

void Mutex::enableFairAdmission(SDL_Semaphore* queuedObserver)
{
    SDL_LockMutex(m_mutex);
    NFS2_ASSERT(!m_count && !m_admission);
    m_admission = SDL_CreateCondition();
    NFS2_ASSERT(m_admission);
    m_queuedObserver = queuedObserver;
    SDL_UnlockMutex(m_mutex);
}

unsigned Mutex::waitingCount() const
{
    SDL_LockMutex(m_mutex);
    const auto waiting = m_admission ? m_nextTicket - m_servingTicket - (m_count ? 1 : 0) : 0;
    SDL_UnlockMutex(m_mutex);
    return unsigned(waiting);
}

bool Mutex::tryAdmissionSnapshot(AdmissionSnapshot& out) const
{
    if(!SDL_TryLockMutex(m_mutex))return false;
    AdmissionSnapshot s;s.ownerHost=m_hostOwner.load();s.ownerEntry=m_ownerEntry;
    s.depth=m_count;s.waiting=unsigned(m_admission?m_nextTicket-m_servingTicket-(m_count?1:0):0);
#ifdef NFS_WEB_PERFORMANCE
    if(m_count && m_name=="ExecutionContext")s.holdMs=webperf::now()-m_holdStart;
#endif
    SDL_UnlockMutex(m_mutex);out=s;return true;
}

void Mutex::lock()
{
    const double began = webperf::now();
    SDL_LockMutex(m_mutex);
    const auto host = SDL_GetCurrentThreadID();
    const auto priorHost = m_hostOwner.load(std::memory_order_relaxed);
    const auto priorEntry = m_ownerEntry;
    if (m_admission && (!m_count || m_hostOwner != host))
    {
        const auto ticket = m_nextTicket++;
        if(m_count && m_queuedObserver)SDL_SignalSemaphore(m_queuedObserver);
        nativewaitaudit::mutex(this,true,m_hostOwner.load(),m_ownerEntry,m_count,unsigned(m_nextTicket-m_servingTicket-(m_count?1:0)));
        // Wait releases ONLY the admission metadata lock. The graphics lease
        // has already retired at the existing pre-VM-unlock hook. No guest
        // memory or graphics state is touched while waiting.
        while (ticket != m_servingTicket || m_count)
            SDL_WaitCondition(m_admission, m_mutex);
    }
    const double acquiredAt = webperf::now();
    webperf::sample(m_name == "ExecutionContext" ? webperf::VmWait : webperf::OtherWait, acquiredAt-began);
    if(m_admission) pauseaudit::acquired(acquiredAt-began,priorHost,priorEntry);
    NFS2_ASSERT(m_owner == 0 || m_owner == Thread::currentThreadId());
    if (m_owner == 0)
    {
        NFS2_ASSERT(m_count == 0);
        m_count = 1;
#ifdef NFS_WEB_PERFORMANCE
        if (m_name == "ExecutionContext") m_holdStart = acquiredAt;
#endif
        m_owner = Thread::currentThreadId();
        m_hostOwner = host;
        m_ownerEntry = pauseaudit::entry();
        if(m_admission)pauseaudit::owner(host,m_ownerEntry);
    }
    else
    {
        m_count++;
    }
    nativewaitaudit::mutex(this,m_admission!=nullptr,m_hostOwner.load(),m_ownerEntry,m_count,unsigned(m_admission?m_nextTicket-m_servingTicket-(m_count?1:0):0));
    if (m_admission) SDL_UnlockMutex(m_mutex);
}

void Mutex::unlock()
{
    if (m_admission) SDL_LockMutex(m_mutex);
    NFS2_ASSERT(m_owner == Thread::currentThreadId());
    NFS2_ASSERT(m_hostOwner == SDL_GetCurrentThreadID());
    if (--m_count == 0)
    {
#ifdef NFS_WEB_PERFORMANCE
        if (m_name == "ExecutionContext") {
            const double elapsed = webperf::now()-m_holdStart;
            webperf::sample(webperf::VmHold,elapsed);
            if(m_admission)pauseaudit::hold(m_hostOwner,m_ownerEntry,elapsed);
        }
#endif
        m_owner = 0;
        m_hostOwner = 0;
        if(m_admission)pauseaudit::owner(0,0);
        if (m_admission)
        {
            ++m_servingTicket;
            SDL_BroadcastCondition(m_admission);
        }
    }
    nativewaitaudit::mutex(this,m_admission!=nullptr,m_hostOwner.load(),m_ownerEntry,m_count,unsigned(m_admission?m_nextTicket-m_servingTicket-(m_count?1:0):0));
    SDL_UnlockMutex(m_mutex);
}

bool Mutex::heldByCurrentThread() const
{
    // A contender may briefly own the metadata mutex while this thread still
    // owns the VM. Its metadata lock cannot invalidate execution ownership.
    if(m_admission)return m_hostOwner.load(std::memory_order_acquire)==SDL_GetCurrentThreadID();
    if(!SDL_TryLockMutex(m_mutex))return false;
    const bool held=m_count>0 && m_hostOwner==SDL_GetCurrentThreadID();
    SDL_UnlockMutex(m_mutex);return held;
}

}
