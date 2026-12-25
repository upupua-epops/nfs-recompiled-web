#include "../experiments/modern-glide3/race_timing_rows.h"

#include <array>
#include <cassert>
#include <iostream>
#include <vector>

int main() {
    for (unsigned count = 0; count <= 16; ++count) {
        for (unsigned local = 0; local <= count; ++local) {
            const auto rows = race_timing::select(count, local);
            std::vector<unsigned> drawn;
            for (unsigned row = rows.next(0); row < count; row = rows.next(row + 1)) {
                drawn.push_back(row);
                assert(drawn.size() <= count);
            }

            std::vector<unsigned> expected;
            if (count <= 8 || local == count) {
                for (unsigned row = 0; row < std::min(count, 8u); ++row) expected.push_back(row);
            } else {
                std::array<bool, 16> include{};
                include[0] = true;
                if (local) include[local] = true;
                unsigned selected = local ? 2 : 1;
                for (unsigned distance = 1; selected < 8; ++distance) {
                    if (local >= distance && !include[local - distance]) {
                        include[local - distance] = true;
                        ++selected;
                    }
                    if (selected < 8 && local + distance < count && !include[local + distance]) {
                        include[local + distance] = true;
                        ++selected;
                    }
                }
                for (unsigned row = 0; row < count; ++row) {
                    if (include[row]) expected.push_back(row);
                }
            }
            assert(drawn == expected);
            assert(rows.visible(count) == expected.size());
        }
    }
    std::cout << "PASS — every local rank and missing-local fallback, N=0–16\n";
}
