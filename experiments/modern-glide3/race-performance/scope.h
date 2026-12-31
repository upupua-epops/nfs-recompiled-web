#pragma once
#include <array>
#include <atomic>
#include <cstdio>
#include <emscripten.h>

namespace glide_batch {
#ifndef NFS_GLIDE_BATCH_REVIEW
inline std::atomic<unsigned> requested{0};
#endif
inline thread_local unsigned active=0;

struct Metrics {
    double start=0, prepare=0, wait=0, commit=0;
    unsigned triangles=0, visible=0, compared=0, mismatches=0;
    std::array<unsigned,5> batches{};
    unsigned rangeHits=0, rangeMisses=0, rangeChecks=0, rangeMismatches=0;
    unsigned tokenHits=0, tokenChecks=0, tokenMismatches=0;

#ifndef NFS_GLIDE_BATCH_REVIEW
    void frame(unsigned mode) {
        if (!mode) return;
        const double now=emscripten_get_now();
        if (!start) start=now;
        if (now-start<1500) return;
        std::printf("[glide-batch] [%u,%.3f,%.3f,%u,%u,%u,%u,%.3f,%.3f,%.3f,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u]\n",
            mode,start,now,triangles,visible,compared,mismatches,prepare,wait,commit,
            batches[1],batches[2],batches[3],batches[4],rangeHits,rangeMisses,rangeChecks,rangeMismatches,
            tokenHits,tokenChecks,tokenMismatches);
        *this={};
        start=now;
    }
#endif
};
inline thread_local Metrics metrics;

class Scene {
    unsigned prior_;
public:
    explicit Scene(bool eligible) : prior_(active) {
#ifdef NFS_GLIDE_BATCH_REVIEW
        active=eligible ? NFS_GLIDE_BATCH_REVIEW : 0;
#else
        active=eligible ? requested.load(std::memory_order_relaxed) : 0;
        metrics.frame(active);
#endif
    }
    ~Scene() { active=prior_; }
};
}
