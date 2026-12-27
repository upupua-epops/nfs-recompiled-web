#pragma once

// Private frontend IDs carried by EA's 16-bit text lists. Keep the existing
// native language IDs and each port resolver's complete reserved range disjoint.
namespace frontend_text_ids {

inline constexpr unsigned musicBase = 0x6000;
inline constexpr unsigned musicStride = 2048;
inline constexpr unsigned musicGroups = 2;
inline constexpr unsigned carBase = 0x7000;
inline constexpr unsigned carCapacity = 96;
inline constexpr unsigned garageBase = 0x7e00;
inline constexpr unsigned garageFixedLabels = 4;
inline constexpr unsigned garageCarCapacity = 80;
inline constexpr unsigned controlsBase = 0x7f20;
inline constexpr unsigned controlsCapacity = 32;
inline constexpr unsigned customEventBase = 0x7e60;
inline constexpr unsigned customEventTrackCapacity = 64;
inline constexpr unsigned customEventFixedLabels = 26;

static_assert(musicBase + musicGroups * musicStride <= carBase);
static_assert(carBase + carCapacity <= garageBase);
static_assert(garageBase + garageFixedLabels + garageCarCapacity <= customEventBase);
static_assert(customEventBase + customEventFixedLabels + customEventTrackCapacity <= controlsBase);
static_assert(controlsBase + controlsCapacity <= 0x8000);

} // namespace frontend_text_ids
