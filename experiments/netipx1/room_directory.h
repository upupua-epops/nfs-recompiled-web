#pragma once

#include <array>
#include <cstdint>

namespace netipx1 {

// Control-plane entries. The service verifies the display name and node
// against the authenticated HOST's original description.
struct DirectoryRoom {
    std::array<uint8_t, 16> id;
    std::array<uint8_t, 6> node;
    std::array<char, 12> name;
    std::array<uint8_t, 4> attributes;
    uint8_t humans = 0, capacity = 0;
};
static_assert(sizeof(DirectoryRoom) == 40);

struct DirectorySnapshot {
    unsigned count = 0;
    bool failed = false;
    std::array<DirectoryRoom, 2> rooms{};
};

inline std::array<uint8_t, 64> directoryGuestRow(const DirectoryRoom& room) {
    std::array<uint8_t, 64> row{};
    for (unsigned i = 0; i < room.name.size(); ++i) row[i] = room.name[i];
    // 49f427 stores the four native attributes as DWORDs. The
    // zero-network IPX address at +2c is copied by 43fdfb.
    for (unsigned i = 0; i < room.attributes.size(); ++i) row[0x1c + 4*i] = room.attributes[i];
    for (unsigned i = 0; i < room.node.size(); ++i) row[0x30+i] = room.node[i];
    row[0x36] = 0x40;
    return row;
}

}
