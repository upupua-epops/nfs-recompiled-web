#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace conversion_cadence {

constexpr unsigned nominal = 64;
constexpr std::array<unsigned, 13> rates{12, 16, 20, 24, 26, 28, 30, 31, 32, 40, 48, 56, nominal};
constexpr auto middleRecovery = 8u;

struct Measurement {
    double ticksPerSecond, scenesPerTick, fullSceneMs, reducedSceneMs, worldMs;
    unsigned deadlineDebtMs;
    int debtChangeMs;
    bool deadlineRebased;
};

class Cadence {
    struct Retry {
        double failedWork = 0;
        unsigned windows = 0;
        unsigned failures = 0;
    };

    unsigned level_ = rates.size() - 1;
    unsigned healthy_ = 0;
    unsigned pressure_ = 0;
    unsigned proposed_ = level_;
    std::array<Retry,rates.size()> retry_{};
    unsigned credit_ = 0;
    uint32_t previousTick_ = 0;
    bool haveTick_ = false;

    static double work(const Measurement& sample, unsigned level) {
        const double opportunities = nominal * std::clamp(sample.scenesPerTick, .75, 1.2);
        const double full = sample.fullSceneMs;
        const double reduced = sample.reducedSceneMs > 0 ? sample.reducedSceneMs : full * .28;
        return opportunities * reduced + nominal * sample.worldMs
            + std::min(double(rates[level]), opportunities) * std::max(0., full - reduced);
    }

    static unsigned capacity(const Measurement& sample, double budget) {
        for (unsigned i = rates.size() - 1; i > 0; --i)
            if (work(sample, i) <= budget) return i;
        return 0;
    }

public:
    unsigned rate() const { return rates[level_]; }

    void observe(const Measurement& sample, bool calibrated) {
        const bool behind = sample.ticksPerSecond < 63.25
            || (sample.deadlineDebtMs > 24 && sample.debtChangeMs > 10);
        pressure_ = behind ? pressure_ + 1 : 0;
        const bool urgent = sample.deadlineRebased || sample.ticksPerSecond < 59.75
            || (sample.deadlineDebtMs > 75 && sample.debtChangeMs > 45);
        const bool sustainedDebt = pressure_ >= 2 && sample.deadlineDebtMs > 58;
        if (urgent || sustainedDebt) {
            healthy_ = pressure_ = 0;
            if (level_ == 0) return;

            auto& retry = retry_[level_];
            retry.failedWork = work(sample, level_);
            retry.failures = std::min(retry.failures + 1, 3u);
            retry.windows = 0;

            // Leave the current rung only when there is sustained debt
            // or a severe overrun. Pick a rung with room to pay debt back.
            const double budget = !urgent && calibrated ? 910. : 900.;
            level_ = std::min(level_ - 1, capacity(sample, budget));
            credit_ = 0;
            return;
        }

        const bool healthy = sample.ticksPerSecond >= 63.5
            && sample.debtChangeMs <= 5 && sample.deadlineDebtMs <= 24;
        const double promotionBudget = calibrated ? 900. : 875.;
        const unsigned possible = healthy ? capacity(sample, promotionBudget) : 0;
        for (unsigned i = level_ + 1; i < retry_.size(); ++i) {
            auto& retry = retry_[i];
            if (retry.failures)
                retry.windows = i <= possible ? retry.windows + 1 : 0;
        }

        if (possible <= level_) {
            healthy_ = 0;
            return;
        }

        // Skip the close, low-rate steps only when the projected workload
        // already fits the 40 FPS rung. Higher rates still recover in order.
        const unsigned next = rates[level_] < 32 && rates[possible] >= 40
            ? middleRecovery : level_ + 1;
        const auto& retry = retry_[next];
        if (retry.failures && retry.windows < (8u << (retry.failures - 1))
            && work(sample, next) > .88 * retry.failedWork) {
            healthy_ = 0;
            return;
        }

        if (proposed_ != next) {
            proposed_ = next;
            healthy_ = 0;
        }
        if (++healthy_ >= 3) {
            level_ = next;
            healthy_ = 0;
            retry_[level_].windows = 0;
        }
    }

    bool admit(uint32_t tick, bool capture) {
        const uint32_t elapsed = haveTick_ ? tick - previousTick_ : 1;
        previousTick_ = tick;
        haveTick_ = true;
        if (rate() == nominal) return true;
        credit_ = std::min(2 * nominal - 1, credit_ + std::min(elapsed, nominal) * rate());
        if (credit_ >= nominal) {
            credit_ -= nominal;
            return true;
        }
        if (capture) credit_ = 0;
        return capture;
    }
};
}
