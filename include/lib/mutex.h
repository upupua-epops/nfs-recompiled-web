#ifndef LIB_MUTEX_H_
#define LIB_MUTEX_H_

#include <lib/winapp.h>
#include <string>
#include <atomic>

namespace win32
{

class Mutex : public GenericResource
{
public:
    Mutex(const char* name);
    ~Mutex();

    void lock();
    // Same blocking SDL acquisition, timed only by an active sampled observer.
    // Resource mutexes only. ExecutionContext always uses lock().
    void lockSampledResource();
    void unlock();
    bool heldByCurrentThread() const;
    // Nonrecursive try for Win32 resource locks. VM admission has no try path.
    bool tryLockUncontendedResource();
    // Opt-in before any guest threads start. Other Win32/resource mutexes
    // retain their existing SDL semantics.
    void enableFairAdmission(SDL_Semaphore* queuedObserver = nullptr);
    unsigned waitingCount() const;
    struct AdmissionSnapshot { uint64_t ownerHost=0; uint32_t ownerEntry=0; unsigned depth=0,waiting=0; double holdMs=0; };
    // Passive diagnostic only: try metadata once; never wait or change admission.
    bool tryAdmissionSnapshot(AdmissionSnapshot&) const;

    x86::reg32 getResourceIndex() const { return m_resourceIndex; }

private:
    template<bool alwaysMeasure> void lockImpl();
    SDL_Mutex*  m_mutex;
    std::string m_name;
    x86::reg32  m_owner;
    x86::reg32  m_count;
    SDL_Condition* m_admission = nullptr;
    SDL_Semaphore* m_queuedObserver = nullptr; // isolated scheduling fixture only
    std::atomic<SDL_ThreadID> m_hostOwner{0};
    uint32_t m_ownerEntry = 0;
    uint64_t m_nextTicket = 0, m_servingTicket = 0;
#ifdef NFS_WEB_PERFORMANCE
    double m_holdStart = 0;
#endif
};

}

#endif

