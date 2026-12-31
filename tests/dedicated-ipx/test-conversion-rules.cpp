#include <lib/conversion_rules.h>
#include "../../experiments/modern-glide3/conversion_room_ticks.h"

#include <array>
#include <cassert>
#include <cstdio>

using conversion::Driver;
using conversion::Outcome;
using conversion::Role;
using conversion::Rules;

static_assert(conversion::defaultLaps(2) == 2 && conversion::defaultLaps(4) == 2);
static_assert(conversion::defaultLaps(5) == 3 && conversion::defaultLaps(8) == 3);
static_assert(conversion::defaultLaps(9) == 4 && conversion::defaultLaps(16) == 4);

int main() {
    const std::array<Driver, 3> drivers{{{30, true}, {17, false}, {23, true}}};
    const std::array<uint32_t, 2> officers{{44, 51}};
    Rules round;
    assert(round.start(4, drivers.data(), drivers.size(), 30, officers.data(), officers.size()));
    assert(round.initialPolice() == 30);
    assert(round.counts().runners == 2 && round.counts().police == 3);
    assert(!round.fine(3, 44, 17));

    // An AI runner's conversion does not remove the reinforcements. The
    // new officer can fine a human. A duplicate never awards a second credit.
    assert(round.fine(4, 44, 23));
    assert(round.entry(23)->role == Role::Police);
    assert(round.entry(44)->conversions == 1 && !round.retirementRequested());
    assert(!round.fine(4, 44, 23));
    assert(round.fine(4, 23, 17));
    assert(round.entry(23)->conversions == 1 && round.retirementRequested());
    assert(round.counts().police == 5 && round.outcome() == Outcome::PoliceWin);
    round.confirmRetirement();
    assert(round.counts().police == 3 && round.entry(44)->role == Role::LeftPolice);
    assert(round.entry(44)->conversions == 1 && round.entry(23)->role == Role::Police);

    // Restart clears progress and does not accept a prior race's events.
    assert(round.start(5, drivers.data(), drivers.size(), 30, officers.data(), officers.size()));
    assert(round.entry(44)->conversions == 0 && !round.retirementRequested());
    assert(!round.escape(4, 17));
    assert(round.escape(5, 17));
    assert(!round.fine(5, 30, 17) && !round.escape(5, 17));
    assert(!round.leave(5, 17) && round.entry(17)->role == Role::Escaped);
    assert(round.outcome() == Outcome::Running);
    assert(round.fine(5, 30, 23));
    assert(round.outcome() == Outcome::Escapes && round.counts().escaped == 1);

    // A human initial officer has no native reinforcements. A disconnected
    // runner is resolved without an escape or a conversion for anyone.
    assert(!round.start(6, drivers.data(), drivers.size(), 17, officers.data(), officers.size()));
    assert(round.generation() == 5);
    assert(round.start(6, drivers.data(), drivers.size(), 17, nullptr, 0));
    assert(round.leave(6, 23) && !round.fine(6, 17, 23));
    assert(round.fine(6, 17, 30));
    assert(round.outcome() == Outcome::Abandoned && !round.retirementRequested());

    // The last human fine may have to wait for a full police register to
    // release a reinforcement slot. The original issuer keeps the credit.
    assert(round.start(7, drivers.data(), drivers.size(), 30, officers.data(), officers.size()));
    assert(!round.requestRetirementForFine(6, 44, 17));
    assert(!round.requestRetirementForFine(7, 44, 23));
    assert(round.requestRetirementForFine(7, 44, 17));
    assert(round.retirementRequested() && round.entry(17)->role == Role::Runner);
    assert(round.entry(44)->conversions == 0 && round.fine(7, 44, 17));
    round.confirmRetirement();
    assert(round.entry(17)->role == Role::Police && !round.retirementRequested());
    assert(round.entry(44)->role == Role::LeftPolice && round.entry(44)->conversions == 1);

    std::array<Driver, conversion::maxParticipants> full{};
    for (uint32_t i = 0; i < full.size(); ++i) full[i] = {100 + i, false};
    assert(round.start(7, full.data(), full.size(), 100, nullptr, 0));
    for (uint32_t i = 1; i < full.size(); ++i) assert(round.fine(7, 100, 100 + i));
    assert(round.counts().police == 16 && round.entry(100)->conversions == 15);
    assert(round.outcome() == Outcome::PoliceWin);
    full.back().id = full.front().id;
    assert(!round.start(8, full.data(), full.size(), 100, nullptr, 0));
    assert(round.generation() == 7);

    conversion::RoomTicks ticks;
    ticks.open(9);
    assert(!ticks.ready(9, 512));
    assert(!ticks.accept(8, 512, 0, {}));
    assert(ticks.accept(9, 512, 0, {}));
    assert(ticks.ready(9, 512) && !ticks.ready(9, 513));
    assert(!ticks.accept(9, 514, 0, {}));
    // Two fines with the same native runner fail together. A valid batch
    // maps police machines 16 and 1 to runner machines 1 and 16.
    assert(!ticks.accept(9, 513, 2, {0x020f, 0, 0, 0}));
    assert(ticks.accept(9, 513, 2, {0xf00f, 0, 0, 0}));
    assert(ticks.officer(9, 513, 1) == 16 && ticks.officer(9, 513, 16) == 1);
    assert(!ticks.officer(9, 513, 2) && !ticks.officer(9, 512, 1));
    assert(!ticks.accept(9, 514, 1, {0x0f, 0, 0, 0}));
    assert(ticks.accept(9, 514, 0, {}, 0x8000));
    assert(!ticks.departed(9, 513, 16));
    assert(ticks.departed(9, 514, 16));
    assert(!ticks.accept(9, 515, 0, {}, 0));
    assert(!ticks.accept(9, 515, 0, {}, 0x18000));
    assert(ticks.accept(9, 515, 0, {}, 0x8000));
    ticks.open(10);
    assert(!ticks.ready(9, 513) && !ticks.ready(10, 512));
    assert(ticks.accept(10, 512, 0, {}) && !ticks.officer(10, 512, 16));
    assert(!ticks.departed(10, 512, 16));
    std::puts("Conversion rules: fines, retirement, escapes, disconnection, Restart, 16 entrants passed");
    std::puts("Conversion confirmation: frontier, two fines, 16 machines and attempt changes passed");
}
