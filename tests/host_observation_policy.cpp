#include "../experiments/netipx1/server-1b/ipx17a_observation_policy.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main() {
    using ipx17a::activeWorldObservationExpired;
    assert(!activeWorldObservationExpired(21999, false, false));
    assert(activeWorldObservationExpired(22000, false, false));
    assert(!activeWorldObservationExpired(84999, true, false));
    assert(activeWorldObservationExpired(85000, true, false));
    for (bool wide : {false, true}) {
        assert(!activeWorldObservationExpired(22000, wide, true));
        assert(!activeWorldObservationExpired(85000, wide, true));
        assert(!activeWorldObservationExpired(3600000, wide, true));
    }
    std::puts("PASS bounded 22/85s diagnostics and managed-room observation policy");
}
