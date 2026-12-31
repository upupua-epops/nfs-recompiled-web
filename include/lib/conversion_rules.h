#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace conversion {

inline constexpr std::size_t maxParticipants = 16;
// One of the 20 native police rows belongs to the initial interceptor.
inline constexpr std::size_t maxReinforcements = 19;

constexpr unsigned defaultLaps(unsigned participants) {
    return participants <= 4 ? 2 : participants <= 8 ? 3 : 4;
}

enum class Role : uint8_t { Runner, Police, Escaped, LeftRunner, LeftPolice };
enum class Outcome : uint8_t { Running, PoliceWin, Escapes, Abandoned };

struct Driver {
    uint32_t id;
    bool nativeAi;
};

struct Entry {
    Driver driver{};
    Role role = Role::Runner;
    unsigned conversions = 0;
};

struct Counts {
    unsigned runners = 0;
    unsigned police = 0;
    unsigned escaped = 0;
};

class Rules {
public:
    bool start(uint32_t generation, const Driver* drivers, std::size_t count, uint32_t initialPolice,
               const uint32_t* reinforcements, std::size_t reinforcementCount) {
        if (!generation || !drivers || count < 2 || count > participants_.size() ||
            reinforcementCount > reinforcements_.size() || (reinforcementCount && !reinforcements)) return false;
        Rules next;
        next.generation_ = generation;
        next.initial_ = initialPolice;
        for (std::size_t i = 0; i < count; ++i) {
            const auto driver = drivers[i];
            if (next.participant(driver.id)) return false;
            next.participants_[next.count_++] = {driver, driver.id == initialPolice ? Role::Police : Role::Runner, 0};
        }
        const auto* initial = next.participant(initialPolice);
        if (!initial || (reinforcementCount && !initial->driver.nativeAi)) return false;
        next.initialAi_ = initial->driver.nativeAi;
        for (std::size_t i = 0; i < reinforcementCount; ++i) {
            const auto id = reinforcements[i];
            if (next.participant(id) || next.reinforcement(id)) return false;
            next.reinforcements_[next.reinforcementCount_++] = {{id, true}, Role::Police, 0};
        }
        *this = next;
        return true;
    }

    bool fine(uint32_t generation, uint32_t officer, uint32_t runner) {
        if (!canFine(generation, officer, runner)) return false;
        auto* issuer = participant(officer);
        if (!issuer) issuer = reinforcement(officer);
        auto* target = participant(runner);
        target->role = Role::Police;
        ++issuer->conversions;
        if (canRetireReinforcements(*issuer, *target)) retirementRequested_ = true;
        return true;
    }

    // Start the same retirement before conversion only when the native police
    // register is full. Credit and role changes still belong to fine().
    bool requestRetirementForFine(uint32_t generation, uint32_t officer, uint32_t runner) {
        if (!canFine(generation, officer, runner) || !canRetireReinforcements(*entry(officer), *entry(runner)))
            return false;
        retirementRequested_ = true;
        return true;
    }

    bool canFine(uint32_t generation, uint32_t officer, uint32_t runner) const {
        if (!generation_ || generation != generation_) return false;
        const auto* issuer = entry(officer);
        const auto* target = entry(runner);
        return issuer && target && issuer->role == Role::Police && target->role == Role::Runner;
    }

    bool escape(uint32_t generation, uint32_t runner) {
        if (!generation_ || generation != generation_) return false;
        auto* target = participant(runner);
        if (!target || target->role != Role::Runner) return false;
        target->role = Role::Escaped;
        return true;
    }

    bool leave(uint32_t generation, uint32_t player) {
        if (!generation_ || generation != generation_) return false;
        auto* entrant = participant(player);
        if (!entrant) return false;
        switch (entrant->role) {
        case Role::Runner: entrant->role = Role::LeftRunner; return true;
        case Role::Police: entrant->role = Role::LeftPolice; return true;
        default: return false;
        }
    }

    void confirmRetirement() {
        if (!retirementRequested_) return;
        for (std::size_t i = 0; i < reinforcementCount_; ++i)
            reinforcements_[i].role = Role::LeftPolice;
        retirementRequested_ = false;
        retired_ = true;
    }

    Counts counts() const {
        Counts totals;
        for (std::size_t i = 0; i < count_; ++i) {
            switch (participants_[i].role) {
            case Role::Runner: ++totals.runners; break;
            case Role::Police: ++totals.police; break;
            case Role::Escaped: ++totals.escaped; break;
            default: break;
            }
        }
        if (!retired_) totals.police += static_cast<unsigned>(reinforcementCount_);
        return totals;
    }

    Outcome outcome() const {
        const auto totals = counts();
        if (!generation_ || totals.runners) return Outcome::Running;
        if (totals.escaped) return Outcome::Escapes;
        for (std::size_t i = 0; i < count_; ++i)
            if (participants_[i].role == Role::LeftRunner) return Outcome::Abandoned;
        return Outcome::PoliceWin;
    }

    const Entry* entry(uint32_t id) const {
        for (std::size_t i = 0; i < count_; ++i)
            if (participants_[i].driver.id == id) return &participants_[i];
        for (std::size_t i = 0; i < reinforcementCount_; ++i)
            if (reinforcements_[i].driver.id == id) return &reinforcements_[i];
        return nullptr;
    }

    uint32_t generation() const { return generation_; }
    uint32_t initialPolice() const { return initial_; }
    bool retirementRequested() const { return retirementRequested_; }

private:
    bool canRetireReinforcements(const Entry& issuer, const Entry& target) const {
        return initialAi_ && reinforcementCount_ && issuer.driver.nativeAi && !target.driver.nativeAi && !retired_;
    }

    Entry* participant(uint32_t id) {
        for (std::size_t i = 0; i < count_; ++i)
            if (participants_[i].driver.id == id) return &participants_[i];
        return nullptr;
    }

    Entry* reinforcement(uint32_t id) {
        for (std::size_t i = 0; i < reinforcementCount_; ++i)
            if (reinforcements_[i].driver.id == id) return &reinforcements_[i];
        return nullptr;
    }

    std::array<Entry, maxParticipants> participants_{};
    std::array<Entry, maxReinforcements> reinforcements_{};
    std::size_t count_ = 0;
    std::size_t reinforcementCount_ = 0;
    uint32_t generation_ = 0;
    uint32_t initial_ = 0;
    bool initialAi_ = false;
    bool retirementRequested_ = false;
    bool retired_ = false;
};

} // namespace conversion
