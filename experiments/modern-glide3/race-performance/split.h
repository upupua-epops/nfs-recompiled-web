#pragma once
#include "adaptive.h"

namespace scene_split {
inline thread_local bool omit=false;
inline thread_local bool vehicle=false;

template<class App>
uint32_t read(App& app,uint32_t address) {
    return race_scope::read(app,address);
}

struct Frame {
    double start=0;
    uint32_t tick=0;
    bool active=false;
    template<class App>
    explicit Frame(App& app) {
        if (!race_scope::canReduce(app)) {
            adaptive::leave();
            return;
        }
        active=true;
        start=emscripten_get_now();
        tick=read(app,0x7d3684);
        const bool capture=read(app,0x7a2778);
        omit=adaptive::omitScene(app,2,start,tick,capture);
    }
    ~Frame() {
        if (!active) return;
        const auto spent=emscripten_get_now()-start;
        adaptive::sceneFinished(omit,spent);
        omit=false;
    }
};
struct Vehicle {
    bool previous=vehicle;
    Vehicle() { vehicle=true; }
    ~Vehicle() { vehicle=previous; }
};
inline bool suppressPolygonList() {
    if (!(omit && vehicle)) return false;
    return true;
}
inline bool suppressSwap() {
    if (!omit) return false;
    return true;
}

} // namespace scene_split
