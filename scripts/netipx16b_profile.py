"""Relocate verified EA storage for the isolated nine-participant IPX profile."""

import re


# PC, encoding, original guest displacement, relocated storage.
# The initialization loop uses a one-based counter and base minus four.
RESERVATION_OPERANDS = (
    (0x49f529, "891485e4027a00", 0x7a02e4, "ipx16b::reservationPointers - 4"),
    (0x49f538, "891485e4027a00", 0x7a02e4, "ipx16b::reservationPointers - 4"),
    (0x49f58a, "8b9fe8027a00", 0x7a02e8, "ipx16b::reservationPointers"),
    (0x49f5a6, "8987e8027a00", 0x7a02e8, "ipx16b::reservationPointers"),
    (0x49f5da, "8b90e8027a00", 0x7a02e8, "ipx16b::reservationPointers"),
    (0x49f60a, "83b9e8027a0000", 0x7a02e8, "ipx16b::reservationPointers"),
    (0x49f61d, "0504037a00", 0x7a0304, "ipx16b::reservationRecords"),
    (0x49f624, "8981e8027a00", 0x7a02e8, "ipx16b::reservationPointers"),
)

# Ready rows, all in the lobby translation. The anchor for type-2 options
# at 0x79f8f0 belongs to a distinct object and is deliberately left alone.
READY_SITES = (
    0x49a4b7, 0x49a5f5, 0x49a607, 0x49a611, 0x49aa43, 0x49abb3, 0x49ac2f,
    0x49ad1c, 0x49ad76, 0x49ad82, 0x49ad8e, 0x49ad9a, 0x49ada6, 0x49adb4,
    0x49adc2, 0x49add6, 0x49addc, 0x49ae0a, 0x49ae13, 0x49af6b, 0x49af8b,
    0x49afcd, 0x49b016, 0x49b039, 0x49b04a, 0x49b060, 0x49b0d2, 0x49b104,
    0x49b137, 0x49b1aa, 0x49b235, 0x49b285, 0x49b372, 0x49bbcb, 0x49bbf8,
)

RECORD_SITES = {
    "nfs3hp.26.cpp": (0x49eb26, 0x49eb56, 0x49eb5f, 0x49eb9b, 0x49ef19, 0x49ef22, 0x49efcd),
    "nfs3hp.27.cpp": (0x4a5ec0, 0x4a5ecc, 0x4a5f57, 0x4a5f61, 0x4a6126, 0x4a6133,
                       0x4a6186, 0x4a61ad, 0x4a62a4, 0x4a62dd, 0x4a6315, 0x4a6357,
                       0x4a6360, 0x4a6570, 0x4a659a, 0x4a6757, 0x4a676a, 0x4a67d4,
                       0x4a6833, 0x4a6962, 0x4a6976, 0x4a697e, 0x4a6ba9, 0x4a6c2e),
    "nfs3hp.30.cpp": (0x4c4052, 0x4c4088, 0x4c4266, 0x4c426c, 0x4c4279, 0x4c4284,
                       0x4c429b, 0x4c42b5, 0x4c42d5, 0x4c42db, 0x4c42ed, 0x4c42f3,
                       0x4c42f9, 0x4c42fe, 0x4c5629),
}
NAME_SITES = {"nfs3hp.26.cpp": (0x49ebb1,), "nfs3hp.27.cpp": (0x4a678a,),
              "nfs3hp.30.cpp": (0x4c442c,)}
ROSTER_NAME_SITES = {"nfs3hp.25.cpp": (0x49e0cb, 0x49e60e),
                     "nfs3hp.27.cpp": (0x4a66de, 0x4a67a1),
                     "nfs3hp.30.cpp": (0x4c4450,)}
POINTER_SITES = {
    "nfs3hp.7.cpp": (0x42d750,),
    "nfs3hp.26.cpp": (0x49ec90, 0x49ecfd),
    "nfs3hp.27.cpp": (0x4a666d, 0x4a6774, 0x4a689a, 0x4a6a89, 0x4a6aed, 0x4a6b2d),
    "nfs3hp.31.cpp": (0x4c7d8c,),
}
ACK_SITES = {
    "nfs3hp.27.cpp": (0x4a63ba, 0x4a653c, 0x4a6aa3,
                       0x4a6ab3, 0x4a6ada, 0x4a6afb, 0x4a6b1e, 0x4a6b4e, 0x4a6b60, 0x4a6c84),
    "nfs3hp.30.cpp": (0x4c57db, 0x4c5819, 0x4c5825, 0x4c584a, 0x4c5856, 0x4c5bd1),
}
GATE_SITES = {
    "nfs3hp.16.cpp": (0x45503f,),
    "nfs3hp.25.cpp": (0x49ac9d,),
    "nfs3hp.26.cpp": (0x49ec86, 0x49eca1, 0x49ed3a, 0x49ed44, 0x49ed54, 0x49edbb),
    "nfs3hp.27.cpp": (0x4a63ce, 0x4a6544, 0x4a67fd, 0x4a6814, 0x4a68f3, 0x4a6903, 0x4a6a96),
    "nfs3hp.32.cpp": (0x4cde69, 0x4ce8a6, 0x4ce935, 0x4ce9d1, 0x4cea81),
}
PARTS = {"nfs3hp.25.cpp", "nfs3hp.29.cpp", *RECORD_SITES, *POINTER_SITES, *ACK_SITES, *GATE_SITES}

RING_OPERANDS = (
    (0x4c644a, "888c8310377d00", 0x7d3710, "ipx16b::ringData - 4"),
    (0x4c6451, "888c8311377d00", 0x7d3711, "ipx16b::ringData - 3"),
    (0x4c6458, "888c8312377d00", 0x7d3712, "ipx16b::ringData - 2"),
    (0x4c645f, "888c8313377d00", 0x7d3713, "ipx16b::ringData - 1"),
    (0x4c6485, "c7049514577d0004000000", 0x7d5714, "ipx16b::slotCursors - 4"),
)
RING_RANGES = (
    (0x7d36f0, 8 * 4, (0x4c67ea, 0x4c6846), "ipx16b::activeCommands"),
    (0x7d3714, 8 * 512, (0x4c659b, 0x4c6733, 0x4c6757, 0x4c67d9, 0x4c68ec, 0x4c6918,
                         0x4c6921), "ipx16b::ringData"),
    (0x7d4714, 8 * 512, (0x4c643b, 0x4c6477, 0x4c6589, 0x4c65bc, 0x4c66d1, 0x4c678a,
                         0x4c6824, 0x4c68a4, 0x4c68c1), "ipx16b::ringValid"),
    (0x7d5718, 8 * 4, (0x4c6546, 0x4c65ed, 0x4c664e, 0x4c6654, 0x4c66b6, 0x4c66e6, 0x4c66eb,
                       0x4c66fa, 0x4c6700, 0x4c670d, 0x4c6790, 0x4c687e, 0x4c68ad, 0x4c68ba,
                       0x4c6989, 0x4c69b3, 0x4c69e5, 0x4c69ec, 0x4c69fc, 0x4c6b29, 0x4c6b83,
                       0x4c6bce, 0x4c6bee, 0x4c6bf4, 0x4c6c2b), "ipx16b::slotCursors"),
)

# The ninth slot-map word occupies the unused type-1 word at 0x7a228a.
# The live name/Ready for each slot is still published in its original type 3.
_capacity = "ipx16b::lobbyCapacity(app)"
_sessionCapacity = "(ipx16b::nineInRace(app) ? 9 : 8)"
_remoteCapacity = f"{_capacity} - 1"
LIVE_OPERANDS = {
    "nfs3hp.25.cpp": (
        # Create saves the selected provider at 49e5fc and only publishes
        # it globally at 49e767. The startup global can still contain zero.
        (0x49e6ca, "c7056c047a0008000000", 8, "ipx16b::lobbyCapacity(app, app->getMemory<uint32_t>(cpu.ebp - 8))"),
    ),
    "nfs3hp.26.cpp": (
        (0x49eb3a, "6683fa07", 7, _remoteCapacity),
        (0x49ed19, "83fb07", 7, _remoteCapacity),
        (0x49ed64, "b910000000", 16, f"2 * {_sessionCapacity}"),
        (0x49ed69, "bb12000000", 18, f"2 + 2 * {_sessionCapacity}"),
        (0x49edb6, "b910000000", 16, f"2 * {_sessionCapacity}"),
        (0x49ef01, "83fa07", 7, _remoteCapacity),
        (0x49f483, "83fb07", 7, _remoteCapacity),
        (0x49f4c0, "833de0017a0007", 7, _remoteCapacity),
        (0x49f530, "83f807", 7, "ipx16b::remoteCapacity"),
        (0x49f57e, "83f907", 7, _remoteCapacity),
        (0x49f5ce, "83f907", 7, _remoteCapacity),
        (0x49f5fe, "83f807", 7, _remoteCapacity),
    ),
    "nfs3hp.27.cpp": (
        (0x4a633b, "6683ff07", 7, _remoteCapacity),
        (0x4a63b5, "ba10000000", 16, "ipx16b::gateBytes"),
        (0x4a63c9, "ba10000000", 16, "ipx16b::gateBytes"),
        (0x4a6534, "83f808", 8, "ipx16b::machines"),
        (0x4a6555, "ba4c030000", 0x34c, "ipx16b::remoteBytes"),
        (0x4a6582, "83f907", 7, "ipx16b::remoteCapacity"),
        (0x4a66a6, "83f808", 8, "(ipx16b::wireHasNinthSlot(app) ? ipx16b::playerCapacity : 8)"),
        (0x4a6735, "837d7e07", 7, _remoteCapacity),
        (0x4a6809, "837d7e08", 8, f"(ipx16b::dedicatedLobbyCapacity(app) ? ipx16b::dedicatedMachines : {_sessionCapacity})"),
        (0x4a68fb, "83f808", 8, "ipx16b::machines"),
    ),
    "nfs3hp.30.cpp": (
        (0x4c60c8, "83ec24", 0x24, "0x28"),
        (0x4c60ed, "8865dc", -0x24, "-0x28"),
        (0x4c6133, "8d45dd", -0x23, "-0x27"),
        (0x4c6141, "bb21000000", 0x21, "ipx16b::nineInRace(app) ? 37 : 33"),
        (0x4c614c, "8d55dc", -0x24, "-0x28"),
        (0x4c6490, "83fa08", 8, "ipx16b::playerCapacity"),
    ),
}


def change_operand(source, pc, encoding, original, destination):
    marker = f"    // {pc:08x}  {encoding} "
    if source.count(marker) != 1:
        raise ValueError(f"Unexpected profile instruction at {pc:x}")
    start = source.index("\n", source.index(marker)) + 1
    end = source.index("    // ", start)
    hexadecimal = ('-' if original < 0 else '') + f'0x{abs(original):x}'
    body, replacements = re.subn(rf"(?<![\w-]){original}(\)?)\s*/\*\s*{hexadecimal}\s*\*/",
                                 rf"({destination})\1", source[start:end])
    if replacements != 1:
        raise ValueError(f"Unexpected profile operand at {pc:x}")
    return source[:start] + body + source[end:]


def relocate_reservation_operands(source):
    for pc, encoding, original, destination in RESERVATION_OPERANDS:
        source = change_operand(source, pc, encoding, original, destination)
    return source


def relocate_range(source, base, size, sites, destination):
    operands = []
    for pc, encoding, disassembly in re.findall(r"^    // (\w{8})  ([a-f0-9]+) +([^\n]+)", source, re.M):
        for constant in re.findall(r"0x([a-f0-9]+)\b", disassembly):
            address = int(constant, 16)
            if base <= address < base + size:
                operands.append((int(pc, 16), encoding, address))
    if tuple(pc for pc, _, _ in operands) != sites:
        raise ValueError(f"Storage references changed for {destination}")
    for pc, encoding, address in operands:
        source = change_operand(source, pc, encoding, address, f"{destination} + {address - base}")
    return source


def sync_legacy_roster_names(source, pc, destination, origin):
    marker = f"    // {pc:08x}  "
    if source.count(marker) != 1:
        raise ValueError(f"Unexpected legacy roster copy boundary at {pc:x}")
    return source.replace(marker,
        f"    std::memcpy(&app->getMemory<void>(ipx16b::{destination}),\n"
        f"                &app->getMemory<void>(ipx16b::{origin}),\n"
        "                8 * ipx16b::nameSize);\n" + marker)


def prepare_17b_wire(source, part):
    def edit(pc, encoding, code):
        nonlocal source
        marker = f"    // {pc:08x}  {encoding} "
        if source.count(marker) != 1:
            raise ValueError(f"Missing IPX17B boundary {pc:x}")
        source = source.replace(marker, "#ifdef NFS_NETIPX17B\n" + code + "\n#endif\n" + marker)

    if part == "nfs3hp.7.cpp":
        # The file and generated paths both write three DWORDs per row.
        # At index 12 the stock table abuts the unrelated car pointers.
        for pc, encoding, old, new in (
            (0x42bbf4, "89b3b8f95e00", 0x5ef9b8, "ipx16b::gridStorage"),
            (0x42bbff, "8983bcf95e00", 0x5ef9bc, "ipx16b::gridStorage + 4"),
            (0x42bc0d, "8983c0f95e00", 0x5ef9c0, "ipx16b::gridStorage + 8"),
            (0x42bc47, "8982b8f95e00", 0x5ef9b8, "ipx16b::gridStorage"),
            (0x42bc50, "8982bcf95e00", 0x5ef9bc, "ipx16b::gridStorage + 4"),
            (0x42bc5a, "8982c0f95e00", 0x5ef9c0, "ipx16b::gridStorage + 8"),
            (0x42bc7b, "8b0c85b8f95e00", 0x5ef9b8, "ipx16b::gridStorage"),
            (0x42bc84, "8b1485bcf95e00", 0x5ef9bc, "ipx16b::gridStorage + 4"),
            (0x42bc8d, "8b0485c0f95e00", 0x5ef9c0, "ipx16b::gridStorage + 8"),
            (0x42bc22, "83f90c", 12, "ipx17b::generatedGridRows(app)"),
        ):
            source = change_operand(source, pc, encoding, old, new)
        edit(0x42bbbc, "bb01000000",
             "    if (ipx17b::generatedGridRows(app) > ipx16b::stockGridRows) {\n"
             "        std::fputs(\"[ipx17b-grid-boundary] start.dat defines a 12-row grid\\n\", stderr);\n"
             "        std::abort();\n"
             "    }")
        edit(0x42bdf8, "8b0485ecdb6f00",
             "    if (ipx17b::generatedGridRows(app) > ipx16b::stockGridRows) {\n"
             "        const unsigned car = cpu.eax;\n"
             "        const unsigned count = ipx17b::generatedGridRows(app);\n"
             "        const unsigned row = car < count ? app->getMemory<uint32_t>(0x6fdbec + car * 4) : count;\n"
             "        if (row >= count) {\n"
             "            std::fprintf(stderr, \"[ipx17b-grid-boundary] invalid native grid order car=%u row=%u grid=%u\\n\", car, row, count);\n"
             "            std::abort();\n"
             "        }\n"
             "        std::printf(\"[ipx17b-grid] car=%u row=%u segment=%u\\n\", car, row,\n"
             "                    uint32_t(app->getMemory<uint32_t>(ipx16b::gridStorage + row * ipx16b::gridRowBytes)));\n"
             "    }")
        source = '#include <cstdio>\n#include <cstdlib>\n#include "ipx17b_wire.h"\n' + source
    if part == "nfs3hp.25.cpp":
        for pc, encoding in ((0x49af5b, "668b8e7a227a00"), (0x49af7f, "6683be7a227a00ff")):
            source = change_operand(source, pc, encoding, 0x7a227a, "ipx16b::liveSlotMap(app)")
    if part == "nfs3hp.26.cpp":
        # The native fallback at 49ebd7 used the first unscanned row.
        # In the larger arena the same index can already hold a connection.
        source = change_operand(source, 0x49eb84, "6683fa08", 8,
                                "ipx16b::lobbyCapacity(app) - 1")
        edit(0x49ebec, "e8bf030000",
             "    if (ipx16b::dedicatedLobbyCapacity(app)) {\n"
             "        const unsigned row = cpu.dx;\n"
             "        if (row >= ipx16b::remoteCapacity || app->getMemory<uint32_t>(\n"
             "                ipx16b::peerRecords + row * ipx16b::peerRecordSize + 36)) {\n"
             "            std::fprintf(stderr, \"[ipx17b-join-boundary] pc=49ebec row=%u unavailable\\n\", row);\n"
             "            std::abort();\n"
             "        }\n"
             "    }")
        source = '#include <cstdio>\n#include <cstdlib>\n' + source
        for pc, encoding, old, new in (
            (0x49ecf8, "83ec14", 20, "2 + ipx16b::gateBytes"),
            (0x49ed59, "8d7dee", -18, "-int(ipx16b::gateBytes)"),
            (0x49ed64, "b910000000", 16, "2 * ipx16b::departureGateWords(app)"),
            (0x49ed69, "bb12000000", 18, "2 + 2 * ipx16b::departureGateWords(app)"),
            (0x49ed6e, "8d55ec", -20, "-int(2 + ipx16b::gateBytes)"),
            (0x49ed71, "8865ec", -20, "-int(2 + ipx16b::gateBytes)"),
            (0x49edb6, "b910000000", 16, "2 * ipx16b::departureGateWords(app)"),
        ):
            source = change_operand(source, pc, encoding, old, new)
    if part == "nfs3hp.27.cpp":
        for pc, encoding, old, new in (
            (0x4a6698, "663b14457a227a00", 0x7a227a, "ipx16b::liveSlotMap(app)"),
            (0x4a66ab, "663b14457a227a00", 0x7a227a, "ipx16b::liveSlotMap(app)"),
            (0x4a66a6, "83f808", 8, "ipx16b::lobbyMapRows(app)"),
            (0x4a67f6, "66893d7a227a00", 0x7a227a, "ipx16b::liveSlotMap(app)"),
            # Move the outgoing type-1 buffer sixteen bytes below its stock
            # position. Keep the biased EBP, scratch index and unwind intact.
            (0x4a66c8, "81ec80000000", 128, "0x90"),
            (0x4a6854, "8d7d02", 2, "-14"),
            (0x4a6893, "8d5502", 2, "-14"),
            (0x4a6896, "66894566", 102, "86"),
        ):
            source = change_operand(source, pc, encoding, old, new)
        edit(0x4a68a1, "e83af8ffff", "    cpu.ebx = ipx16b::appendRosterMap(app, uint32_t(cpu.edx));")
        edit(0x4a645e, "ff148dbcec5500",
             "    if (!ipx17b::validPayload(app, uint32_t(cpu.edx), uint32_t(cpu.ebx), uint32_t(cpu.ecx)))\n"
             "        goto L_0x004a6465;")
        edit(0x4a68d0, "51", "    const unsigned ipx17bRosterSize = cpu.ebx;")
        edit(0x4a692c, "66891d96227a00",
             "    ipx17b::publishReceivedMap(app, ipx17bRosterSize, uint32_t(cpu.esi));")
        source = '#include "ipx17b_wire.h"\n' + source
    if part == "nfs3hp.29.cpp":
        # Native replay stores 32 samples for each of four control bytes.
        # The ninth legacy bank abuts the unrelated camera globals.
        for pc, encoding, old, new in (
            (0x4bcd2f, "8914852c3e7a00", 0x7a3e2c, "ipx16b::replayCursors - 4"),
            (0x4bcd36, "83f808", 8, "(ipx16b::dedicatedLobbyCapacity(app) ? ipx16b::playerCapacity : 8)"),
            (0x4bcd3e, "8914852c3e7a00", 0x7a3e2c, "ipx16b::replayCursors - 4"),
            (0x4bd018, "8b90303e7a00", 0x7a3e30, "ipx16b::replayCursors"),
            (0x4bd028, "889c3247d57c00", 0x7cd547, "ipx16b::replaySamples - 1"),
            (0x4bd035, "889c3267d57c00", 0x7cd567, "ipx16b::replaySamples + 31"),
            (0x4bd042, "889c3287d57c00", 0x7cd587, "ipx16b::replaySamples + 63"),
            (0x4bd04f, "8990303e7a00", 0x7a3e30, "ipx16b::replayCursors"),
            (0x4bd055, "889c32a7d57c00", 0x7cd5a7, "ipx16b::replaySamples + 95"),
            (0x4bd069, "8db648d57c00", 0x7cd548, "ipx16b::replaySamples"),
            (0x4bd073, "8998303e7a00", 0x7a3e30, "ipx16b::replayCursors"),
            (0x4bd0a0, "833c85303e7a0000", 0x7a3e30, "ipx16b::replayCursors"),
            (0x4bd0d9, "8db848d57c00", 0x7cd548, "ipx16b::replaySamples"),
            (0x4bd0ee, "8b0495303e7a00", 0x7a3e30, "ipx16b::replayCursors"),
            (0x4bd0fa, "8a8848d57c00", 0x7cd548, "ipx16b::replaySamples"),
            (0x4bd106, "8a8868d57c00", 0x7cd568, "ipx16b::replaySamples + 32"),
            (0x4bd112, "8a8888d57c00", 0x7cd588, "ipx16b::replaySamples + 64"),
            (0x4bd118, "8a80a8d57c00", 0x7cd5a8, "ipx16b::replaySamples + 96"),
            (0x4bd14a, "8b0495303e7a00", 0x7a3e30, "ipx16b::replayCursors"),
            (0x4bd158, "890495303e7a00", 0x7a3e30, "ipx16b::replayCursors"),
            (0x4bd1c5, "83b8303e7a0020", 0x7a3e30, "ipx16b::replayCursors"),
            (0x4bd1d0, "8990303e7a00", 0x7a3e30, "ipx16b::replayCursors"),
        ):
            source = change_operand(source, pc, encoding, old, new)
    if part == "nfs3hp.30.cpp":
        for pc, encoding, old, new in (
            (0x4c60c8, "83ec24", 36, "0x44"),
            (0x4c60ed, "8865dc", -36, "-0x44"),
            (0x4c6133, "8d45dd", -35, "-0x43"),
            (0x4c614c, "8d55dc", -36, "-0x44"),
        ):
            source = change_operand(source, pc, encoding, old, new)
    if part == "nfs3hp.32.cpp":
        # The CRT changes to partitioning at sixteen elements. A pivot
        # compared to itself must compare equal for the partition to shrink.
        # Keep EA's original comparison for every pair of distinct cars.
        edit(0x4cdd43, "8b00",
             "    const uint32_t first = cpu.edx;\n"
             "    const uint32_t sortingCars = app->getMemory<uint32_t>(0x5612f0);\n"
             "    bool customEventSort = false;\n"
             "#ifdef NFS_ADDON_CAREER\n"
             "    customEventSort = custom_event::configuring() && custom_event::Menu::active->racing &&\n"
             "        app->getMemory<uint32_t>(0x6fd3b0) <= 1 && sortingCars >= ipx16b::playerCapacity;\n"
             "#endif\n"
             "    if (first == uint32_t(app->getMemory<uint32_t>(cpu.eax)) &&\n"
             "        ((sortingCars == ipx16b::playerCapacity && ipx16b::dedicatedLobbyCapacity(app)) ||\n"
             "         customEventSort)) {\n"
             "        cpu.eax = 0;\n"
             "        goto L_0x004cddf2;\n"
             "    }")
        edit(0x4cde9a, "e859060200",
             "    if (cpu.edx == ipx16b::playerCapacity && ipx16b::dedicatedLobbyCapacity(app)) {\n"
             "        static thread_local bool observedFirstSort = false;\n"
             "        if (!observedFirstSort) {\n"
             "            observedFirstSort = true;\n"
             "            std::printf(\"[ipx17b-classification-first] count=%u first=%x last=%x\\n\",\n"
             "                        uint32_t(cpu.edx), unsigned(app->getMemory<uint32_t>(cpu.eax)),\n"
             "                        unsigned(app->getMemory<uint32_t>(cpu.eax + 4 * (ipx16b::playerCapacity - 1))));\n"
             "        }\n"
             "    }")
        source = "#include <cstdio>\n" + source
    return source


def instrument(source, part, extended=False):
    if part not in PARTS:
        return source
    if part == "nfs3hp.25.cpp":
        source = relocate_range(source, 0x79f5f0, 8 * 96, READY_SITES, "ipx16b::readyRows")
        source = change_operand(source, 0x49a499, "ba00030000", 0x300, "ipx16b::readyBytes")
        for pc, base in ((0x49bb07, 15), (0x49bb83, 15), (0x49bc3b, 23), (0x49bc5c, 23)):
            marker = f"        netipx1::BarrierScope scope(app, cpu, 0x{pc:x});"
            if source.count(marker) != 1:
                raise ValueError(f"Unexpected resource barrier scope at {pc:x}")
            source = source.replace(marker,
                "        if (ipx16b::nineInRace(app) && cpu.ecx == 8)\n"
                f"            cpu.edx = ipx16b::resourcePhase({base}, cpu.ecx);\n" + marker)
    if part == "nfs3hp.26.cpp":
        source = relocate_reservation_operands(source)
    if part == "nfs3hp.30.cpp":
        # The unindexed sampler at 7d3710 and common cursor at 7d5714 stay put.
        for pc, encoding, original, destination in RING_OPERANDS:
            source = change_operand(source, pc, encoding, original, destination)
        for base, size, sites, destination in RING_RANGES:
            source = relocate_range(source, base, size, sites, destination)
    if part == "nfs3hp.27.cpp":
        # Publish the legacy names before assembling the original 124-byte frame.
        source = sync_legacy_roster_names(source, 0x4a684a, "legacyRosterNames", "rosterNames")
        # Before the 124-byte copy, leave the original reserved word zero
        # unless the preceding native loop has just written the ninth mapping.
        marker = "    // 004a684a  "
        if source.count(marker) != 1:
            raise ValueError("Unexpected ninth roster publication boundary")
        source = source.replace(marker,
            "    if (!ipx16b::wireHasNinthSlot(app))\n"
            "        app->getMemory<uint16_t>(ipx16b::rosterNinthMachine) = 0;\n" + marker)
        # The native callback just copied its original payload into guest state.
        source = sync_legacy_roster_names(source, 0x4a692c, "rosterNames", "legacyRosterNames")
    if extended:
        source = prepare_17b_wire(source, part)
    overridden = {
        0x49ed64, 0x49ed69, 0x49edb6, 0x4a66a6,
        0x4c60c8, 0x4c60ed, 0x4c6133, 0x4c614c,
    }
    for pc, encoding, original, destination in LIVE_OPERANDS.get(part, ()):
        if extended and pc in overridden:
            continue
        source = change_operand(source, pc, encoding, original, destination)
    # ACK includes its preceding WORD for biased DWORD reads. Three gates
    # stores instead use a one-based index and the previous WORD as a base.
    for base, size, sites, destination in (
        (0x7a22e8, 7 * 108, RECORD_SITES, "ipx16b::peerRecords"),
        (0x7a25dc, 7 * 11, NAME_SITES, "ipx16b::remoteNames"),
        (0x7a2215, 8 * 11, ROSTER_NAME_SITES, "ipx16b::rosterNames"),
        (0x7a21f0, 8 * 4, POINTER_SITES, "ipx16b::peerPointers"),
        (0x7a22b8, 8 * 2, ACK_SITES, "ipx16b::ackStorage"),
        (0x7a22c8, 9 * 2, GATE_SITES, "ipx16b::gates - 2"),
    ):
        if part in sites:
            source = relocate_range(source, base, size, sites[part], destination)
    custom_event_header = ('#ifdef NFS_ADDON_CAREER\n#include <lib/custom_event.h>\n#endif\n'
                           if part == 'nfs3hp.32.cpp' else '')
    return custom_event_header + '#include <cstring>\n#include "ipx16b_layout.h"\n' + source
