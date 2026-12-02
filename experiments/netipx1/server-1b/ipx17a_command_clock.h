#pragma once
#include <lib/diagnostic_logging.h>

#include "../ipx17d_traffic_layout.h"
#include "ipx17a_role_boundary.h"
#include "ipx17a_observation_policy.h"
#include <emscripten/emscripten.h>
#ifdef NFS_NETIPX17C_TRACE
#include "ipx17c_clock_trace.h"
#endif

namespace ipx17a {

struct SceneCost {
    unsigned passes = 0;
    uint64_t micros = 0;
    uint64_t maxMicros = 0;
};

struct HostCommandClock {
    win32::WinApplication* app = nullptr;
    uint32_t cursor = 0;
    unsigned reportedCredits = 0;
    unsigned reportedReceives = 0;
    unsigned receivedRows = 0;
    double goAt = 0;
    std::array<uint32_t, 3> reportedCommands{};
    unsigned commandChanges = 0;
    std::array<SceneCost, 3> sceneCost{};
    double vacantAt = 0;
    bool reportedVacancyDeadline = false;
    bool expiryActionDispatched = false;
    bool expiryFromActiveRace = false;
    unsigned controlledResultPolls = 0;
    bool controlledResultPublished = false;
};

// Accessed only with the guest VM owned. This is a clock cursor and has no
// entry in the player table, command rings, or packets.
inline HostCommandClock hostClock;
inline bool observeLastRaceQuit = false;
inline bool observeRaceVacancyDeadline = false;
inline bool expireRaceVacancy = false;
inline bool controlledRaceResult = false;
inline thread_local const x86::CPU* hostClockWriter = nullptr;
inline thread_local const x86::CPU* hostClockReceiver = nullptr;
inline thread_local const x86::CPU* hostPauseClock = nullptr;
inline thread_local uint16_t receivedMachine = 0;

inline bool useHostCommandClock(win32::WinApplication* app, const x86::CPU& cpu) {
    return testCommandClock && hostClock.app == app && omitDedicatedPresentation(app, cpu) &&
           app->getMemory<uint32_t>(0x6fd50c) == 0;
}

// Same inclusive native pipeline as the 16F NativeBlockPipeline timer.
// This measures wall time, including any native callees and dispatches.
struct SceneCostScope {
    SceneCostScope(win32::WinApplication* app, const x86::CPU& cpu) {
        if (!testActiveRace || hostClock.app != app || !hostClock.goAt || cpu.terminate ||
            !app->executionContextHeld(cpu) || !app->getMemory<uint32_t>(0x7d3680))
            return;
        const uint32_t view = app->getMemory<uint32_t>(0x5dd830);
        cost = &hostClock.sceneCost[view == 0x5dd0e0 ? 0 : view == 0x5dd134 ? 1 : 2];
        start = emscripten_get_now();
    }

    ~SceneCostScope() {
        if (!cost)
            return;
        const uint64_t micros = uint64_t((emscripten_get_now() - start) * 1000);
        ++cost->passes;
        cost->micros += micros;
        if (micros > cost->maxMicros)
            cost->maxMicros = micros;
    }

    SceneCostScope(const SceneCostScope&) = delete;
    SceneCostScope& operator=(const SceneCostScope&) = delete;

private:
    SceneCost* cost = nullptr;
    double start = 0;
};

inline void initializeHostCommandClock(win32::WinApplication* app, const x86::CPU& cpu) {
    if (!testCommandClock || !omitDedicatedPresentation(app, cpu))
        return;
    // The original prefill loop just initialized every real row. Read its
    // native next ordinal before phase 6 can admit an input callback.
    hostClock = {app, uint32_t(app->getMemory<uint32_t>(ipx16b::slotCursors))};
    NFS_DIAGNOSTIC(std::printf("[ipx17a-clock-init] pc=4c64ac cursor=%u credit=%u\n", hostClock.cursor,
                uint32_t(app->getMemory<uint32_t>(0x560104))));
}

struct HostClockWriteScope {
    explicit HostClockWriteScope(const x86::CPU* cpu) : active(cpu != nullptr) {
        if (!active)
            return;
        if (hostClockWriter || int32_t(cpu->eax) != -1)
            std::abort();
        hostClockWriter = cpu;
    }
    ~HostClockWriteScope() {
        if (active)
            hostClockWriter = nullptr;
    }
    HostClockWriteScope(const HostClockWriteScope&) = delete;
    HostClockWriteScope& operator=(const HostClockWriteScope&) = delete;
    bool active;
};

inline int dedicatedCommandRow(win32::WinApplication* app, const x86::CPU& cpu) {
    const auto machine = static_cast<uint16_t>(cpu.eax);
    const int row = raceRoster(app, cpu).rowFor(machine);
    if (row < 0)
        return -1;
    const auto record = uint32_t(app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * machine));
    if (record != cpu.esi || !win32::MemMap::containsRange(record, ipx16b::peerRecordSize) ||
        app->getMemory<uint32_t>(record + 36) == 0)
        return -1;
    return row;
}

struct HostClockReceiveScope {
    HostClockReceiveScope(const x86::CPU& cpu, uint16_t machine) {
        if (hostClockWriter || hostClockReceiver || !machine)
            std::abort();
        hostClockReceiver = &cpu;
        receivedMachine = machine;
    }
    ~HostClockReceiveScope() {
        receivedMachine = 0;
        hostClockReceiver = nullptr;
    }
    HostClockReceiveScope(const HostClockReceiveScope&) = delete;
    HostClockReceiveScope& operator=(const HostClockReceiveScope&) = delete;
};

inline void recordRemoteCommand(win32::WinApplication* app, const x86::CPU& cpu) {
    if (hostClockReceiver != &cpu)
        return;
    const unsigned row = cpu.ebx;
    if (row >= ipx16b::playerCapacity)
        std::abort();
    const bool firstForRow = !(hostClock.receivedRows & (1u << row));
    hostClock.receivedRows |= 1u << row;
    if (!firstForRow && hostClock.reportedReceives++ >= 12)
        return;
    NFS_DIAGNOSTIC(std::printf("[ipx17a-clock-remote] pc=4c6790 machine=%u row=%u ordinal=%u sample=%u\n",
                unsigned(receivedMachine), row,
                uint32_t(app->getMemory<uint32_t>(ipx16b::slotCursors + 4 * row)),
                uint32_t(app->getMemory<uint32_t>(0x79c4ac))));
}

inline void recordHostClockCredit(win32::WinApplication* app, const x86::CPU& cpu) {
#ifdef NFS_NETIPX17C_TRACE
    if (ipx17c::active.load(std::memory_order_relaxed) && useHostCommandClock(app, cpu)) {
        ipx17c::record(ipx17c::Stage::credit, app->getMemory<uint32_t>(0x560104),
                       hostClock.cursor, app->getMemory<uint32_t>(0x7d3684));
    }
#endif
    if (!useHostCommandClock(app, cpu) || hostClock.reportedCredits++ >= 12)
        return;
    NFS_DIAGNOSTIC(std::printf("[ipx17a-clock-credit] pc=4c613b ordinal=%u credit=%u consumed=%u "
                "slot0Cursor=%u slot1Cursor=%u sample=%u\n",
                hostClock.cursor - 1, uint32_t(app->getMemory<uint32_t>(0x560104)),
                uint32_t(app->getMemory<uint32_t>(0x7d5714)),
                uint32_t(app->getMemory<uint32_t>(ipx16b::slotCursors)),
                uint32_t(app->getMemory<uint32_t>(ipx16b::slotCursors + 4)),
                uint32_t(app->getMemory<uint32_t>(0x79c4ac))));
}

inline bool completedClockProbe(win32::WinApplication* app, const x86::CPU& cpu) {
    if (!testCommandReceive || testActiveRace || !useHostCommandClock(app, cpu) || hostClock.reportedCredits < 4)
        return false;
    const unsigned players = raceRoster(app, cpu).players;
    return hostClock.receivedRows == (1u << players) - 1;
}

inline bool raceVacant(win32::WinApplication* app, const x86::CPU& cpu) {
    const auto roster = raceRoster(app, cpu);
    if (!roster.players || app->getMemory<uint32_t>(0x7a01e0) != 0)
        return false;
    const unsigned capacity = ipx16b::dedicatedLobbyCapacity(app) ? ipx16b::remoteCapacity : legacySlots - 1;
    if (!win32::MemMap::containsRange(ipx16b::peerRecords, capacity * ipx16b::peerRecordSize))
        return false;
    for (unsigned machine = 1; machine <= roster.players; ++machine)
        if (app->getMemory<uint16_t>(ipx16b::gates + 2 * machine) != 1) return false;
    for (unsigned i = 0; i < capacity; ++i) {
        const auto record = ipx16b::peerRecords + i * ipx16b::peerRecordSize;
        if (app->getMemory<uint32_t>(record + 36)) return false;
    }
    return true;
}

inline void observeRaceVacancy(win32::WinApplication* app, const x86::CPU& cpu) {
    if (!observeRaceVacancyDeadline || hostClock.app != app || !hostClock.goAt || cpu.terminate ||
        !app->executionContextHeld(cpu) || app->getMemory<uint16_t>(localMachineAddress) != 0 ||
        int32_t(app->getMemory<uint32_t>(0x6fd4f4)) != -1)
        return;
    const auto word = [app](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    if (!raceVacant(app, cpu)) {
        hostClock.vacantAt = 0;
        hostClock.reportedVacancyDeadline = false;
        return;
    }
    const double now = emscripten_get_now();
    const bool first = !hostClock.vacantAt;
    if (first)
        hostClock.vacantAt = now;
    else if (hostClock.reportedVacancyDeadline || now - hostClock.vacantAt < reconnectGraceMs)
        return;
    else
        hostClock.reportedVacancyDeadline = true;
    NFS_DIAGNOSTIC(std::printf("[ipx17a-race-vacancy] pc=4c54ae at=%.3f emptyMs=%.3f session=%u connections=%u "
                "cancel=%u paused=%u pauseRequest=%u pauseTarget=%u phaseHold=%u inputStopped=%u tick=%u sample=%u "
                "credit=%u consumed=%u ended=%u reason=%u\n",
                now, now - hostClock.vacantAt, word(0x7a22e0), word(0x7a01e0),
                unsigned(app->getMemory<uint16_t>(0x7a22dc)), word(0x7d36a0), word(0x7d36c0), word(0x7d36c8),
                word(0x56010c), word(0x560108), word(0x7d3684), word(0x79c4ac),
                word(0x560104), word(0x7d5714), word(0x7d369c), word(0x7d36b4)));
}

inline bool vacantRoomActionReady(win32::WinApplication* app, const x86::CPU& cpu) {
    return expireRaceVacancy && hostClock.reportedVacancyDeadline && !hostClock.expiryActionDispatched &&
           useHostCommandClock(app, cpu) && app->getMemory<uint32_t>(0x7d369c) == 0 && raceVacant(app, cpu);
}

inline bool canCloseActiveVacantRace(win32::WinApplication* app, const x86::CPU& cpu) {
    return !controlledRaceResult && app->getMemory<uint32_t>(0x7d36a0) == 0 && vacantRoomActionReady(app, cpu);
}

inline void dispatchVacantRoomAction(x86::CPU& cpu, bool paused) {
    hostClock.expiryActionDispatched = true;
    hostClock.expiryFromActiveRace = !paused;
    cpu.eax = controlledRaceResult ? 1 : 5;
    NFS_DIAGNOSTIC(std::printf("[ipx17a-race-expiry] pc=4c4c0c action=%u paused=%u at=%.3f\n",
                uint32_t(cpu.eax), unsigned(paused), emscripten_get_now()));
}

inline bool supplyActiveVacantRoomAction(win32::WinApplication* app, x86::CPU& cpu) {
    if (!canCloseActiveVacantRace(app, cpu))
        return false;
    // Submit the local close action without polling the pause frontend.
    dispatchVacantRoomAction(cpu, false);
    return true;
}

inline void supplyVacantRoomAction(win32::WinApplication* app, x86::CPU& cpu) {
    if (cpu.eax == 0 && app->getMemory<uint32_t>(0x7d36a0) == 1 && vacantRoomActionReady(app, cpu))
        dispatchVacantRoomAction(cpu, true);
}

inline bool skipVacantFinalFrame(win32::WinApplication* app, const x86::CPU& cpu) {
    if (hostClock.app != app || !hostClock.expiryFromActiveRace || !app->executionContextHeld(cpu) ||
        app->getMemory<uint32_t>(0x7a01e0) != 0 || app->getMemory<uint16_t>(0x7a22dc) != 1 ||
        app->getMemory<uint32_t>(0x7d369c) != 1 || app->getMemory<uint32_t>(0x7d36b4) != 1 ||
        app->getMemory<uint32_t>(0x7a3d10) != 0 || app->getMemory<uint32_t>(0x7a2778) != 0)
        return false;
    // The native close action ended the race. No frontend page or capture
    // owns this last frame. Continue at EA's existing post-render boundary.
    NFS_DIAGNOSTIC(std::puts("[ipx17a-race-expiry] pc=4c5475 final-frame-omitted ended=1 connections=0"));
    return true;
}

inline bool watchControlledResult(win32::WinApplication* app, const x86::CPU& cpu) {
    return controlledRaceResult && hostClock.app == app && hostClock.expiryActionDispatched &&
           !hostClock.controlledResultPublished && app->getMemory<uint32_t>(0x7d369c) == 0 && raceVacant(app, cpu);
}

inline void reportHotPursuitEligibility(win32::WinApplication* app, const x86::CPU& cpu) {
    const auto roster = raceRoster(app, cpu);
    constexpr uint32_t configurations = ipx17d::liveConfig;
    constexpr unsigned configurationSize = 108;
    const auto word = [app](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const auto gate = [app](unsigned machine) {
        return machine < ipx16b::machines ? int(app->getMemory<uint16_t>(ipx16b::gates + 2 * machine)) : -1;
    };
    struct Group { uint32_t count, cars; };
    constexpr Group groups[] = {{0x553074, 0x5efd08}, {0x5efd94, 0x5efb88}, {0x553078, 0x5efc08}};
    for (const auto& group : groups) {
        const unsigned count = word(group.count);
        NFS_DIAGNOSTIC(std::printf("[ipx17a-result-group] array=%x count=%u\n", group.cars, count));
        if (count > 32 || (count && !win32::MemMap::containsRange(group.cars, 4 * count))) continue;
        for (unsigned i = 0; i < count; ++i) {
            const uint32_t car = word(group.cars + 4 * i);
            if (!win32::MemMap::containsRange(car, 0x2c8)) continue;
            const uint32_t index = word(car + 0x1f0);
            const uint32_t config = word(car + 0x220);
            int row = -1, machine = -1;
            if (config >= configurations && (config - configurations) % configurationSize == 0) {
                const unsigned candidate = (config - configurations) / configurationSize;
                if (candidate < roster.players) {
                    row = candidate;
                    machine = roster.machineByRow[candidate];
                }
            }
            NFS_DIAGNOSTIC(std::printf("[ipx17a-result-car] array=%x entry=%u car=%x index=%u cfg=%x humanRow=%d"
                        " machine=%d rawGate=%d mappedGate=%d flags=%x state=%u finishTick=%u\n",
                        group.cars, i, car, index, config, row, machine, gate(index), gate(unsigned(machine)),
                        unsigned(app->getMemory<uint8_t>(car + 0x200)), word(car + 0x2c4), word(car + 0x228)));
        }
    }
}

inline void observeControlledResult(win32::WinApplication* app, const x86::CPU& cpu) {
    const uint32_t ended = app->getMemory<uint32_t>(0x7d369c);
    hostClock.controlledResultPublished = ended != 0;
    const bool first = hostClock.controlledResultPolls++ == 0;
    if (!ended && !first) return;
    NFS_DIAGNOSTIC(std::printf("[ipx17a-controlled-result] pc=4c4a8d callee=4ceae0 at=%.3f mode=%u tick=%u "
                "before=0 after=%u eax=%u connections=%u\n", emscripten_get_now(),
                uint32_t(app->getMemory<uint32_t>(0x6fd3b8)), uint32_t(app->getMemory<uint32_t>(0x7d3684)),
                ended, uint32_t(cpu.eax), uint32_t(app->getMemory<uint32_t>(0x7a01e0))));
    if (!ended && first) reportHotPursuitEligibility(app, cpu);
}

inline bool observeActiveWorld(win32::WinApplication* app, const x86::CPU& cpu) {
    if (!testActiveRace || !useHostCommandClock(app, cpu) || !app->getMemory<uint32_t>(0x7d3680))
        return false;
    const double now = emscripten_get_now();
    const bool first = hostClock.goAt == 0;
    if (first)
        hostClock.goAt = now;
    const uint32_t tick = app->getMemory<uint32_t>(0x7d3684);
    if (first || tick % 128 == 0) {
        const auto read = [app](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
        const uint32_t track = read(0x6fd4ac);
        const uint32_t registered = read(0x5efd8c);
        const uint32_t parked = read(0x56ebc0);
        // These are the original operands compared by 40c239–40c24c.
        // Read Hometown's initialized row only in this instrumented sample.
        const int limit = track == 0 ? int(read(0x56ef80)) : -1;
        const int active = registered <= 16 && parked <= registered ? int(registered - parked) : -1;
        NFS_DIAGNOSTIC(std::printf("[ipx17d-traffic-world] tick=%u option=%u humans=%u opponents=%u other=%u traffic=%u total=%u"
                    " track=%u mode=%u flags=%x spawnLimit=%d registered=%u parked=%u active=%d\n",
                    tick, read(0x6fd4e8), read(0x6fd514), read(0x6fd520),
                    read(0x6fd524), read(0x6fd528), read(0x6fd510),
                    track, read(0x6fd3b8), read(0x6fd4fc), limit, registered, parked, active));
    }
#ifdef NFS_NETIPX17C_TRACE
    if (first) ipx17c::active.store(true, std::memory_order_release);
    ipx17c::record(ipx17c::Stage::world, app->getMemory<uint32_t>(0x560104), hostClock.cursor, tick);
#endif
    const bool wide = ipx16b::dedicatedLobbyCapacity(app);
    const unsigned players = app->getMemory<uint32_t>(0x6fd514);
    if (!players || players > ipx16b::playerCapacity) return false;
    const std::array<uint32_t, 3> commands = {
        app->getMemory<uint32_t>(ipx16b::activeCommands), app->getMemory<uint32_t>(ipx16b::activeCommands + 4),
        wide ? uint32_t(app->getMemory<uint32_t>(ipx16b::activeCommands + 4 * (players - 1))) : 0};
    const bool changed = commands != hostClock.reportedCommands;
    if (changed)
        hostClock.reportedCommands = commands;
    if (first || tick % 128 == 0 || (changed && hostClock.commandChanges++ < 64))
        NFS_DIAGNOSTIC(std::printf("[ipx17a-active-world] at=%.3f localRow=-1 tick=%u credit=%u consumer=%u a=%08x b=%08x last=%08x players=%u\n",
                    now, tick, uint32_t(app->getMemory<uint32_t>(0x560104)),
                    uint32_t(app->getMemory<uint32_t>(0x7d5714)), commands[0], commands[1], commands[2], players));
#ifdef NFS_NETIPX17B
    if (first || (changed && hostClock.commandChanges <= 64)) {
        NFS_DIAGNOSTIC(std::printf("[ipx17b-consumed] tick=%u cursor=%u rows=", tick,
                    uint32_t(app->getMemory<uint32_t>(0x7d5714))));
        for (unsigned row = 0; row < players; ++row)
            NFS_DIAGNOSTIC(std::printf("%s%08x", row ? "," : "",
                        uint32_t(app->getMemory<uint32_t>(ipx16b::activeCommands + 4 * row))));
        NFS_DIAGNOSTIC(std::puts(""));
    }
    if (first) {
        for (unsigned row = 0; row < players; ++row) {
            const auto car = uint32_t(app->getMemory<uint32_t>(ipx17d::liveAllCars + 4 * row));
            if (!win32::MemMap::containsRange(car, 0x224)) continue;
            NFS_DIAGNOSTIC(std::printf("[ipx17b-car] tick=%u row=%u ptr=%x index=%u rank=%u config=%x\n",
                        tick, row, car, uint32_t(app->getMemory<uint32_t>(car + 0x1f0)),
                        uint32_t(app->getMemory<uint32_t>(car + 0x1fc)),
                        uint32_t(app->getMemory<uint32_t>(car + 0x220))));
        }
    }
#endif
    if (first || tick % 128 == 0) {
        const auto& [main, mirror, other] = hostClock.sceneCost;
        NFS_DIAGNOSTIC(std::printf("[ipx17a-scene-cost] pc=41cdc0 at=%.3f tick=%u "
                    "main=%u,%llu,%llu mirror=%u,%llu,%llu other=%u,%llu,%llu\n",
                    now, tick, main.passes, (unsigned long long)main.micros, (unsigned long long)main.maxMicros,
                    mirror.passes, (unsigned long long)mirror.micros, (unsigned long long)mirror.maxMicros,
                    other.passes, (unsigned long long)other.micros, (unsigned long long)other.maxMicros));
    }
    return activeWorldObservationExpired(now - hostClock.goAt, wide || observeLastRaceQuit, expireRaceVacancy);
}

#ifdef NFS_NETIPX17C_TRACE
inline void traceCreditStage(ipx17c::Stage stage, win32::WinApplication* app, const x86::CPU& cpu) {
    if (!ipx17c::active.load(std::memory_order_relaxed) || !useHostCommandClock(app, cpu))
        return;
    ipx17c::record(stage, app->getMemory<uint32_t>(0x560104), hostClock.cursor,
                   stage == ipx17c::Stage::producerResult ? uint32_t(cpu.eax)
                                                         : uint32_t(app->getMemory<uint32_t>(0x7d3684)));
}
#endif

}
