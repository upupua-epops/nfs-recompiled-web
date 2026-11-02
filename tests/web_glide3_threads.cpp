#include <lib/winapp.h>
#include <lib/thread.h>
#include <lib/webperformance.h>
#include <SDL3/SDL.h>
#include "../experiments/modern-glide3/tls_runtime.h"
#include "../experiments/modern-glide3/vertex_batch.h"
#include "../experiments/modern-glide3/epoch_ownership.h"
#include <atomic>
#include <cstdio>
static x86::reg8 image[4096]{};
static DriverTLS tls;
static uint32_t slot;
static uint32_t parentFS;
static uint32_t rangeAcrossThreads;
static SDL_Semaphore* done;
static std::atomic<unsigned> starts{0},finishes{0},yields{0};
static SDL_Mutex* graphicsGate;
static SDL_Semaphore *hostWaiting,*hostActive,*childAttempt;
static std::atomic<SDL_ThreadID> graphicsOwner{0};
static driver_glide3::VertexBatch pendingVertices; // controlled logical queue, not GL
static std::atomic<unsigned> queueRetirements{0};
static uint32_t graphicsFS=0;
static void releaseGraphics(win32::WinApplication& app,const x86::CPU& cpu){
    NFS2_ASSERT(app.executionContextHeld(cpu));
    if(graphicsOwner.load()==SDL_GetCurrentThreadID()){
        NFS2_ASSERT(pendingVertices.size()==3);pendingVertices.clear();++queueRetirements;
        graphicsOwner=0;graphicsFS=0;++yields;SDL_UnlockMutex(graphicsGate);
    }
}
static void beginGraphics(win32::WinApplication& app,const x86::CPU& cpu){
    NFS2_ASSERT(app.executionContextHeld(cpu));SDL_LockMutex(graphicsGate);
    NFS2_ASSERT(!graphicsOwner.load());graphicsOwner=SDL_GetCurrentThreadID();
    graphicsFS=cpu.efs;
    bool reused=false;auto full=[&]{return app.executionContextHeld(cpu);};
    NFS2_ASSERT(driver_glide3::epochOwnershipHeld(true,graphicsOwner.load(),SDL_GetCurrentThreadID(),graphicsFS,cpu.efs,true,full,reused) && reused);
    NFS2_ASSERT(!driver_glide3::epochOwnershipHeld(true,graphicsOwner.load(),SDL_GetCurrentThreadID(),graphicsFS,cpu.efs+4096,true,full,reused));
    NFS2_ASSERT(pendingVertices.empty());NFS2_ASSERT(pendingVertices.append({}));
}
static void interop(win32::WinApplication&,bool begin){
    if(begin){SDL_SignalSemaphore(hostWaiting);SDL_LockMutex(graphicsGate);NFS2_ASSERT(!graphicsOwner.load() && pendingVertices.empty());}
    else SDL_UnlockMutex(graphicsGate);
}
static int hostRenderer(void* base){
    auto& app=*static_cast<win32::WinApplication*>(base);app.hostGraphicsInterop(true);
    SDL_SignalSemaphore(hostActive);NFS2_ASSERT(SDL_WaitSemaphoreTimeout(childAttempt,10000));
    app.hostGraphicsInterop(false);return 0; // releases gate BEFORE any VM reacquire
}
class App:public win32::WinApplication {
public:App(bool fair):WinApplication("thread-contract.exe",0x400000,{{image,0x400000,4096}}) {if(fair)enableFairExecutionAdmission();}
};
static void lifecycle(win32::WinApplication& app,x86::CPU& cpu,bool start) {
    NFS2_ASSERT(app.getMemory<uint32_t>(cpu.efs+4)==win32::Thread::currentThreadId());
    NFS2_ASSERT(app.executionContextHeld(cpu));
    if(start) {tls.start(cpu.efs);++starts;}else {tls.finish(cpu.efs);++finishes;}
}
static void child(win32::WinApplication* app,x86::CPU& cpu) {
    const std::array<uint32_t,3> ranges={rangeAcrossThreads,rangeAcrossThreads+16,rangeAcrossThreads+32};
    NFS2_ASSERT(win32::MemMap::containsRanges(ranges.data(),3,16)==7);
    uint32_t value=9;NFS2_ASSERT(tls.get(cpu.efs,slot,value) && value==0);
    NFS2_ASSERT(win32::Thread::currentThreadId()!=1 && app->getMemory<uint32_t>(cpu.efs+4)!=1);
    NFS2_ASSERT(tls.set(cpu.efs,slot,0x2222));
    auto foreign=cpu;foreign.efs=parentFS;NFS2_ASSERT(!app->executionContextHeld(foreign));
    SDL_SignalSemaphore(childAttempt);beginGraphics(*app,cpu);
    SDL_SignalSemaphore(done);cpu.eax=0; // VM retirement hook releases this lease

}
static void parent(win32::WinApplication* app,x86::CPU& cpu) {
    win32::MemMap liveRanges(4096);rangeAcrossThreads=liveRanges.getBlockStart();
    uint32_t value=9;NFS2_ASSERT(tls.get(cpu.efs,slot,value) && value==0);
    NFS2_ASSERT(tls.set(cpu.efs,slot,0x1111));
    parentFS=cpu.efs;
    // Recursive unlock is conservative: release graphics even while an outer
    // VM lock remains. A subsequent epoch never inherits the former state.
    app->lockContext(cpu);beginGraphics(*app,cpu);app->unlockContext(cpu);
    NFS2_ASSERT(!graphicsOwner.load() && app->executionContextHeld(cpu));
    beginGraphics(*app,cpu);
    for(unsigned round=0;round<4;++round){
        unsigned fullChecks=0;const bool reuse=round&1;const auto began=win32::webperf::now();
        for(unsigned i=0;i<32768;++i){bool reused=false;
            NFS2_ASSERT(driver_glide3::epochOwnershipHeld(reuse,graphicsOwner.load(),SDL_GetCurrentThreadID(),graphicsFS,cpu.efs,true,
                [&]{++fullChecks;return app->executionContextHeld(cpu);},reused));
        }
        const double elapsed=win32::webperf::now()-began;NFS2_ASSERT(fullChecks==(reuse?0u:32768u));
        std::printf("[epoch-ownership-AB] round=%u reuse=%u checks=32768 fullVMValidations=%u elapsedMs=%.3f realVMAndThread=1 noGL=1 noGame=1\n",round,unsigned(reuse),fullChecks,elapsed);
    }
    auto* host=SDL_CreateThread(hostRenderer,"controlled-host-renderer",app);NFS2_ASSERT(host);
    NFS2_ASSERT(SDL_WaitSemaphoreTimeout(hostWaiting,10000));
    app->unlockContext(cpu); // host can now own graphics WITHOUT owning the VM
    NFS2_ASSERT(SDL_WaitSemaphoreTimeout(hostActive,10000));app->lockContext(cpu);
    win32::Thread worker(app,0x70001000,0,0);
    app->unlockContext(cpu);NFS2_ASSERT(!app->executionContextHeld(cpu));NFS2_ASSERT(SDL_WaitSemaphoreTimeout(done,10000));app->lockContext(cpu);
    // Reacquiring the VM lock orders the child's context retirement before
    // inspection. No sleep-based attempt to guess a scheduling interleaving.
    NFS2_ASSERT(tls.get(cpu.efs,slot,value) && value==0x1111);
    NFS2_ASSERT(tls.contextCount()==1 && starts.load()==finishes.load()+1);
    int result=1;SDL_WaitThread(host,&result);NFS2_ASSERT(result==0 && !graphicsOwner.load());
    // unmark uses the same pre-unlock ordering. Restore this test context so
    // the ordinary runThread retirement still has its required marked lock.
    win32::Mutex* marked=app->getMemory<win32::Mutex*>(cpu.efs+8);
    beginGraphics(*app,cpu);app->unmarkContext(cpu);NFS2_ASSERT(!graphicsOwner.load() && !app->executionContextHeld(cpu));
    app->getMemory<win32::Mutex*>(cpu.efs+8)=marked;app->lockContext(cpu);
    cpu.eax=0;
}
int main() {
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));done=SDL_CreateSemaphore(0);NFS2_ASSERT(done);
    graphicsGate=SDL_CreateMutex();hostWaiting=SDL_CreateSemaphore(0);hostActive=SDL_CreateSemaphore(0);childAttempt=SDL_CreateSemaphore(0);
    slot=tls.allocate();NFS2_ASSERT(slot!=0xffffffff);
    for(bool fair:{false,true}){
        App app(fair);app.setThreadLifecycle(lifecycle);app.setExecutionRelease(releaseGraphics);app.setGraphicsInterop(interop);
        app.registerMethod(0x70001000,{"real child thread TLS",child});
        app.registerMethod(0x70002000,{"real parent thread TLS",parent});
        for(unsigned i=0;i<2;++i){x86::CPU cpu{};app.runThread(cpu,0x70002000);NFS2_ASSERT(tls.contextCount()==0);
            const std::array<uint32_t,3> stale={rangeAcrossThreads,rangeAcrossThreads+16,rangeAcrossThreads+32};
            NFS2_ASSERT(win32::MemMap::containsRanges(stale.data(),3,16)==0);}
    }
    NFS2_ASSERT(starts==8 && finishes==8 && yields==16 && queueRetirements==16);NFS2_ASSERT(tls.release(slot));
    SDL_DestroySemaphore(hostWaiting);SDL_DestroySemaphore(hostActive);SDL_DestroySemaphore(childAttempt);SDL_DestroyMutex(graphicsGate);SDL_DestroySemaphore(done);SDL_Quit();
    std::puts("GLIDE3-THREAD-INTEGRATION-PASS: real SDL/guest child threads, FS+4, TLS isolation, explicit semaphore and VM ordering, context retirement/reuse, pre-unlock/unmark and recursive boundaries, serialized foreign host renderer gate without lock inversion; no game or GL");
}
