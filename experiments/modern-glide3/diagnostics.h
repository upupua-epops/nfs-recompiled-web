#pragma once
#include <atomic>
#include <lib/diagnostic_logging.h>
#include <array>
#include <algorithm>
#include <sstream>
#include <emscripten/emscripten.h>

namespace driver_glide3::diagnostics {
// Shared by serialized guest callers and the browser snapshot reader. No
// allocation, formatting, locks or browser messages on an observed event.
inline std::atomic<bool> groupRanges{true};
// Controlled A/B changes only redundant active-unit selection, never Dispatch.
inline std::atomic<bool> textureUnitReuse{true};
inline std::atomic<bool> verbose{false}, imageDetail{false}, primitiveChecks{false}, clearTrace{false}, bridgeReuse{true}, serializedReuse{true}, batching{true}, deltaState{true}, ownershipReuse{true}, samplerReuse{true};
enum Counter { Triangles, Lines, Sources, States, Uploads, Clears, FrontWrites,
    Swaps, Presents, Finishes, Readbacks, ErrorQueries, UniformQueries, GLRequests,
    Imports, Threads, ClearFront, ClearBack, DrawFront, DrawBack, DepthDraws, BlendDraws, PendingQueries, GLState, GLBind, GLTransfer, GLDraw, GLQuery, GLSync, GLReadback, GLOther, ContextAcquires, ContextReleases, MakeCurrent, NativeScopes, StateApplications, StateReuses, RenderEpochs, EpochYields, HostInterop, TMUQueries, CapabilityQueries, NativeQuad, NativeQuadMesh, NativeTri, NativeTriMesh, NativeTriStrip, NativeTriFan, NativeLine, NativeLineMesh, NativeLineStrip, VertexTransfers, VertexBytes, BatchFlushes, BatchedTriangles, BatchStateBreaks, BatchCapacityBreaks, BatchBoundaries, SourceChanges, SourceReuses, UploadBytes, FullStateApplications, DeltaStateApplications, OwnershipFullChecks, OwnershipReuses, SamplerWrites, SamplerReuses, CounterCount };
enum Timer { Draw, Present, Finish, Readback, Lease, Dispatch, GraphicsGateWait, VertexSubmit, WorldUpdate, NativeBlockPipeline, TimerCount };
inline const char* counterNames[]={"triangles","lines","sources","states","uploads","clears","frontWrites","swaps","presents","finishes","readbacks","errorQueries","uniformQueries","glRequests","imports","threadEvents","clearFront","clearBack","drawFront","drawBack","depthDraws","blendDraws","pendingSwapQueries","glState","glBind","glTransfer","glDraw","glQuery","glSync","glReadback","glOther","contextAcquires","contextReleases","makeCurrentRequests","nativeScopes","stateApplications","stateReuses","renderEpochs","epochYields","hostInterop","tmuQueries","capabilityQueries","nativeQuad","nativeQuadMesh","nativeTri","nativeTriMesh","nativeTriStrip","nativeTriFan","nativeLine","nativeLineMesh","nativeLineStrip","vertexTransfers","vertexBytes","batchFlushes","batchedTriangles","batchStateBreaks","batchCapacityBreaks","batchBoundaries","sourceChanges","sourceReuses","uploadBytes","fullStateApplications","deltaStateApplications","ownershipFullChecks","ownershipReuses","textureSamplerWrites","textureSamplerReuses"};
inline const char* timerNames[]={"draw","present","finish","readback","contextLease","dispatch","graphicsGateWait","vertexSubmit","worldUpdate","nativeBlockPipeline"};
static_assert(sizeof(counterNames)/sizeof(*counterNames)==CounterCount);
static_assert(sizeof(timerNames)/sizeof(*timerNames)==TimerCount);
inline std::array<std::atomic<uint64_t>,CounterCount> counters{};
inline std::array<std::atomic<bool>,CounterCount> reported{};
inline std::array<std::atomic<bool>,3> reportedTMU{};
inline bool reportTMU(unsigned kind){if constexpr(!NFS_DIAGNOSTICS)return false;counters[TMUQueries].fetch_add(1,std::memory_order_relaxed);return verbose || !reportedTMU[kind].exchange(true);}
inline std::array<std::atomic<uint64_t>,TimerCount> counts{},micros{},maximum{};
// Dispatch keeps its existing independent duration policy. Counts remain exact;
// raw full/sample banks handle a detail-mode change even inside a live scope.
inline std::atomic<bool> dispatchSampling{true};
inline constexpr uint32_t DispatchSampleWeight=1024;
inline std::atomic<uint32_t> dispatchThreadSeed{0x41c64e6d};
inline thread_local uint32_t dispatchRandomState=0;
inline bool sampleDispatch(){
    // Independent of cost_audit's root sampler; no periodic frame/primitive alias.
    auto x=dispatchRandomState;
    if(!x){
        // Once per host-thread lifetime. Identical fixed seeds would bias
        // callbacks that retire before their first selected Dispatch.
        x=dispatchThreadSeed.fetch_add(0x9e3779b9,std::memory_order_relaxed);
        x^=x>>16;x*=0x85ebca6b;x^=x>>13;x*=0xc2b2ae35;x^=x>>16;
        if(!x)x=0x6d2b79f5;
    }
    x^=x<<13;x^=x>>17;x^=x<<5;dispatchRandomState=x;
    return (x&(DispatchSampleWeight-1))==0;
}
inline std::atomic<uint64_t> dispatchSampledCalls{0},dispatchFullCalls{0};
inline std::atomic<uint64_t> dispatchSampledNanos{0},dispatchFullNanos{0},dispatchObservedMaxNanos{0};
// Draw duration sampling is independent of Dispatch and cost_audit. The
// completion counter stays exact; unselected scopes do no clock/duration work.
inline std::atomic<bool> drawSampling{true};
inline constexpr uint32_t DrawSampleWeight=1024;
inline std::atomic<uint32_t> drawThreadSeed{0x27d4eb2d};
inline thread_local uint32_t drawRandomState=0;
inline bool sampleDraw(){
    auto x=drawRandomState;
    if(!x){x=drawThreadSeed.fetch_add(0x9e3779b9,std::memory_order_relaxed);x^=x>>16;x*=0x85ebca6b;x^=x>>13;x*=0xc2b2ae35;x^=x>>16;if(!x)x=0x6d2b79f5;}
    x^=x<<13;x^=x>>17;x^=x<<5;drawRandomState=x;return (x&(DrawSampleWeight-1))==0;
}
inline std::atomic<uint64_t> drawSampledCalls{0},drawFullCalls{0};
inline std::atomic<uint64_t> drawSampledNanos{0},drawFullNanos{0},drawObservedMaxNanos{0};
inline std::atomic<uint64_t> lastPresentUs{0};
inline std::atomic<uint64_t> raceGeneration{0},raceConfiguration{0},raceSession{0};
inline std::atomic<unsigned> raceReason{1};
// Only serialized guest execution writes these tags. Readers never wait.
inline void tagRace(unsigned reason,uint64_t configuration,uint64_t session){
    if constexpr(!NFS_DIAGNOSTICS)return;
    if(raceReason.load()==reason && raceConfiguration.load()==configuration && raceSession.load()==session)return;
    raceGeneration.fetch_add(1,std::memory_order_acq_rel);
    raceReason.store(reason,std::memory_order_relaxed);raceConfiguration.store(configuration,std::memory_order_relaxed);raceSession.store(session,std::memory_order_relaxed);
    raceGeneration.fetch_add(1,std::memory_order_release);
}
inline std::array<std::atomic<uint64_t>,9> frameHistogram{};
inline constexpr double frameLimits[]={4,8,16,33,66,128,500,2000};
inline uint64_t add(Counter c){if constexpr(!NFS_DIAGNOSTICS)return 0;return counters[c].fetch_add(1,std::memory_order_relaxed);}
inline void add(Counter c,uint64_t n){if constexpr(!NFS_DIAGNOSTICS)return;counters[c].fetch_add(n,std::memory_order_relaxed);}
inline bool report(Counter c){if constexpr(!NFS_DIAGNOSTICS)return false;const auto previous=add(c);return verbose.load(std::memory_order_relaxed)||(previous==0 && !reported[c].exchange(true,std::memory_order_relaxed));}
struct Scope {
    Timer timer;bool sampled=false,measured=true;double start=0;
    explicit Scope(Timer t,bool forceDrawFull=false):timer(t){
        if constexpr(!NFS_DIAGNOSTICS)return;
        if(t==Dispatch){sampled=dispatchSampling.load(std::memory_order_relaxed) && !verbose.load(std::memory_order_relaxed);measured=!sampled || sampleDispatch();}
        else if(t==Draw){sampled=!forceDrawFull && drawSampling.load(std::memory_order_relaxed) && !verbose.load(std::memory_order_relaxed);measured=!sampled || sampleDraw();}
        if(measured)start=emscripten_get_now();
    }
    ~Scope(){
        if constexpr(!NFS_DIAGNOSTICS)return;
        if(!measured){counts[timer].fetch_add(1,std::memory_order_relaxed);return;} // no clock or duration accounting
        const double elapsed=std::max(0.0,emscripten_get_now()-start);
        counts[timer].fetch_add(1,std::memory_order_relaxed);
        if(timer==Dispatch){
            const uint64_t ns=uint64_t(elapsed*1000000);
            (sampled?dispatchSampledCalls:dispatchFullCalls).fetch_add(1,std::memory_order_relaxed);
            (sampled?dispatchSampledNanos:dispatchFullNanos).fetch_add(ns,std::memory_order_relaxed);
            auto old=dispatchObservedMaxNanos.load(std::memory_order_relaxed);
            while(old<ns && !dispatchObservedMaxNanos.compare_exchange_weak(old,ns,std::memory_order_relaxed)){}
            return;
        }
        if(timer==Draw){
            const uint64_t ns=uint64_t(elapsed*1000000);
            (sampled?drawSampledCalls:drawFullCalls).fetch_add(1,std::memory_order_relaxed);
            (sampled?drawSampledNanos:drawFullNanos).fetch_add(ns,std::memory_order_relaxed);
            auto old=drawObservedMaxNanos.load(std::memory_order_relaxed);
            while(old<ns && !drawObservedMaxNanos.compare_exchange_weak(old,ns,std::memory_order_relaxed)){}
            return;
        }
        const uint64_t us=uint64_t(elapsed*1000);micros[timer].fetch_add(us,std::memory_order_relaxed);auto old=maximum[timer].load(std::memory_order_relaxed);while(old<us&&!maximum[timer].compare_exchange_weak(old,us,std::memory_order_relaxed)){}
    }
};
inline void presented(){
    if constexpr(!NFS_DIAGNOSTICS)return;
    add(Presents);const uint64_t now=uint64_t(emscripten_get_now()*1000),prior=lastPresentUs.exchange(now);
    if(!prior)return;unsigned i=0;const double ms=double(now-prior)/1000;while(i<8 && ms>frameLimits[i])++i;frameHistogram[i].fetch_add(1,std::memory_order_relaxed);
}
inline std::string snapshot(){
    static uint64_t priorGeneration=~uint64_t(0);static double previousNow=0;
    const double now=emscripten_get_now();const auto generation=raceGeneration.load(std::memory_order_acquire);
    const auto config=raceConfiguration.load(),session=raceSession.load();const auto reason=raceReason.load();
    std::ostringstream o;o.precision(15);o<<"{\"nowMs\":"<<now<<",\"windowMs\":"<<(previousNow?now-previousNow:0)<<",\"raceConfiguration\":"<<config<<",\"raceSession\":"<<session<<",\"raceReason\":"<<reason<<",\"batching\":"<<(batching?"true":"false")<<",\"deltaState\":"<<(deltaState?"true":"false")<<",\"ownershipReuse\":"<<(ownershipReuse?"true":"false")<<",\"samplerReuse\":"<<(samplerReuse?"true":"false")<<",\"textureUnitReuse\":"<<(textureUnitReuse?"true":"false")<<",\"rangeGrouping\":"<<(groupRanges?"true":"false")<<",\"detail\":"<<(verbose?"true":"false")<<",\"primitiveChecks\":"<<((primitiveChecks||verbose)?"true":"false")<<",\"timingContract\":\"nested elapsed wall time, includes waits; not CPU-only or GPU time; do not sum\",\"counters\":{";
    for(unsigned i=0;i<CounterCount;++i){if(i)o<<',';o<<'"'<<counterNames[i]<<"\":"<<counters[i].exchange(0);}
    o<<"},\"timingSchema\":4,\"dispatchTimingPolicy\":\"per-thread independent 1/1024; verbose or explicit full-measurement control times all; raw durations only, no population estimate\",\"dispatchSamplingConfigured\":"<<(dispatchSampling?"true":"false")
     <<",\"drawTimingPolicy\":\"per-thread independent 1/1024; verbose, drawTiming=full or forceDrawFull times all; raw durations only, no population estimate\",\"drawSamplingConfigured\":"<<(drawSampling?"true":"false")
     <<",\"timingCollection\":\"independent atomic counters; in-flight durations can cross collection boundaries; Draw and Dispatch have no legacy total/max; single snapshot collector\",\"cpuWallMs\":{";
    for(unsigned i=0;i<TimerCount;++i){if(i)o<<',';o<<'"'<<timerNames[i]<<"\":{\"n\":"<<counts[i].exchange(0);
        if(i==Dispatch){
            const auto samples=dispatchSampledCalls.exchange(0),full=dispatchFullCalls.exchange(0);
            o<<",\"sampledCalls\":"<<samples<<",\"fullyTimedCalls\":"<<full<<",\"sampleWeight\":"<<DispatchSampleWeight
             <<",\"sampledDurationMs\":"<<dispatchSampledNanos.exchange(0)/1000000.0
             <<",\"fullyTimedDurationMs\":"<<dispatchFullNanos.exchange(0)/1000000.0<<",\"observedMaxMs\":";
            const auto max=dispatchObservedMaxNanos.exchange(0);if(samples+full)o<<max/1000000.0;else o<<"null";
            o<<",\"durationSemantics\":\"raw measured subset only; observed maximum is not the population maximum; not comparable to legacy total\"}";
        }else if(i==Draw){
            const auto selected=drawSampledCalls.exchange(0),full=drawFullCalls.exchange(0);
            const auto selectedNs=drawSampledNanos.exchange(0),fullNs=drawFullNanos.exchange(0),max=drawObservedMaxNanos.exchange(0);
            o<<",\"sampledCalls\":"<<selected<<",\"fullyTimedCalls\":"<<full<<",\"sampleWeight\":"<<DrawSampleWeight
             <<",\"sampledDurationMs\":"<<selectedNs/1000000.0<<",\"fullyTimedDurationMs\":"<<fullNs/1000000.0<<",\"observedMaxMs\":";
            if(max || selected+full)o<<max/1000000.0;else o<<"null";
            o<<",\"durationSemantics\":\"raw inclusive measured subset only; observed max is not population max; no extrapolation; independent fields can land in adjacent snapshots\"}";
        }else o<<",\"total\":"<<micros[i].exchange(0)/1000.0<<",\"max\":"<<maximum[i].exchange(0)/1000.0<<'}';
    }
    o<<"},\"presentationBinsMs\":[4,8,16,33,66,128,500,2000,\"overflow\"],\"presentationHist\":[";
    for(unsigned i=0;i<9;++i){if(i)o<<',';o<<frameHistogram[i].exchange(0);}
    const auto endGeneration=raceGeneration.load(std::memory_order_acquire);
    o<<"],\"entireWindowSameActiveConfiguration\":"<<((previousNow && generation==priorGeneration && generation==endGeneration && !(generation&1) && !reason)?"true":"false")<<"}";
    priorGeneration=(generation==endGeneration && !(generation&1))?endGeneration:~uint64_t(0);previousNow=now;return o.str();
}
}
