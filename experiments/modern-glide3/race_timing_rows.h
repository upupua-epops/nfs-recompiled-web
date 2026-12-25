#pragma once

#include <algorithm>

namespace race_timing {
constexpr unsigned rowLimit = 8;

// The leader occupies row zero. The other seven rows form a window centered
// on the local racer as far as the two ends of the standings allow.
struct Rows {
    unsigned count = 0;
    unsigned start = 1;

    constexpr unsigned visible(unsigned nativeCount) const {
        return count ? rowLimit : nativeCount;
    }

    constexpr unsigned next(unsigned nativeRow) const {
        if (!count || !nativeRow) return nativeRow;
        const auto row = std::max(nativeRow, start);
        return row < start + rowLimit - 1 ? row : count;
    }
};

constexpr Rows select(unsigned count, unsigned localRow) {
    if (count <= rowLimit) return {};
    const unsigned preferred = localRow < count && localRow > 3 ? localRow - 3 : 1;
    return {count, std::min(preferred, count - (rowLimit - 1))};
}
}
