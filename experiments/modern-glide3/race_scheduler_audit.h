#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
#include <sstream>
namespace driver_glide3 {
struct SchedulerSample {
    // Native reset counter, input sequence, 42dc60 signal count, its /2
    // divider, accepted input-frame tokens, world ticks. Only the latter has
    // established seconds (ticks/64); the others are independent stage counts.
    std::array<uint32_t,6> counts{};
    uint64_t updates=0,presents=0;
    uint32_t inputConsumed=0,target=0,cursor=0,deadline=0,hostTicks=0,step16=0;
};
struct SchedulerTotals {
    std::array<uint64_t,6> advances{};
    uint64_t samples=0,clockHookMismatches=0,counterResets=0,inputResyncs=0;
    uint32_t maxInputBacklog=0,maxResyncGap=0,maxDeadlineDebtMs=0,maxTargetMinusCursor=0;
    std::array<uint64_t,10> updatesPerSwap{};
    std::string json() const{
        std::ostringstream o;o<<"{\"samples\":"<<samples<<",\"stageAdvances\":[";
        for(unsigned i=0;i<advances.size();++i){if(i)o<<',';o<<advances[i];}
        o<<"],\"clockHookMismatches\":"<<clockHookMismatches<<",\"counterResets\":"<<counterResets
         <<",\"inputResyncs\":"<<inputResyncs<<",\"maxResyncGap\":"<<maxResyncGap<<",\"maxInputBacklog\":"<<maxInputBacklog
         <<",\"maxNativeDeadlineDebtMs\":"<<maxDeadlineDebtMs<<",\"maxTargetMinusCursor\":"<<maxTargetMinusCursor<<",\"updatesPerSwapBins0To8AndOverflow\":[";
        for(unsigned i=0;i<updatesPerSwap.size();++i){if(i)o<<',';o<<updatesPerSwap[i];}o<<"]}";return o.str();
    }
};
class SchedulerAudit {
    SchedulerSample previous{};bool started=false,haveSwap=false;uint64_t previousSwapUpdates=0;
public:
    SchedulerTotals total{},window{};
    SchedulerSample last{};
    void pause(){started=haveSwap=false;}
    void resync(uint32_t gap){for(auto* t:{&total,&window}){++t->inputResyncs;t->maxResyncGap=std::max(t->maxResyncGap,gap);}}
    void sample(const SchedulerSample& s){
        last=s;
        if(!started){previous=s;started=true;return;}
        bool reset=s.updates<previous.updates || s.presents<previous.presents;
        for(unsigned i=0;i<s.counts.size();++i)reset=reset || s.counts[i]<previous.counts[i];
        for(auto* t:{&total,&window}){
            ++t->samples;
            if(reset){++t->counterResets;continue;}
            for(unsigned i=0;i<s.counts.size();++i)t->advances[i]+=s.counts[i]-previous.counts[i];
            if(s.counts[5]-previous.counts[5]!=s.updates-previous.updates)++t->clockHookMismatches;
            auto positive=[](uint32_t a,uint32_t b){const auto delta=int32_t(a-b);return delta>0?uint32_t(delta):0u;};
            t->maxInputBacklog=std::max(t->maxInputBacklog,positive(s.counts[1],s.inputConsumed));
            t->maxTargetMinusCursor=std::max(t->maxTargetMinusCursor,positive(s.target,s.cursor));
            t->maxDeadlineDebtMs=std::max(t->maxDeadlineDebtMs,positive(s.hostTicks,s.deadline));
            if(s.presents!=previous.presents && haveSwap)++t->updatesPerSwap[std::min<uint64_t>(9,s.updates-previousSwapUpdates)];
        }
        if(reset)haveSwap=false;
        if(s.presents!=previous.presents){previousSwapUpdates=s.updates;haveSwap=true;}
        previous=s;
    }
    SchedulerTotals takeWindow(){auto v=window;window={};return v;}
};
}
