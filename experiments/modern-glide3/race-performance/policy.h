#pragma once

#include <array>
#include <cmath>

namespace conversion_lod {

struct Ladder {
    std::array<float, 3> depth;
    std::array<float, 3> pixels;
};

constexpr Ladder mainView{{42.f, 79.f, 160.f}, {120.f, 65.f, 22.f}};
constexpr Ladder mirrorView{{23.f, 38.f, 91.f}, {150.f, 86.f, 27.f}};

inline int distanceLod(Ladder ladder, float depth, float extent, int previous) {
    if (!std::isfinite(depth) || !std::isfinite(extent) || extent <= 0) return 0;
    int detail = 0;
    for (int level = 1; level <= 3; ++level) {
        const bool held = previous >= level;
        if (depth >= ladder.depth[level-1] * (held ? .90f : 1.f)
                && extent < ladder.pixels[level-1] * (held ? 1.12f : 1.f))
            detail = level;
    }
    return detail;
}

}
