#pragma once

#include "conversion_grid_vehicle.h"

#if NFS_CONVERSION_ROOM
#include <emscripten/threading.h>

namespace conversion_asset_trial {

using GridNodes = std::array<std::array<uint8_t, 6>, conversion::maxParticipants>;

inline GridNodes gridNodes(WinApplication& app, unsigned count) {
    GridNodes nodes{};
    for (unsigned machine = 1; machine <= count; ++machine) {
        const auto peer = read(app, ipx16b::peerPointers + 4 * machine);
        if (!MemMap::containsRange(peer, 0x3e)) continue;
        for (unsigned byte = 0; byte < nodes[machine - 1].size(); ++byte)
            nodes[machine - 1][byte] = app.getMemory<uint8_t>(peer + 0x38 + byte);
    }
    return nodes;
}

inline void selectRoomPolice(WinApplication& app, const x86::CPU& owner, Native catalogueCount,
                             Native catalogueRecord) {
    if (read(app, 0x6fd3b8) != 3 || !ipx16b::dedicatedLobbyCapacity(&app)) return;
    const auto roster = ipx17a::raceRoster(&app, owner);
    if (roster.players < 2 || roster.players > conversion::maxParticipants) return;
    const auto nodes = gridNodes(app, roster.players);
    const auto localMachine = unsigned(app.getMemory<uint16_t>(0x7a2278));
    const auto attempt = localMachine ? conversion::roomTicks.attempt() : unsigned(MAIN_THREAD_EM_ASM_INT({
        return Module.approvedConversionAttempt?.() ?? 0;
    }));
    if (!attempt) return;
    PoliceAssignments assignments{};
    const unsigned selection = MAIN_THREAD_EM_ASM_INT({
        const read = Module.approvedConversionGrid ?? Module.nfsRoomTracks?.conversionGrid;
        return read?.($0, $1, $2, $3) ?? 0;
    }, nodes.data(), roster.players, localMachine, assignments.data());
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-room-preflight] local=%u players=%u selection=%u "
        "civil=%u police=%u rivals=%u staged=%u\n",
        localMachine, roster.players, selection, read(app, 0x6fd518), read(app, 0x6fd51c),
        read(app, 0x6fd520), read(app, uint32_t(owner.ebp) - 4)));
    const auto reject = [&] { conversionMismatch(app, 0, roster.players); };
    if (!selection) return reject();
    const auto machine = unsigned(selection & 0xff);
    const auto laps = selection >> 8;
    const auto row = roster.rowFor(uint16_t(machine));
    constexpr uint32_t humanRunnerCount = 0x6fd518;
    constexpr uint32_t humanPoliceCount = 0x6fd51c;
    constexpr uint32_t aiRunnerCount = 0x6fd520;
    constexpr uint32_t aiPoliceCount = 0x6fd524;
    if (row < 0 || laps < 1 || laps > 64 ||
        read(app, humanRunnerCount) != roster.players || read(app, humanPoliceCount) ||
        read(app, aiRunnerCount) ||
        read(app, uint32_t(owner.ebp) - 4) != roster.players ||
        !MemMap::containsRange(ipx17d::configRows, roster.players * ipx17d::configStride))
        return reject();
    const auto count = uint32_t(call(app, owner, catalogueCount).eax);
    for (unsigned i = 0; i < roster.players; ++i) {
        const auto descriptor = ipx17d::configRows + i * ipx17d::configStride;
        const auto& pair = assignments[roster.machineByRow[i] - 1];
        if (read(app, descriptor + 0x18) != 1 || read(app, descriptor + 0x14) != pair.civilian ||
            pair.interceptor >= count) return reject();
        const auto grade = catalogueGrade(app, owner, catalogueRecord, pair.civilian, false);
        if (!grade || catalogueGrade(app, owner, catalogueRecord, pair.interceptor, true) != grade)
            return reject();
    }
    const auto descriptor = ipx17d::configRows + unsigned(row) * ipx17d::configStride;
    const auto& police = assignments[machine - 1];
    app.getMemory<uint32_t>(descriptor + 0x14) = police.interceptor;
    app.getMemory<uint32_t>(descriptor + 0x18) = 9;
    app.getMemory<uint32_t>(humanRunnerCount) = roster.players - 1;
    app.getMemory<uint32_t>(humanPoliceCount) = 1;
    app.getMemory<uint32_t>(aiPoliceCount) = 0;
    app.getMemory<uint32_t>(0x6fd4b4) = laps;
    app.getMemory<uint32_t>(0x6fd4b8) = laps + 1;
    app.getMemory<uint32_t>(0x6fd4bc) = laps + 1;
    ruleInitialOrdinal.store(unsigned(row), std::memory_order_relaxed);
    policeAssignments = assignments;
    conversionRoster = roster;
    roomAttempt = attempt;
    roomConversionGrid = true;
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-room-start] local=%u row=%d machine=%u civil=%u officer=%u "
        "class=%u entrants=%u laps=%u\n", localMachine, row, machine, police.civilian, police.interceptor,
        *catalogueGrade(app, owner, catalogueRecord, police.civilian, false), roster.players, laps));
}

} // namespace conversion_asset_trial
#endif
