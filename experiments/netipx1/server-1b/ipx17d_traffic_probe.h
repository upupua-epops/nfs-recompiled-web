#pragma once

#include <nfs3hp.h>
#include <emscripten.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include "../ipx17a_race_roster.h"
#include "../ipx_hot_pursuit_policy.h"
#include "../lobby_room_options.h"

namespace ipx17d {
inline std::atomic<unsigned> configuredTrafficPool{0};

#ifdef SERVER_IPX17A_ROLE_PROBE
inline bool storageConstructorProbe = false;
inline bool storageLive = false;
#endif

// The native type-5 transfer still traverses its original 0x890-byte
// window. Relocate its physical access to the 16 stock configuration rows;
// the logical cursor, scalar header, grid tail and frame size stay original.
inline constexpr uint32_t configurationTransferAddress(uint32_t address) {
    constexpr uint32_t stockConfig = 0x6fd52c;
    if (address >= stockConfig && address < stockConfig + 16 * configStride)
        return configRows + (address - stockConfig);
    return address;
}

// 4781b0 also handles replay images. Its live input points at the legacy
// aggregate header, whose inline car records have been moved separately.
inline constexpr uint32_t liveRaceRecordAddress(uint32_t image, uint32_t address) {
    constexpr uint32_t liveImage = 0x6fbb40;
    constexpr uint32_t stockConfig = liveImage + 0x19ec;
    if (image == liveImage && address >= stockConfig && address < stockConfig + capacity * configStride)
        return configRows + (address - stockConfig);
    return address;
}

inline void applyPursuitPopulation(win32::WinApplication* app, const x86::CPU& cpu) {
    if (!ipx16b::dedicatedLobbyCapacity(app) || app->getMemory<uint32_t>(0x6fd3b0) != 4 ||
        app->getMemory<uint32_t>(0x6fd3b8) != 3)
        return;

    const auto get = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const auto roster = ipx17a::raceRoster(app, cpu);
    const unsigned runners = get(0x6fd518);
    const unsigned interceptors = get(0x6fd51c);
    const auto traffic = configuredTrafficPool.load(std::memory_order_relaxed);
    const auto plan = netipx1::hot_pursuit::population(runners, interceptors, traffic);
    const auto humans = get(uint32_t(cpu.ebp) - 4);
    if (!plan || !roster.players || humans != roster.players || runners + interceptors != humans ||
        get(0x6fd4ac) != 0 || (traffic && get(0x6fd4e8) != 0) ||
        !win32::MemMap::containsRange(arenaBase, arenaSize)) {
        std::fputs("[pursuit-capacity] invalid population, traffic option or arena at 474b15\n", stderr);
        std::abort();
    }

    // EA has classified every human row. Its original append loops create
    // AI runners, police, and traffic using independent counters.
    app->getMemory<uint32_t>(0x6fd520) = plan->aiRunners;
    app->getMemory<uint32_t>(0x6fd524) = plan->aiPolice;
    app->getMemory<uint32_t>(0x6fd528) = traffic;
    std::printf("[pursuit-population] machine=%u runners=%u interceptors=%u aiRunners=%u aiPolice=%u total=%u traffic=%u\n",
                unsigned(app->getMemory<uint16_t>(0x7a2278)), runners, interceptors,
                plan->aiRunners, plan->aiPolice, plan->vehicles() + traffic, traffic);
}

inline bool pursuitTargetHasRoom(win32::WinApplication* app, uint32_t target) {
    if (!ipx16b::dedicatedLobbyCapacity(app) || app->getMemory<uint32_t>(0x6fd3b8) != 3)
        return true;
    if (!win32::MemMap::containsRange(target, 0x62c))
        return false;
    const uint32_t pursuit = app->getMemory<uint32_t>(target + 0x628);
    return pursuit != 0 && win32::MemMap::containsRange(pursuit, 0x60) &&
        netipx1::hot_pursuit::canAssignPolice(app->getMemory<uint32_t>(pursuit + 0x2c));
}

inline void applyTrafficConstructorLimit(win32::WinApplication* app, x86::CPU& cpu) {
    const auto get = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const auto humans = get(0x6fd518);
#ifdef SERVER_IPX17A_ROLE_PROBE
    const bool component = storageConstructorProbe;
    if (!component && !storageLive) return;
#else
    constexpr bool component = false;
#endif
    const auto lobbyCapacity = ipx16b::lobbyCapacity(app);
    if (!component && (get(0x6fd3b0) != 4 ||
        (lobbyCapacity != ipx16b::legacyMachines && lobbyCapacity != ipx16b::dedicatedMachines)))
        return;

    // EA clears the count before branching around traffic construction for Off.
    const auto next = get(uint32_t(cpu.ebp) - 4);
    const auto rivals = get(0x6fd520);
    const auto number = get(netipx1::lobby_options::opponentCountOption);
    const auto trafficPool = configuredTrafficPool.load(std::memory_order_relaxed);
    const auto plan = netipx1::lobby_options::normalRacePlan(humans, number, trafficPool);
    const bool stage = component ? humans == 2 :
        humans != 0 && ipx17a::raceRoster(app, cpu).players == humans;
    const bool rivalCountMatches = component || lobbyCapacity != ipx16b::dedicatedMachines
        ? rivals == 0 : plan.canStart && rivals == plan.rivals;
    if (!stage || !rivalCountMatches || next != humans + rivals || uint32_t(cpu.ebx) != rivals || cpu.edi ||
        get(0x6fd524) || get(0x6fd4ac) || get(0x6fd3b8) || get(0x6fd4e8)) {
        std::fprintf(stderr, "[traffic-layout-overflow] pc=473e2e humans=%u rivals=%u number=%u next=%u traffic=%u\n",
                     humans, rivals, number, next, trafficPool);
        std::abort();
    }

    if (!supportedTrafficPool(trafficPool) || !trafficPool || humans > ipx16b::playerCapacity ||
        !fitsVehiclePool(next, trafficPool) || !win32::MemMap::containsRange(arenaBase, arenaSize)) {
        std::fprintf(stderr, "[traffic-layout-overflow] pc=473e2e humans=%u traffic=%u capacity=%u\n",
                     humans, trafficPool, capacity);
        std::abort();
    }
    std::printf("[traffic-constructor] stock=%d independent=%u humans=%u rivals=%u total=%u machine=%u\n",
                int32_t(cpu.edx), trafficPool, humans, rivals, next + trafficPool,
                unsigned(app->getMemory<uint16_t>(0x7a2278)));
    cpu.edx = trafficPool;
}

inline void observeTrafficWorld(win32::WinApplication* app, const x86::CPU& cpu) {
    const auto get = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    if (!get(0x7d3680) || !ipx16b::dedicatedLobbyCapacity(app) ||
        !app->executionContextHeld(cpu) || get(0x6fd4ac) || get(0x6fd3b8) ||
        get(0x6fd4e8))
        return;
    const auto tick = get(0x7d3684);
    if (tick % 128) return;
    const auto roster = ipx17a::raceRoster(app, cpu);
    if (!roster.players || get(0x6fd514) != roster.players) return;
    const auto registered = get(0x5efd8c);
    const auto parked = get(0x56ebc0);
    const auto active = registered <= capacity && parked <= registered ? int(registered - parked) : -1;
    std::printf("[traffic-native-tick] tick=%u machine=%u option=%u limit=%u cars=%u registered=%u parked=%u active=%d at=%.3f\n",
                tick, unsigned(app->getMemory<uint16_t>(0x7a2278)), get(0x6fd4e8), get(0x56ef80),
                get(0x6fd510), registered, parked, active, emscripten_get_now());
}

inline void inspectTrafficStorage(win32::WinApplication* app, x86::CPU&) {
    const auto get = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const auto total = get(0x6fd510);
    const auto registered = get(0x5efd9c);
    const auto trafficCount = get(0x5efd8c);
    const auto bad = [] {
        std::fputs("[traffic-layout-overflow] inconsistent native car registration\n", stderr);
        std::abort();
    };
    if (!total || total != registered || total > capacity || trafficCount > total) bad();

    unsigned trafficIndex = 0;
    for (unsigned row = 0; row < total; ++row) {
        const auto car = get(allCars + row * 4);
        const auto config = configRows + configStride * row;
        if (car != carObjects + carStride * row || get(car + 0x220) != config ||
            get(classified + row * 4) != car || get(previousClassification + row * 4) != car ||
            get(car + 0x1f0) != row) bad();

        const bool configuredTraffic = (get(config + 0x18) & 4) != 0;
        const bool registeredTraffic = (get(car + 0x200) & 0x10) != 0;
        if (configuredTraffic != registeredTraffic) bad();
        if (registeredTraffic && (trafficIndex >= trafficCount || get(traffic + 4 * trafficIndex++) != car)) bad();
    }
    if (trafficIndex != trafficCount) bad();
    std::printf("[traffic-storage-native] cars=%u traffic=%u capacity=%u config=%x primary=%x\n",
                registered, trafficCount, capacity, configRows, allCars);
}
}
