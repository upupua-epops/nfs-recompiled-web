#include "../experiments/modern-glide3/diagnostics.h"
#include <cassert>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>
#include <iostream>
static std::atomic<uint64_t> reads{0};
static thread_local double timeMs=0;
double emscripten_get_now(){++reads;timeMs+=.125;return timeMs;}
using namespace driver_glide3::diagnostics;
static uint32_t seedFor(bool selected){for(uint32_t n=1;;++n){drawRandomState=n;if(sampleDraw()==selected)return n;}}
static double field(const std::string& text,const char* name){
    const auto draw=text.find("\"draw\":{");assert(draw!=std::string::npos);
    const auto key=std::string("\"")+name+"\":";const auto at=text.find(key,draw);
    assert(at!=std::string::npos && at<text.find('}',draw));return std::stod(text.substr(at+key.size()));
}
int main(){
    snapshot();verbose=false;drawSampling=true;const auto dispatchPhase=dispatchRandomState;
    drawRandomState=seedFor(false);auto before=reads.load();
    {Scope scope(Draw);}assert(reads==before && counts[Draw]==1 && !drawSampledCalls && !drawFullCalls);
    drawRandomState=seedFor(true);
    {Scope scope(Draw);drawSampling=false;}
    assert(reads==before+2 && counts[Draw]==2 && drawSampledCalls==1 && drawSampledNanos==125000);
    {Scope scope(Draw);drawSampling=true;}
    verbose=true;{Scope scope(Draw);verbose=false;}
    {Scope scope(Draw,true);}
    assert(counts[Draw]==5 && drawFullCalls==3 && drawFullNanos==375000 && dispatchRandomState==dispatchPhase);
    std::cout<<"DRAW-PRODUCTION-MIXED:"<<snapshot()<<'\n';
    assert(!counts[Draw] && !drawSampledCalls && !drawFullCalls && !drawFullNanos);
    std::cout<<"DRAW-PRODUCTION-EMPTY:"<<snapshot()<<'\n';
    {Scope a(Draw,true);{Scope b(Draw,true);}}
    assert(counts[Draw]==2 && drawFullCalls==2 && drawFullNanos==500000 && drawObservedMaxNanos==375000);snapshot();
    for(unsigned round=0;round<4;++round){for(unsigned i=0;i<262144;++i){Scope scope(Draw);}}
    assert(counts[Draw]==1048576 && drawSampledCalls>850 && drawSampledCalls<1200);
    snapshot();
    for(unsigned lifetime=0;lifetime<4096;++lifetime){drawRandomState=0;for(unsigned n=0;n<8;++n){Scope scope(Draw);}}
    assert(counts[Draw]==32768 && drawSampledCalls>12 && drawSampledCalls<55);snapshot();
    // Four writers plus one live collector. Counters/durations may appear in
    // adjacent individual snapshots, but none may be lost or fabricated.
    std::mutex mutex;std::condition_variable cv;unsigned ready=0;bool start=false;
    std::atomic<unsigned> done{0};std::vector<std::thread> writers;
    for(unsigned t=0;t<4;++t)writers.emplace_back([&]{
        {std::unique_lock<std::mutex> lock(mutex);++ready;cv.notify_all();cv.wait(lock,[&]{return start;});}
        for(unsigned i=0;i<32768;++i){Scope scope(Draw,(i&1)==0);}
        ++done;
    });
    {std::unique_lock<std::mutex> lock(mutex);cv.wait(lock,[&]{return ready==4;});start=true;cv.notify_all();}
    double n=0,full=0,sampled=0,fullMs=0,sampledMs=0;unsigned snapshots=0;
    auto collect=[&]{const auto s=snapshot();n+=field(s,"n");full+=field(s,"fullyTimedCalls");sampled+=field(s,"sampledCalls");fullMs+=field(s,"fullyTimedDurationMs");sampledMs+=field(s,"sampledDurationMs");++snapshots;};
    do {collect();}while(done.load()!=4);
    for(auto& writer:writers)writer.join();collect();
    assert(n==131072 && full==65536 && sampled>25 && sampled<110);
    assert(fullMs==full*.125 && sampledMs==sampled*.125);
    assert(dispatchRandomState==dispatchPhase && !counts[Dispatch]);
    std::cout<<"DRAW-CONCURRENT-TOTALS n="<<n<<" full="<<full<<" sampled="<<sampled<<" snapshots="<<snapshots<<'\n';
    std::puts("DRAW-SAMPLING-PASS: exact counts, independent selection, no unsampled clocks, full/detail override, latched modes, nesting, short TLS lifetimes and concurrent lossless atomic publication; no mutex in runtime collector, Dispatch unchanged");
}
