#pragma once

#include "ipx16b_layout.h"
#include "ipx17d_traffic_layout.h"

#include <algorithm>
#include <optional>

namespace netipx1::hot_pursuit {

inline constexpr unsigned policePerTarget = 8;
inline constexpr unsigned allInterceptorRunners = 8;

struct Population {
    unsigned runners;
    unsigned interceptors;
    unsigned aiRunners;
    unsigned aiPolice;

    constexpr unsigned vehicles() const {
        return runners + interceptors + aiRunners + aiPolice;
    }
};

constexpr bool supportedTraffic(unsigned traffic) {
    return traffic == 0 || traffic == ipx17d::hometownRushHourLimit;
}

// The native runner and police allowances are independent of traffic.
constexpr std::optional<Population> population(unsigned runners, unsigned interceptors, unsigned traffic) {
    if (runners > ipx16b::playerCapacity ||
        interceptors > ipx16b::playerCapacity - runners ||
        runners + interceptors == 0 || !supportedTraffic(traffic))
        return std::nullopt;

    Population plan{runners, interceptors, 0, 0};
    if (interceptors == 0) {
        plan.aiPolice = std::max(runners + 4, 8u);
    } else if (runners == 0) {
        plan.aiRunners = allInterceptorRunners;
    } else if (runners > interceptors) {
        plan.aiPolice = std::min(4u, (runners - interceptors + 3) / 4);
    }

    if (!ipx17d::fitsVehiclePool(plan.vehicles(), traffic) ||
        interceptors + plan.aiPolice > ipx17d::policeRegisterCapacity)
        return std::nullopt;
    return plan;
}

constexpr bool canAssignPolice(unsigned assigned) {
    return assigned < policePerTarget;
}

} // namespace netipx1::hot_pursuit
