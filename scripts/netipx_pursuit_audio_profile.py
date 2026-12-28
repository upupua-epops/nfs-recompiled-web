"""Verify and relocate the native audio tables for the dedicated pursuit profile."""

from pathlib import Path
import re

from netipx16b_profile import change_operand


BANK_OPERANDS = {
    37: (0x4e8c68, 0x4e8cbf, 0x4e8cf9, 0x4e8d00, 0x4e8d7b, 0x4e8e0b),
    38: (0x4e8e96, 0x4e8ea5, 0x4e8f13, 0x4e9c1c),
    44: (0x4fb216,),
    46: (0x5024b1, 0x502584, 0x50258d, 0x5025b3, 0x5025cc),
}
VEHICLE_MAP_OPERANDS = (
    0x40a2fc, 0x40ab4f, 0x40ab70, 0x40ab9a, 0x40abbb, 0x40abdf, 0x40ac29, 0x40ac69,
)
POLICE_RADIO_SAMPLES = {
    0x40aecf: 'eax', 0x40af07: 'eax * 4', 0x40af19: 'eax', 0x40af2c: 'eax * 4',
    0x40afd1: 'edx * 4', 0x40aff5: 'eax * 4', 0x40b03c: 'edx * 4',
    0x40b07f: 'edx * 4', 0x40b0d5: 'edx * 4', 0x40b147: 'eax * 4', 0x40b167: 'edx * 4',
}
POLICE_RADIO_LEVELS = {
    0x40aeea: 'eax', 0x40b004: 'eax * 4', 0x40b08c: 'eax * 4',
    0x40b0e2: 'eax * 4', 0x40b176: 'eax * 4',
}
SCRATCH_OPERANDS = {
    0x40a06b: ("row", "ecx"), 0x40a081: ("model", "ecx"),
    0x40a0dc: ("model", "ecx"), 0x40a0fa: ("model", "edx"), 0x40a13b: ("model", "edx"),
    0x40a204: ("row", "edx"), 0x40a225: ("model", "ecx"), 0x40a230: ("row", "ecx"),
    0x40a237: ("model", "ecx"), 0x40a248: ("row", "ecx"), 0x40a27d: ("row", "ecx"),
    0x40a286: ("model", "ecx"), 0x40a293: ("model", "ecx"), 0x40a2a0: ("row", "ecx"),
    0x40a2c7: ("model", "ecx"),
}
UNITS = (None, 1, 3, *BANK_OPERANDS)
INSTRUCTION = re.compile(r"^    // ([\da-f]{8})  ([\da-f]+) +([^\n]+)", re.M)


def verify_inventory(generation):
    found = {}
    for path in generation.glob("nfs3hp.[0-9]*.cpp"):
        unit = int(path.name.split(".")[1])
        sites = set()
        for pc, _, operands in INSTRUCTION.findall(path.read_text()):
            if any(0xa0a13c <= int(value, 16) < 0xa0a25c
                   for value in re.findall(r"\b0x([a-f0-9]+)\b", operands)):
                sites.add(int(pc, 16))
        if sites:
            found[unit] = sites
    if found != {unit: set(sites) for unit, sites in BANK_OPERANDS.items()}:
        raise ValueError(f"Native bank operand inventory changed: {found}")


def patch(source, unit, read_pe):
    if unit is None:
        anchor = "{ voodoo2a::s__rsrcSegment, 0xab8200, 1024 }"
        assert source.count(anchor) == 1
        source = source.replace(anchor, anchor +
                                ", { nullptr, pursuit_audio::sectionBase, pursuit_audio::sectionSize }")
        return '#include "pursuit_audio.h"\n' + source

    def span(pc):
        matches = list(re.finditer(rf"^    // {pc:08x}  ([\da-f]+) ", source, re.M))
        marker, = matches
        native = bytes.fromhex(marker[1])
        if read_pe(pc, len(native)) != native:
            raise ValueError(f"PE mismatch at {pc:#x}")
        start = source.index("\n", marker.start()) + 1
        return marker, start, source.index("    // ", start)

    def operand(pc, old, value):
        nonlocal source
        marker, _, _ = span(pc)
        source = change_operand(source, pc, marker[1], old, value)

    def before(pc, statement):
        nonlocal source
        marker, _, _ = span(pc)
        source = source[:marker.start()] + statement + "\n" + source[marker.start():]

    def memory(pc, old, new):
        nonlocal source
        _, start, end = span(pc)
        assert source[start:end].count(old) == 1, (pc, source[start:end])
        source = source[:start] + source[start:end].replace(old, new) + source[end:]

    for pc in BANK_OPERANDS.get(unit, ()):
        _, _, assembly = next(row for row in INSTRUCTION.findall(source) if int(row[0], 16) == pc)
        original, = [int(v, 16) for v in re.findall(r"\b0x([a-f0-9]+)\b", assembly)
                     if 0xa0a13c <= int(v, 16) < 0xa0a25c]
        operand(pc, original, f"pursuit_audio::banks + {original - 0xa0a13c}")

    if unit == 1:
        before(0x40a010, "    pursuit_audio::VehicleScratch scratch;")
        before(0x40a03c, "    pursuit_audio::requireVehicleCount(app->getMemory<uint32_t>(0x5efd9c));")
        before(0x40a2e5, "    pursuit_audio::requireSpeech(app->getMemory<uint32_t>(cpu.ebp - 8));")
        operand(0x40a309, 23, "pursuit_audio::endSpeech + 1") # The full table is still valid.
        for pc, (field, reg) in SCRATCH_OPERANDS.items():
            displacement = "-168) /* -0xa8" if field == "row" else "-104) /* -0x68"
            memory(pc, f"app->getMemory<x86::reg32>(cpu.{reg} + x86::reg32({displacement} */ + cpu.ebp * 1)",
                   f"scratch.at(cpu.{reg}).{field}")
        for pc in VEHICLE_MAP_OPERANDS:
            memory(pc, "x86::reg32(5697064) /* 0x56ee28 */ + cpu.eax * 4",
                   "pursuit_audio::byVehicle + pursuit_audio::vehicleRow(cpu.eax) * 4")
        memory(0x40a682, "cpu.eax + x86::reg32(5706020) /* 0x571124 */",
               "pursuit_audio::speechHandleAddress(cpu.edi)")
        for base, extension, operands in (
            (0x5524f8, 'extraPoliceRadioSample', POLICE_RADIO_SAMPLES),
            (0x552520, 'extraPoliceRadioLevel', POLICE_RADIO_LEVELS),
        ):
            sites = {int(pc, 16) for pc, _, assembly in INSTRUCTION.findall(source)
                     if re.search(rf'\b0x{base:x}\b', assembly)}
            if sites != operands.keys():
                raise ValueError(f'Native police radio operand inventory changed at {base:#x}: {sites}')
            for pc, offset in operands.items():
                address = f'x86::reg32({base}) /* 0x{base:x} */'
                old = f'{address} + cpu.{offset}' if '*' in offset else f'cpu.{offset} + {address}'
                memory(pc, old, f'pursuit_audio::policeRadioAddress(0x{base:x}, pursuit_audio::{extension}, cpu.{offset})')
        before(0x40a8fe, '    pursuit_audio::initializeExtraPoliceRadio(app);')
    elif unit == 3:
        before(0x413750, "    pursuit_audio::requireSpeech(cpu.ebx);")
        memory(0x4138c3, "cpu.ebx + x86::reg32(5706020) /* 0x571124 */",
               "pursuit_audio::speechRecordAtOffset(cpu.ebx)")
        memory(0x4138cc, "cpu.ebx + x86::reg32(5706028) /* 0x57112c */",
               "pursuit_audio::speechRecordAtOffset(cpu.ebx) + pursuit_audio::bufferField")
        operand(0x410adb, 23, "pursuit_audio::cleanupCount")
        for pc in (0x410af0, 0x410b03):
            memory(pc, "cpu.ecx + x86::reg32(5706028) /* 0x57112c */",
                   "pursuit_audio::cleanupBufferAddress(cpu.ecx)")
        before(0x410b0c, "    pursuit_audio::clearSpeech(app);")
        # Preserve the native fixed-bank comparisons and their volume branch.
        before(0x41838e, """    if (app->getMemory<uint32_t>(0x6fd3b8) == 3) {
        if (pursuit_audio::isRacerBank(app, cpu.eax)) goto L_0x004183c6;
        goto L_0x004183cf;
    }""")
    elif unit == 37:
        operand(0x4e8c49, 24, "pursuit_audio::bankCount")
        before(0x4e8c68, "    if (!pursuit_audio::validHandle(cpu.ebx)) goto L_0x004e8ca0;")
        before(0x4e8d6f, """    if (!pursuit_audio::validHandle(cpu.eax))
        pursuit_audio::reject("bank-add", cpu.eax, pursuit_audio::bankCount);""")
        before(0x4e8e02, """    if (!pursuit_audio::validHandle(cpu.edx))
        pursuit_audio::reject("bank-size", cpu.edx, pursuit_audio::bankCount);""")
    elif unit == 46:
        operand(0x502575, 24, "pursuit_audio::bankCount")
        operand(0x5025c5, 288, "pursuit_audio::bankCount * pursuit_audio::bankStride")
        before(0x5024b1, """    if (!pursuit_audio::validHandle(cpu.eax) ||
        app->getMemory<uint32_t>(pursuit_audio::banks + cpu.ecx * 4) == 0)
        goto L_0x0050254c;""")
    return '#include "pursuit_audio.h"\n' + source


STATE = (0x412f39, 0x413007, 0x4130c9, 0x4131a0, 0x413216, 0x4132ae, 0x4132e1)
STAMP = (0x412f5b, 0x412fdf, 0x41302a, 0x4130b6, 0x4132c8, 0x4132ed)
ELAPSED = (0x412fee, 0x413030, 0x4130be, 0x4132d0)
def patch_voice_timing(source, read_pe):
    for pcs, base, name in ((STATE, 0x5710c8, "status"), (STAMP, 0x5710d0, "stamp"),
                            (ELAPSED, 0x5710f0, "elapsed")):
        refs = re.findall(rf"^    // ([\da-f]{{8}}) +[\da-f]+ +[^\n]*\b0x{base:x}\b", source, re.M)
        assert sorted(int(pc, 16) for pc in refs) == sorted(pcs), (name, refs)
        operand = rf"x86::reg32\({base}\) /\* 0x{base:x} \*/"
        index = r"(cpu\.e[ad]x(?: \* 4)?)"
        for pc in pcs:
            anchor = f"    // {pc:08x} "
            assert source.count(anchor) == 1
            start = source.index(anchor)
            opcode = source[start + len(anchor):].lstrip().split(maxsplit=1)[0]
            if read_pe(pc, len(opcode) // 2).hex() != opcode:
                raise ValueError(f"PE mismatch at {pc:#x}")
            end = source.index("    // ", start + len(anchor))
            block = source[start:end]
            match = re.search(rf"{operand} \+ {index}|{index} \+ {operand}", block)
            assert match is not None, (pc, block)
            row = match[1] or match[2]
            block = block[:match.start()] + f"pursuit_timing::{name}({row})" + block[match.end():]
            source = source[:start] + block + source[end:]
    initialize = "    // 00412a9e  31c0 "
    assert source.count(initialize) == 1
    source = source.replace(initialize, "    pursuit_timing::initializeExtraRows(app);\n" + initialize)
    return '#include "pursuit_timing.h"\n' + source

def unit_for(path):
    if path.name == "nfs3hp.cpp" or path.name == "nfs3hp.cpp.o":
        return None
    match = re.match(r"nfs3hp\.(\d+)\.", path.name)
    return int(match[1]) if match else -1


def patch_client(source, unit, read_pe):
    if unit in UNITS:
        source = patch(source, unit, read_pe)
    return patch_voice_timing(source, read_pe) if unit == 3 else source


def apply_host(command, generation, output, read_pe):
    verify_inventory(generation)
    command.insert(1, "-DNFS_PURSUIT_AUDIO_HOST=1")
    for unit in UNITS:
        original, = [part for part in command if isinstance(part, Path) and unit_for(part) == unit]
        basename = "nfs3hp" if unit is None else f"nfs3hp.{unit}"
        source = generation / f"{basename}.cpp" if original.suffix == ".o" else original
        destination = output / f"{basename}.pursuit_audio.cpp"
        destination.write_text(patch(source.read_text(), unit, read_pe))
        command[command.index(original)] = destination
