#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <emscripten.h>
#include <SDL3/SDL_thread.h>

namespace final_perf {
enum : unsigned { Profile = 1, Quiet = 2, Overlap = 4, SwapTrace = 8,
                  Compact = 16, Direct = 32, NativeShadow = 64, CadenceTrial = 128,
                  SlimTelemetry = 256, ThreadStamp = 512, CalibratedBudget = 1024, VertexStream = 2048, SingleMapping = 4096, CameraReplay = 8192 };
inline std::atomic<unsigned> requested{0};
inline std::atomic<unsigned> blockSize{384};
inline unsigned reviewLanes=4;
inline thread_local unsigned active = 0;
inline thread_local bool fullScene = false;
inline thread_local SDL_ThreadID sceneThread = 0;

inline SDL_ThreadID currentThread() {
    return (active&ThreadStamp) ? sceneThread : SDL_GetCurrentThreadID();
}

struct Counters {
    double started = 0, upload = 0, dispatch = 0, present = 0, join = 0, setup = 0;
    uint64_t uploadBytes = 0, submits = 0, packedBytes = 0, packed = 0, prefix = 0;
    std::array<double, 4> work{}, delay{}, lock{};
    std::array<unsigned, 4> jobs{};
    std::array<double, 8> cameras{};
    std::array<unsigned, 513> swaps{};
    std::array<unsigned,16> lotSizes{};
    double worstSwap = 0, lastSwap = 0, fullMs = 0, omittedMs = 0;
    unsigned full = 0, omitted = 0, tick = 0;
    uint64_t compact = 0, nativeShadow = 0, direct = 0, directShadow = 0;

    void write(double now, unsigned flags, unsigned cursor) {
        std::printf("[final-profile] [%u,%.3f,%.3f,%u,%u,%u,%u,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%llu,%llu,%llu,%llu,%llu,%.4f",
            flags, started, now, tick, cursor, full, omitted, fullMs, omittedMs, upload, dispatch, present, join, setup,
            static_cast<unsigned long long>(uploadBytes), static_cast<unsigned long long>(submits),
            static_cast<unsigned long long>(packedBytes), static_cast<unsigned long long>(packed),
            static_cast<unsigned long long>(prefix), worstSwap);
        for (const auto& values : {work, delay, lock}) for (double value : values) std::printf(",%.4f", value);
        for (unsigned value : jobs) std::printf(",%u", value);
        for (double value : cameras) std::printf(",%.4f", value);
        for (unsigned value : swaps) std::printf(",%u", value);
        std::printf("]\n");
        if (flags & (Compact|Direct|NativeShadow))
            std::printf("[final-native] [%u,%.3f,%.3f,%llu,%llu,%llu,%llu]\n", flags, started, now,
                static_cast<unsigned long long>(compact), static_cast<unsigned long long>(nativeShadow),
                static_cast<unsigned long long>(direct), static_cast<unsigned long long>(directShadow));
        if (flags&Profile) {
            std::printf("[final-batches] [%u,%.3f,%.3f",flags,started,now);
            for (unsigned jobs : lotSizes) std::printf(",%u",jobs);
            std::printf("]\n");
        }
        const double last = lastSwap;
        *this = {};
        lastSwap = last;
        started = now;
        tick = cursor;
    }
};
inline thread_local Counters counts;

class Scene {
    const unsigned previous_;
    const bool priorFull_;
    const SDL_ThreadID previousThread_;
    double begin_ = 0;
public:
    Scene(bool eligible, bool complete, unsigned cursor) : previous_(active), priorFull_(fullScene),
        previousThread_(sceneThread) {
        active = eligible ? requested.load(std::memory_order_relaxed) : 0;
        fullScene = eligible && complete;
        if(active&ThreadStamp) sceneThread=SDL_GetCurrentThreadID();
        if (!(active & (Profile|SwapTrace))) return;
        begin_ = emscripten_get_now();
        if (!counts.started || begin_ - counts.started > 3500) {
            counts = {};
            counts.started = begin_;
            counts.tick = cursor;
        }
        if (begin_ - counts.started >= 1500) counts.write(begin_, active, cursor);
    }
    ~Scene() {
        if (begin_) {
            const double elapsed = emscripten_get_now() - begin_;
            if (fullScene) { ++counts.full; counts.fullMs += elapsed; }
            else { ++counts.omitted; counts.omittedMs += elapsed; }
        }
        active = previous_;
        fullScene = priorFull_;
        sceneThread = previousThread_;
    }
};

class View {
    const unsigned index_;
    const double begin_;
public:
    explicit View(unsigned slot) : index_(slot + (fullScene ? 0 : 4)),
        begin_((active & Profile) ? emscripten_get_now() : 0) {}
    ~View() { if (begin_) counts.cameras[index_] += emscripten_get_now() - begin_; }
};

struct Present {
    const double begin = (active & Profile) ? emscripten_get_now() : 0;
    ~Present() { if (begin) counts.present += emscripten_get_now() - begin; }
};

inline void presented() {
    if (!(active & (Profile|SwapTrace))) return;
    const double now = emscripten_get_now();
    if (counts.lastSwap) {
        const double delta = now - counts.lastSwap;
        counts.worstSwap = delta > counts.worstSwap ? delta : counts.worstSwap;
        const auto bin = delta < 256 ? unsigned(delta * 2) : 512u;
        ++counts.swaps[bin];
    }
    counts.lastSwap = now;
}
}
