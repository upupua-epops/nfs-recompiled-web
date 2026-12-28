#pragma once

#include <lib/custom_event.h>

#include <random>

#include "conversion_grid_vehicle.h"

namespace conversion_asset_trial {

inline void selectLocalPolice(WinApplication& app, const x86::CPU& owner, Native catalogueCount,
                              Native catalogueRecord, Native openViv, Native readPhysics, Native closeViv,
                              Native makePolice) {
    if (!custom_event::localConversionRace() || localConversionGrid ||
        read(app, 0x6fd3b0) != 0 || read(app, 0x7a22e0) || !app.executionContextHeld(owner)) return;

    // At 474b4c EA has materialized the real human and AI runner rows.
    // The police append loop has not run and the race has yet to load.
    constexpr auto human = ipx17d::configRows;
    constexpr auto rival = human + ipx17d::configStride;
    constexpr uint32_t humanRunnerCount = 0x6fd518;
    constexpr uint32_t humanPoliceCount = 0x6fd51c;
    constexpr uint32_t aiRunnerCount = 0x6fd520;
    constexpr uint32_t aiPoliceCount = 0x6fd524;
    const auto nativePolice = read(app, aiPoliceCount);
    if (read(app, humanRunnerCount) != 1 || read(app, humanPoliceCount) ||
        read(app, aiRunnerCount) != 1 || !nativePolice ||
        (read(app, uint32_t(owner.ebp) - 4) != 2) ||
        !MemMap::containsRange(human, 2 * ipx17d::configStride) || read(app, vivHandle)) return;

    std::random_device random;
    const unsigned initial = std::uniform_int_distribution<unsigned>(0, 1)(random);
    const auto row = initial == 0 ? human : rival;
    const auto civilModel = read(app, row + 0x14);
    if (read(app, row + 0x18) != (initial == 0 ? 1u : 2u)) return;
    PoliceAssignments entrants{};
    entrants[0].civilian = read(app, human + 0x14);
    entrants[1].civilian = read(app, rival + 0x14);
    const auto assignments = drawPolice(app, owner, entrants, 2, catalogueCount, catalogueRecord,
                                        openViv, readPhysics, closeViv);
    if (!assignments) return;
    const auto interceptor = (*assignments)[initial].interceptor;

    if (initial == 0) {
        app.getMemory<uint32_t>(row + 0x18) = 9;
        app.getMemory<uint32_t>(humanRunnerCount) = 0;
        app.getMemory<uint32_t>(humanPoliceCount) = 1;
        app.getMemory<uint32_t>(aiPoliceCount) = 0;
    } else {
        // Preserve the original rival's name and slot. The native police row
        // initializer supplies the controller descriptor and its colour data.
        std::array<uint8_t, 11> name{};
        std::memcpy(name.data(), &app.getMemory<uint8_t>(row + 0x34), name.size());
        call(app, owner, makePolice, row, initial, 1);
        std::memcpy(&app.getMemory<uint8_t>(row + 0x34), name.data(), name.size());
        app.getMemory<uint32_t>(aiRunnerCount) = 0;
        app.getMemory<uint32_t>(aiPoliceCount) = nativePolice - 1;
        car_catalogue::conversionPoliceConfig = row;
    }
    app.getMemory<uint32_t>(row + 0x14) = interceptor;
    policeAssignments = *assignments;
    ruleInitialOrdinal.store(initial, std::memory_order_relaxed);
    conversionEnabled.store(true, std::memory_order_relaxed);
    localConversionGrid = true;
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-grid] initial=%u civil=%u interceptor=%u class=%u reinforcements=%u laps=%u\n",
                 initial, civilModel, interceptor, *catalogueGrade(app, owner, catalogueRecord, civilModel, false),
                 read(app, aiPoliceCount), read(app, 0x6fd4b4)));
}

inline void finalizeLocalPolice(WinApplication& app) {
    if (localConversionGrid && car_catalogue::conversionPoliceConfig) {
        // Count the AI initial officer after EA appends the reinforcements.
        app.getMemory<uint32_t>(0x6fd524) = read(app, 0x6fd524) + 1;
    }
}

} // namespace conversion_asset_trial
