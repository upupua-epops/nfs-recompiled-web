#pragma once
// NET-SERVER-1B evidence only. One native writer per buffer; immutable published rows.
#include <atomic>
#include <cstdint>
#include <emscripten/emscripten.h>
#include <lib/memmap.h>
#include <lib/webperformance.h>
#include <lib/winapp.h>
#ifdef SERVER_1C_COMPARE
#include "server-1b/server_1c_state.h"
#endif

namespace server_1b {
constexpr uint32_t maxTicks = 4096, maxSamples = 2048, maxCars = 16;
constexpr uint32_t fields[] = {0x98, 0x9c, 0xa0, 0xa4, 0xa8, 0xac,
                                0x1f0, 0x234, 0x238, 0x2bc, 0x2c4, 0x2c8};
struct Car {
    uint32_t valid, values[sizeof(fields) / sizeof(fields[0])];
};
struct Tick {
    double finishMs, durationMs, vmMs, otherWaitMs, proxyMs;
    uint32_t tick, cursor, consumed, credit, sample, halfSignals;
    uint32_t go, ended, slots, machines, local, total, commands[2], valid;
    Car cars[maxCars];
};
struct Sample { uint32_t ordinal, tick, go, local, credit; };
static_assert(sizeof(Tick) == 936 && sizeof(Sample) == 20);
inline Tick ticks[maxTicks];
inline Sample samples[maxSamples];
inline std::atomic<uint32_t> tickCount{}, sampleCount{};
inline uint32_t read(win32::WinApplication* app, uint32_t address) {
    return app->getMemory<uint32_t>(address);
}
inline void input(win32::WinApplication* app) {
    if (read(app, 0x6fd514) != 2 || app->getMemory<uint16_t>(0x7a2276) != 2) return;
    const auto i = sampleCount.load(std::memory_order_relaxed);
    if (i == maxSamples) return;
    samples[i] = {read(app, 0x79c4ac), read(app, 0x7d3684), read(app, 0x7d3680),
                  app->getMemory<uint16_t>(0x7a2278), read(app, 0x560104)};
    sampleCount.store(i + 1, std::memory_order_release);
}
inline void copyState(win32::WinApplication* app, Tick& row, uint32_t tick
#ifdef SERVER_1C_COMPARE
                      , server_1c::Frame* sidecar
#endif
)
{
    row.tick = tick;
    row.cursor = read(app, 0x7d36b0);
    row.consumed = read(app, 0x7d5714);
    row.credit = read(app, 0x560104);
    row.sample = read(app, 0x79c4ac);
    row.halfSignals = read(app, 0x5efdf8);
    row.go = read(app, 0x7d3680);
    row.ended = read(app, 0x7d369c);
    row.slots = read(app, 0x6fd514);
    row.machines = app->getMemory<uint16_t>(0x7a2276);
    row.local = app->getMemory<uint16_t>(0x7a2278);
    row.total = read(app, 0x6fd510);
    row.commands[0] = read(app, 0x7d36f0);
    row.commands[1] = read(app, 0x7d36f4);
    row.valid = row.slots == 2 && row.machines == 2 && row.total >= 2 && row.total <= maxCars;
#ifdef SERVER_1C_COMPARE
    auto& frame = *sidecar;
    frame.tick = tick;
    for (unsigned i = 0; i < net1::lobby::ConfigAddresses.size(); ++i)
        frame.setup[i] = read(app, net1::lobby::ConfigAddresses[i]);
#endif
    for (uint32_t i = 0; row.valid && i < row.total; ++i) {
        const auto car = read(app, 0x5efac8 + 4 * i);
        if (!car || !win32::MemMap::containsRange(car, 0x2cc)) {
            row.valid = 0;
            break;
        }
        row.cars[i].valid = 1;
        for (unsigned j = 0; j < sizeof(fields) / sizeof(fields[0]); ++j)
            row.cars[i].values[j] = read(app, car + fields[j]);
#ifdef SERVER_1C_COMPARE
        server_1c::copyCar(app, frame, i, car);
#endif
    }
}

#ifdef SERVER_1C_COMPARE
struct Initial {
    Tick tick;
    server_1c::Frame frame;
    uint32_t randomState[9];
};
#ifdef SERVER_1C_REPLAY
static_assert(sizeof(Initial) == 2552);
#else
static_assert(sizeof(Initial) == 2512);
#endif
inline Initial initial{};
inline std::atomic<bool> initialReady{};
inline void captureInitial(win32::WinApplication* app)
{
    if (initialReady.load(std::memory_order_relaxed)) return;
    copyState(app, initial.tick, 0, &initial.frame);
    if (!initial.tick.valid || initial.frame.invalidCars) return;
    for (unsigned i = 0; i < 6; ++i)
        initial.randomState[i] = read(app, 0x5644e0 + i * 4);
    for (unsigned i = 0; i < 3; ++i)
        initial.randomState[6 + i] = read(app, 0x554f10 + i * 4);
    initialReady.store(true, std::memory_order_release);
}
#endif

struct Scope {
    win32::WinApplication* app;
    uint32_t before = 0, index = maxTicks;
    double start = 0;
#ifdef SERVER_1C_COMPARE
    server_1c::Frame* savedRecording = server_1c::recording;
#endif
#ifdef NFS_WEB_PERFORMANCE
    win32::webperf::WaitCapture waits;
    win32::webperf::WaitCapture* previous = nullptr;
    bool restored = false;
#endif

    explicit Scope(win32::WinApplication* application) : app(application) {
        if (read(app, 0x6fd514) != 2 || app->getMemory<uint16_t>(0x7a2276) != 2) return;
        index = tickCount.load(std::memory_order_relaxed);
        if (index == maxTicks) return;
        before = read(app, 0x7d3684);
#ifdef SERVER_1C_COMPARE
        if (index == 0 && before == 0) captureInitial(app);
        auto& frame = server_1c::frames[index];
        frame.callbackCount = frame.invalidCars = 0;
#ifdef SERVER_1C_REPLAY
        frame.tick = before + 1;
        frame.replay = {};
#endif
        server_1c::recording = &frame;
#endif
#ifdef NFS_WEB_PERFORMANCE
        previous = win32::webperf::exchangeWaitCapture(&waits);
#endif
        start = emscripten_get_now();
    }
    ~Scope() {
#ifdef SERVER_1C_COMPARE
        server_1c::recording = savedRecording;
#endif
#ifdef NFS_WEB_PERFORMANCE
        if (index != maxTicks && !restored) win32::webperf::exchangeWaitCapture(previous);
#endif
    }
    void returned() {
        if (index == maxTicks) return;
        const auto finish = emscripten_get_now();
#ifdef NFS_WEB_PERFORMANCE
        win32::webperf::exchangeWaitCapture(previous);
        restored = true;
#endif
        const auto tick = read(app, 0x7d3684);
        if (tick != before + 1) return;
        auto& row = ticks[index];
        row.finishMs = finish;
        row.durationMs = finish - start;
#ifdef NFS_WEB_PERFORMANCE
        row.vmMs = waits.vm;
        row.otherWaitMs = waits.other;
        row.proxyMs = waits.proxy;
#endif
        copyState(app, row, tick
#ifdef SERVER_1C_COMPARE
                  , &server_1c::frames[index]
#endif
        );
        tickCount.store(index + 1, std::memory_order_release);
    }
};
}
extern "C" {
EMSCRIPTEN_KEEPALIVE const void* nfs_server_1b_ticks() { return server_1b::ticks; }
EMSCRIPTEN_KEEPALIVE const void* nfs_server_1b_samples() { return server_1b::samples; }
EMSCRIPTEN_KEEPALIVE uint32_t nfs_server_1b_tick_count() { return server_1b::tickCount.load(std::memory_order_acquire); }
EMSCRIPTEN_KEEPALIVE uint32_t nfs_server_1b_sample_count() { return server_1b::sampleCount.load(std::memory_order_acquire); }
#ifdef SERVER_1C_COMPARE
EMSCRIPTEN_KEEPALIVE const void* nfs_server_1c_frames() { return server_1c::frames; }
EMSCRIPTEN_KEEPALIVE const void* nfs_server_1c_initial() {
    return server_1b::initialReady.load(std::memory_order_acquire) ? &server_1b::initial : nullptr;
}
EMSCRIPTEN_KEEPALIVE uint32_t nfs_server_1c_frame_bytes() { return sizeof(server_1c::Frame); }
EMSCRIPTEN_KEEPALIVE uint32_t nfs_server_1c_initial_bytes() { return sizeof(server_1b::Initial); }
EMSCRIPTEN_KEEPALIVE void nfs_server_1c_set_seed(uint32_t seed) { server_1c::trialSeed = seed; }
#endif
}
