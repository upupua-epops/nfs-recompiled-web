#include "ipx_hot_pursuit_policy.h"
#include "server-1b/sc32_capacity.h"

#include <cassert>
#include <limits>

int main() {
    using namespace netipx1::hot_pursuit;
    const auto largest = population(16, 0, 40);
    assert(largest && largest->vehicles() == 36 && largest->aiPolice == 20 && largest->aiRunners == 0);
    assert(ipx17d::sc32::capacityFor(largest->vehicles() + 40, false) == 533);
    assert(ipx17d::sc32::capacityFor(largest->vehicles() + 40, true) == 534);
    assert(ipx17d::sc64::capacityFor(largest->vehicles() + 40) == 230);

    const auto mixed = population(12, 4, 40);
    assert(mixed && mixed->aiPolice == 2 && mixed->aiRunners == 0 && mixed->vehicles() == 18);
    const auto allInterceptors = population(0, 16, 40);
    assert(allInterceptors && allInterceptors->aiPolice == 0 && allInterceptors->aiRunners == 8 &&
           allInterceptors->vehicles() == 24);

    for (unsigned runners = 0; runners <= 16; ++runners) {
        for (unsigned interceptors = 0; interceptors <= 16; ++interceptors) {
            const unsigned humans = runners + interceptors;
            const auto result = population(runners, interceptors, 40);
            const auto off = population(runners, interceptors, 0);
            assert(bool(result) == (humans > 0 && humans <= 16));
            assert(bool(off) == bool(result));
            for (unsigned traffic : {0u, 8u, 16u, 24u, 40u}) {
                const auto level = population(runners, interceptors, traffic);
                assert(bool(level) == bool(off));
                if (level) {
                    assert(level->runners == off->runners && level->interceptors == off->interceptors);
                    assert(level->aiRunners == off->aiRunners && level->aiPolice == off->aiPolice);
                    assert(ipx17d::fitsVehiclePool(level->vehicles(), traffic));
                }
            }
            assert(!population(runners, interceptors, 41));
            if (!result)
                continue;
            assert(result->vehicles() <= 36);
            assert(result->aiRunners == off->aiRunners && result->aiPolice == off->aiPolice);
            assert(interceptors + result->aiPolice <= ipx17d::policeRegisterCapacity);
            if (!runners)
                assert(result->aiRunners == 8 && result->aiPolice == 0);
            if (runners == interceptors && humans > 0)
                assert(result->aiPolice == 0);
            if (runners > 0 && interceptors > 0 && runners > interceptors) {
                const unsigned difference = runners - interceptors;
                assert(result->aiPolice <= 4);
                assert(4 * result->aiPolice >= difference);
                assert(4 * (result->aiPolice - 1) < difference);
            }
        }
    }
    assert(!population(std::numeric_limits<unsigned>::max(), 1, 40));
    assert(!population(1, std::numeric_limits<unsigned>::max(), 40));
    assert(canAssignPolice(7));
    assert(!canAssignPolice(8));
    assert(!canAssignPolice(20));
}
