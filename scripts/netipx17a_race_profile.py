"""Separate IPX machine indices from native race configuration rows."""

PARTS = {"nfs3hp.21.cpp", "nfs3hp.25.cpp", "nfs3hp.26.cpp", "nfs3hp.30.cpp", "nfs3hp.32.cpp"}
OPTION_WRITES = {
    "nfs3hp.14.cpp": ((0x44bee6, "c705d0d46f0002000000", "2", 1),
                     (0x44bfbc, "8915d0d46f00", "cpu.edx", 1),
                     (0x44bfd8, "8935d0d46f00", "cpu.esi", 1),
                     (0x44c0bc, "8935d0d46f00", "cpu.esi", 1)),
    "nfs3hp.20.cpp": ((0x472550, "890dd0d46f00", "cpu.ecx", 2),),
    "nfs3hp.21.cpp": ((0x473cd9, "a1d0d46f00", "app->getMemory<uint32_t>(0x6fd4d0)", 1),),
    "nfs3hp.25.cpp": ((0x49a84d, "a3d0d46f00", "cpu.eax", 1),),
}


def instrument(source, part, read_pe=None, *, client_credit=False, wide_start=False, extended=False):
    options_audit = client_credit and wide_start and part in OPTION_WRITES
    if part not in PARTS and not options_audit:
        return source

    def insert(pc, encoding, block, count=1):
        nonlocal source
        prefix = f"    // {pc:08x}  {encoding} "
        if source.count(prefix) != count or (read_pe and read_pe(pc, len(encoding) // 2).hex() != encoding):
            raise ValueError(f"unexpected dedicated race instruction {pc:x} in {part}")
        source = source.replace(prefix, block + prefix)

    def compare_operand(pc, encoding, original, operand):
        nonlocal source
        prefix = f"    // {pc:08x}  {encoding} "
        if source.count(prefix) != 1 or (read_pe and read_pe(pc, len(encoding) // 2).hex() != encoding):
            raise ValueError(f"unexpected dedicated comparison {pc:x} in {part}")
        start = source.index("\n", source.index(prefix)) + 1
        end = source.index(" result = tmp1", start)
        block = source[start:end]
        if block.count(original) != 1:
            raise ValueError(f"unexpected translated operand at {pc:x} in {part}")
        source = source[:start] + block.replace(original, operand) + source[end:]

    if options_audit:
        for pc, encoding, value, count in OPTION_WRITES[part]:
            insert(pc, encoding, f"    ipx17a::observeOpponentOption(app, cpu, {pc:#x}, uint32_t({value}));\n", count)
        if part == "nfs3hp.14.cpp":
            if source.count("L_0x0044bfde:\n") != 1:
                raise ValueError("missing opponent menu continuation")
            insert(0x44bfb1, "ba02000000",
                   "    if (ipx17a::keepDedicatedOpponentOption(app, cpu)) goto L_0x0044bfde;\n")
    if part == "nfs3hp.25.cpp":
        insert(0x49ad3f, "b82cd56f00",
               "    cpu.edx = ipx17a::raceConfigOffset(app, cpu, uint32_t(cpu.edx));\n")
        if wide_start:
            # Four Start loops retain the real machine operand and visit its
            # matching player resource. Machine zero owns no resource row.
            for pc, encoding in ((0x49baed, "31c9"), (0x49bb2b, "89c6"),
                                 (0x49bb99, "31c9"), (0x49bc46, "31c9")):
                marker = f"    // {pc:08x}  {encoding} "
                if source.count(marker) != 1 or (read_pe and read_pe(pc, len(encoding)//2).hex() != encoding):
                    raise ValueError(f"unexpected player resource loop initializer {pc:x}")
                body = source.index("\n", source.index(marker)) + 1
                end = source.index("\n", body)
                source = (source[:end] + "\n    if (ipx17a::fullDedicatedRaceRoster(app, cpu)) cpu.ecx = 1;" +
                          source[end:])
            for pc, base in ((0x49bb07, 15), (0x49bb83, 15), (0x49bc3b, 23), (0x49bc5c, 23)):
                scope = f"        netipx1::BarrierScope scope(app, cpu, 0x{pc:x});"
                if source.count(scope) != 1:
                    raise ValueError(f"missing native resource phase scope {pc:x}")
                source = source.replace(scope,
                    "        if (ipx17a::fullDedicatedRaceRoster(app, cpu)) {\n"
                    "            NFS2_ASSERT(cpu.ecx >= 1 && cpu.ecx <= ipx16b::playerCapacity);\n"
                    f"            cpu.edx = ipx16b::resourcePhase({base}, cpu.ecx - 1);\n"
                    "        }\n" + scope)
    elif part == "nfs3hp.30.cpp":
        if extended and not client_credit:
            for pc, encoding in (
                (0x4c6316, "e8a5d8f4ff"), (0x4c631b, "e8b0d0fdff"),
                (0x4c6332, "e8b9e2ffff"), (0x4c6337, "e894d0fdff"),
                (0x4c634e, "e88d65ffff"), (0x4c6353, "e878d0fdff"),
                (0x4c636a, "e8f14c0300"), (0x4c636f, "e85cd0fdff"),
                (0x4c46af, "e88c0bfbff"), (0x4c46b4, "e817edfdff"),
                (0x4c46c8, "e86381f6ff"), (0x4c46cd, "e8feecfdff"),
                (0x4c46d2, "e809cbfaff"), (0x4c46d7, "e8f4ecfdff"),
                (0x4c46dc, "e87f17f4ff"), (0x4c46e1, "e82a9df4ff"),
                (0x4c46e6, "e86584f4ff"), (0x4c46eb, "e830ccf3ff"),
                (0x4c46f0, "e8fb5ff4ff"), (0x4c46f5, "e8f6f7fcff"),
                (0x4c46fa, "e871560000"), (0x4c46ff, "e8fc950000"),
                (0x4c4704, "e8b7e2f4ff"), (0x4c4709, "e84272f8ff"),
                (0x4c470e, "e8fd81ffff"), (0x4c4713, "89ec"),
            ):
                insert(pc, encoding, f'    std::puts("[ipx17b-race-entry] pc={pc:06x}");\n')
        if not client_credit:
            compare_operand(0x4c54a0, "833df4d46f0000",
                            "app->getMemory<x86::reg32>(x86::reg32(7329012) /* 0x6fd4f4 */)",
                            "ipx17a::omitDedicatedPresentation(app, cpu) ? 0u : "
                            "uint32_t(app->getMemory<uint32_t>(0x6fd4f4))")
            compare_operand(0x4c57bc, "3b1d14d56f00",
                            "x86::reg32(x86::sreg32(app->getMemory<x86::reg32>(x86::reg32(7329044) /* 0x6fd514 */)))",
                            "ipx17a::retirementMachineBound(app, cpu)")
        if wide_start:
            credit_size = "cpu.ebx = (ipx16b::nineInRace(app) ? 37 : 33);"
            if source.count(credit_size) != 1:
                raise ValueError("missing native aggregate size at 4c6141")
            source = source.replace(credit_size,
                "cpu.ebx = (ipx16b::nineInRace(app) || ipx17a::fullDedicatedRaceRoster(app, cpu) ? 37 : 33);"
                if not extended else
                "{ const unsigned packedRows = ipx17a::raceRoster(app, cpu).players;\n"
                "    cpu.ebx = packedRows > 8 ? 1 + 4 * packedRows : (ipx16b::nineInRace(app) ? 37 : 33); }")
        insert(0x4c6031, "a3f4d46f00",
               "    if (const auto roster = ipx17a::raceRoster(app, cpu); roster.players) {\n"
               "        cpu.eax = uint32_t(roster.rowFor(uint16_t(cpu.eax)));\n"
               "        std::printf(\"[ipx17a-loading-local] pc=4c6031 localRow=%d\\n\", int32_t(cpu.eax));\n"
               "    }\n")
        if client_credit:
            for pc in (0x4c54a0, 0x4c6632, 0x4c6b3f):
                compare_operand(pc, "833df4d46f0000",
                                "app->getMemory<x86::reg32>(x86::reg32(7329012) /* 0x6fd4f4 */)",
                                "ipx17a::clientRoleOperand(app, cpu)")
            insert(0x4c6641, "b801000000", "    ipx17a::observeClientCredit(app, cpu);\n")
    elif part == "nfs3hp.26.cpp" and not client_credit:
        insert(0x49efd6, "a1d8435600", "    ipx17a::beginLobbyPeerSetup(app, cpu);\n")
        insert(0x49eb30, "e87b010000",
               "    if (ipx17a::lobbyPeerReleaseAlreadyCompleted(app, cpu)) goto L_0x0049eb39;\n"
               "    {\n"
               "    const auto row = ipx17a::dedicatedLobbyPeerRow(app, cpu, cpu.eax);\n"
               "    const auto generation = row ? ipx17a::lobbyPeers[*row].generation : 0;\n"
               "    const auto before = row ? uint32_t(app->getMemory<uint32_t>(0x7a01e0)) : 0;\n")
        insert(0x49eb35, "66894dfc",
               "    ipx17a::completeLobbyPeerRelease(app, cpu, row, generation, before);\n"
               "    }\n")
        for pc, encoding in ((0x49eb30, "e87b010000"), (0x49ec9c, "e80f000000"),
                             (0x49ef27, "e884fdffff")):
            insert(pc, encoding,
                   f"    ipx17a::observeLobbyRelease(app, cpu, {pc:#x});\n")
        for pc, encoding in ((0x49ec16, "ff0de0017a00"), (0x49ece6, "891de0017a00")):
            insert(pc, encoding, f"    if (ipx17a::lobbyEmptyGrace) std::printf("
                   f"\"[ipx17a-room-count] pc={pc:06x} before=%u\\n\", "
                   "uint32_t(app->getMemory<uint32_t>(0x7a01e0)));\n")
        compare_operand(0x49ec7b, "3b1514d56f00",
                        "x86::reg32(x86::sreg32(app->getMemory<x86::reg32>(x86::reg32(7329044) /* 0x6fd514 */)))",
                        "ipx17a::retirementMachineBound(app, cpu)")
        insert(0x49ec9c, "e80f000000", "    ipx17a::observePeerRetirement(app, cpu, 0x49ec9c);\n")
        gate_store = ("    app->getMemory<x86::reg16>(cpu.ecx + x86::reg32((ipx16b::gates - 2 + 2))) = cpu.si;\n"
                      "L_0x0049eca8:\n")
        if source.count(gate_store) != 1 or (read_pe and read_pe(0x49eca1, 7).hex() != "6689b1ca227a00"):
            raise ValueError("unexpected retirement gate transition at 49eca1")
        source = source.replace(gate_store, gate_store.replace("L_0x0049eca8:",
                                "    ipx17a::observePeerRetirement(app, cpu, 0x49eca8);\n"
                                "    ::observeDedicatedVoiceRetirement(app, cpu);\nL_0x0049eca8:"))
    elif part == "nfs3hp.21.cpp":
        for pc in (0x473d58, 0x47415d, 0x474514, 0x474969):
            insert(pc, "a3f4d46f00",
                   "    if (const auto roster = ipx17a::raceRoster(app, cpu); roster.players)\n"
                   "        cpu.eax = uint32_t(roster.rowFor(uint16_t(cpu.eax)));\n")
        # Modes 1/2 already skip machines without a player when filling rows.
        for pc in (0x473d6a, 0x47497b):
            insert(pc, "39c3",
                   "    if (const auto roster = ipx17a::raceRoster(app, cpu); roster.players)\n"
                   "        cpu.eax = roster.players;\n")
        for pc, encoding in ((0x473e9f, "01c8"), (0x4742c9, "e8a2f8ffff"),
                             (0x474607, "e864f5ffff"), (0x474c2c, "a118d56f00")):
            insert(pc, encoding, f"    ipx17a::traceRaceConfiguration(app, cpu, {pc:#x});\n")
    elif part == "nfs3hp.32.cpp":
        compare_operand(0x4ce9d1, "66833c45ca227a0000",
                        "app->getMemory<x86::reg16>(x86::reg32((ipx16b::gates - 2 + 2)) + cpu.eax * 2)",
                        "app->getMemory<x86::reg16>(ipx16b::gates + 2 * "
                        "ipx17a::pursuitRacerGateIndex(app, cpu, uint32_t(cpu.eax), uint32_t(cpu.ecx)))")
        compare_operand(0x4cea81, "66833c5dca227a0000",
                        "app->getMemory<x86::reg16>(x86::reg32((ipx16b::gates - 2 + 2)) + cpu.ebx * 2)",
                        "app->getMemory<x86::reg16>(ipx16b::gates + 2 * "
                        "ipx17a::pursuitInterceptorGateIndex(app, cpu, uint32_t(cpu.ebx), uint32_t(cpu.eax)))")
    header = "ipx17a_role_boundary.h" if not client_credit and part in ("nfs3hp.26.cpp", "nfs3hp.30.cpp") \
        else "ipx17a_race_roster.h"
    return f'#include "{header}"\n' + source
