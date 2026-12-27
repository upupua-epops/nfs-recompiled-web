#pragma once
#include <lib/diagnostic_logging.h>

#include <lib/winapp.h>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include "ipx16b_layout.h"
#include "ipx17a_race_roster.h"
#include "lobby_slot_order.h"

void observeDedicatedVoiceRetirement(win32::WinApplication*, const x86::CPU&);

namespace ipx17a {
inline bool requireSlotFreeGate = false;
inline bool slotlessCreate = false;
inline bool observeFirstJoin = false;
inline bool dedicatedLobby = false;
inline bool lobbyEmptyGrace = false;
inline bool testStartBoundary = false;
inline bool testLoadWorld = false;
inline bool testNoLocalView = false;
inline bool testRacePrefix = false;
inline bool testRaceSync = false;
inline bool testCreditBoundary = false;
inline bool testCommandClock = false;
inline bool testCommandReceive = false;
inline bool testActiveRace = false;
inline thread_local const x86::CPU* startCpu = nullptr;
inline thread_local const x86::CPU* viewCpu = nullptr;
inline thread_local const x86::CPU* speechCpu = nullptr;

inline constexpr uint32_t machineCountAddress = 0x7a2276;
inline constexpr uint32_t localMachineAddress = 0x7a2278;
inline uint32_t slotMapAddress(win32::WinApplication* app) {
#ifdef NFS_NETIPX17B
    return ipx16b::liveSlotMap(app);
#else
    (void)app;
    return ipx16b::legacyRosterMap;
#endif
}
inline constexpr uint16_t emptySlot = 0xffff;
inline constexpr unsigned legacySlots = 8;
inline constexpr double reconnectGraceMs = 20000;

// Native 49eb30 can revisit an already closed lobby row while its provider
// attachment is still nonzero. Track completion by row and native setup.
struct LobbyPeerLifetime {
    unsigned generation = 0;
    bool released = false;
    bool duplicateReported = false;
};
inline std::array<LobbyPeerLifetime, ipx16b::remoteCapacity> lobbyPeers{};
inline netipx1::LobbySlotOrder<ipx16b::playerCapacity> lobbySlotOrder;
inline bool lobbyMigrationActive = false;
struct LobbyMigrationScope {
    LobbyMigrationScope() {
        if (lobbyMigrationActive) std::abort();
        lobbyMigrationActive = true;
    }
    ~LobbyMigrationScope() { lobbyMigrationActive = false; }
    LobbyMigrationScope(const LobbyMigrationScope&) = delete;
    LobbyMigrationScope& operator=(const LobbyMigrationScope&) = delete;
};

inline bool livePeerRecord(win32::WinApplication* app, uint32_t record) {
    return record >= ipx16b::peerRecords &&
        (record - ipx16b::peerRecords) % ipx16b::peerRecordSize == 0 &&
        (record - ipx16b::peerRecords) / ipx16b::peerRecordSize < ipx16b::remoteCapacity &&
        win32::MemMap::containsRange(record, ipx16b::peerRecordSize) &&
        app->getMemory<uint32_t>(record + 36) != 0;
}

inline std::optional<unsigned> dedicatedLobbyPeerRow(win32::WinApplication* app, const x86::CPU& cpu,
                                                     uint32_t record) {
    if (!lobbyEmptyGrace || !app->executionContextHeld(cpu) || !ipx16b::dedicatedLobbyCapacity(app) ||
        app->getMemory<uint32_t>(0x6fd3b0) != 4 || app->getMemory<uint32_t>(0x7a22e0) != 3 ||
        app->getMemory<uint16_t>(0x7a22da) != 1)
        return std::nullopt;
    if (record < ipx16b::peerRecords ||
        (record - ipx16b::peerRecords) % ipx16b::peerRecordSize ||
        (record - ipx16b::peerRecords) / ipx16b::peerRecordSize >= ipx16b::remoteCapacity ||
        !win32::MemMap::containsRange(record, ipx16b::peerRecordSize))
        return std::nullopt;
    return (record - ipx16b::peerRecords) / ipx16b::peerRecordSize;
}

// A retired native receive queue can precede the provider attachment being
// cleared. At 51d827 EA otherwise enters its queue mutex through a null pool.
// Use EA's own unavailable-record return at 51d820 in this dedicated lobby.
inline bool unavailableLobbyPeerQueue(win32::WinApplication* app, const x86::CPU& cpu) {
    if (cpu.terminate || app->getMemory<uint16_t>(localMachineAddress) != 0) return false;
    const auto row = dedicatedLobbyPeerRow(app, cpu, cpu.eax);
    if (!row || app->getMemory<uint32_t>(cpu.eax + 0x10) != 0) return false;
    static unsigned reports = 0;
    if (reports++ < 12)
        NFS_DIAGNOSTIC(std::printf("[ipx17a-lobby-peer-queue-unavailable] row=%u machines=%u\n",
            *row, unsigned(app->getMemory<uint16_t>(machineCountAddress))));
    return true;
}

// At 49eb7f EA has copied the pending provider address to [ebp-19]. A
// delayed Join reply can outlive the guest's Join timeout; a subsequent Join
// from the same node must not allocate a second native peer record. Follow
// EA's existing completed-search path, leaving the original record to its
// normal disconnect/rejoin lifecycle.
inline bool duplicatePendingLobbyNode(win32::WinApplication* app, const x86::CPU& cpu) {
    if (cpu.terminate || !lobbyEmptyGrace || !app->executionContextHeld(cpu) ||
        !ipx16b::dedicatedLobbyCapacity(app) ||
        app->getMemory<uint16_t>(localMachineAddress) != 0 ||
        app->getMemory<uint32_t>(0x6fd3b0) != 4 ||
        app->getMemory<uint32_t>(0x7a22e0) != 3 ||
        app->getMemory<uint16_t>(0x7a22da) != 1 ||
        cpu.ebp < 0x19 ||
        !win32::MemMap::containsRange(cpu.ebp - 0x19, 20) ||
        !win32::MemMap::containsRange(ipx16b::peerRecords,
            ipx16b::remoteCapacity * ipx16b::peerRecordSize))
        return false;
    const uint32_t pendingNode = cpu.ebp - 0x19 + 4;
    for (unsigned row = 0; row < ipx16b::remoteCapacity; ++row) {
        const uint32_t record = ipx16b::peerRecords + row * ipx16b::peerRecordSize;
        if (!app->getMemory<uint32_t>(record + 36) ||
            !app->getMemory<uint32_t>(record + 0x10)) continue;
        bool same = true;
        for (unsigned byte = 0; byte < 6; ++byte)
            same &= app->getMemory<uint8_t>(record + 0x38 + byte) ==
                app->getMemory<uint8_t>(pendingNode + byte);
        if (!same) continue;
        static unsigned reports = 0;
        if (reports++ < 12)
            NFS_DIAGNOSTIC(std::printf("[ipx17a-duplicate-pending-join] row=%u\n", row));
        return true;
    }
    return false;
}

// 49ec16 already decrements EA's connection count when provider setup fails.
// The provider has no receive queue to retire, but leaves INVALID_SOCKET in
// the peer marker. Clear only that failed marker so a later Join can reuse the
// row and the roster cannot mistake it for a live connection.
inline void retireFailedLobbyPeerSetup(win32::WinApplication* app, const x86::CPU& cpu) {
    if (cpu.terminate || app->getMemory<uint16_t>(localMachineAddress) != 0) return;
    const auto row = dedicatedLobbyPeerRow(app, cpu, cpu.esi);
    if (!row || app->getMemory<uint32_t>(cpu.esi + 0x24) != 0xffffffff ||
        app->getMemory<uint32_t>(cpu.esi + 0x10) != 0) return;
    app->getMemory<uint32_t>(cpu.esi + 0x24) = 0;
    NFS_DIAGNOSTIC(std::printf("[ipx17a-failed-peer-setup-retired] row=%u marker=ffffffff connections=%u\n",
        *row, unsigned(app->getMemory<uint32_t>(0x7a01e0))));
}

inline void beginLobbyPeerSetup(win32::WinApplication* app, const x86::CPU& cpu) {
    const auto row = dedicatedLobbyPeerRow(app, cpu, cpu.ebx);
    if (!row) return;
    lobbyPeers[*row] = {lobbyPeers[*row].generation + 1};
}

inline bool lobbyPeerReleaseAlreadyCompleted(win32::WinApplication* app, const x86::CPU& cpu) {
    const auto row = dedicatedLobbyPeerRow(app, cpu, cpu.eax);
    if (!row || !lobbyPeers[*row].released) return false;
    auto& peer = lobbyPeers[*row];
    if (!peer.duplicateReported) {
        NFS_DIAGNOSTIC(std::printf("[voice-room-lobby-release-duplicate] row=%u connections=%u\n", *row,
                    uint32_t(app->getMemory<uint32_t>(0x7a01e0))));
        peer.duplicateReported = true;
    }
    return true;
}

inline void completeLobbyPeerRelease(win32::WinApplication* app, const x86::CPU& cpu,
                                     std::optional<unsigned> row, unsigned generation, uint32_t before) {
    if (!row || !before) return;
    const uint32_t record = ipx16b::peerRecords + *row * ipx16b::peerRecordSize;
    if (dedicatedLobbyPeerRow(app, cpu, record) == row && lobbyPeers[*row].generation == generation &&
        app->getMemory<uint32_t>(record + 36) == 0 &&
        app->getMemory<uint32_t>(0x7a01e0) == before - 1)
        lobbyPeers[*row].released = true;
}

inline void observeLobbyRelease(win32::WinApplication* app, const x86::CPU& cpu, unsigned site) {
    static unsigned remaining = 20;
    if (!lobbyEmptyGrace || !remaining || !app->executionContextHeld(cpu) ||
        app->getMemory<uint32_t>(0x6fd3b0) != 4)
        return;
    const uint32_t record = cpu.eax;
    if (record < ipx16b::peerRecords ||
        (record - ipx16b::peerRecords) % ipx16b::peerRecordSize ||
        (record - ipx16b::peerRecords) / ipx16b::peerRecordSize >= ipx16b::remoteCapacity ||
        !win32::MemMap::containsRange(record, ipx16b::peerRecordSize))
        return;
    --remaining;
    NFS_DIAGNOSTIC(std::printf("[voice-room-lobby-release] site=%06x row=%u connections=%u attached=%u live=%u\n",
                site, (record - ipx16b::peerRecords) / ipx16b::peerRecordSize,
                uint32_t(app->getMemory<uint32_t>(0x7a01e0)),
                uint32_t(app->getMemory<uint32_t>(record + 16)),
                uint32_t(app->getMemory<uint32_t>(record + 36))));
}

inline unsigned lobbyPlayerRows(win32::WinApplication* app) {
    return ipx16b::dedicatedLobbyCapacity(app) ? ipx16b::playerCapacity : legacySlots;
}

inline std::optional<unsigned> publishedLobbyPopulation(win32::WinApplication* app, const x86::CPU& cpu) {
    if (!app->executionContextHeld(cpu) || cpu.terminate ||
        app->getMemory<uint32_t>(0x55e71c) != 1 || app->getMemory<uint32_t>(0x6fd3b0) != 4 ||
        app->getMemory<uint32_t>(0x7a22e0) != 3 || app->getMemory<uint32_t>(0x7a22e4) != 1 ||
        app->getMemory<uint16_t>(0x7a22da) != 1 || app->getMemory<uint16_t>(0x7a22dc) != 0 ||
        app->getMemory<uint16_t>(localMachineAddress) != 0 || app->getMemory<uint8_t>(0x7a2214) != 1)
        return std::nullopt;

    const unsigned capacity = ipx16b::dedicatedLobbyCapacity(app) ? ipx16b::playerCapacity : legacySlots - 1;
    const unsigned machines = app->getMemory<uint16_t>(machineCountAddress);
    if (!machines || machines > capacity + 1 ||
        !win32::MemMap::containsRange(ipx16b::peerRecords, capacity * ipx16b::peerRecordSize))
        return std::nullopt;

    // A partial lobby publishes only the legacy slot fields. The serialized
    // ninth word is zero until the full dedicated roster is published.
#ifdef NFS_NETIPX17B
    const unsigned rows = lobbyPlayerRows(app);
#else
    const unsigned rows = machines == ipx16b::dedicatedMachines ? ipx16b::playerCapacity : legacySlots;
#endif
    unsigned assigned = 0;
    for (unsigned row = 0; row < rows; ++row) {
        const unsigned machine = app->getMemory<uint16_t>(slotMapAddress(app) + 2 * row);
        if (machine == emptySlot) continue;
        if (machine >= machines) return std::nullopt;
        const uint32_t record = app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * machine);
        if (!machine || machine >= machines || row >= capacity || (assigned & (1u << machine)) ||
            !livePeerRecord(app, record)) return std::nullopt;
        assigned |= 1u << machine;
    }
    unsigned active = 0;
    for (unsigned row = 0; row < capacity; ++row)
        active += app->getMemory<uint32_t>(ipx16b::peerRecords + row * ipx16b::peerRecordSize + 36) != 0;
    if (assigned != (1u << machines) - 2 || active != machines - 1 ||
        app->getMemory<uint32_t>(0x7a01e0) != active) return std::nullopt;
    return active;
}

// Called under the same VM lease as publishedLobbyPopulation. EA copies the
// provider address to peer+0x34 in 49efb0. 4f5880 packs network, node and port
// at offsets 0, 4 and 10. Log a scalar witness without retaining guest pointers.
inline void observePublishedLobbyAddresses(win32::WinApplication* app, unsigned population) {
    for (unsigned machine = 1; machine <= population; ++machine) {
        const uint32_t record = app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * machine);
        const auto byte = [app, record](uint32_t offset) {
            return unsigned(app->getMemory<uint8_t>(record + 0x34 + offset));
        };
        NFS_DIAGNOSTIC(std::printf("[ipx17a-lobby-address] machine=%u node=%02x%02x%02x%02x%02x%02x port=%04x\n",
                    machine, byte(4), byte(5), byte(6), byte(7), byte(8), byte(9),
                    (byte(10) << 8) | byte(11)));
    }
}

inline bool emptyRosterAtCreate(win32::WinApplication* app, const x86::CPU& cpu) {
    return slotlessCreate && app->getMemory<uint32_t>(0x7a22e0) == 3 &&
           app->getMemory<uint32_t>(0x7a22e4) == 1 &&
           app->getMemory<uint32_t>(uint32_t(cpu.ebp) - 8) == 1;
}

inline void clearInitialRosterNames(win32::WinApplication* app) {
    lobbySlotOrder.clear();
    std::memset(&app->getMemory<void>(ipx16b::rosterNames), 0, ipx16b::machines * ipx16b::nameSize);
#ifdef NFS_NETIPX17B
    std::memset(&app->getMemory<void>(ipx16b::slotMapStorage), 0xff, ipx16b::playerCapacity * 2);
#endif
}

// EA has assigned machine IDs from its live records but has not yet serialized
// the lobby. Keep its machine-indexed names and gates. Use each remote record's
// stable connection order for players, while machine zero is transport only.
inline void separateLobbySlots(win32::WinApplication* app) {
    const unsigned count = app->getMemory<uint16_t>(machineCountAddress);
    const bool wide = ipx16b::dedicatedLobbyCapacity(app);
    const unsigned rows = lobbyPlayerRows(app);
    const auto stop = [count](const char* reason) {
        std::fprintf(stderr, "[ipx17a-roster-stop] pc=4a684a machines=%u reason=%s\n", count, reason);
        std::abort();
    };
    if (app->getMemory<uint32_t>(0x7a22e0) != 3 || app->getMemory<uint32_t>(0x7a22e4) != 1 ||
        app->getMemory<uint16_t>(0x7a22da) != 1 || app->getMemory<uint16_t>(0x7a22dc) != 0 ||
        app->getMemory<uint16_t>(localMachineAddress) != 0 ||
        app->getMemory<uint8_t>(0x7a2214) != 1 ||
        count == 0 || count > (wide ? ipx16b::dedicatedMachines : legacySlots) ||
        app->getMemory<uint16_t>(slotMapAddress(app)) != 0)
        stop("outside the audited IPX HOST lobby");

    std::array<uint16_t, ipx16b::playerCapacity> playerSlots;
    playerSlots.fill(emptySlot);
    std::array<netipx1::LobbyConnection, ipx16b::playerCapacity> live{};
    const unsigned remoteRows = wide ? rows : rows - 1;
    for (unsigned machine = 1; machine < count; ++machine) {
        const auto record = uint32_t(app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * machine));
        if (record < ipx16b::peerRecords)
            stop("machine points outside the EA peer arena");
        const auto offset = record - ipx16b::peerRecords;
        const unsigned recordIndex = offset / ipx16b::peerRecordSize;
        if (offset % ipx16b::peerRecordSize || recordIndex >= remoteRows ||
            !win32::MemMap::containsRange(record, ipx16b::peerRecordSize) ||
            app->getMemory<uint32_t>(record + 36) == 0 ||
            playerSlots[recordIndex] != emptySlot || (!wide &&
            app->getMemory<uint16_t>(slotMapAddress(app) + 2 * (recordIndex + 1)) != machine))
            stop("machine does not match a unique native record index");
        playerSlots[recordIndex] = machine;
        live[machine - 1].machine = machine;
        for (unsigned byte = 0; byte < 6; ++byte)
            live[machine - 1].node[byte] = app->getMemory<uint8_t>(record + 0x38 + byte);
    }

    for (unsigned row = 0; row < remoteRows; ++row) {
        const auto record = ipx16b::peerRecords + row * ipx16b::peerRecordSize;
        if (bool(app->getMemory<uint32_t>(record + 36)) != (playerSlots[row] != emptySlot))
            stop("native machine count differs from live mapped peers");
    }

#ifdef NFS_NETIPX17B
    if (wide && lobbyMigrationActive) {
        const auto previous = lobbySlotOrder;
        if (!lobbySlotOrder.update(live, count - 1)) stop("invalid connection identities");
        playerSlots.fill(emptySlot);
        for (unsigned row = 0; row < rows; ++row) {
            const bool present = row < lobbySlotOrder.size();
            // A displaced profile is not evidence that its new occupant is
            // Ready. Each surviving client republishes its own native type 3.
            if (row >= previous.size() || !present ||
                previous[row].node != lobbySlotOrder[row].node)
                std::memset(&app->getMemory<void>(ipx16b::readyRows + row * ipx16b::readyRowSize),
                            0, ipx16b::readyRowSize);
            if (present) playerSlots[row] = lobbySlotOrder[row].machine;
        }
    }
#endif
    for (unsigned slot = 0; slot < rows; ++slot)
        app->getMemory<uint16_t>(slotMapAddress(app) + 2 * slot) = playerSlots[slot];
#ifdef NFS_NETIPX17B
    if (wide)
        std::memcpy(&app->getMemory<void>(ipx16b::legacyRosterMap), playerSlots.data(),
                    ipx16b::ninthRosterSlots * 2);
#endif
    std::memset(&app->getMemory<void>(ipx16b::rosterNames), 0, ipx16b::nameSize);
    NFS_DIAGNOSTIC(std::printf("[ipx17a-dedicated-roster] machines=%u players=%u localMachine=0 "
                "slot0Machine=%u slot1Machine=%u\n", count, count - 1,
                unsigned(playerSlots[0]), unsigned(playerSlots[1])));
    if (wide && count >= 10 && playerSlots[count - 2] == count - 1)
        NFS_DIAGNOSTIC(std::printf("[ipx17b-last-row] pc=4a684a machines=%u players=%u lastMachine=%u\n",
                    count, count - 1, unsigned(playerSlots[count - 2])));
}

inline bool lobbyPeersReady(win32::WinApplication* app) {
    const unsigned count = app->getMemory<uint16_t>(machineCountAddress);
    const bool wide = ipx16b::dedicatedLobbyCapacity(app);
    unsigned minMachines = 3;
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
    if (wide && app->getMemory<uint32_t>(0x6fd3b8) == 0) minMachines = 2;
#endif
    if (count < minMachines || count > (wide ? ipx16b::dedicatedMachines : legacySlots))
        return false;
    unsigned readyMachines = 0;
    for (unsigned slot = 0; slot < lobbyPlayerRows(app); ++slot) {
#ifdef NFS_NETIPX17B
        const auto machine = app->getMemory<uint16_t>(slotMapAddress(app) + 2 * slot);
#else
        const auto machine = slot == legacySlots && count != ipx16b::dedicatedMachines ? emptySlot :
            uint16_t(app->getMemory<uint16_t>(slotMapAddress(app) + 2 * slot));
#endif
        if (machine == emptySlot)
            continue;
        const auto record = ipx16b::readyRows + ipx16b::readyRowSize * slot;
        if (machine == 0 || machine >= count || (readyMachines & (1u << machine)) ||
            app->getMemory<uint8_t>(record) != 3 ||
            app->getMemory<uint32_t>(record + 4) != slot || app->getMemory<uint8_t>(record + 8) == 0)
            return false;
        const auto peer = app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * machine);
        if (!livePeerRecord(app, peer))
            return false;
        readyMachines |= 1u << machine;
    }
    return readyMachines == (1u << count) - 2;
}

// 4a6440 dispatches (EAX=peer record, EDX=payload) before type 3 takes
// its own mutex or copies into readyRows. An in-flight pre-migration slot
// must not overwrite another player's profile or be forwarded to clients.
inline bool discardStaleLobbyProfile(win32::WinApplication* app, const x86::CPU& cpu) {
    if (!lobbyMigrationActive || !dedicatedLobby || !app->executionContextHeld(cpu) || cpu.terminate ||
        !ipx16b::dedicatedLobbyCapacity(app) || app->getMemory<uint32_t>(0x6fd3b0) != 4 ||
        app->getMemory<uint32_t>(0x7a22e0) != 3 || app->getMemory<uint32_t>(0x7a22e4) != 1 ||
        app->getMemory<uint16_t>(0x7a22da) != 1 || app->getMemory<uint16_t>(0x7a22dc) != 0 ||
        app->getMemory<uint16_t>(localMachineAddress) != 0 ||
        !win32::MemMap::containsRange(cpu.edx, 1) || app->getMemory<uint8_t>(cpu.edx) != 3)
        return false;
    if (!win32::MemMap::containsRange(cpu.edx, ipx16b::readyRowSize)) std::abort();
    const unsigned row = app->getMemory<uint32_t>(uint32_t(cpu.edx) + 4);
    const unsigned machine = row < ipx16b::playerCapacity
        ? app->getMemory<uint16_t>(slotMapAddress(app) + row * 2) : emptySlot;
    const bool valid = row < lobbySlotOrder.size() && machine > 0 &&
        machine < app->getMemory<uint16_t>(machineCountAddress) && livePeerRecord(app, cpu.eax) &&
        app->getMemory<uint32_t>(ipx16b::peerPointers + machine * 4) == cpu.eax;
    if (!valid) {
        static unsigned reports = 0;
        if (reports++ < 32) NFS_DIAGNOSTIC(std::printf("[lobby-profile-stale] row=%u machine=%u peer=%x\n",
                                      row, machine, uint32_t(cpu.eax)));
    }
    return !valid;
}

struct StartBoundaryScope {
    explicit StartBoundaryScope(const x86::CPU& cpu) {
        if (startCpu) std::abort();
        startCpu = &cpu;
    }
    ~StartBoundaryScope() { startCpu = nullptr; }
    StartBoundaryScope(const StartBoundaryScope&) = delete;
    StartBoundaryScope& operator=(const StartBoundaryScope&) = delete;
};

// 49abd0 checks player readiness using machine indices. Only the dedicated local endpoint has no
// player row to check. Every remote follows the native loop.
inline bool startAtFirstRemote(win32::WinApplication* app, const x86::CPU& cpu) {
    return testStartBoundary && startCpu == &cpu && !cpu.terminate &&
           app->executionContextHeld(cpu) &&
           app->getMemory<uint32_t>(0x7a22e0) == 3 &&
           app->getMemory<uint32_t>(0x7a22e4) == 1 &&
           app->getMemory<uint16_t>(0x7a22da) == 1 &&
           app->getMemory<uint16_t>(0x7a22dc) == 0 &&
           app->getMemory<uint16_t>(localMachineAddress) == 0 &&
           lobbyPeersReady(app);
}

inline bool omitDedicatedPresentation(win32::WinApplication* app, const x86::CPU& cpu) {
    return testNoLocalView && app->getMemory<uint16_t>(localMachineAddress) == 0 &&
           int32_t(app->getMemory<uint32_t>(0x6fd4f4)) == -1 &&
           raceRoster(app, cpu).players != 0;
}

inline unsigned retirementMachineBound(win32::WinApplication* app, const x86::CPU& cpu) {
    return omitDedicatedPresentation(app, cpu)
        ? uint16_t(app->getMemory<uint16_t>(machineCountAddress))
        : uint32_t(app->getMemory<uint32_t>(0x6fd514));
}

inline void observePeerRetirement(win32::WinApplication* app, const x86::CPU& cpu, unsigned pc) {
    if (!omitDedicatedPresentation(app, cpu)) return;
    const unsigned machine = cpu.edx;
    if (!machine || machine >= app->getMemory<uint16_t>(machineCountAddress)) return;
    const uint32_t record = app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * machine);
    if (!record || !win32::MemMap::containsRange(record, ipx16b::peerRecordSize)) return;
    NFS_DIAGNOSTIC(std::printf("[ipx17a-native-retirement] pc=%06x machine=%u gate=%u peerState=%u peerStatus=%u connections=%u\n",
                pc, machine, unsigned(app->getMemory<uint16_t>(ipx16b::gates + 2 * machine)),
                uint32_t(app->getMemory<uint32_t>(record + 16)), uint32_t(app->getMemory<uint32_t>(record + 36)),
                uint32_t(app->getMemory<uint32_t>(0x7a01e0))));
}

struct ViewScope {
    explicit ViewScope(const x86::CPU& cpu) {
        if (viewCpu) std::abort();
        viewCpu = &cpu;
    }
    ~ViewScope() { viewCpu = nullptr; }
    ViewScope(const ViewScope&) = delete;
    ViewScope& operator=(const ViewScope&) = delete;
};

struct RaceSpeechScope {
    explicit RaceSpeechScope(const x86::CPU& cpu) {
        if (speechCpu) std::abort();
        speechCpu = &cpu;
    }
    ~RaceSpeechScope() { speechCpu = nullptr; }
    RaceSpeechScope(const RaceSpeechScope&) = delete;
    RaceSpeechScope& operator=(const RaceSpeechScope&) = delete;
};

inline bool useGenericRaceSpeech(win32::WinApplication* app, const x86::CPU& cpu) {
    return testRacePrefix && speechCpu == &cpu && omitDedicatedPresentation(app, cpu);
}

inline void observeCreate(win32::WinApplication* app, uint32_t pc) {
    const unsigned localMachine = app->getMemory<uint16_t>(0x7a2278);
    const unsigned slotZeroMachine = app->getMemory<uint16_t>(0x7a227a);
    NFS_DIAGNOSTIC(std::printf("[ipx17a-create] pc=%06x mode=%u topology=%u count=%u "
                "rosterType=%u localMachine=%u slot0Machine=%u requestedCapacity=%u firstNameByte=%u\n",
                pc, unsigned(app->getMemory<uint32_t>(0x7a22e0)), unsigned(app->getMemory<uint32_t>(0x7a22e4)),
                unsigned(app->getMemory<uint16_t>(0x7a2276)), unsigned(app->getMemory<uint8_t>(0x7a2214)),
                localMachine, slotZeroMachine, unsigned(app->getMemory<uint32_t>(0x7a046c)),
                unsigned(app->getMemory<uint8_t>(ipx16b::rosterNames))));
}

inline bool observeHostedParkingPoint(win32::WinApplication* app) {
    observeCreate(app, 0x49e5f0);
    unsigned mapped = 0, localSlots = 0;
    const auto count = app->getMemory<uint16_t>(0x7a2276);
    if (count > ipx16b::machines) return false;
    const auto machine = app->getMemory<uint16_t>(0x7a2278);
    for (unsigned slot = 0; slot < count; ++slot) {
        const auto assigned = app->getMemory<uint16_t>(slotMapAddress(app) + 2 * slot);
        mapped += assigned < ipx16b::machines;
        localSlots += assigned == machine;
        NFS_DIAGNOSTIC(std::printf("[ipx17a-roster] slot=%u machine=%u\n", slot, unsigned(assigned)));
    }
    NFS_DIAGNOSTIC(std::printf("[ipx17a-role-boundary] transportMachine=%u mappedSlots=%u localSlots=%u\n",
                unsigned(machine), mapped, localSlots));
    return mapped == 0 && localSlots == 0 && app->getMemory<uint8_t>(0x7a2214) == 1 &&
           app->getMemory<uint8_t>(ipx16b::rosterNames) == 0;
}
}
