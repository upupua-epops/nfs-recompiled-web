#include <lib/nativewaitaudit.h>
#include <lib/webperformance.h>
#include <lib/mutex.h>
#ifdef NFS_NETIPX_MC1_WIRE
#include <lib/mc2_trace.h>
#endif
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
    lockImpl<true>();
}

void Mutex::lockSampledResource()
{
    NFS2_ASSERT(!m_admission && m_name != "ExecutionContext");
    lockImpl<false>();
}

template<bool alwaysMeasure>
void Mutex::lockImpl()
{
    const bool measure = alwaysMeasure || webperf::hasWaitCapture();
    const double began = measure ? webperf::now() : 0.;
    SDL_LockMutex(m_mutex);
    const auto host = SDL_GetCurrentThreadID();
    const auto priorHost = m_hostOwner.load(std::memory_order_relaxed);
    const auto priorEntry = m_ownerEntry;
    if (m_admission && (!m_count || m_hostOwner != host))
    {
        const auto ticket = m_nextTicket++;
#ifdef NFS_NETIPX_MC1_WIRE
        if (m_name == "ExecutionContext" && (mc2trace::peerCall || pauseaudit::entry() == 0x48ed30)
            && mc2trace::observer.load(std::memory_order_relaxed))
            mc2trace::observe(mc2trace::queued, webperf::now(), host, pauseaudit::entry(), ticket);
#endif
        if(m_count && m_queuedObserver)SDL_SignalSemaphore(m_queuedObserver);
        nativewaitaudit::mutex(this,true,m_hostOwner.load(),m_ownerEntry,m_count,unsigned(m_nextTicket-m_servingTicket-(m_count?1:0)));
        // Wait releases ONLY the admission metadata lock. The graphics lease
        // has already retired at the existing pre-VM-unlock hook. No guest
        // memory or graphics state is touched while waiting.
        while (ticket != m_servingTicket || m_count)
            SDL_WaitCondition(m_admission, m_mutex);
    }
    const double acquiredAt = measure ? webperf::now() : 0.;
    const bool vm=m_name=="ExecutionContext";
    if (measure) webperf::sample(vm ? webperf::VmWait : webperf::OtherWait, acquiredAt-began);
#ifdef NFS_WEB_PERFORMANCE
    if(vm && acquiredAt-began>=8)webperf::pacingSpan(webperf::VmWait,began,acquiredAt,priorHost,priorEntry);
#endif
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
#ifdef NFS_NETIPX_MC1_WIRE
        if (vm) {
            if (const auto collect = mc2trace::waitObserver.load(std::memory_order_acquire))
                collect(acquiredAt - began);
            if (mc2trace::peerCall || m_ownerEntry == 0x48ed30)
                mc2trace::observe(mc2trace::acquired, acquiredAt, host, m_ownerEntry, m_servingTicket);
        }
#endif
#ifdef NFS_WEB_PERFORMANCE
        if(vm)webperf::ownerAcquired(acquiredAt,host,m_ownerEntry);
#endif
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
            const double end=webperf::now();
            const double elapsed=end-m_holdStart;
            webperf::ownerReleased(end);
#ifdef NFS_NETIPX_MC1_WIRE
            if (const auto collect = mc2trace::holdObserver.load(std::memory_order_acquire))
                collect(m_holdStart, end, m_hostOwner, m_ownerEntry, m_servingTicket);
#endif
            webperf::sample(webperf::VmHold,elapsed);
            if(elapsed>=16)webperf::pacingSpan(webperf::VmHold,m_holdStart,end);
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

bool Mutex::tryLockUncontendedResource()
{
    if (m_admission || !SDL_TryLockMutex(m_mutex)) return false;
    if (m_count) {
        SDL_UnlockMutex(m_mutex);
        return false;
    }
    m_count = 1;
    m_owner = Thread::currentThreadId();
    m_hostOwner = SDL_GetCurrentThreadID();
    m_ownerEntry = pauseaudit::entry();
    nativewaitaudit::mutex(this,false,m_hostOwner.load(),m_ownerEntry,m_count,0);
    return true;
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
