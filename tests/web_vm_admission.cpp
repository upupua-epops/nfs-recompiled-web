// Node/WASM, actual SDL pthreads and VM mutex. No game, browser or GL.
#include <lib/mutex.h>
#include <lib/webperformance.h>
#include <lib/pauseaudit.h>
#include <SDL3/SDL.h>
#include <atomic>
#include <cstdio>
#include <vector>
using win32::Mutex;
struct Run {
    Mutex vm{"ExecutionContext"};
    SDL_Semaphore *attempt=SDL_CreateSemaphore(0),*queued=SDL_CreateSemaphore(0);
    std::atomic<unsigned> admitted{0};
    std::atomic<unsigned> draws{0},keyDelivery{0},timerDelivery{0};
    bool fifo=false;
    double keyWait=0,timerWait=0;
    ~Run(){SDL_DestroySemaphore(attempt);SDL_DestroySemaphore(queued);}
};
static int key(void* p){
    auto& r=*static_cast<Run*>(p);win32::pauseaudit::ThreadScope role(0x701000);
    SDL_SignalSemaphore(r.attempt);const auto start=win32::webperf::now();r.vm.lock();
    r.keyWait=win32::webperf::now()-start;if(r.fifo)NFS2_ASSERT(r.admitted==0);r.keyDelivery=1;++r.admitted;r.vm.unlock();return 0;
}
static int timer(void* p){
    auto& r=*static_cast<Run*>(p);win32::pauseaudit::ThreadScope role(0x48ed30);
    SDL_SignalSemaphore(r.attempt);const auto start=win32::webperf::now();r.vm.lock();
    r.timerWait=win32::webperf::now()-start;if(r.fifo)NFS2_ASSERT(r.admitted==1);r.timerDelivery=1;++r.admitted;r.vm.unlock();return 0;
}
static void workload(Run& r){
    // Fixed work in the protected owner. Volatile arithmetic prevents removal;
    // it is not a delay/pacing implementation and changes no native guest code.
    volatile uint32_t result=1;for(unsigned j=0;j<4096;++j)result=result*1664525+1013904223;
    (void)result;++r.draws;
}
static void exercise(bool fair,unsigned round){
    Run r;r.fifo=fair;if(fair)r.vm.enableFairAdmission(r.queued);
    win32::pauseaudit::ThreadScope role(0x702000);
    r.vm.lock();NFS2_ASSERT(r.vm.heldByCurrentThread());
    r.vm.lock();r.vm.unlock();NFS2_ASSERT(r.vm.heldByCurrentThread()); // recursive ownership
    auto* input=SDL_CreateThread(key,"controlled-key",&r);NFS2_ASSERT(input);
    NFS2_ASSERT(SDL_WaitSemaphoreTimeout(r.attempt,10000));
    if(fair){NFS2_ASSERT(SDL_WaitSemaphoreTimeout(r.queued,10000));NFS2_ASSERT(r.vm.waitingCount()==1);}
    auto* clock=SDL_CreateThread(timer,"controlled-timer",&r);NFS2_ASSERT(clock);
    NFS2_ASSERT(SDL_WaitSemaphoreTimeout(r.attempt,10000));
    if(fair){NFS2_ASSERT(SDL_WaitSemaphoreTimeout(r.queued,10000));NFS2_ASSERT(r.vm.waitingCount()==2);}
    const auto began=win32::webperf::now();unsigned barges=0;
    for(unsigned i=0;i<2000;++i){r.vm.unlock();r.vm.lock();if(r.admitted.load()!=2)++barges;workload(r);}
    const auto elapsed=win32::webperf::now()-began;r.vm.unlock();
    int result=1;SDL_WaitThread(input,&result);NFS2_ASSERT(result==0);SDL_WaitThread(clock,&result);NFS2_ASSERT(result==0);
    NFS2_ASSERT(r.keyDelivery==1 && r.timerDelivery==1 && r.draws==2000);
    if(fair)NFS2_ASSERT(barges==0 && r.vm.waitingCount()==0);
    std::printf("VM-ADMISSION-AB round=%u fifo=%u rounds=2000 draws=%u bargesWhileReady=%u keyMs=%.3f timerMs=%.3f workloadMs=%.3f\n",round,unsigned(fair),r.draws.load(),barges,r.keyWait,r.timerWait,elapsed);
}
// Host pthreads deliberately share guest Thread::currentThreadId's default 1;
// the VM must distinguish real host owners despite this alias.
int main(){
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    for(unsigned i=0;i<8;++i){exercise(false,i);exercise(true,i);}
    SDL_Quit();std::puts("VM-ADMISSION-PASS: exact work; ready key/timer admitted before owner reentry; recursive and host ownership; bounded semaphore coordination, no game or pacing change");
}
