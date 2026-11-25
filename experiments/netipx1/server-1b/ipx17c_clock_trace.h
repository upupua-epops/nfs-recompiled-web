#pragma once

#include <atomic>
#include <cstdint>
#include <emscripten/emscripten.h>

namespace ipx17c {

enum class Stage : uint32_t {
    dispatch = 1, vmAcquired, timerSignal, world,
    producerEnter, producerResult, credit, fanoutEnter, fanoutReturn,
    signalSet, signalVm, fanoutVm, criticalEnter, criticalLeave,
    fanoutVmTotal, criticalEnterTotal, criticalLeaveTotal
};

struct Entry {
    double at;
    double duration;
    Stage stage;
    uint32_t sequence;
    uint32_t first;
    uint32_t second;
};
static_assert(sizeof(Entry) == 32);

struct Datagram {
    double at;
    uint32_t credit, target, headerWord, digest, length, reserved;
};
static_assert(sizeof(Datagram) == 32);

template<uint32_t Capacity, typename Record = Entry> struct Stream {
    Record rows[Capacity];
    std::atomic<uint32_t> published{0};
    std::atomic<uint32_t> omitted{0};

    // One timer worker writes dispatches. Guest entries are serialized by the VM.
    void append(Record entry) {
        const auto next = published.load(std::memory_order_relaxed);
        if (next == Capacity) {
            omitted.fetch_add(1, std::memory_order_relaxed);
            return;
        }
        rows[next] = entry;
        published.store(next + 1, std::memory_order_release);
    }
};

inline std::atomic<bool> active{false};
inline Stream<32768> scheduler;
inline Stream<131072> guest;
inline Stream<65536, Datagram> queued;
inline thread_local uint32_t timerId = 0;
inline thread_local uint32_t fanoutCredit = 0;
inline uint32_t dispatches = 0;
inline uint32_t lastSignalId = 0;

struct SpanTotal {
    double duration = 0;
    double maximum = 0;
    uint32_t count = 0;

    void add(double elapsed) {
        ++count;
        duration += elapsed;
        if (elapsed > maximum) maximum = elapsed;
    }
};

inline thread_local SpanTotal* fanoutTotals = nullptr;

struct FanoutScope {
    explicit FanoutScope(uint32_t credit) : previous(fanoutCredit), previousTotals(fanoutTotals) {
        fanoutCredit = credit;
        fanoutTotals = credit ? totals : nullptr;
    }
    ~FanoutScope() {
        if (fanoutCredit) {
            const double now = emscripten_get_now();
            for (unsigned i = 0; i < 3; ++i) {
                const auto& total = totals[i];
                guest.append({now, total.duration, Stage(unsigned(Stage::fanoutVmTotal) + i),
                              fanoutCredit, total.count, uint32_t(total.maximum * 1000)});
            }
        }
        fanoutCredit = previous;
        fanoutTotals = previousTotals;
    }
    uint32_t previous;
    SpanTotal* previousTotals;
    SpanTotal totals[3];
};

inline void onDispatch(double at, double lateness) {
    if (!active.load(std::memory_order_relaxed))
        return;
    timerId = ++dispatches;
    scheduler.append({at, lateness, Stage::dispatch, timerId, 0, 0});
}

inline void onTimerAcquired(double wait, uint32_t priorEntry) {
    if (active.load(std::memory_order_relaxed) && timerId)
        guest.append({emscripten_get_now(), wait, Stage::vmAcquired, timerId, priorEntry, 0});
}

inline void onSignal(uint32_t pulse, uint32_t reset) {
    if (active.load(std::memory_order_relaxed))
        guest.append({emscripten_get_now(), 0, Stage::timerSignal, lastSignalId, pulse, reset});
}

inline void onSignalSet(uint32_t event) {
    if (active.load(std::memory_order_relaxed) && timerId) {
        lastSignalId = timerId;
        guest.append({emscripten_get_now(), 0, Stage::signalSet, timerId, event, 0});
    }
}

inline void onOtherVm(Stage stage, uint32_t sequence, double wait, uint32_t priorEntry) {
    if (!active.load(std::memory_order_relaxed) || !sequence)
        return;
    if (stage == Stage::fanoutVm)
        fanoutTotals[0].add(wait);
    if (stage != Stage::fanoutVm || wait >= 0.5)
        guest.append({emscripten_get_now(), wait, stage, sequence, priorEntry, 0});
}

inline void onCriticalSection(Stage stage, double began, uint32_t section) {
    const double finished = emscripten_get_now();
    const double duration = finished - began;
    fanoutTotals[stage == Stage::criticalEnter ? 1 : 2].add(duration);
    if (duration >= 0.5)
        guest.append({finished, duration, stage, fanoutCredit, section, 0});
}

inline void onQueued(double at, const uint8_t* bytes, unsigned length) {
    if (!at || length < 54 || length > 86 || bytes[11] != 0xea || bytes[12] != 0x64 ||
        bytes[13] != 0x61 || bytes[14] != 0x74 || bytes[15] != 0xfe ||
        bytes[16] != length - 21 || bytes[21] != 6)
        return;
    auto networkWord = [&](unsigned offset) {
        return uint32_t(bytes[offset]) << 24 | uint32_t(bytes[offset + 1]) << 16 |
               uint32_t(bytes[offset + 2]) << 8 | uint32_t(bytes[offset + 3]);
    };
    uint32_t digest = 2166136261u;
    for (unsigned i = 11; i < length; ++i)
        digest = (digest ^ bytes[i]) * 16777619u;
    queued.append({at, fanoutCredit, networkWord(2), networkWord(17), digest, length - 11, 0});
}

inline void record(Stage stage, uint32_t credit, uint32_t cursor, uint32_t tick) {
    if (active.load(std::memory_order_relaxed))
        guest.append({emscripten_get_now(), 0, stage, credit, cursor, tick});
}

}
