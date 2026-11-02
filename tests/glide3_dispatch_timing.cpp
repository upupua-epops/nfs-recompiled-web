// Uses the real diagnostics header with a deterministic host clock declaration
// supplied by the test runner, never an alternative production implementation.
#include "../experiments/modern-glide3/diagnostics.h"
#include <cassert>
#include <thread>
#include <vector>
#include <iostream>
static std::atomic<uint64_t> clockReads{0};
static thread_local double fakeTime=0;
double emscripten_get_now(){++clockReads;fakeTime+=.125;return fakeTime;}
using namespace driver_glide3::diagnostics;
static uint32_t seedFor(bool selected){
    for(uint32_t seed=1;;++seed){dispatchRandomState=seed;if(sampleDispatch()==selected)return seed;}
}
int main(){
    snapshot();verbose=false;dispatchSampling=true;
    dispatchRandomState=seedFor(false);const auto before=clockReads.load();
    {Scope s(Dispatch);}assert(clockReads==before && counts[Dispatch]==1 && !dispatchSampledCalls && !dispatchFullCalls);
    dispatchRandomState=seedFor(true);
    {Scope s(Dispatch);dispatchSampling=false;} // mode is latched at entry
    assert(clockReads==before+2 && counts[Dispatch]==2 && dispatchSampledCalls==1 && !dispatchFullCalls);
    assert(dispatchSampledNanos==125000);
    {Scope s(Dispatch);dispatchSampling=true;}
    assert(dispatchFullCalls==1 && dispatchFullNanos==125000);
    verbose=true;dispatchRandomState=seedFor(false);
    {Scope s(Dispatch);verbose=false;}
    assert(dispatchFullCalls==2 && counts[Dispatch]==4);
    std::cout<<"DISPATCH-MIXED:"<<snapshot()<<'\n';
    assert(!counts[Dispatch] && !dispatchSampledCalls && !dispatchFullCalls && !dispatchSampledNanos && !dispatchFullNanos);
    std::cout<<"DISPATCH-EMPTY:"<<snapshot()<<'\n';
    const auto drawReads=clockReads.load();
    {Scope a(Present);{Scope b(Present);}}
    assert(clockReads==drawReads+4 && counts[Present]==2 && micros[Present]==500 && maximum[Present]==375);
    snapshot();
    // Publication does not reset PRNG phase or change exact call accounting.
    uint64_t completed=0,samples=0;constexpr unsigned rounds=4,calls=262144;
    for(unsigned round=0;round<rounds;++round){
        for(unsigned i=0;i<calls;++i){Scope s(Dispatch);}
        completed+=counts[Dispatch].load();samples+=dispatchSampledCalls.load();
        snapshot();
    }
    assert(completed==uint64_t(rounds)*calls && samples>850 && samples<1200);
    // TLS selection and atomic totals: independent real host threads, no loss.
    std::vector<std::thread> workers;
    for(unsigned t=0;t<4;++t)workers.emplace_back([]{for(unsigned i=0;i<65536;++i){Scope s(Dispatch);}});
    for(auto& worker:workers)worker.join();
    assert(counts[Dispatch]==4*65536 && dispatchSampledCalls>150 && dispatchSampledCalls<400 && !dispatchFullCalls);
    std::cout<<"DISPATCH-THREADS:"<<snapshot()<<'\n';
    // Many short TLS lifetimes must not restart an identical unsampled prefix.
    // Exercise the actual first-use path without creating thousands of threads;
    // the preceding real-thread test separately checks TLS and atomic totals.
    for(unsigned lifetime=0;lifetime<4096;++lifetime){
        dispatchRandomState=0;for(unsigned i=0;i<8;++i){Scope s(Dispatch);}
    }
    assert(counts[Dispatch]==32768 && dispatchSampledCalls>12 && dispatchSampledCalls<55);
    snapshot();
    dispatchSampling=false;
    {Scope outer(Dispatch);{Scope inner(Dispatch);}}
    assert(counts[Dispatch]==2 && dispatchFullCalls==2 && dispatchFullNanos==500000 && dispatchObservedMaxNanos==375000);
    std::cout<<"DISPATCH-FULL:"<<snapshot()<<'\n';
    std::puts("DISPATCH-TIMING-PASS: exact counts, no unsampled clocks, independent TLS selection, detail/full/mixed modes, nested inclusive timing, publication reset and unchanged other timers");
}
