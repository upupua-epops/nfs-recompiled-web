#ifdef NFS_GLIDE3_RACE_PERFORMANCE
#include "race-performance/cost_audit.h"
#else
#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <sstream>
#include <cassert>

namespace driver_glide3::cost {
// Writers and snapshot() execute under the existing guest VM serialization
// (or the single-threaded isolated harness). No browser access to this bank.
// Tags/stacks are host-thread local: a yielded producer cannot tag another
// thread's commands. Nothing here owns guest memory or changes GL ordering.
enum Category { Unknown, TrackMain, TrackMirror, TrackOther, VehicleMain,
                VehicleMirror, VehicleOther, Mixed, CategoryCount };
enum Operation { NativeDraw, Contract, Ranges, Decode, Prepare, Submit, OperationCount };
inline const char* categoryNames[]={"unknown","track-main","track-mirror","track-other-view",
    "vehicle-pipeline-main","vehicle-pipeline-mirror","vehicle-pipeline-other-view","mixed-batch"};
inline const char* operationNames[]={"translated-native-draw","glide-contract","guest-ranges",
    "guest-decode","draw-prepare","batch-submit"};
using Waits=std::array<double,3>;
struct Hooks { double (*now)()=nullptr;Waits (*waits)()=nullptr;void (*sampling)(bool)=nullptr; };
inline Hooks hooks;
inline bool enabled=true;
inline bool calibrationOnly=false;
inline std::array<std::array<double,2>,OperationCount> emptyBaseline{};
inline double calibrationWallMs=0;
inline constexpr unsigned SampleWeight=1024;
struct Work {uint64_t primitives=0,triangles=0,lines=0,draws=0,batches=0,vertices=0;double producerMs=0;uint64_t producers=0;};
struct Timing {uint64_t calls=0,samples=0,crossWindow=0;double inclusive=0,exclusive=0;Waits wait{},selfWait{};};
struct Bank {std::array<Work,CategoryCount> work{};std::array<std::array<Timing,OperationCount>,CategoryCount> time{};uint64_t tags=0,misses=0,overflow=0,ambiguous=0,mixedBatches=0,direct=0,directConflicts=0;};
inline Bank bank;
inline double windowStart=0;
inline uint64_t configuration=0,session=0,generation=0,windowGeneration=0;inline unsigned reason=1;
inline void tag(unsigned r,uint64_t c,uint64_t s){if(r!=reason || c!=configuration || s!=session){++generation;reason=r;configuration=c;session=s;}}
inline thread_local Category producer=Unknown,current=Unknown;
inline thread_local Category directCategory=Unknown;
// Only inserted at pinned vehicle callsites that close their freshly built
// local list and execute it synchronously via 0x49c420 -> 0x434950.
struct DirectScope {Category prior;DirectScope():prior(directCategory){directCategory=producer;}~DirectScope(){directCategory=prior;}};
struct Current {Category prior;explicit Current(Category c):prior(current){current=c;}~Current(){current=prior;}};
inline thread_local uint32_t randomState=0x9e3779b9;
inline thread_local unsigned gateDepth=0;
inline thread_local bool selected=false;
struct Sample;inline thread_local Sample* parent=nullptr;
inline double now(){return hooks.now?hooks.now():0;}
inline Waits waits(){return hooks.waits?hooks.waits():Waits{};}
inline bool choose(){if(calibrationOnly)return true;uint32_t x=randomState;x^=x<<13;x^=x>>17;x^=x<<5;randomState=x;return (x&(SampleWeight-1))==0;}
struct Sample {
    Operation operation;Category category;bool live=false,measured=false,root=false;
    Sample* outer=nullptr;double start=0,children=0;Waits before{},childWait{};
    explicit Sample(Operation op):operation(op),category(current){
        if(!enabled)return;live=true;root=gateDepth++==0;
        if(root){selected=choose();if(selected && hooks.sampling)hooks.sampling(true);}
        ++bank.time[category][operation].calls;
        measured=selected;if(!measured)return;
        outer=parent;parent=this;before=waits();start=now();
    }
    ~Sample(){
        if(!live)return;
        if(measured){
            const double elapsed=std::max(0.,now()-start);const auto after=waits();
            auto& t=bank.time[category][operation];++t.samples;if(start<windowStart)++t.crossWindow;
            t.inclusive+=elapsed;t.exclusive+=std::max(0.,elapsed-children);
            for(unsigned i=0;i<3;++i){const double d=std::max(0.,after[i]-before[i]);t.wait[i]+=d;t.selfWait[i]+=std::max(0.,d-childWait[i]);if(outer)outer->childWait[i]+=d;}
            if(outer)outer->children+=elapsed;parent=outer;
        }
        --gateDepth;if(root){if(selected && hooks.sampling)hooks.sampling(false);selected=false;}
    }
    Sample(const Sample&)=delete;
};
inline Category category(unsigned kind,uint32_t view){
    if(!kind)return Unknown;
    const unsigned slot=view==0x5dd0e0?0:view==0x5dd134?1:2;
    return Category((kind==1?TrackMain:VehicleMain)+slot);
}
struct Producer {
    Category previousProducer=Unknown,previousCurrent=Unknown,value=Unknown;double start=0;bool live=false;
    Producer(unsigned kind=0,uint32_t view=0){activate(kind,view);}
    void activate(unsigned kind,uint32_t view){if(!enabled || !kind)return;assert(!live);live=true;previousProducer=producer;previousCurrent=current;value=category(kind,view);producer=current=value;start=now();}
    void finish(){if(live){auto& w=bank.work[value];w.producerMs+=std::max(0.,now()-start);++w.producers;producer=previousProducer;current=previousCurrent;live=false;}}
    ~Producer(){finish();}
};
// Bounded provenance only. Full/ambiguous tables lose attribution, never data.
struct Node {uint32_t address=0,epoch=0;Category value=Unknown;bool pending=false,ambiguous=false;};
inline std::array<Node,16384> nodes{};inline uint32_t epoch=1;
inline void nextFrame(){if(!enabled)return;if(++epoch==0){nodes={};epoch=1;}}
inline size_t slot(uint32_t address){return ((address>>2)*2654435761u)&(nodes.size()-1);}
inline void queue(uint32_t address){
    if(!enabled || !address)return;
    const auto first=slot(address);
    for(unsigned i=0;i<8;++i){auto& n=nodes[(first+i)&(nodes.size()-1)];
        if(n.epoch!=epoch || n.address==address){
            if(n.epoch==epoch && n.address==address && n.pending && n.value!=producer){if(!n.ambiguous)++bank.ambiguous;n.ambiguous=true;n.value=Unknown;}
            else if(!n.pending || n.epoch!=epoch)n={address,epoch,producer,true,false};
            ++bank.tags;return;}}
    ++bank.overflow;
}
inline Category lookup(uint32_t address,bool* conflicted=nullptr){
    if(conflicted)*conflicted=false;
    const auto first=slot(address);
    for(unsigned i=0;i<8;++i){auto& n=nodes[(first+i)&(nodes.size()-1)];if(n.epoch!=epoch)break;if(n.address==address){if(conflicted)*conflicted=n.ambiguous;const auto value=n.pending && !n.ambiguous?n.value:Unknown;n.pending=false;n.value=Unknown;n.ambiguous=false;if(value==Unknown)++bank.misses;return value;}}
    ++bank.misses;return Unknown;
}
struct Emission {
    Category previous;explicit Emission(uint32_t address):previous(current){if(enabled){
        bool conflict=false;current=lookup(address,&conflict);
        if(directCategory!=Unknown){
            if(conflict || (current!=Unknown && current!=directCategory)){current=Unknown;++bank.directConflicts;}
            else {current=directCategory;++bank.direct;}
        }
    }}
    ~Emission(){current=previous;}
};
inline void primitive(bool line,unsigned vertices){if(enabled){auto& w=bank.work[current];++w.primitives;if(line)++w.lines;else ++w.triangles;w.vertices+=vertices;}}
inline Category merge(Category a,Category b){return a==b?a:Mixed;}
inline void submitted(Category c,bool batch){if(enabled){++bank.work[c].draws;if(batch){++bank.work[c].batches;if(c==Mixed)++bank.mixedBatches;}}}
inline void reset(double start){bank={};windowStart=start;windowGeneration=generation;}
inline void calibrate(bool groupedRanges=false){
    // Startup-only empty hierarchy. Quantifies conditional sampling bias and
    // timer/recording granularity; never silently subtract it from real data.
    const bool prior=enabled;enabled=true;calibrationOnly=true;reset(now());
    const double began=now();
    for(unsigned i=0;i<8192;++i){Sample n(NativeDraw);{Sample c(Contract);
        if(groupedRanges){Sample r(Ranges);}
        for(unsigned v=0;v<3;++v){if(!groupedRanges){Sample r(Ranges);}{Sample d(Decode);}}
        {Sample p(Prepare);{Sample s(Submit);}}
    }}
    calibrationWallMs=std::max(0.,now()-began);
    for(unsigned o=0;o<OperationCount;++o){const auto& t=bank.time[Unknown][o];if(t.samples)emptyBaseline[o]={t.inclusive/t.samples,t.exclusive/t.samples};}
    calibrationOnly=false;enabled=prior;reset(now());
}
inline std::string snapshot(double end){
    std::ostringstream s;s.precision(15);
    s<<"{\"startMonotonicMs\":"<<windowStart<<",\"endMonotonicMs\":"<<end<<",\"raceConfiguration\":"<<configuration<<",\"raceSession\":"<<session<<",\"raceReason\":"<<reason<<",\"entireWindowSameActiveConfiguration\":"<<((!reason && windowGeneration==generation)?"true":"false")
     <<",\"sampleWeight\":"<<SampleWeight<<",\"timing\":\"sampled inclusive/exclusive elapsed, not GPU or exclusive CPU; waits are subsets; raw sample ms includes observer bias, compare empty baseline before extrapolating; producer elapsed separate and inclusive\",\"emptyBaselineInclusiveExclusiveMsPerSample\":[";
    for(unsigned o=0;o<OperationCount;++o){if(o)s<<',';s<<'['<<emptyBaseline[o][0]<<','<<emptyBaseline[o][1]<<']';}
    s<<"],\"startupCalibrationWallMs\":"<<calibrationWallMs<<",\"categories\":[";
    for(unsigned c=0;c<CategoryCount;++c){if(c)s<<',';s<<'"'<<categoryNames[c]<<'"';}
    s<<"],\"workColumns\":[\"primitives\",\"triangles\",\"lines\",\"draws\",\"batches\",\"inputVertices\",\"producerCalls\",\"producerInclusiveMs\"],\"work\":[";
    for(unsigned c=0;c<CategoryCount;++c){if(c)s<<',';const auto& w=bank.work[c];s<<'['<<w.primitives<<','<<w.triangles<<','<<w.lines<<','<<w.draws<<','<<w.batches<<','<<w.vertices<<','<<w.producers<<','<<w.producerMs<<']';}
    s<<"],\"operations\":[";for(unsigned o=0;o<OperationCount;++o){if(o)s<<',';s<<'"'<<operationNames[o]<<'"';}
    s<<"],\"timingColumns\":[\"category\",\"operation\",\"calls\",\"samples\",\"inclusiveSampleMs\",\"exclusiveSampleMs\",\"vmAcquireSampleMs\",\"mutexAcquireSampleMs\",\"legacyProxySampleMs\",\"selfVmAcquireSampleMs\",\"selfMutexAcquireSampleMs\",\"selfLegacyProxySampleMs\",\"crossWindowSamples\"],\"timings\":[";
    bool first=true;for(unsigned c=0;c<CategoryCount;++c)for(unsigned o=0;o<OperationCount;++o){const auto& t=bank.time[c][o];if(!t.calls && !t.samples)continue;if(!first)s<<',';first=false;
        s<<'['<<c<<','<<o<<','<<t.calls<<','<<t.samples<<','<<t.inclusive<<','<<t.exclusive;for(auto w:t.wait)s<<','<<w;for(auto w:t.selfWait)s<<','<<w;s<<','<<t.crossWindow<<']';}
    s<<"],\"queuedTagWrites\":"<<bank.tags<<",\"unknownNodes\":"<<bank.misses<<",\"tagTableOverflow\":"<<bank.overflow<<",\"ambiguousNodes\":"<<bank.ambiguous<<",\"mixedBatches\":"<<bank.mixedBatches<<",\"directListNodes\":"<<bank.direct<<",\"directListConflicts\":"<<bank.directConflicts<<'}';
    const auto text=s.str();reset(end);return text;
}
}
#endif
