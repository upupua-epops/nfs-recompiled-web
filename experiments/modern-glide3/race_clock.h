#pragma once
#include <cmath>
#include <cstdint>

namespace driver_glide3 {
inline unsigned raceClockReason(bool loop,bool visible,bool go,bool paused,bool exit,uint32_t mode,bool car){
    return !loop?1:!visible?4:!go?2:paused?3:exit?5:mode>1?6:!car?7:0;
}
// Passive observer. Its clock is injected, never used to schedule the guest.
struct RaceClockSample {
    double now=0;
    uint64_t session=0,visibility=0,updates=0,presents=0;
    uint32_t ticks=0,lap=0,lapTicks=0,car=0;
    // 0 active, 1 outside race, 2 countdown, 3 pause, 4 hidden,
    // 5 finishing, 6 unsupported race mode, 7 unidentified player/lap.
    unsigned reason=1;
    uint64_t configuration=0;
};
struct RaceClockTotals {
    double realMs=0,simulationTicks=0,lapTicks=0,lapRealMs=0,excludedMs=0,maxIntervalMs=0;
    uint64_t updates=0,presents=0,intervals=0,breaks=0,laps=0,resets=0,gaps=0,configurations=0;
    uint64_t excluded[8]={};
};
class RaceClock {
    RaceClockSample previous{};
    bool started=false;
public:
    RaceClockTotals total{},window{};
    void sample(const RaceClockSample& s) {
        if(!started){previous=s;started=true;return;}
        const auto p=previous;previous=s;
        const double ms=s.now-p.now;
        if(!std::isfinite(ms) || ms<0){++total.resets;++window.resets;return;}
        unsigned reason=s.reason?s.reason:p.reason;
        bool discontinuity=s.session!=p.session || s.ticks<p.ticks || s.updates<p.updates || s.presents<p.presents;
        bool lap=s.lap!=p.lap || s.car!=p.car || s.lapTicks<p.lapTicks;
        bool gap=ms>2000 || s.visibility!=p.visibility;
        bool config=s.configuration!=p.configuration;
        if(reason || discontinuity || lap || gap || config){
            // Restart the current valid window at every phase boundary;
            // lifetime totals retain already measured valid segments.
            window.realMs=window.simulationTicks=window.lapTicks=window.lapRealMs=0;
            window.maxIntervalMs=0;
            window.updates=window.presents=window.intervals=0;
        }
        auto accumulate=[&](RaceClockTotals& t) {
            if(reason || discontinuity || lap || gap || config){
                ++t.breaks;t.excludedMs+=ms;
                if(reason<8 && reason)++t.excluded[reason];
                if(discontinuity)++t.resets;if(lap)++t.laps;if(gap)++t.gaps;
                if(config)++t.configurations;
                return;
            }
            t.realMs+=ms;t.simulationTicks+=uint32_t(s.ticks-p.ticks);
            if(ms>t.maxIntervalMs)t.maxIntervalMs=ms;
            t.lapTicks+=uint32_t(s.lapTicks-p.lapTicks);t.lapRealMs+=ms;
            t.updates+=s.updates-p.updates;t.presents+=s.presents-p.presents;++t.intervals;
        };
        accumulate(total);accumulate(window);
    }
    RaceClockTotals takeWindow(){const auto out=window;window={};return out;}
};
}
