#pragma once
#include <lib/diagnostic_logging.h>

#include "ipx17a_race_roster.h"
#include "ipx17b_wire.h"
#include "lobby_room_options.h"
#ifdef NFS_ADDON_CAREER
#include <lib/custom_event.h>
#endif
#include <algorithm>
#include <array>
#include <random>

namespace ipx18a {

inline constexpr uint32_t order = 0x6fdbec;
inline constexpr unsigned stockAnchors = 8;

inline uint32_t word(win32::WinApplication* app, uint32_t address) {
    return app->getMemory<uint32_t>(address);
}

inline unsigned gridPlayers(win32::WinApplication* app, const x86::CPU& cpu) {
    if (word(app, 0x6fd3b8) != 0)
        return 0;
    const unsigned players = ipx17a::raceRoster(app, cpu).players;
    const unsigned cars = word(app, 0x6fd510);
    const unsigned traffic = word(app, 0x6fd528);
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
    if (traffic) {
        // EA builds the grid for humans and rivals. The dedicated draw
        // permutes only the human slots and leaves the AI slots intact.
        const auto plan = netipx1::lobby_options::normalRacePlan(players,
            word(app, netipx1::lobby_options::opponentCountOption), traffic);
        return plan.canStart && plan.rivals == word(app, 0x6fd520) &&
               !word(app, 0x6fd4e8) && !word(app, 0x6fd4ac) && !word(app, 0x6fd524) &&
               players == word(app, 0x6fd514) &&
               cars == players + plan.rivals + traffic ? players : 0;
    }
#else
    if (traffic)
        return 0;
#endif
    if (players < 2 || players > cars || cars > ipx16b::playerCapacity ||
        cars - players != word(app, 0x6fd520))
        return 0;
    return players;
}

inline unsigned localCustomCompactRows(win32::WinApplication* app) {
#ifdef NFS_ADDON_CAREER
    const unsigned mode = word(app, 0x6fd3b8);
    if (word(app, 0x6fd3b0) != 0 || mode > 3)
        return 0;
    const auto rivals = custom_event::raceOpponentCount(app);
    if (!rivals || *rivals >= ipx16b::playerCapacity)
        return 0;
    const unsigned humanRunners = word(app, 0x6fd518);
    const unsigned humanPolice = word(app, 0x6fd51c);
    const unsigned aiRunners = word(app, 0x6fd520);
    const unsigned aiPolice = word(app, 0x6fd524);
    const unsigned traffic = word(app, 0x6fd528);
    if (humanRunners > 1 || humanPolice != 1 - humanRunners || aiRunners > *rivals ||
        aiPolice > ipx17d::policeRegisterCapacity || !ipx17d::supportedTrafficPool(traffic))
        return 0;
    const unsigned runners = humanRunners + aiRunners;
    if (word(app, 0x6fd510) != runners + humanPolice + aiPolice + traffic)
        return 0;
    // An interceptor counts toward the compact-grid threshold, but uses EA's
    // separate pursuit placement. Conversion can assign that role to an AI.
    const unsigned initialAi = custom_event::localConversionRace() && humanRunners ? 1 : 0;
    const unsigned participants = runners + humanPolice + initialAi;
    if (mode == 2 ? participants > 1 + *rivals : participants != 1 + *rivals)
        return 0;
    return participants > stockAnchors ? runners : 0;
#else
    return 0;
#endif
}

inline unsigned compactCount(win32::WinApplication* app, const x86::CPU& cpu) {
    if (const unsigned local = localCustomCompactRows(app))
        return local;
    if (const unsigned racers = ipx17b::pursuitGridRows(app))
        return racers > stockAnchors ? racers : 0;
    const unsigned players = gridPlayers(app, cpu);
    return players > stockAnchors && players == word(app, 0x6fd510) - word(app, 0x6fd528) ? players : 0;
}

inline uint32_t gridRow(unsigned row) {
    return ipx16b::gridStorage + row * ipx16b::gridRowBytes;
}

// At 42ba51 the native generator has selected the segment and travel direction.
// The following native code derives the lateral offset for edi using that segment.
inline void useOppositeLane(win32::WinApplication* app, x86::CPU& cpu, unsigned row) {
    if (row < stockAnchors || row >= compactCount(app, cpu))
        return;
    const uint32_t anchor = gridRow(row - stockAnchors);
    const auto lateral = int32_t(word(app, anchor + 4));
    const uint32_t segment = word(app, anchor);
    const uint32_t segments = word(app, 0x5dd948);
    if (!lateral || !segments || uint64_t(segments) + uint64_t(segment) * 36 + 36 > UINT32_MAX ||
        !win32::MemMap::containsRange(segments + segment * 36, 36)) {
        std::fprintf(stderr, "[ipx18a-grid-stop] anchor=%u segment=%u lateral=%d\n",
                     row - stockAnchors, segment, lateral);
        std::abort();
    }
    app->getMemory<uint32_t>(cpu.ecx) = segment;
    cpu.edi = lateral < 0 ? 1 : 0;
}

inline void preserveLongitudinalOffset(win32::WinApplication* app, const x86::CPU& cpu) {
    const unsigned row = cpu.ecx;
    if (row >= stockAnchors && row < compactCount(app, cpu))
        app->getMemory<uint32_t>(cpu.ebp - 8) = word(app, gridRow(row - stockAnchors) + 8);
}

#ifdef SERVER_IPX17A_ROLE_PROBE
struct GridDraw {
    win32::WinApplication* app = nullptr;
    ipx17a::RaceRoster roster{};
    std::array<unsigned, ipx16b::playerCapacity> slots{};
    bool pending = false;
};
inline GridDraw draw;

inline void armGridDraw(win32::WinApplication* app, const x86::CPU& cpu) {
    draw = {};
    if (word(app, 0x6fd3b8) != 0 || app->getMemory<uint16_t>(0x7a2278) != 0)
        return;
    const auto roster = ipx17a::raceRoster(app, cpu);
    if (roster.players >= 2)
        draw = {app, roster, {}, true};
}

// The HOST's native type-5 serialization includes all 16 car-to-grid words.
// Run once after accepted native Start. A subsequent load of the same start
// republishes the saved allocation without drawing another permutation.
inline void publishGridDraw(win32::WinApplication* app, const x86::CPU& cpu) {
    if (draw.app != app || word(app, 0x6fd3b8) != 0)
        return;
    const auto roster = ipx17a::raceRoster(app, cpu);
    const unsigned count = gridPlayers(app, cpu);
    if (!count || count != draw.roster.players || roster.machineByRow != draw.roster.machineByRow ||
        app->getMemory<uint16_t>(0x7a2278) != 0 || int32_t(word(app, 0x6fd4f4)) != -1 ||
        !win32::MemMap::containsRange(order, 4 * count)) {
        std::fputs("[ipx18a-grid-stop] invalid dedicated Start roster at type-5 publication\n", stderr);
        std::abort();
    }
    if (draw.pending) {
        for (unsigned row = 0; row < count; ++row)
            draw.slots[row] = word(app, order + 4 * row);
        auto initial = draw.slots;
        std::sort(initial.begin(), initial.begin() + count);
        for (unsigned row = 0; row < count; ++row)
            if (initial[row] != row) {
                std::fputs("[ipx18a-grid-stop] native human grid indices are not a permutation\n", stderr);
                std::abort();
            }
        std::random_device entropy;
        std::mt19937 engine(entropy());
        std::shuffle(draw.slots.begin(), draw.slots.begin() + count, engine);
        draw.pending = false;
        NFS_DIAGNOSTIC(std::printf("[ipx18a-grid-draw] players=%u\n", count));
    }
    for (unsigned row = 0; row < count; ++row)
        app->getMemory<uint32_t>(order + 4 * row) = draw.slots[row];
}
#endif

inline void observePlacement(win32::WinApplication* app, const x86::CPU& cpu) {
    const bool network = ipx17a::raceRoster(app, cpu).players != 0;
#if NFS_DIAGNOSTICS && defined(NFS_ADDON_CAREER)
    const bool local = !network && word(app, 0x6fd3b0) == 0 && custom_event::raceOpponentCount(app);
    if (!network && !local)
        return;
#else
    if (!network)
        return;
#endif
    const uint32_t car = word(app, cpu.ebp - 4);
    if (!win32::MemMap::containsRange(car, 0x224))
        return;
    const unsigned row = word(app, car + 0x1f8);
#if NFS_DIAGNOSTICS && defined(NFS_ADDON_CAREER)
    if (local) {
        const unsigned role = word(app, car + 0x200) & 0x30;
        if (role != 0x10)
            std::fprintf(stderr, "[custom-grid] row=%u slot=%d role=%x segment=%u lateral=%d forward=%d "
                "x=%.6f y=%.6f z=%.6f compact=%u runners=%u:%u police=%u:%u\n",
                row, !role && row < ipx16b::playerCapacity ? int(word(app, order + 4 * row)) : -1,
                role, word(app, car + 8), int32_t(word(app, cpu.ebp - 0x2c)),
                int32_t(word(app, cpu.ebp - 0x24)), double(app->getMemory<float>(car + 0x98)),
                double(app->getMemory<float>(car + 0x9c)), double(app->getMemory<float>(car + 0xa0)),
                localCustomCompactRows(app), word(app, 0x6fd518), word(app, 0x6fd520),
                word(app, 0x6fd51c), word(app, 0x6fd524));
        return;
    }
#endif
    const unsigned mode = word(app, 0x6fd3b8);
    const unsigned count = gridPlayers(app, cpu);
    if (count && row < word(app, 0x6fd510) - word(app, 0x6fd528)) {
        const unsigned slot = word(app, order + 4 * row);
        if (slot >= word(app, 0x6fd510) - word(app, 0x6fd528)) {
            std::fputs("[ipx18a-grid-stop] invalid grid slot\n", stderr);
            std::abort();
        }
        NFS_DIAGNOSTIC(std::printf("[ipx18a-placement] machine=%u row=%u slot=%u segment=%u lateral=%d forward=%d "
                    "x=%.6f y=%.6f z=%.6f\n", unsigned(app->getMemory<uint16_t>(0x7a2278)), row,
                    slot, word(app, car + 8), int32_t(word(app, cpu.ebp - 0x2c)),
                    int32_t(word(app, cpu.ebp - 0x24)), double(app->getMemory<float>(car + 0x98)),
                    double(app->getMemory<float>(car + 0x9c)), double(app->getMemory<float>(car + 0xa0))));
    }
    if (mode == 3) {
        const uint32_t config = word(app, car + 0x220);
        if (!win32::MemMap::containsRange(config, 0x20))
            return;
        NFS_DIAGNOSTIC(std::printf("[ipx18a-pursuit-placement] machine=%u localRow=%d row=%u worldIndex=%u model=%u "
                    "configFlags=%x worldFlags=%x segment=%u policeHumans=%u x=%.6f y=%.6f z=%.6f\n",
                    unsigned(app->getMemory<uint16_t>(0x7a2278)), int32_t(word(app, 0x6fd4f4)),
                    row, word(app, car + 0x1f0), word(app, config + 0x14), word(app, config + 0x18),
                    word(app, car + 0x200), word(app, car + 8), word(app, 0x6fd51c),
                    double(app->getMemory<float>(car + 0x98)), double(app->getMemory<float>(car + 0x9c)),
                    double(app->getMemory<float>(car + 0xa0))));
        const unsigned racers = ipx17b::pursuitGridRows(app);
        if (racers && row < racers && !(word(app, car + 0x200) & 0x20))
            NFS_DIAGNOSTIC(std::printf("[pursuit-grid] machine=%u racers=%u row=%u slot=%u segment=%u lateral=%d forward=%d\n",
                        unsigned(app->getMemory<uint16_t>(0x7a2278)), racers, row,
                        word(app, order + row * 4), word(app, car + 8),
                        int32_t(word(app, cpu.ebp - 0x2c)), int32_t(word(app, cpu.ebp - 0x24))));
    }
}

}
