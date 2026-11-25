#pragma once

#include <cstdint>

namespace win32 { class WinApplication; }

namespace ipx16b {
inline constexpr uint32_t sectionBase = 0x00ac0000;
#ifdef NFS_NETIPX17B
inline constexpr uint32_t sectionSize = 0x6000;
inline constexpr uint32_t playerCapacity = 16;
#else
inline constexpr uint32_t sectionSize = 0x4000;
inline constexpr uint32_t playerCapacity = 9;
#endif

inline constexpr uint32_t legacyMachines = 9;
inline constexpr uint32_t dedicatedMachines = playerCapacity + 1;
#ifdef NFS_NETIPX17A_LOBBY_CAPACITY
inline constexpr uint32_t machines = dedicatedMachines;
#else
inline constexpr uint32_t machines = legacyMachines;
#endif
inline constexpr uint32_t remoteCapacity = machines - 1;
inline constexpr uint32_t reservationPointers = sectionBase;
inline constexpr uint32_t reservationRecords = reservationPointers + remoteCapacity * 4;
inline constexpr uint32_t reservationRecordSize = 20;
inline constexpr uint32_t readyRows = reservationRecords + remoteCapacity * reservationRecordSize;
inline constexpr uint32_t readyRowSize = 96;
inline constexpr uint32_t readyBytes = playerCapacity * readyRowSize;
inline constexpr uint32_t peerRecords = readyRows + readyBytes;
inline constexpr uint32_t peerRecordSize = 108;
inline constexpr uint32_t remoteNames = peerRecords + remoteCapacity * peerRecordSize;
inline constexpr uint32_t nameSize = 11;
inline constexpr uint32_t peerPointers = (remoteNames + remoteCapacity * nameSize + 3) & ~uint32_t{3};
inline constexpr uint32_t ackStorage = peerPointers + machines * 4;
inline constexpr uint32_t acknowledgements = ackStorage + 2;
inline constexpr uint32_t gates = (acknowledgements + machines * 2 + 3) & ~uint32_t{3};
inline constexpr uint32_t activeCommands = (gates + machines * 2 + 3) & ~uint32_t{3};
inline constexpr uint32_t ringData = activeCommands + playerCapacity * 4;
inline constexpr uint32_t ringBankSize = 128 * 4;
inline constexpr uint32_t ringValid = ringData + playerCapacity * ringBankSize;
inline constexpr uint32_t slotCursors = ringValid + playerCapacity * ringBankSize;
inline constexpr uint32_t rosterNames = slotCursors + playerCapacity * 4;
inline constexpr uint32_t legacyRosterNames = 0x7a2215;
inline constexpr uint32_t rosterNinthMachine = 0x7a228a;
inline constexpr uint32_t legacyRosterMap = 0x7a227a;
inline constexpr uint32_t slotMapStorage = (rosterNames + machines * nameSize + 1) & ~uint32_t{1};
#ifdef NFS_NETIPX17B
inline constexpr unsigned stockGridRows = 12;
inline constexpr unsigned gridRowBytes = 3 * sizeof(uint32_t);
inline constexpr uint32_t gridStorage = (slotMapStorage + 2 * playerCapacity + 3) & ~uint32_t{3};
inline constexpr unsigned replayRowBytes = 4 * 32;
inline constexpr uint32_t replaySamples = gridStorage + playerCapacity * gridRowBytes;
inline constexpr uint32_t replayCursors = replaySamples + playerCapacity * replayRowBytes;
static_assert(replayCursors + playerCapacity * sizeof(uint32_t) <= sectionBase + sectionSize);
#endif
inline constexpr unsigned stockRosterBytes = 124;
inline constexpr unsigned ninthRosterSlots = 9;
inline constexpr unsigned expandedRosterBytes = stockRosterBytes + 2 * (playerCapacity - ninthRosterSlots);
inline constexpr uint32_t gateBytes = machines * 2;
inline constexpr uint32_t remoteBytes = remoteCapacity * (peerRecordSize + nameSize);
inline constexpr uint32_t lastGridPhase = 36;
inline constexpr uint32_t lastCarPhase = 37;

#ifdef NFS_NETIPX17B
uint32_t liveSlotMap(win32::WinApplication* app);
unsigned lobbyMapRows(win32::WinApplication* app);
unsigned departureGateWords(win32::WinApplication* app);
unsigned appendRosterMap(win32::WinApplication* app, uint32_t payload);
#endif

unsigned lobbyCapacity(win32::WinApplication* app, uint32_t provider);
unsigned lobbyCapacity(win32::WinApplication* app);
bool nineInRace(win32::WinApplication* app);
bool dedicatedLobbyCapacity(win32::WinApplication* app);
bool wireHasNinthSlot(win32::WinApplication* app);

// The original ranges 15..22 and 23..30 share a boundary at index eight.
// Give the two additional rounds unused IDs and retain the native round order.
inline constexpr unsigned resourcePhase(unsigned base, unsigned source) {
    if (source < 8) return base + source;
    if (source == 8) return base == 15 ? lastGridPhase : lastCarPhase;
    return (base == 15 ? 38 : 45) + source - 9;
}

static_assert(peerPointers % 4 == 0 && ackStorage % 4 == 0 && gates % 4 == 0);
inline constexpr unsigned phaseCount = resourcePhase(23, playerCapacity - 1) + 1;
static_assert(slotMapStorage + 2 * playerCapacity <= sectionBase + sectionSize);
static_assert(expandedRosterBytes + 10 < 172); // EA receive buffer at 4f5480.
}
