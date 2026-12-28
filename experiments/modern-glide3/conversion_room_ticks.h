#pragma once

#include <array>
#include <atomic>
#include <cstdint>

#include <lib/conversion_rules.h>

namespace conversion {

// Written by the room's WebSocket callbacks. The guest race thread only reads
// these values, without entering a JS callback or releasing the VM.
class RoomTicks {
public:
    void open(uint32_t attempt) {
        attempt_.store(0, std::memory_order_release);
        last_.store(0, std::memory_order_relaxed);
        for (auto& fine : fines_) fine.store(0, std::memory_order_relaxed);
        for (auto& tick : departed_) tick.store(0, std::memory_order_relaxed);
        acceptedDepartures_ = 0;
        attempt_.store(attempt, std::memory_order_release);
    }

    bool accept(uint32_t attempt, uint32_t tick, unsigned count, const std::array<uint32_t, 4>& pairs,
                uint32_t departed = 0) {
        if (!attempt || attempt_.load(std::memory_order_acquire) != attempt ||
            !tick || count >= maxParticipants || departed >= (1u << maxParticipants) ||
            (acceptedDepartures_ & departed) != acceptedDepartures_)
            return false;
        const auto last = last_.load(std::memory_order_relaxed);
        if (last && tick != last + 1) return false;
        unsigned runners = 0;
        for (unsigned i = 0; i < count; ++i) {
            const auto pair = decode(pairs, i);
            const unsigned runner = pair >> 4;
            if ((pair & 0xf) == runner || (runners & (1u << runner)) ||
                fines_[runner].load(std::memory_order_relaxed))
                return false;
            runners |= 1u << runner;
        }
        for (unsigned i = 0; i < count; ++i) {
            const auto pair = decode(pairs, i);
            fines_[pair >> 4].store((uint64_t(tick) << 8) | ((pair & 0xf) + 1), std::memory_order_relaxed);
        }
        const unsigned newDepartures = departed & ~acceptedDepartures_;
        if (newDepartures) {
            for (unsigned bit = 0; bit < maxParticipants; ++bit)
                if (newDepartures & (1u << bit)) departed_[bit].store(tick, std::memory_order_relaxed);
            acceptedDepartures_ = departed;
        }
        last_.store(tick, std::memory_order_release);
        return true;
    }

    bool ready(uint32_t attempt, uint32_t tick) const {
        return attempt && last_.load(std::memory_order_acquire) >= tick &&
               attempt_.load(std::memory_order_acquire) == attempt;
    }

    unsigned officer(uint32_t attempt, uint32_t tick, unsigned runner) const {
        if (!runner || runner > maxParticipants || !ready(attempt, tick)) return 0;
        const auto state = fines_[runner - 1].load(std::memory_order_acquire);
        return (state >> 8) == tick && attempt_.load(std::memory_order_acquire) == attempt ?
            unsigned(state & 0xff) : 0;
    }

    uint32_t attempt() const { return attempt_.load(std::memory_order_acquire); }

    bool departed(uint32_t attempt, uint32_t tick, unsigned machine) const {
        if (!machine || machine > maxParticipants || !ready(attempt, tick)) return false;
        const auto retired = departed_[machine - 1].load(std::memory_order_acquire);
        return retired && retired <= tick && attempt_.load(std::memory_order_acquire) == attempt;
    }

private:
    static unsigned decode(const std::array<uint32_t, 4>& pairs, unsigned index) {
        return (pairs[index / 4] >> (8 * (index % 4))) & 0xff;
    }

    std::atomic<uint32_t> attempt_{0};
    std::atomic<uint32_t> last_{0};
    std::array<std::atomic<uint64_t>, maxParticipants> fines_{};
    std::array<std::atomic<uint32_t>, maxParticipants> departed_{};
    unsigned acceptedDepartures_ = 0;
};

inline RoomTicks roomTicks;

} // namespace conversion
