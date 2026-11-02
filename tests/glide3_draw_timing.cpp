#include "../experiments/modern-glide3/draw_timing_experiment.h"
#include <thread>
#include <vector>
#include <iostream>
static std::atomic<uint64_t> clockReads{0};
static thread_local double fakeTime=0;
double emscripten_get_now(){++clockReads;fakeTime+=.125;return fakeTime;}
namespace d=driver_glide3::diagnostics;
namespace t=driver_glide3::draw_timing;
static uint32_t seedFor(bool selected){for(uint32_t s=1;;++s){t::randomState=s;if(t::select()==selected)return s;}}
int main(){
    t::snapshot();d::verbose=false;t::mode=t::Mode::Sampled;
    const auto dispatchPhase=d::dispatchRandomState;
    t::randomState=seedFor(false);auto before=clockReads.load();
    {t::Scope scope;}assert(clockReads==before && d::counts[d::Draw]==1 && t::population==1 && !t::samples);
    t::randomState=seedFor(true);
    {t::Scope scope;t::mode=t::Mode::CountOnly;}
    assert(clockReads==before+2 && d::counts[d::Draw]==2 && t::samples==1 && t::nanos==125000);
    before=clockReads.load();{t::Scope scope;t::mode=t::Mode::Full;}
    assert(clockReads==before && d::counts[d::Draw]==3 && t::countOnly==1);
    {t::Scope outer;{t::Scope inner;}}
    assert(d::counts[d::Draw]==5 && d::drawFullNanos==500000 && d::drawObservedMaxNanos==375000);
    t::mode=t::Mode::Sampled;d::verbose=true;
    {t::Scope scope;d::verbose=false;}
    assert(d::counts[d::Draw]==6 && d::drawFullNanos==625000);
    assert(d::dispatchRandomState==dispatchPhase && !d::counts[d::Dispatch]);
    std::cout<<"DRAW-MIXED:"<<t::snapshot()<<'\n';
    assert(!d::counts[d::Draw] && !t::population && !t::samples && !t::nanos && !t::countOnly);
    std::cout<<"DRAW-EMPTY:"<<t::snapshot()<<'\n';
    uint64_t n=0,selected=0;
    for(unsigned round=0;round<4;++round){
        for(unsigned i=0;i<262144;++i){t::Scope scope;}
        n+=d::counts[d::Draw].load();selected+=t::samples.load();t::snapshot();
    }
    assert(n==4*262144 && selected>850 && selected<1200);
    std::vector<std::thread> workers;
    for(unsigned i=0;i<4;++i)workers.emplace_back([]{for(unsigned n=0;n<65536;++n){t::Scope scope;}});
    for(auto& worker:workers)worker.join();
    assert(d::counts[d::Draw]==262144 && t::population==262144 && t::samples>150 && t::samples<400);
    std::cout<<"DRAW-THREADS:"<<t::snapshot()<<'\n';
    for(unsigned i=0;i<4096;++i){t::randomState=0;for(unsigned n=0;n<8;++n){t::Scope scope;}}
    assert(d::counts[d::Draw]==32768 && t::samples>12 && t::samples<55);t::snapshot();
    d::dispatchSampling=false;{d::Scope scope(d::Dispatch);}
    assert(d::counts[d::Dispatch]==1 && d::dispatchFullCalls==1 && d::dispatchFullNanos==125000);
    std::cout<<"DRAW-DISPATCH-UNCHANGED:"<<t::snapshot()<<'\n';
    std::puts("DRAW-TIMING-PASS: exact original counts, no unsampled clocks, original full Scope, detail override, latched modes, nested timing, independent TLS sampling, quiescent reset and real threads; Dispatch unchanged");
}
