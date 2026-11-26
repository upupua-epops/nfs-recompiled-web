#pragma once

#include "ipx17d_traffic_layout.h"

namespace ipx17d {

inline constexpr uint32_t legacyReplayBase = 0x7c3f48;
static_assert(legacyReplayBase + replayIntervals * replayLegacyRows * sizeof(uint32_t) ==
              0x7a3e50 + 0x296f8);

inline constexpr uint32_t replayHistoryAddress(uint32_t interval, uint32_t row) {
    if (interval >= replayIntervals || row >= capacity) return 0;
    if (row < replayLegacyRows)
        return legacyReplayBase + (interval * replayLegacyRows + row) * sizeof(uint32_t);
    return replayExtraHistory + (interval * replayExtraRows + row - replayLegacyRows) * sizeof(uint32_t);
}

template<class Application>
void resetReplayExtension(Application* app, uint32_t firstIntervalValue) {
    for (uint32_t i = 0; i < replayIntervals * replayExtraRows; ++i)
        app->template getMemory<uint32_t>(replayExtraHistory + i * sizeof(uint32_t)) =
            i < replayExtraRows ? firstIntervalValue : 0;
    app->template getMemory<uint32_t>(replayHasWideHistory) = 0;
}

template<class Application>
bool replayNeedsWideRows(Application* app) {
    return app->template getMemory<uint32_t>(0x6fd510) > replayLegacyRows ||
           app->template getMemory<uint32_t>(replayHasWideHistory) != 0;
}

} // namespace ipx17d
