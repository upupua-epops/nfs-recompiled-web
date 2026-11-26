#pragma once

#ifdef NFS_NETIPX17B
#include "ipx16b_layout.h"
#include "ipx17d_traffic_layout.h"
#include <lib/winapp.h>
#include <cstring>

namespace ipx17b {

inline unsigned pursuitGridRows(win32::WinApplication* app) {
    if (!ipx16b::dedicatedLobbyCapacity(app) ||
        app->getMemory<uint32_t>(0x6fd3b0) != 4 || app->getMemory<uint32_t>(0x6fd3b8) != 3)
        return 0;
    const unsigned humans = app->getMemory<uint32_t>(0x6fd518);
    const unsigned opponents = app->getMemory<uint32_t>(0x6fd520);
    if (humans > ipx16b::playerCapacity || opponents > ipx16b::playerCapacity - humans)
        return 0;
    return humans + opponents;
}

inline unsigned generatedGridRows(win32::WinApplication* app) {
    if (const unsigned racers = pursuitGridRows(app))
        return racers;
    unsigned cars = app->getMemory<uint32_t>(0x6fd510);
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
    const unsigned humans = app->getMemory<uint32_t>(0x6fd514);
    const unsigned opponents = app->getMemory<uint32_t>(0x6fd520);
    const unsigned traffic = app->getMemory<uint32_t>(0x6fd528);
    // 473e9f/473ea3 passes humans + opponents to the native grid-order
    // initializer. Traffic takes the 42bdbd path before the grid lookup.
    if (traffic && humans <= ipx16b::playerCapacity && opponents <= ipx16b::playerCapacity - humans &&
        cars == humans + opponents + traffic && cars <= ipx17d::capacity)
        cars = humans + opponents;
#endif
    if (ipx16b::dedicatedLobbyCapacity(app) && cars > ipx16b::stockGridRows &&
        cars <= ipx16b::playerCapacity)
        return cars;
    return ipx16b::stockGridRows;
}

// 4a5ef0 passes the native payload and its length in EDX/EBX to 4a6440.
// Keep native reliable framing, dispatch and the original type-1 prefix.
inline bool validPayload(win32::WinApplication* app, uint32_t payload, unsigned bytes, unsigned type) {
    if (!ipx16b::dedicatedLobbyCapacity(app)) return true;
    const bool host = app->getMemory<uint16_t>(0x7a22da) != 0;
    if (type != 1 && type != 3 && type != 6 && type != 14) return true;
    if (!win32::MemMap::containsRange(payload, bytes)) return false;
    if (type == 6) {
        const unsigned players = app->getMemory<uint32_t>(0x6fd514);
        return host ? bytes == 6 : players <= ipx16b::playerCapacity &&
                                  bytes == 1u + 4u * (players > 8 ? players : 8u);
    }
    if (type == 14) return !host && bytes == 2 + 2 * ipx16b::departureGateWords(app);
    if (type == 3)
        return bytes == ipx16b::readyRowSize &&
               app->getMemory<uint32_t>(payload + 4) < ipx16b::playerCapacity;
    if (host || (bytes != ipx16b::stockRosterBytes && bytes != ipx16b::expandedRosterBytes))
        return false;
    const unsigned count = app->getMemory<uint16_t>(payload + 98);
    const unsigned local = app->getMemory<uint16_t>(payload + 100);
    if (count < 2 || count > ipx16b::dedicatedMachines || !local || local >= count)
        return false;
    const unsigned prefixSlots = count <= 9 && bytes == ipx16b::stockRosterBytes ? 8 : 9;
    unsigned mask = 0;
    const auto accept = [&](uint16_t machine) {
        if (machine == 0xffff) return true;
        if (!machine || machine >= count || (mask & (1u << machine))) return false;
        mask |= 1u << machine;
        return true;
    };
    for (unsigned row = 0; row < prefixSlots; ++row)
        if (!accept(app->getMemory<uint16_t>(payload + 102 + 2 * row))) return false;
    if (bytes == ipx16b::expandedRosterBytes)
        for (unsigned row = 9; row < ipx16b::playerCapacity; ++row)
            if (!accept(app->getMemory<uint16_t>(payload + ipx16b::stockRosterBytes + 2 * (row - 9))))
                return false;
    return mask == (1u << count) - 2;
}

inline void publishReceivedMap(win32::WinApplication* app, unsigned bytes, uint32_t tail) {
    if (!ipx16b::dedicatedLobbyCapacity(app)) return;
    auto* map = &app->getMemory<uint16_t>(ipx16b::slotMapStorage);
    const unsigned machines = app->getMemory<uint16_t>(0x7a2276);
    const unsigned prefixSlots = machines <= 9 && bytes == ipx16b::stockRosterBytes ? 8 : 9;
    std::memcpy(map, &app->getMemory<void>(ipx16b::legacyRosterMap), prefixSlots * 2);
    std::memset(map + prefixSlots, 0xff, (ipx16b::playerCapacity - prefixSlots) * 2);
    if (bytes == ipx16b::expandedRosterBytes)
        std::memcpy(map + 9, &app->getMemory<void>(tail),
                    ipx16b::expandedRosterBytes - ipx16b::stockRosterBytes);
}
}
#endif
