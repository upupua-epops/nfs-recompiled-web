#pragma once

#include <array>
#include <atomic>

namespace custom_event {

// Upper byte is the EA engine profile and lower byte the staged addon row.
// Publish the pair together before the native world loader opens any files.
inline std::atomic<int> activeTrackProjection{-1};
inline std::atomic<int> roomTrackProjection{-1};
inline std::atomic<int> roomSelectedTrack{-1};
inline std::atomic<bool> roomSeriesActive{false};
// UI-only projection of the server-published plan: mode, round count, index,
// first circuit. EA's native race mode and protocol remain untouched.
inline std::atomic<unsigned> roomPlanPresentation{0};
inline std::atomic<bool> isolatedResults{false};
inline std::atomic<bool> isolatedRoomResults{false};
inline std::array<std::atomic<unsigned>, 55> stagedArtwork{};
inline constexpr unsigned selectionArt = 1, loadingArt = 2;

} // namespace custom_event
