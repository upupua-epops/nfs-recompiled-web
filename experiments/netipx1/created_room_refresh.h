#pragma once

#include <cstdint>

namespace netipx1 {

// Accessed with the IPX mutex. Searches and menu transitions run on the
// native frontend thread. The transport only announces or assigns a HOST.
class CreatedRoomRefresh {
public:
    uint32_t begin() {
        if (generation) return 0;
        if (!++sequence) ++sequence;
        generation = sequence;
        return generation;
    }

    bool assign(uint32_t attempt, uint64_t node) {
        if (!attempt || attempt != generation || host || !node) return false;
        host = node;
        return true;
    }

    bool matches(uint32_t attempt, uint64_t node) const {
        return attempt && generation == attempt && host && host == node;
    }

    bool announce(uint64_t node) {
        if (!host || node != host || announcementSeen) return false;
        announcementSeen = pending = true;
        return true;
    }

    uint64_t target() const { return pending ? host : 0; }

    // An already scheduled native search can satisfy the same request.
    uint64_t startSearch() {
        const auto node = target();
        pending = false;
        return node;
    }

    bool cancel(uint32_t attempt = 0) {
        if (!generation || (attempt && attempt != generation)) return false;
        generation = 0;
        host = 0;
        pending = announcementSeen = false;
        return true;
    }

private:
    uint32_t sequence = 0, generation = 0;
    uint64_t host = 0;
    bool pending = false, announcementSeen = false;
};

// EA SAP response. Check the advertised node and game port as well as the
// envelope source and ports before waking the creator's menu.
inline uint64_t createdRoomAdvertisement(const uint8_t* packet, unsigned size) {
    constexpr unsigned header = 11;
    if (size != header + 66 || packet[6] != 4 || packet[7] != 0x52) return 0;
    const bool directed = packet[8] == 0x40 && packet[9] == 0 && packet[10] == 0;
    const bool broadcast = packet[8] == 4 && packet[9] == 0x52 && packet[10] == 1;
    if (!directed && !broadcast) return 0;
    const auto* sap = packet + header;
    if (sap[0] != 0 || sap[1] != 2 || sap[2] != 8 || sap[3] != 0xbe ||
        sap[62] != 0x40 || sap[63] != 0)
        return 0;
    constexpr char prefix[] = "EAGAME.";
    for (unsigned byte = 0; byte < sizeof(prefix) - 1; ++byte)
        if (sap[4 + byte] != prefix[byte]) return 0;
    uint64_t node = 0;
    for (unsigned byte = 0; byte < 6; ++byte) {
        if (packet[byte] != sap[56 + byte]) return 0;
        node |= uint64_t(packet[byte]) << (8 * byte);
    }
    return node;
}

}
