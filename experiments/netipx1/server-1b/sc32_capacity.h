#pragma once

#include <cstdint>
#include "ipx17d_traffic_layout.h"

namespace ipx17d::sc32 {

constexpr uint32_t originalCapacity = 144;

constexpr uint32_t required(uint32_t vehicles, bool extraModeCallback)
{
    // Six unconditional vehicle callbacks and at most one additional
    // callback selected by the vehicle flags.
    return 7 * vehicles + 1 + uint32_t(extraModeCallback);
}

constexpr uint32_t capacityFor(uint32_t vehicles, bool extraModeCallback)
{
    const uint32_t demand = required(vehicles, extraModeCallback);
    return demand > originalCapacity ? demand : originalCapacity;
}

constexpr bool canInsert(uint32_t capacity, uint32_t count)
{
    return capacity >= originalCapacity &&
           capacity <= capacityFor(ipx17d::capacity, true) && count < capacity;
}

} // namespace ipx17d::sc32

namespace ipx17d::sc64 {

constexpr uint32_t required(uint32_t vehicles)
{
    // 42c910, up to two conditional adds at 42c89d/42c93c,
    // plus the two fixed callbacks at 4bc927/4bc93d.
    return 3 * vehicles + 2;
}

constexpr uint32_t capacityFor(uint32_t vehicles)
{
    const uint32_t demand = required(vehicles);
    return demand > sc32::originalCapacity ? demand : sc32::originalCapacity;
}

constexpr bool canInsert(uint32_t capacity, uint32_t count)
{
    return capacity >= sc32::originalCapacity &&
           capacity <= capacityFor(ipx17d::capacity) && count < capacity;
}

} // namespace ipx17d::sc64
