#pragma once

#include <cstdint>

namespace ipx17d {
inline constexpr unsigned capacity = 24;
inline constexpr unsigned configStride = 108;
inline constexpr unsigned carStride = 0x9ac;
inline constexpr unsigned workspaceStride = 0x4ac;

// Only a separate HOST component build maps and redirects to this arena.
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
inline constexpr uint32_t arenaEnd = collisionCandidates + tableBytes;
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
