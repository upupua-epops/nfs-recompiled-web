#pragma once

#include "policy.h"
#include "race_scope.h"
#include <lib/memmap.h>
#include <algorithm>
#include <cstdint>
#if defined(NFS_LOD_DISTANCE_AUDIT) || defined(NFS_PHASE4C_WITNESS)
#include <atomic>
#include <cstdio>
#include <emscripten.h>
#endif

namespace conversion_lod {

constexpr uint32_t mainAddress = 0x5dd0e0;
constexpr uint32_t mirrorAddress = 0x5dd134;
constexpr uint32_t tickAddress = 0x7d3684;
constexpr uint32_t viewAddress = 0x5dd830;
constexpr uint32_t frameCorners = 0x7a3bf0;

#ifndef NFS_LOD_DISTANCE_PROFILE
#define NFS_LOD_DISTANCE_PROFILE 0
#endif
#ifdef NFS_LOD_DISTANCE_AUDIT
inline std::atomic<unsigned> requested{0};
// Actual triangles submitted for vehicle model draws. Queued triangles
// are counted before their parallel culling and direct ones after culling.
struct Sample {
    unsigned draws=0, submitted=0;
    double milliseconds=0;
};
struct FrameAudit {
    uint32_t tick=0;
    bool open=false;
    int camera=-1, level=-1;
    std::array<std::array<Sample,5>,2> models{};
    // Last distance bucket is for visible vehicles with no valid projection.
    std::array<std::array<std::array<unsigned,9>,5>,2> distribution{};
    std::array<unsigned,2> nativeVisible{};
    std::array<unsigned,2> projectionCount{};
    std::array<float,2> extentSum{};
};
inline thread_local FrameAudit stats;
inline thread_local uint32_t previousSample=~0u;
inline unsigned profile() { return requested.load(std::memory_order_relaxed); }
struct Frame {
    Frame(bool full, uint32_t tick) {
        stats.open=full && tick>=800 && tick<=4352 && previousSample!=tick/32;
        if (!stats.open) return;
        previousSample=tick/32;
        stats={};
        stats.tick=tick;
        stats.open=true;
    }
    ~Frame() {
        if (!stats.open) return;
        stats.open=false;
        std::printf("[distance-frame] [%u,%u",stats.tick,profile());
        for (unsigned camera=0; camera<2; ++camera) {
            std::printf(",[%u,%u,%.3f",stats.nativeVisible[camera],stats.projectionCount[camera],
                double(stats.extentSum[camera]));
            for (unsigned level=0; level<5; ++level) {
                const auto& m=stats.models[camera][level];
                std::printf(",[%u,%u,%.6f",m.draws,m.submitted,m.milliseconds);
                for (unsigned n:stats.distribution[camera][level]) std::printf(",%u",n);
                std::printf("]");
            }
            std::printf("]");
        }
        std::printf("]\n");
    }
};

struct Model {
    double began=0;
    explicit Model(int view) {
        if (!stats.open || view<0) return;
        stats.camera=view;
        stats.level=-1;
        began=emscripten_get_now();
    }
    ~Model() {
        if (!began) return;
        if (stats.level>=0) {
            auto& row=stats.models[stats.camera][stats.level];
            ++row.draws;
            row.milliseconds+=emscripten_get_now()-began;
        }
        stats.camera=stats.level=-1;
    }
};

inline void meshLevel(int actual) {
    if (stats.open && stats.camera>=0) stats.level=actual;
}
inline void triangle() {
    if (stats.open && stats.level>=0) ++stats.models[stats.camera][stats.level].submitted;
}
#else
inline constexpr unsigned profile() { return NFS_LOD_DISTANCE_PROFILE; }
#endif

inline int cameraIndex(uint32_t view) {
    return view==mainAddress ? 0 : view==mirrorAddress ? 1 : -1;
}

template<class App>
uint32_t word(App& app, uint32_t address) {
    return app.template getMemory<uint32_t>(address);
}

template<class App>
int camera(App& app) { return cameraIndex(word(app,viewAddress)); }

struct Entry {
    uint32_t actor=0, shape=0, tick=0;
    int reduction=0;
};
inline thread_local std::array<std::array<Entry,80>,2> decisions{};
inline thread_local uint32_t measuringActor=0;
inline thread_local float pixels=0;
inline thread_local bool measuring=false;
inline thread_local bool renderScene=false;
inline thread_local float projectionScale=1.f;
#ifdef NFS_PHASE4C_WITNESS
inline thread_local unsigned lastWitness=0;
inline thread_local std::array<unsigned,2> tested{}, changed{};
#endif

template<class App>
bool raceView(App& app) {
    return race_scope::canReduce(app);
}

struct Scene {
    template<class App>
    Scene(App& app,bool active) {
        const auto height=word(app,0x6fd1e8);
        renderScene=active && height>=480 && height<=2160;
#ifdef NFS_PHASE4C_WITNESS
        if (renderScene && race_scope::ipx(app)) {
            const auto tick=word(app,tickAddress);
            if (tick<lastWitness) { lastWitness=0; tested={}; changed={}; }
            if (tick-lastWitness>=512) {
                if (tested[0] || tested[1])
                    std::printf("[ipx-lod-witness] tick=%u main=%u/%u mirror=%u/%u\n",
                                tick,changed[0],tested[0],changed[1],tested[1]);
                lastWitness=tick; tested={}; changed={};
            }
        }
#endif
        projectionScale=1080.f / (renderScene ? height : 1080u);
    }
    ~Scene() { renderScene=false; }
};

inline bool applies(unsigned mode,int view) {
    return renderScene && mode && (view==1 || (view==0 && mode>=2));
}

template<class App>
void begin(App& app,uint32_t actor) {
    const unsigned mode=profile();
    const int view=mode ? camera(app) : -1;
    measuring=applies(mode,view);
#ifdef NFS_LOD_DISTANCE_AUDIT
    measuring=measuring || stats.open;
#endif
    measuringActor=measuring ? actor : 0;
    pixels=0;
}

template<class App>
void corners(App& app) {
    if (!measuring) return;
    float x0=32768.f,x1=-32768.f,y0=32768.f,y1=-32768.f;
    for (unsigned i=0;i<8;++i) {
        const uint32_t corner=frameCorners+i*32;
        // Near-plane clipping means the projected bound is not reliable.
        if (app.template getMemory<uint8_t>(corner+20)&16) return;
        const float x=app.template getMemory<float>(corner);
        const float y=app.template getMemory<float>(corner+4);
        if (!std::isfinite(x) || !std::isfinite(y) || std::abs(x)>32768.f || std::abs(y)>32768.f) return;
        x0=std::min(x0,x); x1=std::max(x1,x);
        y0=std::min(y0,y); y1=std::max(y1,y);
    }
    pixels=std::max(x1-x0,y1-y0)*projectionScale;
}

template<class App>
bool renderable(App& app,uint32_t shape,int level) {
    // 12+ pieces have native dispatch slots. Both the source and target
    // must be drawable, and the target mesh must save actual FCE faces.
    const auto count=word(app,shape+0xf8);
    if (count<12 || count>64 || level<1 || level>3) return false;
    const auto faces=[&](unsigned slot) { return word(app,shape+0x6fc+slot*4); };
    const uint32_t dest=level==3 ? faces(11) : faces(10);
    if (level==1) {
        unsigned high=0, medium=0;
        for (unsigned part=0;part<5;++part) {
            const auto mediumPart=faces(part+5);
            if (!mediumPart) return false;
            medium+=mediumPart;
            high+=faces(part);
        }
        return medium<high;
    }
    if (level==2) {
        unsigned medium=0;
        for (unsigned part=5;part<10;++part) {
            if (!faces(part)) return false;
            medium+=faces(part);
        }
        return dest>0 && dest<medium;
    }
    return dest>0 && dest<faces(10);
}

template<class App>
void finish(App& app,uint32_t actor,int native) {
    if (!measuring || measuringActor!=actor) return;
    const int view=camera(app);
    if (view<0) return;
    const float depth=app.template getMemory<float>(actor+0x8b8);
    int chosen=native;
    const unsigned mode=profile();
    if (native>=0 && native<3 && applies(mode,view)) {
        const auto ordinal=word(app,actor+0x1f0);
        const auto shape=word(app,actor+0x8a4);
        if (ordinal>0 && ordinal<decisions[view].size() && shape) {
            auto& old=decisions[view][ordinal];
            const auto tick=word(app,tickAddress);
            const bool same=old.actor==actor && old.shape==shape && tick>old.tick && tick-old.tick<=16;
            int reduced=distanceLod(view==1 ? mirrorView : mainView,depth,pixels,same ? old.reduction : 0);
            if (reduced>native && win32::MemMap::containsRange(shape,0x72c)) {
                while (reduced>native && !renderable(app,shape,reduced)) --reduced;
            } else {
                reduced=native;
            }
            // Hold only a reduction introduced by this policy. Native LOD
            // or a clipped sample must never seed the hysteresis.
            chosen=std::max(native,reduced);
            old={actor,shape,tick,chosen>native ? chosen : 0};
        }
    }
#ifdef NFS_LOD_DISTANCE_AUDIT
    if (stats.open && chosen>=0 && chosen<=3) {
        ++stats.nativeVisible[view];
        const unsigned bucket=depth<20 ? 0 : depth<30 ? 1 : depth<40 ? 2 : depth<60 ? 3 :
            depth<80 ? 4 : depth<100 ? 5 : depth<150 ? 6 : 7;
        ++stats.distribution[view][chosen][pixels>0 ? bucket : 8];
        if (pixels>0) {
            ++stats.projectionCount[view];
            stats.extentSum[view]+=pixels;
        }
    }
#endif
}

template<class App>
int dispatch(App& app,uint32_t actor,uint32_t shape,int native) {
    const unsigned mode=profile();
    if (!renderScene || !mode || native<0 || native>=3) return native;
    const int view=camera(app);
    if (!applies(mode,view)) return native;
    const unsigned ordinal=word(app,actor+0x1f0);
    if (ordinal==0 || ordinal>=decisions[view].size()) return native;
    const auto& entry=decisions[view][ordinal];
    int chosen=native;
    if (entry.actor==actor && entry.shape==shape && entry.tick==word(app,tickAddress)
            && entry.reduction>native) chosen=entry.reduction;
#ifdef NFS_PHASE4C_WITNESS
    if (race_scope::ipx(app)) { ++tested[view]; changed[view]+=chosen>native; }
#endif
    return chosen;
}

}
