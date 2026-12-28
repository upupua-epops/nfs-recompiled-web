#pragma once
#include <lib/diagnostic_logging.h>

#include "ipx17d_traffic_layout.h"

#include <lib/winapp.h>
#include "ipx16b_layout.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#if NFS_CONVERSION_ROOM
#include <atomic>
#endif
#if defined(__EMSCRIPTEN__) && !defined(SERVER_IPX17A_ROLE_PROBE)
#include <emscripten/emscripten.h>
#endif

namespace ipx17a {

#ifdef SERVER_IPX17A_ROLE_PROBE
inline bool testRaceConfiguration = false;
#else
inline constexpr bool testRaceConfiguration = true;
#endif

struct RaceRoster {
    unsigned players = 0;
    std::array<uint16_t, ipx16b::playerCapacity> machineByRow{};
    int rowFor(uint16_t machine) const {
        for (unsigned row = 0; row < players; ++row)
            if (machineByRow[row] == machine)
                return int(row);
        return -1;
    }
};

// Both builds read the original roster. The dedicated endpoint remains
// machine 0. Compact player rows can follow a different order than peer records.
inline RaceRoster raceRoster(win32::WinApplication* app, const x86::CPU& cpu) {
#ifdef NFS_NETIPX17B
    const uint32_t map = ipx16b::liveSlotMap(app);
#else
    constexpr uint32_t map = ipx16b::legacyRosterMap;
#endif
    const unsigned machines = app->getMemory<uint16_t>(0x7a2276);
    const auto local = app->getMemory<uint16_t>(0x7a2278);
#if defined(NFS_GLIDE3_TOUCH_PREVIEW) || defined(NFS_NETIPX_TOUCH_ROOM_AI)
    const unsigned minMachines = ipx16b::dedicatedLobbyCapacity(app) &&
        app->getMemory<uint32_t>(0x6fd3b8) == 0 ? 2 : 3;
#else
    constexpr unsigned minMachines = 3;
#endif
#ifdef NFS_NETIPX17B
    const bool fullDedicated = machines > 8 && machines <= ipx16b::dedicatedMachines &&
                               ipx16b::dedicatedLobbyCapacity(app);
#else
    const bool fullDedicated = machines == ipx16b::dedicatedMachines && ipx16b::dedicatedLobbyCapacity(app);
#endif
    if (!testRaceConfiguration || cpu.terminate || !app->executionContextHeld(cpu) ||
        machines < minMachines || (machines > 8 && !fullDedicated) || local >= machines ||
        app->getMemory<uint32_t>(0x6fd3b0) != 4 ||
        app->getMemory<uint32_t>(0x55e71c) != 1 ||
        app->getMemory<uint32_t>(0x7a22e0) != 3 || app->getMemory<uint32_t>(0x7a22e4) != 1 ||
        app->getMemory<uint16_t>(0x7a22dc) != 0 ||
        bool(app->getMemory<uint16_t>(0x7a22da)) != (local == 0) ||
        app->getMemory<uint8_t>(0x7a2214) != 1)
        return {};

    RaceRoster roster;
    unsigned assigned = 0;
    const unsigned storedRows = fullDedicated ? ipx16b::playerCapacity : 8;
    for (unsigned slot = 0; slot < storedRows; ++slot) {
        const auto machine = app->getMemory<uint16_t>(map + 2 * slot);
        if (machine == 0xffff)
            continue;
        if (slot != roster.players || !machine || machine >= machines ||
            (assigned & (1u << machine)))
            return {};
        assigned |= 1u << machine;
        roster.machineByRow[roster.players++] = machine;
    }
    return roster.players == machines - 1 ? roster : RaceRoster{};
}

inline bool fullDedicatedRaceRoster(win32::WinApplication* app, const x86::CPU& cpu) {
    const auto players = raceRoster(app, cpu).players;
#ifdef NFS_NETIPX17B
    return players >= 8 && ipx16b::dedicatedLobbyCapacity(app);
#else
    return players == ipx16b::playerCapacity;
#endif
}

#ifdef NFS_NETIPX17B
#if NFS_CONVERSION_ROOM
inline std::atomic<bool> conversionPlanAccepted{};
#endif
// Two-player named rooms and wide races share the dedicated HOST without a
// local player row. Keep the low-count predicate out of indexed barriers.
inline bool namedDedicatedRaceRoster(win32::WinApplication* app, const x86::CPU& cpu,
                                     bool preparingConversion = false) {
    if (fullDedicatedRaceRoster(app, cpu)) return true;
    if (!ipx16b::dedicatedLobbyCapacity(app) ||
        !win32::MemMap::containsRange(ipx16b::slotMapStorage, 2 * ipx16b::playerCapacity))
        return false;
    const auto roster = raceRoster(app, cpu);
    bool normal = false;
#if NFS_CONVERSION_ROOM
    const bool conversion = (preparingConversion || conversionPlanAccepted.load(std::memory_order_relaxed)) &&
        app->getMemory<uint32_t>(0x6fd3b8) == 3 && roster.players >= 2;
#else
    const bool conversion = false;
    (void)preparingConversion;
#endif
#if defined(NFS_GLIDE3_TOUCH_PREVIEW) || defined(NFS_NETIPX_TOUCH_ROOM_AI)
    normal = roster.players > 0 && app->getMemory<uint32_t>(0x6fd3b8) == 0;
#endif
    if (!conversion && !normal && roster.players == 4) {
        // The voice trial uses Hometown Hot Pursuit. The HOST checks Off before Start.
        if (app->getMemory<uint32_t>(0x6fd4ac) != 0 || app->getMemory<uint32_t>(0x6fd3b8) != 3)
            return false;
    } else if (!conversion && !normal && roster.players != 2) {
        return false;
    }
    for (unsigned slot = roster.players; slot < ipx16b::playerCapacity; ++slot)
        if (app->getMemory<uint16_t>(ipx16b::slotMapStorage + 2 * slot) != 0xffff)
            return false;
    return true;
}
#endif

inline unsigned pursuitGateIndex(win32::WinApplication* app, const x86::CPU& cpu,
                                 unsigned carIndex, unsigned groupIndex,
                                 uint32_t groupCars, uint32_t groupCount, unsigned groupCapacity) {
    const auto roster = raceRoster(app, cpu);
    if (!roster.players || carIndex >= roster.players || groupIndex >= groupCapacity ||
        groupIndex >= app->getMemory<uint32_t>(groupCount))
        return carIndex;

    // 42874d writes the world car index. The dedicated roster gives that
    // car's human row a different machine index. Verify both native tables.
    const auto car = uint32_t(app->getMemory<uint32_t>(groupCars + 4 * groupIndex));
    if (car != app->getMemory<uint32_t>(ipx17d::liveAllCars + 4 * carIndex) ||
        !win32::MemMap::containsRange(car, 0x224) ||
        app->getMemory<uint32_t>(car + 0x1f0) != carIndex ||
        app->getMemory<uint32_t>(car + 0x220) != ipx17d::liveConfig + ipx17d::configStride * carIndex)
        return carIndex;
    return roster.machineByRow[carIndex];
}

inline unsigned pursuitRacerGateIndex(win32::WinApplication* app, const x86::CPU& cpu,
                                      unsigned carIndex, unsigned groupIndex) {
    return pursuitGateIndex(app, cpu, carIndex, groupIndex, 0x5efd08, 0x553074, 32);
}

inline unsigned pursuitInterceptorGateIndex(win32::WinApplication* app, const x86::CPU& cpu,
                                            unsigned carIndex, unsigned groupIndex) {
    if (!ipx16b::dedicatedLobbyCapacity(app) || app->getMemory<uint32_t>(0x6fd3b8) != 3)
        return carIndex;
    // 4287e7 registers only human interceptors in this 16-entry list.
    return pursuitGateIndex(app, cpu, carIndex, groupIndex, 0x5efc08, 0x553078, 16);
}

inline uint32_t raceConfigOffset(win32::WinApplication* app, const x86::CPU& cpu, uint32_t original) {
    const auto roster = raceRoster(app, cpu);
    if (!roster.players)
        return original;
    const int row = roster.rowFor(uint16_t(cpu.ecx));
    if (row < 0) {
        std::fprintf(stderr, "[ipx17a-race-config-stop] pc=49ad3f machine=%u has no row\n", uint32_t(cpu.ecx));
        std::abort();
    }
    return 108 * unsigned(row);
}

#if defined(__EMSCRIPTEN__) && !defined(SERVER_IPX17A_ROLE_PROBE)
inline bool keepDedicatedOpponentOption(win32::WinApplication* app, const x86::CPU& cpu) {
    // The receiving lobby already applied Opponent Car: None. The local
    // car-class menu would otherwise select AI again after that publication.
#ifdef NFS_NETIPX17B
    // Named two-player rooms also use the dedicated allocation.
    bool supported = namedDedicatedRaceRoster(app, cpu);
#else
    bool supported = fullDedicatedRaceRoster(app, cpu);
#endif
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
    supported |= ipx16b::lobbyCapacity(app) == ipx16b::legacyMachines &&
        app->getMemory<uint32_t>(0x6fd4ac) == 0 && app->getMemory<uint32_t>(0x6fd4e8) == 0 &&
        app->getMemory<uint8_t>(0x79f909) == 0 && raceRoster(app, cpu).players == 2;
#endif
    if (!supported || app->getMemory<uint16_t>(0x7a22da) ||
        app->getMemory<uint16_t>(0x7a2298) || app->getMemory<uint8_t>(0x79f8f0) != 2 ||
        app->getMemory<uint8_t>(0x79f8f1) || app->getMemory<uint32_t>(0x6fd3b8) ||
        app->getMemory<uint32_t>(0x6fd4ac) != app->getMemory<uint8_t>(0x79f8f2) ||
        app->getMemory<uint8_t>(0x79f908) || app->getMemory<uint32_t>(0x6fd4d0))
        return false;
    static unsigned reports = 0;
    if (reports++ < 4)
        NFS_DIAGNOSTIC(std::printf("[ipx17a-opponents-retained] pc=44bfb1 machine=%u wire=0 applied=0\n",
                    unsigned(app->getMemory<uint16_t>(0x7a2278))));
    return true;
}

inline void observeOpponentOption(win32::WinApplication* app, const x86::CPU& cpu, uint32_t pc,
                                  uint32_t next) {
    if (!ipx16b::dedicatedLobbyCapacity(app) || app->getMemory<uint16_t>(0x7a22da) ||
        app->getMemory<uint32_t>(0x7a22e0) != 3 || !app->executionContextHeld(cpu))
        return;
    const auto current = uint32_t(app->getMemory<uint32_t>(0x6fd4d0));
    static unsigned reports = 0;
    if (pc != 0x473cd9 && current == next)
        return;
    if (reports++ >= 64)
        return;
    NFS_DIAGNOSTIC(std::printf("[ipx17a-opponents] pc=%x ms=%.3f machine=%u current=%u next=%u wire=%u mode=%u configMode=%u\n",
                pc, emscripten_get_now(), unsigned(app->getMemory<uint16_t>(0x7a2278)), current, next,
                unsigned(app->getMemory<uint8_t>(0x79f908)), uint32_t(app->getMemory<uint32_t>(0x6fd3b0)),
                uint32_t(app->getMemory<uint32_t>(0x6fd3b8))));
}

inline uint32_t clientRoleOperand(win32::WinApplication* app, const x86::CPU& cpu) {
    const uint32_t row = app->getMemory<uint32_t>(0x6fd4f4);
    if (row || app->getMemory<uint16_t>(0x7a22da))
        return row;
    const uint16_t machine = app->getMemory<uint16_t>(0x7a2278);
    const auto roster = raceRoster(app, cpu);
    // Both legacy instructions compare this operand with zero. Zero was
    // the player-host discriminator in the original Client-Server roster.
    return roster.rowFor(machine) == 0 ? 1u : row;
}

inline void observeClientCredit(win32::WinApplication* app, const x86::CPU& cpu) {
    const uint32_t credit = app->getMemory<uint32_t>(0x560104);
    if (credit > 8 && credit % 256)
        return;
    if (!raceRoster(app, cpu).players || app->getMemory<uint16_t>(0x7a22da))
        return;
    NFS_DIAGNOSTIC(std::printf("[ipx17a-safari-credit] pc=4c663b at=%.3f machine=%u row=%u credit=%u tick=%u\n",
                emscripten_get_now(), unsigned(app->getMemory<uint16_t>(0x7a2278)),
                uint32_t(app->getMemory<uint32_t>(0x6fd4f4)), credit,
                uint32_t(app->getMemory<uint32_t>(0x7d3684))));
}
#endif

inline void traceRaceConfiguration(win32::WinApplication* app, const x86::CPU& cpu, uint32_t pc) {
    const auto roster = raceRoster(app, cpu);
    if (!roster.players)
        return;
    constexpr uint32_t configs = ipx17d::liveConfig;
    const unsigned humans = app->getMemory<uint32_t>(0x6fd514);
    const unsigned cars = app->getMemory<uint32_t>(0x6fd510);
    NFS_DIAGNOSTIC(std::printf("[ipx17a-race-config] pc=%06x machine=%u machines=%u humans=%u cars=%u localRow=%d\n",
                pc, unsigned(app->getMemory<uint16_t>(0x7a2278)),
                unsigned(app->getMemory<uint16_t>(0x7a2276)), humans, cars,
                int32_t(app->getMemory<uint32_t>(0x6fd4f4))));
#if defined(NFS_GLIDE3_TOUCH_PREVIEW) || defined(NFS_NETIPX_TOUCH_ROOM_AI)
    if (pc == 0x473e9f) NFS_DIAGNOSTIC(std::printf("[touch-room-loading] machine=%u humans=%u rivals=%u traffic=%u opponent=%u\n",
        unsigned(app->getMemory<uint16_t>(0x7a2278)), humans, uint32_t(app->getMemory<uint32_t>(0x6fd520)),
        uint32_t(app->getMemory<uint32_t>(0x6fd528)), uint32_t(app->getMemory<uint32_t>(0x6fd4d4))));
#endif
    for (unsigned row = 0; row < roster.players; ++row) {
        char name[12]{};
        const uint32_t config = configs + 108 * row;
        for (unsigned ch = 0; ch < 11; ++ch)
            name[ch] = app->getMemory<char>(config + 0x34 + ch);
        NFS_DIAGNOSTIC(std::printf("[ipx17a-race-row] row=%u machine=%u name=%s car=%u\n", row,
                    unsigned(roster.machineByRow[row]), name,
                    uint32_t(app->getMemory<uint32_t>(config + 0x14))));
    }
}

}
