#pragma once

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <lib/winapp.h>
#include "../../net1/lobby_audit.h"

#ifdef SERVER_1C_REPLAY
#include "server_1c_tape.generated.h"
#endif

namespace server_1c {

constexpr unsigned maxFrames = 4096, maxCars = 16, maxCallbacks = 96;
struct Callback { uint32_t entry, car; };
struct Car {
    uint32_t model, trackNode;
    uint32_t basis[9];
};
#ifdef SERVER_1C_REPLAY
struct ReplayTrace {
    uint32_t copies[2], native[2], decodes[2], used[2], faults;
};
#endif
struct Frame {
    uint32_t tick, callbackCount, invalidCars;
    uint32_t setup[net1::lobby::ConfigAddresses.size()];
    Car cars[maxCars];
    Callback callbacks[maxCallbacks];
#ifdef SERVER_1C_REPLAY
    ReplayTrace replay;
#endif
};
#ifdef SERVER_1C_REPLAY
static_assert(sizeof(Frame) == 1576);
#else
static_assert(sizeof(Frame) == 1540);
#endif
inline Frame frames[maxFrames];
inline thread_local Frame* recording = nullptr;
inline std::atomic<uint32_t> trialSeed{};
inline uint32_t clientSubmissions = 0;
inline bool raceSetup = false;
inline unsigned seedStores = 0, gridReads = 0;

inline void seedSource(x86::CPU& cpu, uint32_t site)
{
    const auto seed = trialSeed.load(std::memory_order_relaxed);
    if (!seed || raceSetup) return;
    if (seedStores++ < 8)
        std::printf("[server-1c-seed-source] site=%x original=%u selected=%u\n",
                    site, uint32_t(cpu.eax), seed);
    cpu.eax = seed;
}

inline void observeSeed(win32::WinApplication* app, x86::CPU& cpu, uint32_t site)
{
    if (app->getMemory<uint16_t>(0x7a2276) != 2
            || app->getMemory<uint32_t>(0x7a22e4) != 1) return;
    if (site == 0x49ab0b || site == 0x49a893) {
        static unsigned packets = 0;
        if (packets++ >= 12) return;
    } else if (site == 0x474c81) {
        if (!raceSetup || gridReads++ >= 16) return;
        std::printf("[server-1c-grid-index] tableIndex=%u option=%u\n", uint32_t(cpu.edx), uint32_t(cpu.eax));
        return;
    } else if (site == 0x4a36c1) {
        if (raceSetup) return;
        raceSetup = true;
    }
    std::printf("[server-1c-seed] site=%x local=%u argument=%u stored=%u\n", site,
                unsigned(app->getMemory<uint16_t>(0x7a2278)), uint32_t(cpu.eax),
                uint32_t(app->getMemory<uint32_t>(0x6fd3b4)));
}

inline void observeInputSubmission(win32::WinApplication* app, x86::CPU& cpu)
{
    if (app->getMemory<uint16_t>(0x7a2276) != 2
            || app->getMemory<uint16_t>(0x7a2278) != 1
            || app->getMemory<uint32_t>(0x7a22e4) != 1
            || cpu.edx != 0x7d36e4 || app->getMemory<uint8_t>(0x7d36e4) != 6) return;
    ++clientSubmissions;
}

inline uint32_t nextInputOrdinal(win32::WinApplication* app, unsigned local)
{
    // HOST admits from its own next slot. CLIENT has no per-slot enqueue
    // cursor on this native path, so number its genuine type-6 submissions.
    return local == 0 ? app->getMemory<uint32_t>(0x7d5718) : clientSubmissions;
}

#ifdef SERVER_1C_REPLAY
inline bool replayTick()
{
    return recording && recording->tick && recording->tick <= tape::lastTick;
}

inline uint32_t tapeWord(unsigned tick, unsigned slot)
{
    uint32_t word = 0;
    for (const auto& change : tape::changes) {
        if (change.tick > tick) break;
        word = change.word[slot];
    }
    return word;
}

inline bool replaySession(win32::WinApplication* app)
{
    return app->getMemory<uint32_t>(0x7a22e4) == 1
        && app->getMemory<uint32_t>(0x7a22e0) == 3
        && app->getMemory<uint16_t>(0x7a2278) < 2
        && app->getMemory<uint32_t>(0x6fd3b4) == 197;
}

// Operand of the original 4c685d copy. Other destinations, including the
// network sender's stack temporary, keep the guest source operand.
inline uint32_t inputSource(win32::WinApplication* app, x86::CPU& cpu)
{
    const uint32_t native = app->getMemory<uint32_t>(cpu.esi);
    if (!replayTick() || cpu.ees + cpu.edi != 0x79c4a8) return native;
    auto& trace = recording->replay;
    if (!replaySession(app) || cpu.ecx != 1 || cpu.flags.df
            || (cpu.esi != 0x7d36f0 && cpu.esi != 0x7d36f4)) {
        trace.faults |= 1;
        return native;
    }
    const unsigned slot = (cpu.esi - 0x7d36f0) / 4;
    ++trace.copies[slot];
    trace.native[slot] = native;
    return tapeWord(recording->tick, slot);
}

inline void observeReplayDecode(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!replayTick()) return;
    auto& trace = recording->replay;
    if (!win32::MemMap::containsRange(cpu.ecx, 0x1f8)) {
        trace.faults |= 2;
        return;
    }
    const unsigned slot = app->getMemory<uint32_t>(cpu.ecx + 0x1f4);
    if (slot >= 2 || cpu.ecx != app->getMemory<uint32_t>(0x5efa48 + 4 * slot)) {
        trace.faults |= 4;
        return;
    }
    const uint32_t word = app->getMemory<uint32_t>(0x79c4a8);
    if (trace.decodes[slot] >= trace.copies[slot] || word != tapeWord(recording->tick, slot))
        trace.faults |= 8;
    ++trace.decodes[slot];
    trace.used[slot] = word;
}
#endif

inline void observeCallback(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!recording || !win32::MemMap::containsRange(cpu.ebx, 16)) return;
    const auto index = recording->callbackCount++;
    if (index >= maxCallbacks) return;
    auto& output = recording->callbacks[index];
    output.entry = app->getMemory<uint32_t>(cpu.ebx + 0xc);
    output.car = UINT32_MAX; // The argument is not a registered car.
    const auto cars = app->getMemory<uint32_t>(0x6fd510);
    for (unsigned i = 0; i < cars && i < maxCars; ++i) {
        if (cpu.eax != app->getMemory<uint32_t>(0x5efac8 + 4 * i)) continue;
        output.car = i;
        break;
    }
}

inline void copyCar(win32::WinApplication* app, Frame& frame, unsigned i, uint32_t address)
{
    const auto descriptor = app->getMemory<uint32_t>(address + 0x220);
    if (!win32::MemMap::containsRange(descriptor, 0x18)) {
        ++frame.invalidCars;
        return;
    }
    auto& car = frame.cars[i];
    car.model = app->getMemory<uint32_t>(descriptor + 0x14);
    car.trackNode = app->getMemory<uint32_t>(address + 0x1c);
    for (unsigned axis = 0; axis < 9; ++axis)
        car.basis[axis] = app->getMemory<uint32_t>(address + 0xc0 + axis * 4);
}

}
