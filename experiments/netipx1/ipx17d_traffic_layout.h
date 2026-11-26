#pragma once

#include <cstdint>

namespace ipx17d {
inline constexpr unsigned capacity = 76;
inline constexpr unsigned policeRegisterCapacity = 20;
inline constexpr unsigned policeAssignmentStride = 8;
inline constexpr unsigned policeRoadblockStride = 0x50;
inline constexpr unsigned hometownOriginalLimit = 8;
inline constexpr unsigned hometownMediumLimit = 16;
inline constexpr unsigned hometownHighLimit = 24;
inline constexpr unsigned hometownRushHourLimit = 40;

inline constexpr bool supportedTrafficPool(unsigned trafficCount) {
    return trafficCount == 0 || trafficCount == hometownOriginalLimit ||
           trafficCount == hometownMediumLimit || trafficCount == hometownHighLimit ||
           trafficCount == hometownRushHourLimit;
}

inline constexpr bool fitsVehiclePool(unsigned humans, unsigned trafficCount) {
    return trafficCount <= capacity && humans <= capacity - trafficCount;
}
inline constexpr unsigned configStride = 108;
inline constexpr unsigned carStride = 0x9ac;
inline constexpr unsigned workspaceStride = 0x4ac;

// The isolated HOST and browser profile map the same arena.
inline constexpr uint32_t arenaBase = 0x00ad0000;
inline constexpr uint32_t configRows = arenaBase;
inline constexpr uint32_t carObjects = configRows + capacity * configStride;
inline constexpr uint32_t carWorkspace = carObjects + capacity * carStride;
inline constexpr uint32_t firstCarTable = carWorkspace + capacity * workspaceStride;
inline constexpr uint32_t tableBytes = capacity * sizeof(uint32_t);
inline constexpr uint32_t allCars = firstCarTable;
inline constexpr uint32_t sharedActors = allCars + tableBytes;
inline constexpr uint32_t traffic = sharedActors + tableBytes;
inline constexpr uint32_t classified = traffic + tableBytes;
inline constexpr uint32_t previousClassification = classified + tableBytes;
inline constexpr uint32_t teardown = previousClassification + tableBytes;
inline constexpr uint32_t collisionCandidates = teardown + tableBytes;
// Pending native events are indexed by the registered vehicle row.
inline constexpr uint32_t pendingVehicleEvents = collisionCandidates + tableBytes;
// Keep rows 0–15 in the native replay image, and all additional rows in RAM.
inline constexpr uint32_t replayLegacyRows = 16;
inline constexpr uint32_t replayIntervals = 600;
inline constexpr uint32_t replayExtraRows = capacity - replayLegacyRows;
inline constexpr uint32_t replayExtraHistory = pendingVehicleEvents + tableBytes;
inline constexpr uint32_t replayExtraHistoryBytes = replayIntervals * replayExtraRows * sizeof(uint32_t);
inline constexpr uint32_t replayHasWideHistory = replayExtraHistory + replayExtraHistoryBytes;
// EA's five behavior words are indexed by vehicle row, including traffic.
inline constexpr uint32_t vehicleBehaviorStride = 5 * sizeof(uint32_t);
inline constexpr uint32_t vehicleBehavior = replayHasWideHistory + sizeof(uint32_t);
inline constexpr uint32_t policeCars = vehicleBehavior + capacity * vehicleBehaviorStride;
inline constexpr uint32_t policeAssignments = policeCars + policeRegisterCapacity * sizeof(uint32_t);
inline constexpr uint32_t policeRoadblocks = policeAssignments + policeRegisterCapacity * policeAssignmentStride;
inline constexpr uint32_t arenaEnd = policeRoadblocks + policeRegisterCapacity * policeRoadblockStride;
inline constexpr uint32_t arenaSize = (arenaEnd - arenaBase + 0xfff) & ~uint32_t{0xfff};

static_assert(configRows % 4 == 0 && carObjects % 4 == 0 && carWorkspace % 4 == 0);
static_assert(allCars % 4 == 0 && arenaEnd <= arenaBase + arenaSize);
static_assert(arenaBase >= 0x00ac0000 + 0x6000 && arenaBase + arenaSize <= 0x01000000);
}

#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
namespace ipx17d {
inline constexpr uint32_t liveConfig = configRows;
inline constexpr uint32_t liveAllCars = allCars;
inline constexpr uint32_t liveTraffic = traffic;
}
#else
namespace ipx17d {
inline constexpr uint32_t liveConfig = 0x6fd52c;
inline constexpr uint32_t liveAllCars = 0x5efac8;
inline constexpr uint32_t liveTraffic = 0x5efb48;
}
#endif
