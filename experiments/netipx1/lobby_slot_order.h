#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace netipx1 {
// A provider node is a connection identity. Native machine numbers can change
// when EA republishes its peer table; player rows are a third, independent index.
using LobbyNode = std::array<uint8_t, 6>;
struct LobbyConnection {
    LobbyNode node{};
    uint16_t machine = 0;
};

template <size_t Capacity> class LobbySlotOrder {
public:
    bool update(const std::array<LobbyConnection, Capacity>& live, size_t count) {
        if (count > Capacity) return false;
        unsigned machines = 0;
        for (size_t i = 0; i < count; ++i) {
            if (live[i].node == LobbyNode{} || !live[i].machine || live[i].machine > count ||
                (machines & (1u << live[i].machine))) return false;
            machines |= 1u << live[i].machine;
            for (size_t j = 0; j < i; ++j)
                if (live[j].node == live[i].node) return false;
        }
        std::array<LobbyConnection, Capacity> next{};
        size_t written = 0;
        // Compact survivors in their previous player order. Reusing a vacant
        // native peer record must not put a new arrival ahead of the survivors.
        for (size_t row = 0; row < size_; ++row)
            for (size_t i = 0; i < count; ++i)
                if (rows_[row].node == live[i].node) next[written++] = live[i];
        for (size_t i = 0; i < count; ++i) {
            bool retained = false;
            for (size_t row = 0; row < written; ++row)
                retained |= next[row].node == live[i].node;
            if (!retained) next[written++] = live[i];
        }
        rows_ = next;
        size_ = written;
        return true;
    }
    void clear() { rows_ = {}; size_ = 0; }
    size_t size() const { return size_; }
    const LobbyConnection& operator[](size_t row) const { return rows_[row]; }
private:
    size_t size_ = 0;
    std::array<LobbyConnection, Capacity> rows_{};
};
}
