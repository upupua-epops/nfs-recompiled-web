#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <vector>
#include <lib/car_catalogue.h>
#include <lib/diagnostic_logging.h>
#include <lib/conversion_rules.h>
#include <lib/custom_opponent_names.h>
#include <lib/winapp.h>
#include "../netipx1/ipx17a_race_roster.h"
#include "../netipx1/ipx17d_traffic_layout.h"
#if NFS_CONVERSION_ROOM
#include <emscripten/threading.h>
#include "conversion_room_ticks.h"
#endif

namespace conversion_asset_trial {

using win32::MemMap;
using win32::WinApplication;
using Native = void (*)(WinApplication*, x86::CPU&);

inline constexpr uint32_t vivHandle = 0x553070;
inline constexpr uint32_t rng = 0x5644e0;
inline constexpr uint32_t registrationCount = 0x5efd9c;
inline constexpr uint32_t raceTick = 0x7d3684;
inline constexpr uint32_t actorFlags = 0x200;
inline constexpr uint32_t actorState = 0x2c4;
inline constexpr uint32_t finesReceived = 0x2c8;
inline constexpr uint32_t finesIssued = 0x2cc;
inline constexpr uint32_t pursuitTarget = 0x624;
inline constexpr uint32_t pursuitRecord = 0x628;
inline constexpr unsigned pursuitOfficerSlots = (0x50 - 0x30) / sizeof(uint32_t);
inline constexpr uint32_t humanPursuitState = 0x6e0;
inline constexpr uint32_t humanRunners = 0x553074;
inline constexpr uint32_t humanPolice = 0x553078;
inline constexpr uint32_t humanRunnerTable = 0x5efd08;
inline constexpr uint32_t humanPoliceTable = 0x5efc08;
inline constexpr uint32_t aiRunners = 0x5efd94;
inline constexpr uint32_t aiRunnerTable = 0x5efb88;
inline constexpr uint32_t policeCount = 0x5efd88;
inline constexpr uint32_t worldTasks = 0x7d3690;
inline constexpr uint32_t controller = 0x600;
inline constexpr uint32_t runnerAi = 0x409c00;
inline constexpr uint32_t policeAi = 0x4032e0;
inline constexpr uint32_t policeIndex = 0x714;
inline constexpr uint32_t policeAssignment = 0x7ac;
inline constexpr uint32_t visibleFlag = 0x89;
inline constexpr uint32_t activityFlags = 0x620;
inline constexpr uint32_t activityState = 0x630;
inline constexpr uint32_t dormantCount = 0x56ebc0;
inline constexpr uint32_t bodyVelocity = 0xa4;
inline constexpr uint32_t bodyPosition = 0x98;
inline constexpr uint32_t bodyBasis = 0x190;
inline constexpr uint32_t speedCap = 0x1cc;
inline constexpr uint32_t workspaceOffset = ipx17d::carStride;
inline constexpr uint32_t configOffset = workspaceOffset + ipx17d::workspaceStride;
inline constexpr uint32_t carpNameOffset = configOffset + ipx17d::configStride;
inline constexpr char carpName[] = "carp.txt";
inline constexpr uint32_t reserveBytes = carpNameOffset + sizeof(carpName);
// 4a0d20's model-dependent outputs. Runtime position, velocity, angular
// momentum, wheel/contact state and the rest of the actor remain in place.
inline constexpr std::array bodyTerms{
    0xb0u, 0xb4u, 0xf0u, 0xf4u, 0xf8u, 0xfcu, 0x100u, 0x104u,
    0x114u, 0x118u, 0x11cu, 0x120u
};

struct RunnerResources {
    std::array<uint8_t, ipx17d::workspaceStride> workspace{};
    std::array<uint32_t, bodyTerms.size()> physics{};
    uint32_t shape = 0;
    uint32_t specialTexture = 0;
    uint32_t record = 0;
    uint32_t pursuitState = 0;
    uint32_t flags = 0;
    uint32_t descriptorRole = 0;
    uint32_t model = 0;
    uint32_t policeIndex = 0;
    uint32_t policeAssignment = 0;
    uint32_t filledPoliceRow = 0;
    uint32_t previousPoliceEntry = 0;
    std::array<uint32_t, 2> previousAssignment{};
    bool appendedPoliceRow = false;
    uint32_t runnerIndex = 0;
    uint32_t filledHumanPoliceRow = 0;
    uint32_t previousHumanPoliceEntry = 0;
};

struct Trial {
    std::unique_ptr<MemMap> storage;
    uint32_t car = 0;
    uint32_t shape = 0;
    uint32_t texture = 0;
    uint32_t interceptor = 0;
    uint64_t physics = 0;
    float rawSpeedCap = 0;
    bool observed = false;
    bool acceptedFine = false;
    bool human = false;
    bool natural = false;
    uint32_t fineOfficer = 0;
    uint32_t initialControl = 0;
    uint32_t policeControl = 0;
    uint32_t aiTicks = 0;
    uint32_t nextAiSample = 0;
    uint32_t firstAiTarget = 0;
    uint32_t convertedAt = 0;
    std::array<float, 3> position{};
    RunnerResources original;
};
inline std::array<Trial, conversion::maxParticipants> trials;
inline std::array<Trial*, conversion::maxParticipants> converted{};
inline unsigned convertedCount = 0;
inline std::array<uint8_t, ipx17d::capacity> observedPoliceActivity{};
inline std::array<uint32_t, ipx17d::policeRegisterCapacity> retiredPolice{};
inline unsigned retiredCount = 0;
inline uint32_t retirementTick = 0;
inline uint32_t retirementDormantBefore = 0;
inline bool retirementReported = false;
inline conversion::Rules raceRules;
struct RaceSummary {
    struct Driver {
        std::array<char, 12> name{};
        unsigned conversions = 0;
        bool escaped = false;
    };
    uint32_t generation = 0;
    conversion::Outcome outcome = conversion::Outcome::Running;
    Driver initial;
    std::array<Driver, conversion::maxParticipants + conversion::maxReinforcements> drivers{};
    std::size_t count = 0;
};
inline RaceSummary raceSummary;
inline std::unique_ptr<MemMap> hudText;
inline uint32_t nextRuleGeneration = 1;
inline uint32_t lastRuleSummary = UINT32_MAX;
// Published from the browser, consumed on EA's world-update thread. Ordinals
// are resolved again under the VM lock. No guest pointer crosses the bridge.
inline std::atomic<uint32_t> requestedFines{};
#if NFS_CONVERSION_ROOM && NFS_DIAGNOSTICS
inline std::atomic<uint64_t> scheduledRoomFines{};

inline unsigned scheduleRoomFines(uint32_t tick, uint32_t encoded) {
    if (!tick || !encoded || !(encoded & 0xffff)) return 0;
    uint64_t idle = 0;
    return scheduledRoomFines.compare_exchange_strong(idle, (uint64_t(tick) << 32) | encoded);
}
#endif
inline std::atomic<bool> conversionEnabled{};
inline std::atomic<unsigned> ruleInitialOrdinal{ipx17d::capacity};
inline bool diagnosticFine = false;
inline bool localConversionGrid = false;
inline bool roomConversionGrid = false;

inline bool conversionHudActive() {
    return localConversionGrid || (roomConversionGrid && raceRules.generation());
}

inline bool omitConversionTimingRow(WinApplication& app, uint32_t car) {
    return conversionHudActive() && (app.getMemory<uint8_t>(car + actorFlags) & 0x20);
}

// The two HUD renderers consume a rank and total in EAX/EDX. Read the
// native order and apply the timing panel's role filter to those arguments.
inline void conversionPositionDisplay(WinApplication& app, x86::CPU& cpu, uint32_t viewer) {
    if (!conversionHudActive()) return;
    constexpr uint32_t order = 0x5612b0; // Ranked actors supplied by sub_4cde00.
    const uint32_t count = cpu.edx;
    if (!count || count > conversion::maxParticipants) return;
    unsigned total = 0, position = 0;
    for (unsigned i = 0; i < count; ++i) {
        const auto car = app.getMemory<uint32_t>(order + 4 * i);
        if (!car || omitConversionTimingRow(app, car)) continue;
        ++total;
        if (car == viewer) position = total;
    }
    if (position) {
        cpu.eax = position;
        cpu.edx = total;
    }
}

inline bool omitConversionRunnerMarker(WinApplication& app, uint32_t car, uint32_t viewer) {
    if (!conversionHudActive()) return false;
    const bool policeView = (app.getMemory<uint8_t>(viewer + actorFlags) & 0x20) != 0;
    if (app.getMemory<uint8_t>(car + actorFlags) & 0x20) return !policeView;
    const auto* driver = raceRules.entry(app.getMemory<uint32_t>(car + 0x1f0));
    return policeView && driver && driver->role != conversion::Role::Runner;
}

inline bool conversionPoliceMarker(WinApplication& app, uint32_t officer, uint32_t viewer, bool native) {
    if (!conversionHudActive() || (app.getMemory<uint8_t>(viewer + actorFlags) & 0x20))
        return native;
    if (officer == viewer) return false;
    if (app.getMemory<uint32_t>(officer + controller) == policeAi) return native;
    // EA's human pursuit controller activates the siren only in pursuit.
    const auto state = app.getMemory<uint32_t>(officer + humanPursuitState);
    return state >= 3 && state <= 7 && (app.getMemory<uint8_t>(officer + 0x710) & 0x10);
}
struct PoliceAssignment {
    uint32_t civilian;
    uint32_t interceptor;
};
static_assert(sizeof(PoliceAssignment) == 2 * sizeof(uint32_t));
using PoliceAssignments = std::array<PoliceAssignment, conversion::maxParticipants>;
inline PoliceAssignments policeAssignments{};
#if NFS_CONVERSION_ROOM
inline ipx17a::RaceRoster conversionRoster;
inline uint32_t roomAttempt = 0;
inline unsigned roomDepartures = 0;
#endif

inline uint32_t encodeFine(unsigned officer, unsigned runner) {
    if (officer == runner || officer >= ipx17d::capacity || runner >= ipx17d::capacity)
        return 0;
    return 1 + (officer << 8) + runner;
}

inline unsigned requestFines(unsigned officer, unsigned runner,
                             unsigned secondOfficer = 0, unsigned secondRunner = 0) {
    const auto first = encodeFine(officer, runner);
    if (!first) return 0;
    uint32_t second = 0;
    if (secondOfficer || secondRunner) {
        second = encodeFine(secondOfficer, secondRunner);
        if (!second || officer == secondOfficer || runner == secondRunner) return 0;
    }
    uint32_t idle = 0;
    return requestedFines.compare_exchange_strong(idle, first | (second << 16)) ? 1 : 0;
}

inline uint32_t read(WinApplication& app, uint32_t address) {
    return app.getMemory<uint32_t>(address);
}

#if NFS_CONVERSION_ROOM
inline bool roomAuthority(WinApplication& app) {
    return !app.getMemory<uint16_t>(0x7a2278);
}

inline bool awaitConversionStep(WinApplication& app) {
    return roomConversionGrid && !roomAuthority(app) && read(app, 0x7d3680) &&
        conversion::roomTicks.attempt() == roomAttempt &&
        !conversion::roomTicks.ready(roomAttempt, read(app, raceTick) + 1);
}

inline void conversionMismatch(WinApplication& app, uint32_t tick, unsigned runner) {
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-room-mismatch] machine=%u tick=%u runner=%u\n",
                 unsigned(app.getMemory<uint16_t>(0x7a2278)), tick, runner));
    MAIN_THREAD_ASYNC_EM_ASM({
        (Module.closeConversionTransport ?? Module.closeDedicatedIpxBridge)?.();
    });
}
#endif

inline uint32_t actorAt(WinApplication& app, uint32_t ordinal);
inline bool dormant(WinApplication& app, uint32_t car);

inline void observeRoomGrid(WinApplication& app, const x86::CPU& owner) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    const auto roster = ipx17a::raceRoster(&app, owner);
    if (!roster.players) return;
    const auto local = unsigned(app.getMemory<uint16_t>(0x7a2278));
    for (uint32_t row = 0; row < roster.players; ++row) {
        const auto car = actorAt(app, row);
        if (!car) return;
        const auto descriptor = read(app, car + 0x220);
        const auto machine = unsigned(roster.machineByRow[row]);
        if (!MemMap::containsRange(descriptor, ipx17d::configStride)) return;
        const auto peer = read(app, ipx16b::peerPointers + 4 * machine);
        if (!peer || !MemMap::containsRange(peer, 0x3e)) return;
        uint32_t nodeHigh = 0;
        uint16_t nodeLow = 0;
        for (unsigned i = 0; i < 4; ++i)
            nodeHigh = (nodeHigh << 8) | uint8_t(app.getMemory<uint8_t>(peer + 0x38 + i));
        for (unsigned i = 4; i < 6; ++i)
            nodeLow = uint16_t((nodeLow << 8) | uint8_t(app.getMemory<uint8_t>(peer + 0x38 + i)));
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-room-grid] local=%u row=%u machine=%u model=%u "
                                   "actorRole=%02x configRole=%x controller=%08x node=%08x%04x\n",
            local, row, machine, read(app, descriptor + 0x14),
            unsigned(app.getMemory<uint8_t>(car + actorFlags)), read(app, descriptor + 0x18),
            read(app, car + controller), nodeHigh, unsigned(nodeLow)));
    }
}

inline Trial* trialFor(uint32_t car) {
    for (auto& trial : trials)
        if (trial.storage && trial.car == car) return &trial;
    return nullptr;
}

inline bool anyPreparedVehicle() {
    return std::any_of(trials.begin(), trials.end(), [](const Trial& trial) { return bool(trial.storage); });
}

inline bool convertedActor(uint32_t car) {
    const auto* trial = trialFor(car);
    return trial && trial->original.shape;
}

inline bool retiredOfficer(uint32_t car) {
    for (unsigned i = 0; i < retiredCount; ++i)
        if (retiredPolice[i] == car) return true;
    return false;
}

inline uint64_t digest(WinApplication& app, uint32_t address, uint32_t bytes) {
    NFS2_ASSERT(MemMap::containsRange(address, bytes));
    const auto* data = &app.getMemory<uint8_t>(address);
    uint64_t result = 14695981039346656037ull;
    for (uint32_t i = 0; i < bytes; ++i) result = (result ^ data[i]) * 1099511628211ull;
    return result;
}

inline bool allocated(WinApplication& app, uint32_t pointer) {
    // Check the tag of a block whose owner still holds the allocation.
    return pointer >= 16 && MemMap::containsRange(pointer - 16, 20) &&
           app.getMemory<uint16_t>(pointer - 16) == 0x424d &&
           !(app.getMemory<uint8_t>(pointer - 13) & 0x40);
}

inline uint32_t poolFor(WinApplication& app, uint32_t allocation) {
    const auto pool = app.getMemory<uint8_t>(allocation - 14) & 0x0f;
    return read(app, 0x9ef5c0 + pool * 4);
}

inline uint32_t freeBlockCovering(WinApplication& app, uint32_t pool, uint32_t oldHeader) {
    // 4e1890 coalesces through the physical links (+8 and +0xc).
    // An absorbed old header can still look allocated. Start at the pool's
    // live first block, just as 4e1990 does, and check the containing block.
    if (!pool || !MemMap::containsRange(pool, 16)) return 0;
    for (auto block = read(app, pool + 8); block && block <= oldHeader && MemMap::containsRange(block, 16);) {
        const auto next = read(app, block + 8);
        if (next <= block || !MemMap::containsRange(next, 16) || read(app, next + 0xc) != block)
            return 0;
        if (oldHeader < next)
            return app.getMemory<uint16_t>(block) == 0x4246 &&
                   (app.getMemory<uint8_t>(block + 3) & 0x40) ? block : 0;
        block = next;
    }
    return 0;
}

inline x86::CPU call(WinApplication& app, const x86::CPU& owner, Native method,
                     uint32_t eax = 0, uint32_t edx = 0, uint32_t ebx = 0,
                     std::initializer_list<uint32_t> arguments = {}) {
    // The requested routines pop their own stack arguments. Work on a copy
    // of the already-admitted CPU, including its x87 state.
    auto cpu = owner;
    cpu.eax = eax;
    cpu.edx = edx;
    cpu.ebx = ebx;
    for (auto it = arguments.end(); it != arguments.begin();) {
        cpu.esp -= 4;
        app.getMemory<uint32_t>(cpu.esp) = *--it;
    }
    cpu.esp -= 4;
    method(&app, cpu);
    NFS2_ASSERT(!cpu.terminate && cpu.efs == owner.efs && cpu.esp == owner.esp);
    return cpu;
}

inline void readCatalogueCarp(WinApplication& app, const x86::CPU& owner, Native readPhysics, uint32_t scratch) {
    // EA builds "<member prefix>p.txt" at 42c37c–42c3b3. These catalogue
    // cars use the "car" prefix. A null name can read a different VIV member.
    const auto name = scratch + carpNameOffset;
    std::memcpy(&app.getMemory<uint8_t>(name), carpName, sizeof(carpName));
    call(app, owner, readPhysics, scratch, name);
}

inline void reportBody(WinApplication& app, const char* source, uint32_t car) {
    const auto word = [&](uint32_t offset) {
        return double(float(app.getMemory<float>(car + offset)));
    };
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-physics] %s actor=%08x model=%u mass=%.9g "
        "bounds=%.9g,%.9g,%.9g inertia=%.9g,%.9g,%.9g\n",
        source, car, read(app, read(app, car + 0x220) + 0x14), word(0xb0),
        word(0x114), word(0x118), word(0x11c), word(0xf0), word(0xf4), word(0xf8)));
}

inline void nativeBody(WinApplication& app, uint32_t car) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    if (read(app, 0x6fd3b8) != 3 || read(app, 0x6fd3b0) > 1 ||
        car != read(app, ipx17d::liveAllCars) || !MemMap::containsRange(car, ipx17d::carStride))
        return;
    const auto descriptor = read(app, car + 0x220);
    if (MemMap::containsRange(descriptor, ipx17d::configStride))
        reportBody(app, "native", car);
}

inline std::array<std::vector<uint32_t>, 3> interceptorsByClass(WinApplication& app, const x86::CPU& owner,
                                                                Native catalogueCount, Native catalogueRecord) {
    std::array<std::vector<uint32_t>, 3> stock;
    std::array<std::vector<uint32_t>, 3> addons;
    const auto count = uint32_t(call(app, owner, catalogueCount).eax);
    if (!count || count > car_catalogue::capacity) return stock;
    for (uint32_t model = 0; model < count; ++model) {
        const auto record = uint32_t(call(app, owner, catalogueRecord, model).eax);
        if (!record || !MemMap::containsRange(record, 0x38c) || !(read(app, record + 0x380) & 0x10))
            continue;
        // Same catalogue fields consumed by 4396b0 and 439730. Prefer stock
        // entries, then installed addons in their native enumeration order.
        const auto klass = read(app, record + 0x388);
        if (klass >= stock.size()) continue;
        const auto id = car_catalogue::fromGuid(&app, record + 0x31c);
        (id.empty() ? stock : addons)[klass].push_back(model);
    }
    for (std::size_t klass = 0; klass < stock.size(); ++klass)
        stock[klass].insert(stock[klass].end(), addons[klass].begin(), addons[klass].end());
    return stock;
}

inline void reserve(WinApplication& app, const x86::CPU& owner, Trial& current, uint32_t car, bool human,
                    uint32_t interceptor,
                    Native openViv, Native readPhysics,
                    Native vehicleDirectory, Native memberPrefix, Native readShape, Native closeViv,
                    Native freeShape, Native preparePerformance, Native buildBody, Native bindCallbacks) {
    const auto topology = read(app, 0x6fd3b0);
    NFS2_ASSERT(car && app.executionContextHeld(owner) && !current.storage && !read(app, vivHandle));
    const auto descriptor = read(app, car + 0x220);
    NFS2_ASSERT(MemMap::containsRange(descriptor, ipx17d::configStride));

    const auto count = read(app, registrationCount);
    NFS2_ASSERT(count && count <= ipx17d::capacity);
    const auto tableBytes = count * sizeof(uint32_t);
    const auto seed = read(app, rng);
    const auto roster = digest(app, ipx17d::liveAllCars, tableBytes);
    std::array<uint64_t, ipx17d::capacity> registered{};
    for (uint32_t i = 0; i < count; ++i)
        registered[i] = digest(app, read(app, ipx17d::liveAllCars + i * 4), ipx17d::carStride);
    const auto runnerWorkspace = read(app, car + 0x528);
    const auto civilianPhysics = digest(app, runnerWorkspace, ipx17d::workspaceStride);
    const auto runnerClass = read(app, runnerWorkspace);

    current.storage.reset(MemMap::tryAllocate(reserveBytes));
    if (!current.storage) return;
    const auto scratch = current.storage->getBlockStart();
    std::memset(&app.getMemory<uint8_t>(scratch), 0, configOffset + ipx17d::configStride);
    std::memcpy(&app.getMemory<uint8_t>(scratch + configOffset),
                &app.getMemory<uint8_t>(descriptor), ipx17d::configStride);
    app.getMemory<uint32_t>(scratch + 0x220) = scratch + configOffset;
    app.getMemory<uint32_t>(scratch + 0x528) = scratch + workspaceOffset;
    app.getMemory<uint32_t>(scratch + configOffset + 0x14) = interceptor;
    app.getMemory<uint32_t>(scratch + configOffset + 0x18) = 9; // human police form of the native row
    app.getMemory<uint8_t>(scratch + actorFlags) = 0x24;
    app.getMemory<uint32_t>(scratch + 0x1f0) = read(app, car + 0x1f0);
    current.car = car;
    current.human = human;
    current.interceptor = interceptor;

    // Use the no-custom-palette branch of EA's shape reader. The synthetic
    // descriptor belongs exclusively to the scratch mapping, outside all
    // rosters. Real race VIV entries have a native catalogue directory and
    // use the "car" member prefix, including installed interceptor addons.
    const auto directory = uint32_t(call(app, owner, vehicleDirectory, interceptor).eax);
    const auto name = uint32_t(call(app, owner, memberPrefix, interceptor).eax);
    if (!directory || !MemMap::containsRange(directory, 5) || !name || !MemMap::containsRange(name, 4) ||
        std::memcmp(&app.getMemory<uint8_t>(name), "car", 4) != 0) {
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-assets] unavailable catalogue VIV model=%u class=%u\n",
                     interceptor, runnerClass));
        current = {};
        return;
    }
    std::array<char, 5> directoryName{};
    std::memcpy(directoryName.data(), &app.getMemory<char>(directory), 4);
    call(app, owner, openViv, scratch + configOffset);
    const auto viv = read(app, vivHandle);
    if (!viv) {
        NFS_DIAGNOSTIC(std::fputs("[conversion-assets] stock interceptor VIV unavailable\n", stderr));
        current = {};
        return;
    }
    readCatalogueCarp(app, owner, readPhysics, scratch);
    const auto policeClass = read(app, scratch + workspaceOffset);
    if (runnerClass != policeClass) {
        call(app, owner, closeViv);
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-assets] rejected model=%u directory=%s requestedClass=%u carpClass=%u\n",
                     interceptor, directoryName.data(), runnerClass, policeClass));
        current = {};
        return;
    }
    const auto rawPolicePhysics = digest(app, scratch + workspaceOffset, ipx17d::workspaceStride);
    // CARP property 15 is "topspeed", parser row 20. Property 11 is the
    // final gear ratio and has a different workspace offset.
    current.rawSpeedCap = app.getMemory<float>(scratch + workspaceOffset + speedCap);
    // Open the real catalogue VIV with a catalogue row, then prepare the
    // performance and callbacks for the actual kind of participant.
    const auto role = human ? 0x24u : 0x22u;
    app.getMemory<uint8_t>(scratch + actorFlags) = role;
    app.getMemory<uint32_t>(scratch + configOffset + 0x18) = human ? 9 : 8;
    call(app, owner, preparePerformance, scratch);
    call(app, owner, bindCallbacks, scratch);
    current.initialControl = read(app, car + controller);
    current.policeControl = read(app, scratch + controller);
    NFS2_ASSERT(human ? current.initialControl == current.policeControl :
                current.initialControl == runnerAi && current.policeControl == policeAi);
    const uint32_t detail = read(app, 0x6fbc1c) ? 0x100 : read(app, 0x7a278c);
    auto shapeCpu = owner;
    shapeCpu.ecx = 0; // 4b7e54 chooses the no-palette path for a real catalogue VIV
    current.shape = call(app, shapeCpu, readShape, scratch, name, detail, {viv}).eax;
    call(app, owner, closeViv);
    NFS2_ASSERT(!read(app, vivHandle));
    current.physics = digest(app, scratch + workspaceOffset, ipx17d::workspaceStride);
    NFS2_ASSERT(allocated(app, current.shape) && current.shape != read(app, car + 0x8a4));
    current.texture = read(app, current.shape);
    NFS2_ASSERT(allocated(app, current.texture) && current.texture != read(app, read(app, car + 0x8a4)));
    // 42bd3f reads CARP mass, modified for native offline human police.
    // 4a0d20 initializes the scratch body only. Geometry provides the bounds
    // for this comparison, checked against a separate stock police session.
    const auto massValue = float(app.getMemory<float>(scratch + workspaceOffset + 4));
    const auto scale = human && (topology == 0 || read(app, 0x6fd4a0))
        ? float(app.getMemory<float>(0x5efdbc)) : 1.0f;
    const auto mass = massValue * scale;
    uint32_t massBits;
    std::memcpy(&massBits, &mass, sizeof massBits);
    NFS2_ASSERT(std::isfinite(mass) && mass > 0 && MemMap::containsRange(current.shape, 0x34));
    call(app, owner, buildBody, scratch, 0, 0,
         {massBits, read(app, current.shape + 0x28), read(app, current.shape + 0x2c),
          read(app, current.shape + 0x30)});
    reportBody(app, "reserved", scratch);

    bool unchanged = roster == digest(app, ipx17d::liveAllCars, tableBytes);
    for (uint32_t i = 0; i < count; ++i)
        unchanged &= registered[i] == digest(app, read(app, ipx17d::liveAllCars + i * 4), ipx17d::carStride);
    const bool safe = unchanged && count == read(app, registrationCount) && seed == read(app, rng);
    NFS_DIAGNOSTIC(std::fprintf(stderr,
        "[conversion-assets] load actor=%08x scratch=%08x shape=%08x texture=%08x "
        "civilianCARP=%016llx rawPoliceCARP=%016llx policeCARP=%016llx carCap=%.7g "
        "registered=%u stable=%u rngSame=%u vivClosed=1 ordinal=%u human=%u class=%u model=%u directory=%.4s\n",
        car, scratch, current.shape, current.texture, static_cast<unsigned long long>(civilianPhysics),
        static_cast<unsigned long long>(rawPolicePhysics), static_cast<unsigned long long>(current.physics),
        double(current.rawSpeedCap), count, unsigned(unchanged),
        unsigned(seed == read(app, rng)), read(app, car + 0x1f0), unsigned(human), runnerClass, interceptor,
        directoryName.data()));
    if (!safe) {
        call(app, owner, freeShape, current.shape);
        current = {};
        NFS2_ASSERT(safe);
    }
}

inline void prepare(WinApplication& app, const x86::CPU& owner, Native openViv, Native readPhysics,
                    Native vehicleDirectory, Native memberPrefix, Native readShape, Native closeViv,
                    Native freeShape, Native preparePerformance, Native buildBody, Native bindCallbacks,
                    Native catalogueCount, Native catalogueRecord) {
    if (!NFS_DIAGNOSTICS && !localConversionGrid && !roomConversionGrid) return;
    if (read(app, 0x6fd3b8) != 3) return;
    const auto topology = read(app, 0x6fd3b0);
    const auto network = read(app, 0x7a22e0);
    const auto flags = unsigned(app.getMemory<uint8_t>(0x6fd4fc));
    const auto drivers = read(app, 0x6fd518);
    const auto police = read(app, 0x6fd51c);
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-assets] grid topology=%u network=%u flags=%02x "
        "drivers=%u humanPolice=%u\n", topology, network, flags, drivers, police));
    if (topology == 4) observeRoomGrid(app, owner);
    if (roomConversionGrid) {
        const auto roster = ipx17a::raceRoster(&app, owner);
        if (topology != 4 || network != 3 || (flags & 2) || police != 1 ||
            !drivers || drivers + police != roster.players)
            return;
    } else if (topology > 1 || network || (flags & 2) || drivers + police != 1 ||
               (police && !localConversionGrid && !(NFS_DIAGNOSTICS &&
                   conversionEnabled.load(std::memory_order_relaxed) &&
                   ruleInitialOrdinal.load(std::memory_order_relaxed) == 0))) {
        return;
    }
    const auto seed = read(app, rng);
    const bool assignedGrid = localConversionGrid || roomConversionGrid;
    const auto interceptors = assignedGrid ? std::array<std::vector<uint32_t>, 3>{}
                                           : interceptorsByClass(app, owner, catalogueCount, catalogueRecord);
    NFS2_ASSERT(seed == read(app, rng));
    if (!assignedGrid)
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-assets] catalogue candidates classA=%zu classB=%zu classC=%zu\n",
                     interceptors[0].size(), interceptors[1].size(), interceptors[2].size()));
    const auto prepareFor = [&](uint32_t ordinal, uint32_t car, bool human) {
        auto& trial = trials[ordinal];
        const auto workspace = read(app, car + 0x528);
        if (!MemMap::containsRange(workspace, ipx17d::workspaceStride)) return;
        const auto klass = read(app, workspace);
        if (assignedGrid) {
            unsigned slot = ordinal;
#if NFS_CONVERSION_ROOM
            if (roomConversionGrid) {
                if (ordinal >= conversionRoster.players) return;
                slot = conversionRoster.machineByRow[ordinal] - 1;
            }
#endif
            const auto& assigned = policeAssignments[slot];
            if (assigned.civilian == read(app, read(app, car + 0x220) + 0x14)) {
                reserve(app, owner, trial, car, human, assigned.interceptor, openViv, readPhysics, vehicleDirectory,
                        memberPrefix, readShape, closeViv, freeShape, preparePerformance, buildBody, bindCallbacks);
                if (trial.storage) return;
            }
        } else if (klass < interceptors.size()) {
            for (auto model : interceptors[klass]) {
                reserve(app, owner, trial, car, human, model, openViv, readPhysics, vehicleDirectory, memberPrefix,
                        readShape, closeViv, freeShape, preparePerformance, buildBody, bindCallbacks);
                if (trial.storage) return;
            }
        }
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-assets] no compatible interceptor ordinal=%u class=%u\n",
                     read(app, car + 0x1f0), klass));
    };
    for (uint32_t ordinal = 0; ordinal < trials.size(); ++ordinal) {
        const auto car = actorAt(app, ordinal);
        if (!car) break;
        const auto role = unsigned(app.getMemory<uint8_t>(car + actorFlags)) & 0x2f;
        if (role == 0x05 || role == 0x0b) prepareFor(ordinal, car, role == 0x05);
    }
    if (roomConversionGrid) {
        const auto prepared = std::count_if(trials.begin(), trials.end(), [](const Trial& trial) {
            return bool(trial.storage);
        });
        conversionEnabled.store(size_t(prepared) == drivers, std::memory_order_relaxed);
#if NFS_CONVERSION_ROOM
        if (size_t(prepared) != drivers) conversionMismatch(app, 0, conversionRoster.players);
#endif
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-room-assets] machine=%u prepared=%zu runners=%u\n",
                     unsigned(app.getMemory<uint16_t>(0x7a2278)), size_t(prepared), drivers));
    }
}

inline uint32_t actorAt(WinApplication& app, uint32_t ordinal) {
    const auto count = read(app, registrationCount);
    if (count > ipx17d::capacity || ordinal >= count) return 0;
    const auto pointer = read(app, ipx17d::liveAllCars + ordinal * 4);
    if (!MemMap::containsRange(pointer, ipx17d::carStride) || read(app, pointer + 0x1f0) != ordinal)
        return 0;
    return pointer;
}

inline bool localPursuitHasRoom(WinApplication& app, uint32_t runner) {
    if (!localConversionGrid) return true;
    if (!MemMap::containsRange(runner, ipx17d::carStride)) return false;
    const auto record = read(app, runner + pursuitRecord);
    if (!MemMap::containsRange(record, 0x60)) return false;
    // 401969 initializes a new pursuit. In an existing pursuit, the next
    // DWORD at 4019b1 must stay below the ticket state at record + 0x50.
    return !read(app, record + 0x1c) || read(app, record + 0x2c) < pursuitOfficerSlots;
}

struct Fine {
    uint32_t officer = 0;
    uint32_t runner = 0;
    uint32_t issued = 0;
    uint32_t received = 0;
};

inline Fine beforeFine(WinApplication& app, uint32_t officer) {
    if ((!anyPreparedVehicle() && !(NFS_DIAGNOSTICS && roomConversionGrid)) ||
        !MemMap::containsRange(officer, ipx17d::carStride))
        return {};
    const auto runner = read(app, officer + pursuitTarget);
    if (!MemMap::containsRange(runner, ipx17d::carStride) ||
        actorAt(app, read(app, runner + 0x1f0)) != runner ||
        actorAt(app, read(app, officer + 0x1f0)) != officer)
        return {};
    return {officer, runner, read(app, officer + finesIssued), read(app, runner + finesReceived)};
}

inline bool retainConversionRunner(WinApplication& app, const Fine& fine) {
    if (!fine.runner || !conversionEnabled.load(std::memory_order_relaxed) ||
        read(app, fine.runner + actorState)) return false;
    const auto* trial = trialFor(fine.runner);
    return trial && !trial->original.shape &&
        (!trial->acceptedFine || (localConversionGrid && trial->human && raceRules.retirementRequested())) &&
        raceRules.canFine(raceRules.generation(), read(app, fine.officer + 0x1f0),
                         read(app, fine.runner + 0x1f0));
}

inline void afterFine(WinApplication& app, const Fine& fine) {
    if (!fine.runner) return;
    const auto issued = read(app, fine.officer + finesIssued);
    const auto received = read(app, fine.runner + finesReceived);
    if (roomConversionGrid) {
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-room-fine] machine=%u tick=%u officer=%u runner=%u "
            "issued=%u->%u received=%u->%u credit=%u consumed=%u\n",
            unsigned(app.getMemory<uint16_t>(0x7a2278)), read(app, raceTick),
            read(app, fine.officer + 0x1f0), read(app, fine.runner + 0x1f0),
            fine.issued, issued, fine.received, received, read(app, 0x560104), read(app, 0x7d5714)));
    }
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-fine] tick=%u officer=%u runner=%u source=%s "
        "issued=%u->%u received=%u->%u state=%u\n",
        read(app, raceTick), read(app, fine.officer + 0x1f0), read(app, fine.runner + 0x1f0),
        diagnosticFine ? "diagnostic" : "natural", fine.issued, issued, fine.received, received,
        read(app, fine.runner + actorState)));
    auto* trial = trialFor(fine.runner);
    if (trial && conversionEnabled.load(std::memory_order_relaxed) && !trial->original.shape &&
        !(localConversionGrid && trial->acceptedFine) && issued == fine.issued + 1 && received == fine.received + 1 && !read(app, fine.runner + actorState)) {
#if NFS_CONVERSION_ROOM
        if (roomConversionGrid && !roomAuthority(app)) {
            const auto runner = read(app, fine.runner + 0x1f0);
            const auto officer = read(app, fine.officer + 0x1f0);
            const auto tick = read(app, raceTick) + unsigned(!diagnosticFine);
            if (runner >= conversionRoster.players || officer >= conversionRoster.players ||
                conversion::roomTicks.officer(roomAttempt, tick, conversionRoster.machineByRow[runner]) !=
                    conversionRoster.machineByRow[officer]) {
                conversionMismatch(app, tick, runner);
                return;
            }
        }
#endif
        trial->acceptedFine = true;
        trial->natural = !diagnosticFine;
        trial->fineOfficer = read(app, fine.officer + 0x1f0);
    }
}

inline void processFine(WinApplication& app, const x86::CPU& owner, uint32_t request,
                        Native associate, Native stop, Native complete) {
    const auto officerOrdinal = (request - 1) >> 8;
    const auto runnerOrdinal = (request - 1) & 0xff;
    const auto officer = actorAt(app, officerOrdinal);
    const auto runner = actorAt(app, runnerOrdinal);
    const auto* pending = trialFor(runner);
    if (pending && pending->acceptedFine) {
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-fine] rejected duplicate pending ticket officer=%u runner=%u\n",
                     officerOrdinal, runnerOrdinal));
        return;
    }
    if (retiredOfficer(officer)) {
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-fine] rejected retired officer=%u runner=%u\n",
                     officerOrdinal, runnerOrdinal));
        return;
    }
    if (!officer || !runner || !(app.getMemory<uint8_t>(officer + actorFlags) & 0x20) ||
        !(app.getMemory<uint8_t>(runner + actorFlags) & 1) ||
        (app.getMemory<uint8_t>(runner + actorFlags) & 0x20) ||
        read(app, officer + pursuitRecord) || read(app, runner + actorState)) {
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-fine] rejected roles or existing association officer=%u runner=%u\n",
                     officerOrdinal, runnerOrdinal));
        return;
    }
    const auto record = read(app, runner + pursuitRecord);
    if (!MemMap::containsRange(record, 0x60) || read(app, record + 0x2c) || read(app, record + 0x50)) {
        NFS_DIAGNOSTIC(std::fputs("[conversion-fine] rejected busy pursuit record\n", stderr));
        return;
    }

    // Same association as 402d5a. The native stop routine sets the record's
    // ticket deadline. The opt-in fixture completes immediately, by calling
    // the same final routine as 401fd3, without editing timers or statistics.
    call(app, owner, associate, 1, officer, runner, {0});
    if (read(app, officer + pursuitRecord) != record ||
        read(app, officer + pursuitTarget) != runner || read(app, record + 0x2c) != 1) {
        NFS_DIAGNOSTIC(std::fputs("[conversion-fine] association declined by EA\n", stderr));
        return;
    }
    call(app, owner, stop, officer);
    if (read(app, officer + pursuitRecord) != record ||
        read(app, officer + pursuitTarget) != runner || read(app, record + 0x50) != 1) {
        NFS_DIAGNOSTIC(std::fputs("[conversion-fine] stop declined by EA\n", stderr));
        return;
    }
    diagnosticFine = true;
    call(app, owner, complete, officer);
    diagnosticFine = false;
}

inline void tryFines(WinApplication& app, const x86::CPU& owner, Native associate, Native stop, Native complete) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    uint32_t request = requestedFines.load(std::memory_order_relaxed) ? requestedFines.exchange(0) : 0;
#if NFS_CONVERSION_ROOM && NFS_DIAGNOSTICS
    if (roomConversionGrid) {
        request = 0; // IPX diagnostics require the same explicitly scheduled tick.
        const auto scheduled = scheduledRoomFines.load();
        if (scheduled && (scheduled >> 32) <= read(app, raceTick)) {
            scheduledRoomFines.store(0);
            if ((scheduled >> 32) == read(app, raceTick)) request = uint32_t(scheduled);
            else std::fprintf(stderr, "[conversion-fine] missed scheduled tick %u\n", unsigned(scheduled >> 32));
        }
    }
#endif
    if (!request) return;
    if (!request || !anyPreparedVehicle() || !read(app, 0x7d3680) ||
        read(app, 0x7d36a0) || read(app, 0x7d36a8) || !app.executionContextHeld(owner)) {
        NFS_DIAGNOSTIC(std::fputs("[conversion-fine] rejected inactive world\n", stderr));
        return;
    }
    processFine(app, owner, request & 0xffff, associate, stop, complete);
    if (const auto second = request >> 16)
        processFine(app, owner, second, associate, stop, complete);
}

inline uint32_t scheduledController(WinApplication& app, uint32_t car, uint32_t method) {
    const auto scheduler = read(app, worldTasks);
    if (!MemMap::containsRange(scheduler, 8)) return 0;
    const auto count = read(app, scheduler + 4);
    if (count > read(app, scheduler) || count > (UINT32_MAX - 8) / 16 ||
        !MemMap::containsRange(scheduler, 8 + count * 16)) return 0;
    uint32_t slot = 0;
    // 42c876 registers priority 0x15. 4be3a0 calls each row with its owner in EAX.
    for (uint32_t i = 0; i < count; ++i) {
        const auto row = scheduler + 8 + i * 16;
        if (read(app, row) != 0x15 || read(app, row + 8) != car) continue;
        if (slot || read(app, row + 4) != method) return 0;
        slot = row + 4;
    }
    return slot;
}

inline void convertOne(WinApplication& app, const x86::CPU& owner, Trial& current) {
    if (!current.acceptedFine) return;
    current.acceptedFine = false;
    auto& original = current.original;
    const auto car = current.car;
    const auto ordinal = read(app, car + 0x1f0);
    if (raceRules.generation() && !raceRules.canFine(raceRules.generation(), current.fineOfficer, ordinal))
        return;
    const auto runnerTable = current.human ? humanRunnerTable : aiRunnerTable;
    const auto runnerCount = current.human ? humanRunners : aiRunners;
    const auto nativeRole = unsigned(app.getMemory<uint8_t>(car + actorFlags));
    const auto runners = read(app, runnerCount);
    const auto humanOfficers = read(app, humanPolice);
    // EA can leave bit 1 set on the human runner while completing a
    // native ticket. The accepted fine and native roster still identify it.
    const bool localNativeHumanFine = localConversionGrid && current.human && current.natural;
    const unsigned roleMask = current.human && (roomConversionGrid || localNativeHumanFine) ? 0x2du : 0x2fu;
    if (original.shape || !app.executionContextHeld(owner) || actorAt(app, ordinal) != car ||
        !runners || runners > conversion::maxParticipants ||
        (current.human && humanOfficers >= conversion::maxParticipants) || read(app, 0x55fe24) ||
        (nativeRole & roleMask) != (current.human ? 0x05u : 0x0bu)) {
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-change] unsupported live roster ordinal=%u flags=%02x "
                     "runners=%u police=%u secondary=%08x\n", ordinal, nativeRole, runners, humanOfficers, read(app, 0x55fe24)));
        return;
    }
    uint32_t runnerIndex = runners;
    for (uint32_t index = 0; index < runners; ++index) {
        if (read(app, runnerTable + 4 * index) != car) continue;
        if (runnerIndex != runners) return;
        runnerIndex = index;
    }
    if (runnerIndex == runners) return;
    const auto descriptor = read(app, car + 0x220);
    const auto workspace = read(app, car + 0x528);
    const auto count = read(app, policeCount);
    const auto source = current.storage->getBlockStart();
    const auto controllerSlot = scheduledController(app, car, current.initialControl);
    if (count > ipx17d::policeRegisterCapacity || !MemMap::containsRange(descriptor, ipx17d::configStride) ||
        !MemMap::containsRange(workspace, ipx17d::workspaceStride) ||
        !allocated(app, current.shape) || !allocated(app, read(app, car + 0x8a4)) ||
        !controllerSlot || read(app, car + controller) != current.initialControl) {
        NFS_DIAGNOSTIC(std::fputs("[conversion-change] no room or missing owned resources\n", stderr));
        return;
    }
    uint32_t policeSlot = count;
    if (count == ipx17d::policeRegisterCapacity && retirementReported) {
        for (uint32_t index = 0; index < count; ++index) {
            const auto retired = read(app, ipx17d::policeCars + 4 * index);
            if (!retiredOfficer(retired) || !MemMap::containsRange(retired, ipx17d::carStride) ||
                !dormant(app, retired) ||
                read(app, retired + pursuitTarget) || read(app, retired + pursuitRecord)) continue;
            const auto assignment = ipx17d::policeAssignments + index * ipx17d::policeAssignmentStride;
            const auto roadblock = ipx17d::policeRoadblocks + index * ipx17d::policeRoadblockStride;
            const auto action = read(app, assignment);
            const auto lane = read(app, assignment + 4);
            // 4041c5 parks the officer through 403830 with action 2,
            // no target and only the lane parity in the second word.
            const bool parked = localConversionGrid && action == 2 && lane == ((index & 1) << 16);
            if (read(app, roadblock) || (!parked && (action || lane)) || read(app, retired + 0x730)) continue;
            policeSlot = index;
            break;
        }
    }
    if (policeSlot == ipx17d::policeRegisterCapacity) {
        if (localConversionGrid && current.human && !retirementReported &&
            raceRules.requestRetirementForFine(raceRules.generation(), current.fineOfficer, ordinal))
            current.acceptedFine = true;
        return;
    }
    const auto cap = current.rawSpeedCap;
    const auto velocity = [&](uint32_t axis) {
        return float(app.getMemory<float>(car + bodyVelocity + axis * 4));
    };
    const auto speed = std::hypot(velocity(0), velocity(1), velocity(2));
    if (!std::isfinite(cap) || !std::isfinite(speed) || cap <= 0) {
        NFS_DIAGNOSTIC(std::fputs("[conversion-change] invalid native velocity or CARP speed cap\n", stderr));
        return;
    }
    const auto position = digest(app, car + bodyPosition, 12);
    const auto basis = digest(app, car + bodyBasis, 36);
    const auto registration = read(app, registrationCount);
    const auto assignment = ipx17d::policeAssignments + policeSlot * ipx17d::policeAssignmentStride;
    const auto roadblock = ipx17d::policeRoadblocks + policeSlot * ipx17d::policeRoadblockStride;
    if (read(app, roadblock) || (policeSlot == count && (read(app, assignment) || read(app, assignment + 4)))) {
        NFS_DIAGNOSTIC(std::fputs("[conversion-change] police slot still holds a native assignment\n", stderr));
        return;
    }
    original.shape = read(app, car + 0x8a4);
    original.specialTexture = read(app, car + 0x9a8);
    original.record = read(app, car + pursuitRecord);
    original.pursuitState = read(app, car + humanPursuitState);
    original.flags = localNativeHumanFine ? nativeRole & ~0x02u : nativeRole;
    original.model = read(app, descriptor + 0x14);
    original.descriptorRole = read(app, descriptor + 0x18);
    original.policeIndex = read(app, car + policeIndex);
    original.policeAssignment = read(app, car + policeAssignment);
    original.filledPoliceRow = ipx17d::policeCars + policeSlot * 4;
    original.previousPoliceEntry = read(app, original.filledPoliceRow);
    original.previousAssignment = {read(app, assignment), read(app, assignment + 4)};
    original.appendedPoliceRow = policeSlot == count;
    original.runnerIndex = runnerIndex;
    if (current.human) {
        original.filledHumanPoliceRow = humanPoliceTable + 4 * humanOfficers;
        original.previousHumanPoliceEntry = read(app, original.filledHumanPoliceRow);
    }
    std::memcpy(original.workspace.data(), &app.getMemory<uint8_t>(workspace), original.workspace.size());
    for (size_t i = 0; i < bodyTerms.size(); ++i) {
        const auto offset = bodyTerms[i];
        original.physics[i] = read(app, car + offset);
        app.getMemory<uint32_t>(car + offset) = read(app, source + offset);
    }
    std::memcpy(&app.getMemory<uint8_t>(workspace),
                &app.getMemory<uint8_t>(source + workspaceOffset), original.workspace.size());
    app.getMemory<uint32_t>(descriptor + 0x14) = current.interceptor;
    app.getMemory<uint32_t>(descriptor + 0x18) = read(app, source + configOffset + 0x18);
    app.getMemory<uint32_t>(car + 0x8a4) = current.shape;
    app.getMemory<uint32_t>(car + 0x9a8) = read(app, source + 0x9a8);
    app.getMemory<uint32_t>(car + pursuitRecord) = 0;
    app.getMemory<uint8_t>(car + actorFlags) = (original.flags & ~0x2fu) |
        (current.human ? 0x24u : 0x22u);
    // Re-enter EA's normal role dispatch. Its shared human controller
    // otherwise keeps the runner branch, which never checks police lights.
    if (current.human) app.getMemory<uint32_t>(car + humanPursuitState) = 0;
    app.getMemory<uint32_t>(car + controller) = current.policeControl;
    app.getMemory<uint32_t>(controllerSlot) = current.policeControl;
    // The actor registry and race ordinal never move. Only the two role
    // lists used by native pursuit are updated.
    for (uint32_t index = runnerIndex + 1; index < runners; ++index)
        app.getMemory<uint32_t>(runnerTable + 4 * (index - 1)) = read(app, runnerTable + 4 * index);
    app.getMemory<uint32_t>(runnerTable + 4 * (runners - 1)) = 0;
    app.getMemory<uint32_t>(runnerCount) = runners - 1;
    if (current.human) {
        app.getMemory<uint32_t>(original.filledHumanPoliceRow) = car;
        app.getMemory<uint32_t>(humanPolice) = humanOfficers + 1;
    }
    app.getMemory<uint32_t>(car + policeIndex) = policeSlot;
    app.getMemory<uint32_t>(assignment) = 0;
    app.getMemory<uint32_t>(assignment + 4) = 0;
    app.getMemory<uint32_t>(car + policeAssignment) = assignment;
    app.getMemory<uint32_t>(original.filledPoliceRow) = car;
    if (original.appendedPoliceRow) app.getMemory<uint32_t>(policeCount) = count + 1;
    if (speed > cap) {
        const auto scale = cap / speed;
        for (uint32_t i = 0; i < 3; ++i)
            app.getMemory<float>(car + bodyVelocity + i * 4) = velocity(i) * scale;
    }
    const bool retainedPose = position == digest(app, car + bodyPosition, 12) &&
                              basis == digest(app, car + bodyBasis, 36);
    NFS2_ASSERT(retainedPose && actorAt(app, ordinal) == car && read(app, registrationCount) == registration &&
                convertedCount < converted.size());
    converted[convertedCount++] = &current;
    if (raceRules.generation())
        NFS2_ASSERT(raceRules.fine(raceRules.generation(), current.fineOfficer, ordinal));
    current.convertedAt = read(app, raceTick);
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-change] tick=%u actor=%08x ordinal=%u model=%u flags=%02x "
        "speed=%.7g->%.7g cap=%.7g poseSame=%u police=%u->%u source=%s controller=%08x->%08x\n",
        current.convertedAt, car, ordinal,
        read(app, descriptor + 0x14), unsigned(app.getMemory<uint8_t>(car + actorFlags)), double(speed),
        double(std::hypot(velocity(0), velocity(1), velocity(2))), double(cap), unsigned(retainedPose),
        count, read(app, policeCount), current.natural ? "natural" : "diagnostic", current.initialControl,
        current.policeControl));
}

inline void convert(WinApplication& app, const x86::CPU& owner) {
    for (auto& trial : trials) convertOne(app, owner, trial);
}

#if NFS_CONVERSION_ROOM
inline void reportConversionStep(WinApplication& app) {
    if (!roomConversionGrid || !read(app, 0x7d3680)) return;
    const auto tick = read(app, raceTick);
    std::array<uint32_t, 4> pairs{};
    unsigned count = 0;
    const bool authority = roomAuthority(app);
    for (unsigned runner = 0; runner < conversionRoster.players; ++runner) {
        const auto& trial = trials[runner];
        const bool applied = trial.original.shape && trial.convertedAt == tick;
        if (authority) {
            if (!applied || trial.fineOfficer >= conversionRoster.players) continue;
            const unsigned pair = (conversionRoster.machineByRow[trial.fineOfficer] - 1) |
                ((conversionRoster.machineByRow[runner] - 1) << 4);
            pairs[count / 4] |= uint32_t(pair) << ((count % 4) * 8);
            ++count;
        } else {
            const auto expected = conversion::roomTicks.officer(roomAttempt, tick, conversionRoster.machineByRow[runner]);
            if (bool(expected) != applied) {
                conversionMismatch(app, tick, runner);
                return;
            }
        }
    }
    for (unsigned row = 0; row < conversionRoster.players; ++row) {
        const auto machine = conversionRoster.machineByRow[row];
        const auto bit = 1u << (machine - 1);
        if (roomDepartures & bit) continue;
        // EA publishes gate 2 and completes its own retirement with gate 1.
        // Only the HOST's observed completion removes a driver from the rules.
        const bool retired = authority ? app.getMemory<uint16_t>(ipx16b::gates + 2 * machine) == 1 :
            conversion::roomTicks.departed(roomAttempt, tick, machine);
        if (retired && raceRules.generation()) {
            roomDepartures |= bit;
            raceRules.leave(raceRules.generation(), row);
            NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-room-departure] machine=%u row=%u tick=%u\n",
                machine, row, tick));
        }
    }
    if (authority) {
        MAIN_THREAD_ASYNC_EM_ASM({ Module.publishConversionStep?.($0, $1, $2, $3, $4, $5, $6, $7); },
                               roomAttempt, tick, count, pairs[0], pairs[1], pairs[2], pairs[3], roomDepartures);
    }
}
#endif

inline void readNativeResults(WinApplication& app) {
    // The lab builds the rule roster from EA's real One Player grid after
    // explicitly designating the starting police actor. IPX will supply
    // stable participant IDs separately from these native ordinals.
    const auto initialOrdinal = ruleInitialOrdinal.load(std::memory_order_relaxed);
    if (initialOrdinal == ipx17d::capacity || !conversionEnabled.load(std::memory_order_relaxed) ||
        read(app, 0x6fd3b8) != 3 || (!roomConversionGrid && (read(app, 0x6fd3b0) > 1 || read(app, 0x7a22e0))) ||
        !read(app, 0x7d3680) || read(app, 0x7d36a0) || read(app, 0x7d36a8)) return;
    const auto registered = read(app, registrationCount);
    if (registered > ipx17d::capacity) return;
    if (!raceRules.generation()) {
        const auto initial = actorAt(app, initialOrdinal);
        const auto count = read(app, policeCount);
        if (!initial || !(app.getMemory<uint8_t>(initial + actorFlags) & 0x20) ||
            count > ipx17d::policeRegisterCapacity) return;
        const bool initialIsAi = read(app, initial + controller) == policeAi;
        if (initialIsAi && !anyPreparedVehicle()) return;
        std::array<conversion::Driver, conversion::maxParticipants> drivers{};
        drivers[0] = {initialOrdinal, initialIsAi};
        std::size_t driverCount = 1;
        for (uint32_t ordinal = 0; ordinal < registered; ++ordinal) {
            const auto car = actorAt(app, ordinal);
            if (!car) return;
            const auto flags = app.getMemory<uint8_t>(car + actorFlags);
            if ((flags & 0x21) != 1) continue;
            if (driverCount == drivers.size()) return;
            drivers[driverCount++] = {ordinal, !roomConversionGrid && (flags & 2) != 0};
        }
        if (driverCount != 1 + read(app, humanRunners) + read(app, aiRunners)) return;
        std::array<uint32_t, ipx17d::policeRegisterCapacity> reinforcements{};
        std::size_t reinforcementCount = 0;
        bool foundInitial = false;
        for (uint32_t index = 0; index < count; ++index) {
            const auto car = read(app, ipx17d::policeCars + index * 4);
            if (car == initial) {
                foundInitial = true;
                continue;
            }
            if (!car || !MemMap::containsRange(car, ipx17d::carStride) || read(app, car + controller) != policeAi)
                return;
            reinforcements[reinforcementCount++] = read(app, car + 0x1f0);
        }
        if (!foundInitial || !raceRules.start(nextRuleGeneration, drivers.data(), driverCount, initialOrdinal,
                             reinforcements.data(), reinforcementCount)) return;
        ++nextRuleGeneration;
        raceSummary = {};
        hudText.reset(MemMap::tryAllocate(96));
    }
    // Same genuine lap finish fields as addon_career::observeCompetitive.
    const auto laps = read(app, 0x6fd4b4);
    if (!laps) return;
    for (uint32_t ordinal = 0; ordinal < registered; ++ordinal) {
        const auto* entrant = raceRules.entry(ordinal);
        if (!entrant || entrant->role != conversion::Role::Runner) continue;
        const auto car = actorAt(app, ordinal);
        if (car && read(app, car + actorState) == 3 && read(app, car + 0x234) == laps && read(app, car + 0x228)) {
            raceRules.escape(raceRules.generation(), ordinal);
            NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-rules] escape generation=%u ordinal=%u laps=%u finishTick=%u\n",
                         raceRules.generation(), ordinal, laps, read(app, car + 0x228)));
        }
    }
}

inline void drawHud(WinApplication& app, const x86::CPU& owner, uint32_t car, Native drawText) {
    const auto generation = raceRules.generation();
    const auto local = roomConversionGrid ? read(app, 0x6fd4f4) : 0u;
    if (!hudText || !generation || !car || local >= trials.size() || actorAt(app, local) != car ||
        !app.executionContextHeld(owner) || read(app, 0x7d369c) ||
        read(app, 0x7d36a0) || read(app, 0x7d36a8)) return;
    const auto width = read(app, 0x7cdac8);
    const auto height = read(app, 0x7cdacc);
    if (width < 320 || height < 200) return;
    const auto scale = read(app, 0x791b3c);
    const auto text = hudText->getBlockStart();
    auto* const buffer = &app.getMemory<char>(text);
    // Match the race HUD call to 4897f0. Its font scale routine and text
    // colour are process-global. Preserve them across the additional draw.
    constexpr std::array fontState{0x561b34u, 0x840184u, 0x84018cu, 0x840190u};
    std::array<uint32_t, fontState.size()> previous{};
    for (std::size_t i = 0; i < previous.size(); ++i) previous[i] = read(app, fontState[i]);
    const auto counts = raceRules.counts();
    std::snprintf(buffer, 96, "RUNNERS %u   POLICE %u   ESCAPED %u", counts.runners, counts.police, counts.escaped);
    // The center of the top strip is occupied by the rear-view mirror.
    const auto top = height / 6;
    static uint32_t reportedGeneration = 0;
    if (reportedGeneration != generation) {
        reportedGeneration = generation;
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-hud] generation=%u viewport=%ux%u baseline=%u scale=%08x\n",
                     generation, width, height, top, scale));
    }
    // Centering consumes the horizontal extent in slot four, before y.
    call(app, owner, drawText, text, 0, 0, {scale, 0xffeeeeee, 0, width, top, 4});
    if (trials[local].original.shape && read(app, raceTick) - trials[local].convertedAt < 192) {
        std::snprintf(buffer, 96, "YOU HAVE BEEN CONVERTED!");
        call(app, owner, drawText, text, 0, 0, {scale, 0x9ffafa00, 0, width, top + height / 25, 4});
    }
    for (std::size_t i = 0; i < previous.size(); ++i)
        app.getMemory<uint32_t>(fontState[i]) = previous[i];
}

inline void reportRules(WinApplication& app) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    if (!raceRules.generation()) return;
    const auto counts = raceRules.counts();
    const auto outcome = static_cast<unsigned>(raceRules.outcome());
    const auto summary = counts.runners | (counts.police << 8) | (counts.escaped << 16) | (outcome << 24);
    if (summary == lastRuleSummary) return;
    lastRuleSummary = summary;
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-rules] generation=%u tick=%u initial=%u runners=%u police=%u escaped=%u outcome=%u\n",
                 raceRules.generation(), read(app, raceTick), raceRules.initialPolice(), counts.runners,
                 counts.police, counts.escaped, outcome));
}

inline bool trackedFinishReady(WinApplication& app) {
#if NFS_CONVERSION_ROOM
    if (roomConversionGrid && roomAuthority(app) && !read(app, 0x7a01e0)) return false;
#else
    (void)app;
#endif
    const auto outcome = raceRules.outcome();
    // A room emptied by native retirements must leave through the original
    // empty-room path, which owns closure of the remaining transport state.
    return raceRules.generation() && (outcome == conversion::Outcome::PoliceWin ||
           outcome == conversion::Outcome::Escapes) && !raceRules.retirementRequested();
}

inline void reportNativeEnd(WinApplication& app) {
    if (!trackedFinishReady(app) || raceSummary.generation == raceRules.generation()) return;
    const auto counts = raceRules.counts();
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-rules] native-end generation=%u tick=%u outcome=%u initial=%u "
                 "runners=%u police=%u escaped=%u nativeEnd=%u\n",
                 raceRules.generation(), read(app, raceTick), static_cast<unsigned>(raceRules.outcome()),
                 raceRules.initialPolice(), counts.runners, counts.police, counts.escaped, read(app, 0x7d369c)));
    RaceSummary result;
    result.generation = raceRules.generation();
    result.outcome = raceRules.outcome();
    const auto registered = read(app, registrationCount);
    for (uint32_t ordinal = 0; ordinal < registered && ordinal < ipx17d::capacity; ++ordinal) {
        const auto* entrant = raceRules.entry(ordinal);
        if (!entrant) continue;
        const bool initial = ordinal == raceRules.initialPolice();
        const bool escaped = entrant->role == conversion::Role::Escaped;
        if (!initial && !escaped && !entrant->conversions && entrant->role != conversion::Role::Police) continue;
        RaceSummary::Driver driver;
        driver.conversions = entrant->conversions;
        driver.escaped = escaped;
        const auto car = actorAt(app, ordinal);
        const auto descriptor = car ? read(app, car + 0x220) : 0;
        // The name is an 11-byte field in the native live vehicle row.
        if (descriptor && MemMap::containsRange(descriptor, ipx17d::configStride)) {
            const auto field = descriptor + custom_opponents::nameOffset;
            if (custom_opponents::aliasIndex(app, field) >= 0) {
                driver.name[0] = char(custom_opponents::aliasPrefix);
                driver.name[1] = app.getMemory<char>(field + 1);
            } else {
                for (std::size_t i = 0; i < custom_opponents::nameCapacity; ++i) {
                    const auto value = app.getMemory<uint8_t>(field + i);
                    if (!value) break;
                    driver.name[i] = value >= 0x20 && value <= 0x7e ? char(value) : '?';
                }
            }
        }
        if (!driver.name[0]) std::snprintf(driver.name.data(), driver.name.size(), "Driver %u", ordinal + 1);
        if (initial) result.initial = driver;
        if (result.count < result.drivers.size()) result.drivers[result.count++] = driver;
        if (driver.conversions || escaped)
            NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-rules] result ordinal=%u conversions=%u escaped=%u\n",
                         ordinal, driver.conversions, unsigned(escaped)));
    }
    raceSummary = result;
}

inline bool dormant(WinApplication& app, uint32_t car) {
    return read(app, car + activityState) == 1 && !app.getMemory<uint8_t>(car + visibleFlag) &&
           (app.getMemory<uint8_t>(car + activityFlags) & 4);
}

inline bool validOfficerPursuit(WinApplication& app, uint32_t car) {
    const auto target = read(app, car + pursuitTarget);
    const auto record = read(app, car + pursuitRecord);
    if (!target && !record) return true;
    if (!target || !record || !MemMap::containsRange(target, ipx17d::carStride) ||
        actorAt(app, read(app, target + 0x1f0)) != target || read(app, target + pursuitRecord) != record ||
        !MemMap::containsRange(record, 0x60)) return false;
    const auto officers = read(app, record + 0x2c);
    if (officers > pursuitOfficerSlots) return false;
    for (uint32_t i = 0; i < officers; ++i)
        if (read(app, record + 0x30 + i * 4) == car) return true;
    return false;
}

inline void retireReinforcements(WinApplication& app, const x86::CPU& owner,
                                 Native abandonPursuit, Native releaseRoadblock, Native assignPolice) {
    // The lab explicitly designates one officer from the native grid. The
    // other original AI police are reinforcements for this trial.
    if (!raceRules.retirementRequested() || retiredCount || !app.executionContextHeld(owner)) return;
    const auto initialOrdinal = raceRules.initialPolice();
    const auto initial = actorAt(app, initialOrdinal);
    if (!initial || convertedActor(initial) || read(app, initial + controller) != policeAi) return;
    const auto count = read(app, policeCount);
    if (count > ipx17d::policeRegisterCapacity) return;
    std::array<uint32_t, ipx17d::policeRegisterCapacity> candidates{};
    unsigned candidatesCount = 0;
    for (uint32_t index = 0; index < count; ++index) {
        const auto car = read(app, ipx17d::policeCars + index * 4);
        if (car == initial || convertedActor(car)) continue;
        const auto row = ipx17d::policeAssignments + index * ipx17d::policeAssignmentStride;
        if (!car || !MemMap::containsRange(car, ipx17d::carStride) || actorAt(app, read(app, car + 0x1f0)) != car ||
            (app.getMemory<uint8_t>(car + actorFlags) & 0x26u) != 0x22 || read(app, car + controller) != policeAi ||
            read(app, car + policeIndex) != index || read(app, car + policeAssignment) != row ||
            !validOfficerPursuit(app, car)) return;
        if (!dormant(app, car)) {
            const auto flags = app.getMemory<uint8_t>(car + activityFlags);
            if (read(app, car + activityState) != 2 || !app.getMemory<uint8_t>(car + visibleFlag) || (flags & 5))
                return;
        }
        candidates[candidatesCount++] = car;
    }
    if (!candidatesCount) return;
    retiredPolice = candidates;
    retiredCount = candidatesCount;
    retirementTick = read(app, raceTick);
    retirementDormantBefore = read(app, dormantCount);
    for (unsigned i = 0; i < retiredCount; ++i) {
        const auto car = retiredPolice[i];
        const auto index = read(app, car + policeIndex);
        const auto blockade = ipx17d::policeRoadblocks + index * ipx17d::policeRoadblockStride;
        const bool linked = read(app, car + pursuitRecord) != 0;
        const bool deployed = read(app, blockade) != 0;
        if (linked) call(app, owner, abandonPursuit, car);
        if (read(app, blockade)) call(app, owner, releaseRoadblock, index);
        // Match EA's 4041c5 reset of the assignment row, including the
        // native index parity argument and the empty target.
        auto assignCpu = owner;
        assignCpu.ecx = 0;
        call(app, assignCpu, assignPolice, car, 0, 2, {0, index & 1, 0});
        const bool detached = !read(app, car + pursuitRecord) && !read(app, car + pursuitTarget) &&
                              !read(app, car + 0x730) && !read(app, blockade);
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-retirement] scheduled tick=%u ordinal=%u slot=%u detached=%u "
                     "hadPursuit=%u hadRoadblock=%u\n", retirementTick, read(app, car + 0x1f0), index,
                     unsigned(detached), unsigned(linked), unsigned(deployed)));
        NFS2_ASSERT(detached);
    }
}

inline void observeRetirement(WinApplication& app) {
    if (!retiredCount) return;
    // Give the pending native ticket its credit before retiring its issuer.
    const bool waitingForSlot = localConversionGrid && trials[0].acceptedFine;
    if (retirementReported) {
        if (!waitingForSlot) raceRules.confirmRetirement();
        return;
    }
    for (unsigned i = 0; i < retiredCount; ++i)
        if (!dormant(app, retiredPolice[i])) return;
    const auto tick = read(app, raceTick);
    for (unsigned i = 0; i < retiredCount; ++i) {
        const auto car = retiredPolice[i];
        const auto index = read(app, car + policeIndex);
        const auto blockade = ipx17d::policeRoadblocks + index * ipx17d::policeRoadblockStride;
        const bool detached = !read(app, car + pursuitRecord) && !read(app, car + pursuitTarget) &&
                              !read(app, car + 0x730) && !read(app, blockade);
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-retirement] tick=%u ordinal=%u slot=%u parked=1 detached=%u\n",
                     tick, read(app, car + 0x1f0), index, unsigned(detached)));
        NFS2_ASSERT(detached);
    }
    const auto initialOrdinal = raceRules.initialPolice();
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-retirement] tick=%u initial=%u converted=0 retired=%u "
                 "dormantCount=%u->%u nativePoliceRows=%u requestedAt=%u\n", tick, initialOrdinal, retiredCount,
                 retirementDormantBefore, read(app, dormantCount), read(app, policeCount), retirementTick));
    retirementReported = true;
    if (!waitingForSlot) raceRules.confirmRetirement();
}

inline void observePoliceActivity(WinApplication& app, bool initial = false) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    if (!trials[0].storage || (!initial && !conversionEnabled.load(std::memory_order_relaxed))) return;
    const auto tick = read(app, raceTick);
    if (!initial && (tick & 63)) return;
    const auto count = read(app, policeCount);
    if (count > ipx17d::policeRegisterCapacity) return;
    for (uint32_t index = 0; index < count; ++index) {
        const auto car = read(app, ipx17d::policeCars + index * 4);
        if (!MemMap::containsRange(car, ipx17d::carStride)) continue;
        const auto ordinal = read(app, car + 0x1f0);
        if (actorAt(app, ordinal) != car) continue;
        const auto state = read(app, car + activityState);
        const auto visible = app.getMemory<uint8_t>(car + visibleFlag) != 0;
        const auto sleeping = (app.getMemory<uint8_t>(car + activityFlags) & 4) != 0;
        const uint8_t activity = 1 + (state & 15) * 4 + unsigned(visible) * 2 + unsigned(sleeping);
        if (!initial && activity == observedPoliceActivity[ordinal]) continue;
        observedPoliceActivity[ordinal] = activity;
        const auto roadblock = ipx17d::policeRoadblocks + index * ipx17d::policeRoadblockStride;
        const auto assignment = ipx17d::policeAssignments + index * ipx17d::policeAssignmentStride;
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-activity] tick=%u ordinal=%u policeIndex=%u state=%u "
            "visible=%u dormant=%u pursuit=%08x roadblock=%08x assignment=%08x,%08x dormantCount=%u\n",
            tick, ordinal, index, state, unsigned(visible), unsigned(sleeping),
            read(app, car + pursuitRecord), read(app, roadblock), read(app, assignment),
            read(app, assignment + 4), read(app, dormantCount)));
    }
}

inline void observeAi(WinApplication& app, uint32_t car) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    auto* trial = trialFor(car);
    if (!trial || trial->human || !trial->original.shape) return;
    const auto tick = read(app, raceTick);
    const auto target = read(app, car + pursuitTarget);
    if (target && MemMap::containsRange(target, ipx17d::carStride) &&
        actorAt(app, read(app, target + 0x1f0)) == target && !trial->firstAiTarget) {
        trial->firstAiTarget = target;
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-ai] tick=%u ordinal=%u pursuit=%u\n",
                     tick, read(app, car + 0x1f0), read(app, target + 0x1f0)));
    }
    ++trial->aiTicks;
    if (trial->aiTicks != 1 && tick != trial->nextAiSample) return;
    std::array<float, 3> position;
    for (uint32_t i = 0; i < position.size(); ++i)
        position[i] = app.getMemory<float>(car + bodyPosition + i * 4);
    const auto& initial = trial->position;
    const auto distance = trial->aiTicks == 1 ? 0.0 :
        double(std::hypot(position[0] - initial[0], position[1] - initial[1], position[2] - initial[2]));
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-ai] tick=%u ordinal=%u controller=%08x calls=%u distance=%.7g\n",
                 tick, read(app, car + 0x1f0), read(app, car + controller), trial->aiTicks, distance));
    if (trial->aiTicks == 1) trial->position = position;
    trial->nextAiSample = trial->aiTicks == 1 ? tick + 128 : 0;
}

inline void restoreOne(WinApplication& app, const x86::CPU& owner, Trial& current,
                       Native dropPursuit, Native releaseRoadblock) {
    auto& original = current.original;
    const auto car = current.car;
    const auto ordinal = read(app, car + 0x1f0);
    NFS2_ASSERT(original.shape && app.executionContextHeld(owner) && actorAt(app, ordinal) == car);
    if (read(app, car + pursuitRecord)) call(app, owner, dropPursuit, car);
    const auto descriptor = read(app, car + 0x220);
    const auto workspace = read(app, car + 0x528);
    const auto controllerSlot = scheduledController(app, car, current.policeControl);
    const auto index = (original.filledPoliceRow - ipx17d::policeCars) / 4;
    const auto assignment = ipx17d::policeAssignments + index * ipx17d::policeAssignmentStride;
    const auto roadblock = ipx17d::policeRoadblocks + index * ipx17d::policeRoadblockStride;
    const auto runnerTable = current.human ? humanRunnerTable : aiRunnerTable;
    const auto runnerCount = current.human ? humanRunners : aiRunners;
    const auto runners = read(app, runnerCount);
    const auto nativeOfficers = read(app, policeCount);
    NFS2_ASSERT(MemMap::containsRange(descriptor, ipx17d::configStride) &&
               MemMap::containsRange(workspace, ipx17d::workspaceStride) &&
               read(app, original.filledPoliceRow) == car && runners < conversion::maxParticipants &&
               original.runnerIndex <= runners && index < nativeOfficers &&
               (!original.appendedPoliceRow || nativeOfficers == 1 + index) && controllerSlot);
    if (read(app, roadblock)) call(app, owner, releaseRoadblock, index);
    const auto humanOfficers = read(app, humanPolice);
    NFS2_ASSERT(!current.human || (humanOfficers && humanOfficers <= conversion::maxParticipants &&
        original.filledHumanPoliceRow == humanPoliceTable + 4 * (humanOfficers - 1) &&
        read(app, original.filledHumanPoliceRow) == car));
    std::memcpy(&app.getMemory<uint8_t>(workspace), original.workspace.data(), original.workspace.size());
    for (size_t i = 0; i < bodyTerms.size(); ++i)
        app.getMemory<uint32_t>(car + bodyTerms[i]) = original.physics[i];
    app.getMemory<uint32_t>(descriptor + 0x14) = original.model;
    app.getMemory<uint32_t>(descriptor + 0x18) = original.descriptorRole;
    app.getMemory<uint32_t>(car + 0x8a4) = original.shape;
    app.getMemory<uint32_t>(car + 0x9a8) = original.specialTexture;
    app.getMemory<uint32_t>(car + pursuitRecord) = original.record;
    if (current.human) app.getMemory<uint32_t>(car + humanPursuitState) = original.pursuitState;
    app.getMemory<uint8_t>(car + actorFlags) = original.flags;
    app.getMemory<uint32_t>(car + controller) = current.initialControl;
    app.getMemory<uint32_t>(controllerSlot) = current.initialControl;
    for (uint32_t slot = runners; slot > original.runnerIndex; --slot)
        app.getMemory<uint32_t>(runnerTable + 4 * slot) = read(app, runnerTable + 4 * (slot - 1));
    app.getMemory<uint32_t>(runnerTable + 4 * original.runnerIndex) = car;
    app.getMemory<uint32_t>(runnerCount) = runners + 1;
    if (current.human) {
        app.getMemory<uint32_t>(original.filledHumanPoliceRow) = original.previousHumanPoliceEntry;
        app.getMemory<uint32_t>(humanPolice) = humanOfficers - 1;
    }
    app.getMemory<uint32_t>(car + policeIndex) = original.policeIndex;
    app.getMemory<uint32_t>(car + policeAssignment) = original.policeAssignment;
    app.getMemory<uint32_t>(assignment) = original.previousAssignment[0];
    app.getMemory<uint32_t>(assignment + 4) = original.previousAssignment[1];
    app.getMemory<uint32_t>(original.filledPoliceRow) = original.previousPoliceEntry;
    if (original.appendedPoliceRow) app.getMemory<uint32_t>(policeCount) = index;
    original = {};
    current.aiTicks = 0;
    current.nextAiSample = 0;
    current.firstAiTarget = 0;
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-change] restore actor=%08x ordinal=%u model=%u police=%u controller=%08x\n",
                 car, ordinal, read(app, descriptor + 0x14), read(app, policeCount), current.initialControl));
}

inline void restoreRunner(WinApplication& app, const x86::CPU& owner, Native dropPursuit, Native releaseRoadblock) {
    requestedFines.store(0);
#if NFS_CONVERSION_ROOM && NFS_DIAGNOSTICS
    scheduledRoomFines.store(0);
#endif
    observedPoliceActivity.fill(0);
    retiredCount = 0;
    retirementReported = false;
    raceRules = {};
    hudText.reset();
    lastRuleSummary = UINT32_MAX;
    while (convertedCount) {
        auto*& trial = converted[--convertedCount];
        restoreOne(app, owner, *trial, dropPursuit, releaseRoadblock);
        trial = nullptr;
    }
    for (auto& trial : trials) trial.acceptedFine = false;
#if NFS_CONVERSION_ROOM
    roomDepartures = 0;
    // Native Restart calls this with tick zero and keeps the original grid
    // and asset reservations. The new attempt belongs to the accepted pause action.
    if (roomConversionGrid && !read(app, raceTick) && !read(app, 0x7d3680)) {
        const auto machine = unsigned(app.getMemory<uint16_t>(0x7a2278));
        const auto attempt = machine ? conversion::roomTicks.attempt() : unsigned(MAIN_THREAD_EM_ASM_INT({
            return Module.approvedConversionAttempt?.() ?? 0;
        }));
        if (attempt > roomAttempt) {
            NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-room-restart] machine=%u attempt=%u->%u initial=%u\n",
                machine, roomAttempt, attempt, ruleInitialOrdinal.load(std::memory_order_relaxed)));
            roomAttempt = attempt;
        }
    }
#endif
}

inline void observe(WinApplication& app, uint32_t car) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    auto& current = trials[0];
    if (!current.storage || current.observed || car != current.car || read(app, 0x7d3684) < 768)
        return;
    const auto workspace = current.storage->getBlockStart() + workspaceOffset;
    NFS2_ASSERT(!read(app, vivHandle) && allocated(app, current.shape) &&
                read(app, current.shape) == current.texture && allocated(app, current.texture) &&
                digest(app, workspace, ipx17d::workspaceStride) == current.physics);
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-assets] active tick=%u actor=%08x ordinal=%u "
        "model=%u shape=%08x texture=%08x policeCARP=%016llx vivClosed=1\n",
        read(app, 0x7d3684), car, read(app, car + 0x1f0), read(app, read(app, car + 0x220) + 0x14),
        current.shape, current.texture, static_cast<unsigned long long>(current.physics)));
    observePoliceActivity(app, true);
    for (uint32_t ordinal = 0, count = read(app, registrationCount); ordinal < count; ++ordinal) {
        const auto officer = actorAt(app, ordinal);
        if (officer && (app.getMemory<uint8_t>(officer + actorFlags) & 0x20) &&
            !read(app, officer + pursuitRecord))
            NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-fine] available officer=%u target=%u\n",
                         ordinal, read(app, car + 0x1f0)));
    }
    current.observed = true;
}

inline void release(WinApplication& app, const x86::CPU& owner, Native freeShape, Native dropPursuit,
                    Native releaseRoadblock) {
    restoreRunner(app, owner, dropPursuit, releaseRoadblock);
    for (auto& trial : trials) {
        if (!trial.storage) continue;
        NFS2_ASSERT(app.executionContextHeld(owner) && allocated(app, trial.shape) && allocated(app, trial.texture));
        const auto seed = read(app, rng);
        const auto ordinal = read(app, trial.car + 0x1f0);
        const auto shapePool = poolFor(app, trial.shape);
        const auto texturePool = poolFor(app, trial.texture);
        call(app, owner, freeShape, trial.shape);
        const auto shapeBlock = freeBlockCovering(app, shapePool, trial.shape - 16);
        const auto textureBlock = freeBlockCovering(app, texturePool, trial.texture - 16);
        const bool seedUnchanged = seed == read(app, rng);
        NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-assets] release shape=%08x texture=%08x "
            "shapeReleased=%u textureReleased=%u rngSame=%u ordinal=%u freeBlocks=%08x,%08x\n",
            trial.shape, trial.texture, unsigned(shapeBlock != 0), unsigned(textureBlock != 0),
            unsigned(seedUnchanged), ordinal, shapeBlock, textureBlock));
        trial = {};
        NFS2_ASSERT(shapeBlock && textureBlock && seedUnchanged);
    }
    conversionEnabled.store(false);
    localConversionGrid = false;
    roomConversionGrid = false;
    policeAssignments = {};
#if NFS_CONVERSION_ROOM
    conversionRoster = {};
    roomAttempt = 0;
    ipx17a::conversionPlanAccepted.store(false, std::memory_order_relaxed);
#endif
#if NFS_CONVERSION_LOCAL_TRIAL
    car_catalogue::conversionPoliceConfig = 0;
#endif
    ruleInitialOrdinal.store(ipx17d::capacity);
}

} // namespace conversion_asset_trial
