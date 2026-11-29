#include "../../experiments/netipx1/lobby_room_options.h"

using netipx1::lobby_options::normalRacePlan;

static_assert(!normalRacePlan(0, 2, 8).valid);
static_assert(normalRacePlan(1, 0, 0).valid && !normalRacePlan(1, 0, 0).canStart);
static_assert(normalRacePlan(1, 1, 8).canStart && normalRacePlan(1, 1, 8).rivals == 1);
static_assert(normalRacePlan(1, 2, 8).canStart && normalRacePlan(1, 2, 8).rivals == 7);
static_assert(normalRacePlan(2, 2, 0).canStart && normalRacePlan(2, 2, 0).rivals == 6);
static_assert(normalRacePlan(2, 2, 8).canStart && normalRacePlan(2, 2, 8).rivals == 6);
static_assert(normalRacePlan(2, 2, 40).canStart && normalRacePlan(2, 2, 40).rivals == 6);
static_assert(normalRacePlan(7, 2, 24).canStart && normalRacePlan(7, 2, 24).rivals == 1);
static_assert(normalRacePlan(8, 2, 16).canStart && normalRacePlan(8, 2, 16).rivals == 0);
static_assert(normalRacePlan(9, 2, 8).canStart && normalRacePlan(9, 2, 8).rivals == 0);
static_assert(normalRacePlan(16, 2, 40).canStart && normalRacePlan(16, 2, 40).rivals == 0);
static_assert(!normalRacePlan(17, 0, 0).valid);
static_assert(!normalRacePlan(2, 3, 8).valid);
static_assert(!normalRacePlan(2, 2, 7).valid);
