#pragma once

#include <array>
#include <cstdint>
#include "ipx17d_traffic_layout.h"

namespace netipx1::lobby_options {

// Dedicated control envelopes. EA continues to publish Class and Opponent
// through its original type-2 options packet.
constexpr unsigned classOp = 32;
constexpr unsigned opponentOp = 33;
constexpr unsigned firstAssistOp = 34;
constexpr unsigned assistStateOp = 40;
constexpr unsigned trafficOp = 41;
constexpr unsigned opponentNumberOp = 43;
constexpr unsigned reverseTrackOp = 45;
constexpr unsigned mirrorTrackOp = 46;
constexpr std::array<uint32_t, 2> trackVariantAddresses{0x6fd4c0, 0x6fd4c4};

constexpr bool trackVariant(unsigned operation) {
    return operation == reverseTrackOp || operation == mirrorTrackOp;
}
constexpr std::array<unsigned, 5> trafficPools{0, 8, 16, 24, 40};
constexpr uint32_t nativeTrafficOff = 0x6fd4e8;
constexpr uint32_t classAddress = 0x6fd504;
constexpr uint32_t opponentAddress = 0x6fd4d4;
constexpr uint32_t opponentCountOption = 0x6fd4d0;
constexpr unsigned invalidRacePopulation = 10;
constexpr std::array<uint32_t, 6> assists{
    0x6fd474, 0x6fd478, 0x6fd47c, 0x6fd480, 0x6fd484, 0x6fd488
};

constexpr unsigned operation(uint32_t address) {
    if (address == classAddress) return classOp;
    if (address == opponentAddress) return opponentOp;
    for (unsigned i = 0; i < trackVariantAddresses.size(); ++i)
        if (address == trackVariantAddresses[i]) return reverseTrackOp + i;
    for (unsigned i = 0; i < assists.size(); ++i)
        if (address == assists[i]) return firstAssistOp + i;
    return 0;
}

constexpr bool writable(unsigned operation) {
    return (operation >= classOp && operation < assistStateOp) || trackVariant(operation);
}

constexpr bool permitted(unsigned operation, unsigned value, unsigned mode) {
    if (operation == classOp) return mode <= 3 && value <= 3 &&
        (value != 3 || (mode != 1 && mode != 2));
    if (trackVariant(operation)) return mode == 0 && value < 2;
    if (operation == opponentOp) return (mode == 0 || mode == 3) && value < 53;
    return operation >= firstAssistOp && operation < assistStateOp && mode == 0 && value < 2;
}

struct NormalRacePlan {
    unsigned rivals;
    bool valid;
    bool canStart;
};

constexpr NormalRacePlan normalRacePlan(unsigned humans, unsigned number, unsigned traffic) {
    if (humans == 0 || humans > 16 || number > 2) return {};
    const unsigned rivals = humans >= 8 || number == 0 ? 0 : number == 1 ? 1 : 8 - humans;
    const bool valid = ipx17d::supportedTrafficPool(traffic) &&
        ipx17d::fitsVehiclePool(humans + rivals, traffic);
    return {rivals, valid, valid && (humans >= 2 || rivals > 0)};
}

}
