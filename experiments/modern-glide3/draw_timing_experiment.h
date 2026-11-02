#pragma once
#ifndef GLIDE3_DRAW_TIMING_AB
#error "Draw timing experiment is permitted only in the isolated loader harness"
#endif
#include "diagnostics.h"
#include <optional>
#include <cassert>

// Historical probe-only wrapper. Full now explicitly forces the production
// Scope to full timing; it must not inherit the new sampled Draw default.
namespace driver_glide3::draw_timing {
enum class Mode { Full, Sampled, CountOnly };
inline std::atomic<Mode> mode{Mode::Full};
inline constexpr uint32_t Weight=1024;
inline std::atomic<uint32_t> threadSeed{0x27d4eb2d};
inline thread_local uint32_t randomState=0;
inline thread_local unsigned depth=0;
inline std::atomic<uint64_t> population{0},countOnly{0},samples{0},nanos{0},maximum{0};
inline bool select(){
    auto x=randomState;
    if(!x){x=threadSeed.fetch_add(0x9e3779b9,std::memory_order_relaxed);x^=x>>16;x*=0x85ebca6b;x^=x>>13;x*=0xc2b2ae35;x^=x>>16;if(!x)x=0x6d2b79f5;}
    x^=x<<13;x^=x>>17;x^=x<<5;randomState=x;return (x&(Weight-1))==0;
}
class Scope {
    Mode policy;bool measured=false;double start=0;
    std::optional<diagnostics::Scope> full;
public:
    Scope():policy(diagnostics::verbose.load(std::memory_order_relaxed)?Mode::Full:mode.load(std::memory_order_relaxed)){
        ++depth;
        if(policy==Mode::Full)full.emplace(diagnostics::Draw,true);
        else if(policy==Mode::Sampled && (measured=select()))start=emscripten_get_now();
    }
    ~Scope(){
        if(policy==Mode::Full){full.reset();--depth;return;}
        if(policy==Mode::Sampled){
            if(measured){
                const auto ns=uint64_t(std::max(0.,emscripten_get_now()-start)*1000000);
                samples.fetch_add(1,std::memory_order_relaxed);nanos.fetch_add(ns,std::memory_order_relaxed);
                auto old=maximum.load(std::memory_order_relaxed);while(old<ns && !maximum.compare_exchange_weak(old,ns,std::memory_order_relaxed)){}
            }
            population.fetch_add(1,std::memory_order_relaxed);
        }else countOnly.fetch_add(1,std::memory_order_relaxed);
        // Preserve the original exact completion counter for every mode.
        diagnostics::counts[diagnostics::Draw].fetch_add(1,std::memory_order_relaxed);--depth;
    }
    Scope(const Scope&)=delete;
};
inline const char* name(Mode m){return m==Mode::Full?"full":m==Mode::Sampled?"sampled":"count-only-control";}
// Called only between completed frames or after joining all test writers.
// It is NOT a new concurrent game snapshot protocol. Replace the legacy Draw
// total/max object so sampled/count-only records can never masquerade as full.
inline std::string snapshot(){
    assert(!depth);
    const auto n=diagnostics::counts[diagnostics::Draw].load();
    const auto fullNs=diagnostics::drawFullNanos.load(),maxNs=diagnostics::drawObservedMaxNanos.load();
    auto result=diagnostics::snapshot();
    const auto pop=population.exchange(0),only=countOnly.exchange(0),measured=samples.exchange(0);
    const auto duration=nanos.exchange(0),max=maximum.exchange(0);assert(pop+only<=n && measured<=pop);
    std::ostringstream out;out.precision(15);
    out<<"\"draw\":{\"n\":"<<n<<",\"fullyTimedCalls\":"<<n-pop-only<<",\"sampledPopulation\":"<<pop
       <<",\"countOnlyControlCalls\":"<<only<<",\"sampledCalls\":"<<measured<<",\"sampleWeight\":"<<Weight
       <<",\"fullyTimedDurationMs\":"<<fullNs/1000000.0<<",\"sampledDurationMs\":"<<duration/1000000.0
       <<",\"fullyTimedMaxMs\":"<<maxNs/1000000.0<<",\"sampledObservedMaxMs\":";
    if(measured)out<<max/1000000.0;else out<<"null";
    out<<",\"durationSemantics\":\"full production nanosecond accumulator; raw sampled subset in ns accumulator; count-only is no duration measurement; no extrapolation\"}";
    const auto begin=result.find("\"draw\":{");assert(begin!=std::string::npos);
    const auto end=result.find('}',begin);assert(end!=std::string::npos);result.replace(begin,end-begin+1,out.str());
    const auto schema=result.find("\"timingSchema\":4");assert(schema!=std::string::npos);
    result.replace(schema,std::string("\"timingSchema\":4").size(),"\"timingSchema\":3,\"underlyingProductionTimingSchema\":4,\"drawTimingExperiment\":\"isolated-only; quiescent snapshots; exact original counts; Full forces production Scope(Draw,true)\"");
    return result;
}
}
