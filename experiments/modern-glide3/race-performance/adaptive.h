#pragma once

#include "cadence.h"
#include "final_profile.h"
#include "ipx17d_traffic_layout.h"
#include "scene_probe.h"
#include <SDL3/SDL_timer.h>
#include <atomic>
#include <cmath>
#include <cstdio>

namespace adaptive {

struct Window {
    double start=0;
    uint32_t tick=0, debt=0, resetCount=0;
    unsigned full=0, reduced=0, presents=0, peakPending=0;
    double fullMs=0, reducedMs=0, worldMs=0;
};

struct State {
    conversion_cadence::Cadence cadence;
    Window window;
    unsigned mode=0;
    double full=0, reduced=0, world=0;
};

inline thread_local State state;

inline void smooth(double& mean,double value,double weight) {
    mean=mean ? mean+(value-mean)*weight : value;
}

template<class App> void noteTarget(App& app) {
    if (!state.window.start || !race_scope::ipx(app)) return;
    const auto pending=race_scope::pendingWorldTicks(app);
    state.window.peakPending=std::max(state.window.peakPending,pending ? pending-1 : 0);
}

inline void leave() {
    if (state.window.start) state={};
}

template<class App> bool omitScene(App& app,unsigned mode,double now,uint32_t tick,bool capture) {
    auto& window=state.window;
    if (window.start && (mode!=state.mode || tick<window.tick || now-window.start>2500.)) state={};
    if (!window.start || now-window.start>=800.) {
        const auto read=[&](uint32_t address){return scene_probe::word(app,address);};
        const bool ipx=race_scope::ipx(app);
        const auto delta=ipx ? 0 : int32_t(uint32_t(SDL_GetTicks())-read(0x79c178));
        const auto queued=window.peakPending;
        const auto debt=ipx ? unsigned(std::min(queued*1000ull/64,60000ull))
                            : unsigned(std::max(delta,0));
        const auto resets=read(0x55e2d0);
        if (window.start) {
            const auto ticks=tick-window.tick;
            const double interval=now-window.start;
            const double rate=1000.*ticks/interval;
            const double opportunities=double(window.full+window.reduced)/std::max(1u,ticks);
            const bool rebased=!ipx && resets!=window.resetCount;
            // A peer can run short of credits even when the local renderer has
            // headroom. Do not treat that idle period as a graphics overrun.
            const double localMs=(window.fullMs+window.reducedMs+window.worldMs)/std::max(1u,ticks);
            const bool waitingForCredits=ipx && queued<=1 && localMs<900./64.;
            if (mode==2) state.cadence.observe({waitingForCredits ? std::max(rate,64.) : rate,
                                              opportunities,state.full,state.reduced,state.world,
                                              debt,int(debt)-int(window.debt),rebased},
                    final_perf::requested.load(std::memory_order_relaxed)&final_perf::CalibratedBudget);
        }
        window={now,tick,debt,resets};
        state.mode=mode;
    }
    return mode==2 && !state.cadence.admit(tick,capture);
}

inline void sceneFinished(bool reduced,double spent) {
    if (!state.window.start) return;
    if (reduced) {
        ++state.window.reduced;
        state.window.reducedMs+=spent;
        smooth(state.reduced,spent,.12);
    } else {
        ++state.window.full;
        state.window.fullMs+=spent;
        smooth(state.full,spent,.16);
    }
}

inline void presented() { if (state.window.start) ++state.window.presents; }

struct World {
    double entered=0;
    explicit World(bool observe) {
        if (observe && state.window.start) entered=emscripten_get_now();
    }
    ~World() {
        if (!entered) return;
        const double spent=emscripten_get_now()-entered;
        smooth(state.world,spent,.1);
        state.window.worldMs+=spent;
    }
};

} // namespace adaptive
