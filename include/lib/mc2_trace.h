#pragma once

#include <atomic>
#include <cstdint>

namespace win32::mc2trace {

enum Kind : uint32_t {
    queued = 1, acquired, released, timerDispatch, timerPulse, timerSignal,
    worldStep, remoteCommand, remoteCredit, creditBlocked, creditEligible,
    foreignHold, foreignTurns, longHold, creditCapped
};

using Observer = void(*)(Kind, double, uint64_t, uint32_t, double);
inline std::atomic<Observer> observer{nullptr};
inline thread_local bool peerCall = false;
using HoldObserver = void(*)(double, double, uint64_t, uint32_t, uint64_t);
inline std::atomic<HoldObserver> holdObserver{nullptr};
inline std::atomic<void(*)(double)> waitObserver{nullptr};

inline void observe(Kind kind, double time, uint64_t thread, uint32_t entry, double value = 0) {
    if (const auto emit = observer.load(std::memory_order_acquire))
        emit(kind, time, thread, entry, value);
}

}
