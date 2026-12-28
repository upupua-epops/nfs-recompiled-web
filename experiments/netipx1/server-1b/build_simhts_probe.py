"""Link a separate simhts component using the existing headless WASM objects."""

import argparse
from hashlib import file_digest
import json
import os
from pathlib import Path
import re
import runpy
import shlex
import struct
import subprocess
import sys


def sha256(path):
    with path.open("rb") as stream:
        return file_digest(stream, "sha256").hexdigest()


def compact_host_method_registration(source):
    # Keep the guest entries and their order. Compiling thousands of expanded
    # std::string constructions in one WASM function costs seconds and
    # temporary gigabytes during dedicated HOST startup.
    lines = source.splitlines(keepends=True)
    registrations = [i for i, line in enumerate(lines) if line.lstrip().startswith('registerMethod(')]
    if not registrations or registrations != list(range(registrations[0], registrations[-1] + 1)):
        raise ValueError('Expected one consecutive HOST method registration block')
    first, last = registrations[0], registrations[-1] + 1
    row = re.compile(r'    registerMethod\((0x[0-9a-f]+), \{("[^"\n]+"), (&[^\n]+)\}\);\n')
    table = []
    for line in lines[first:last]:
        entry = row.fullmatch(line)
        if entry is None:
            raise ValueError(f'Unexpected generated HOST method registration: {line.strip()}')
        address, name, callback = entry.groups()
        table.append(f'        {{{address}, {name}, {callback}}},\n')
    return ''.join(lines[:first] + [
        '    static constexpr struct {\n',
        '        x86::reg32 address;\n',
        '        const char* name;\n',
        '        win32::MethodPtr callback;\n',
        '    } methods[] = {\n',
        *table,
        '    };\n',
        '    for (const auto& entry : methods)\n',
        '        registerMethod(entry.address, {entry.name, entry.callback});\n',
    ] + lines[last:])


def pe_reader(path):
    image = path.read_bytes()
    pe, = struct.unpack_from("<I", image, 60)
    count, = struct.unpack_from("<H", image, pe + 6)
    optional_size, = struct.unpack_from("<H", image, pe + 20)
    base, = struct.unpack_from("<I", image, pe + 24 + 28)
    sections = [
        struct.unpack_from("<III", image, pe + 24 + optional_size + index * 40 + 12)
        for index in range(count)
    ]

    def read(address, size):
        for rva, length, offset in sections:
            delta = address - base - rva
            if 0 <= delta and delta + size <= length:
                return image[offset + delta:offset + delta + size]
        raise ValueError(f"no original bytes at 0x{address:x}")

    return read


def preserve_x87_copy_integers(routine):
    # This PE-verified routine uses x87 only to transfer signed qwords.
    # Mirror those stack slots as integers while keeping the guest push,
    # exchange and pop sequence. The generic FPU representation stays intact.
    routine = routine.replace("\n{\n", "\n{\n    x86::reg64 copyStack[8]{};\n", 1)
    load = (r"(    // [^\n]* -fild qword ptr [^\n]*\n)"
            r"    cpu\.fpu\.push\(x86::Float\(x86::sreg64\(app->getMemory<x86::reg64>\(([^;\n]+?)\)\)\)\);")
    routine, loads = re.subn(load, lambda m: m[1] +
        "    {\n"
        f"        const x86::reg64 word = app->getMemory<x86::reg64>({m[2]});\n"
        "        cpu.fpu.push(x86::Float(x86::sreg64(word)));\n"
        "        copyStack[cpu.fpu.count & 7] = word;\n"
        "    }", routine)
    exchange = r"(    // [^\n]* -fxch st\(([13])\)\n    \{\n)"
    routine, exchanges = re.subn(exchange, lambda m: m[1] +
        "        const auto top = cpu.fpu.count & 7;\n"
        f"        const auto other = (cpu.fpu.count - {m[2]}) & 7;\n"
        "        std::swap(copyStack[top], copyStack[other]);\n", routine)
    store = (r"(    // [^\n]* -fistp qword ptr [^\n]*\n"
             r"    app->getMemory<x86::reg64>\([^;\n]+?\) = )"
             r"x86::reg64\(x86::sreg64\(cpu\.fpu\.rndint\(\)\)\);")
    routine, stores = re.subn(store, lambda m: m[1] + "copyStack[cpu.fpu.count & 7];", routine)
    if (loads, exchanges, stores) != (21, 8, 21):
        raise ValueError(f"unexpected x87 copy instructions: {loads}/{exchanges}/{stores}")
    return routine


def wrap_scene_draws(source, read_pe, sites=None):
    marker = re.compile(
        r"^    // (00[0-9a-f]{6})  (ff15[0-9a-f]{8}) +[-+]call dword ptr \[0x(9ef9(?:4c|60|74))\]\n"
        r"    cpu.ip = app->getMemory<x86::reg32>\(x86::reg32\(([0-9]+)\) /\* 0x\3 \*/\);\n"
        r"    cpu.esp -= 4;\n    app->dynamic_call\(cpu.ip, cpu\);\n"
        r"    if \(cpu.terminate\) return;", re.MULTILINE)

    checked = []

    def wrap(match):
        site, raw, slot, decimal = match.groups()
        if sites is not None and int(site, 16) not in sites:
            return match[0]
        call = b"\xff\x15" + int(slot, 16).to_bytes(4, "little")
        if int(slot,16) != int(decimal) or call.hex() != raw or read_pe(int(site,16), 6) != call:
            raise ValueError(f"unexpected scene emitter at {site}")
        checked.append(int(site, 16))
        return (f"    if (!frdprobe::prepareSceneGeometry(app, cpu, 0x{slot}, 0x{site})) {{\n"
                + match[0] + "\n    }")

    candidates = re.findall(r"^    // 00[0-9a-f]{6}  ff15[0-9a-f]{8} +[-+]call dword ptr "
                            r"\[0x9ef9(?:4c|60|74)\]$", source, re.MULTILINE)
    source = marker.sub(wrap, source)
    if not checked or (sites is None and len(checked) != len(candidates)) or (
            sites is not None and sorted(checked) != sorted(sites)):
        raise ValueError("scene producer translation coverage changed")
    print(f"[scene-emission-pe] checked CALL encodings={len(checked)}", flush=True)
    return '#include "scene_emission_scope.h"\n' + source


def wrap_scene_calls(source, read_pe, overlay=False):
    scopes = [(site, 0x4bc470) for site in (0x4bc6d8, 0x4bc712, 0x4bc772)]
    if overlay:
        scopes.append((0x4bc43c, 0x482620))
    for site, target in scopes:
        expected = b"\xe8" + (target - (site + 5)).to_bytes(4, "little", signed=True)
        if expected != read_pe(site, 5):
            raise ValueError(f"unexpected scene call at {site:x}")
        marker = re.compile(
            rf"^    // {site:08x}  {expected.hex()} +-call {target:#x}\n"
            rf"    cpu.esp -= 4;\n    sub_{target:x}\(app, cpu\);\n"
            r"    if \(cpu.terminate\) return;", re.MULTILINE)
        source, replaced = marker.subn(
            lambda match: "    {\n    frdprobe::WorldSceneEmission scene(app, cpu);\n"
                          + match[0] + "\n    }", source)
        if not replaced or (target == 0x482620 and replaced != 3):
            raise ValueError(f"missing scene scope at {site:x}")
    return '#include "scene_emission_scope.h"\n' + source


def wrap_hud_emission(source, read_pe, unit):
    if unit == 29:
        site, raw, aliases = 0x4bc3f2, "e80967fcff", 3
        call = (f"    // {site:08x}  {raw}             -call 0x482b00\n"
                "    cpu.esp -= 4;\n    sub_482b00(app, cpu);\n    if (cpu.terminate) return;")
        replacement = "    {\n    frdprobe::WorldHudEmission hud(app, cpu);\n" + call + "\n    }"
    else:
        site, slot = {25: (0x49bf90, 0x9ef90c), 30: (0x4c2086, 0x9ef930)}[unit]
        raw = "ff15" + slot.to_bytes(4, "little").hex()
        aliases = 1
        call = (f"    // {site:08x}  {raw}           -call dword ptr [{slot:#x}]\n"
                f"    cpu.ip = app->getMemory<x86::reg32>(x86::reg32({slot}) /* {slot:#x} */);\n"
                "    cpu.esp -= 4;\n    app->dynamic_call(cpu.ip, cpu);\n    if (cpu.terminate) return;")
        replacement = (f"    if (!frdprobe::prepareHudMesh(app, cpu, {slot:#x})) {{\n" + call + "\n    }")
    if source.count(call) != aliases or read_pe(site, len(raw) // 2).hex() != raw:
        raise ValueError(f"unexpected HUD CALL at {site:x}")
    return '#include "scene_emission_scope.h"\n' + source.replace(call, replacement)


def instrument_native_race(source, read_pe, unit, comparison=False):
    if unit == 23:
        hooks = {0x48f550: ("53", """    server_1b_input::NativeSample stimulus(app->getMemory<uint32_t>(0x79c4ac),
        app->getMemory<uint32_t>(0x7d3680)!=0, app->getMemory<uint16_t>(0x7a2276)==2 &&
        app->getMemory<uint16_t>(0x7a2278)==0 && app->getMemory<uint32_t>(0x7a22e4)==1 &&
        app->getMemory<uint32_t>(0x6fd514)==2);
""")}
        header = '<lib/server_1b_input.h>'
        if comparison:
            raw, hook = hooks[0x48f550]
            hooks[0x48f550] = (raw, hook.replace('app->getMemory<uint32_t>(0x79c4ac)',
                                        'server_1c::nextInputOrdinal(app, 0)')
                                   .replace('==2);', '==2, 0);'))
    else:
        hooks = {
            0x4c48d0: ("53", "    server_1b::Scope serverTick(app);\n"),
            0x4c60c0: ("53", "    server_1b::input(app);\n"),
            0x4c4abb: ("c3", "    serverTick.returned();\n"),
        }
        header = '"server_1b_observer.h"'
    for site, (raw, hook) in hooks.items():
        marker = f"    // {site:08x}  {raw} "
        if read_pe(site, len(raw) // 2).hex() != raw or source.count(marker) != 1:
            raise ValueError(f"unexpected native input/tick site {site:x}")
        source = source.replace(marker, hook + marker)
    extra = '#include "server_1c_state.h"\n' if comparison and unit == 23 else ''
    return f'#include {header}\n' + extra + source


def instrument_authority(source, read_pe, unit):
    if unit == 14:
        for site, raw in ((0x44b230, "53"), (0x44b45c, "89c2"), (0x44b483, "8945f0")):
            marker = f"    // {site:08x}  {raw} "
            if source.count(marker) != 1 or read_pe(site, len(raw) // 2).hex() != raw:
                raise ValueError(f"unexpected authority menu site {site:x}")
            source = source.replace(marker, f"    server_2a::observeMenu(app, cpu, {site:#x});\n" + marker)
        site, raw = 0x44b45c, "89c2"
        marker = f"    // {site:08x}  {raw} "
        if (source.count(marker) != 1 or read_pe(site, 2).hex() != raw
                or read_pe(0x53a9cc, 8) != b"racenow\0"):
            raise ValueError("unexpected native Race action")
        action = """
    if (cpu.ax == 13 && server_2a::takeStart(app, cpu)) {
        const auto eax = cpu.eax, edx = cpu.edx, ebx = cpu.ebx, ip = cpu.ip;
        const auto flags = cpu.flags;
        const uint32_t page = app->getMemory<uint32_t>(0x559230);
        cpu.eax = page;
        cpu.edx = 0x53a9cc;
        cpu.esp -= 4;
        sub_442a40(app, cpu);
        if (cpu.terminate) return;
        const uint32_t raceButton = cpu.eax;
        const uint32_t callback = server_2a::raceButtonCallback(app, raceButton);
        if (callback) {
            cpu.edx = page;
            cpu.ebx = 13;
            cpu.ip = callback;
            cpu.esp -= 4;
            app->dynamic_call(cpu.ip, cpu);
            if (cpu.terminate) return;
            cpu.edx = edx;
            cpu.ebx = ebx;
            cpu.ip = ip;
            cpu.flags = flags;
            std::printf("[server-2a-native-race-action] result=%u\\n", uint32_t(cpu.eax));
            goto L_0x0044b483;
        }
        cpu.eax = eax;
        cpu.edx = edx;
        cpu.ebx = ebx;
        cpu.ip = ip;
        cpu.flags = flags;
    }
"""
        source = source.replace(marker, action + marker)
        for site, raw, publication in (
            (0x44aa9b, "e850faffff", "e89be60800"),
            (0x44b767, "e884edffff", "e8b7d90800"),
        ):
            call = (f"    // {site:08x}  {raw}             -call 0x44a4f0\n"
                    "    cpu.esp -= 4;\n    sub_44a4f0(app, cpu);\n    if (cpu.terminate) return;")
            if source.count(call) != 1 or read_pe(site, 5).hex() != raw:
                raise ValueError(f"unexpected original frontend transition {site:x}")
            publish_site = 0x44aaa0 if site == 0x44aa9b else 0x44b784
            publish = f"    // {publish_site:08x}  {publication} "
            if source.count(publish) != 1 or read_pe(publish_site, 5).hex() != publication:
                raise ValueError(f"unexpected frontend publication {publish_site:x}")
            source = source.replace(call, """    {
    frdprobe::FrontendSceneEmission emission(app, cpu,
        app->getMemory<uint32_t>(0x6fd3b0) == 1 && !app->getMemory<uint32_t>(0x7a22e0));
""" + call).replace(publish, "    }\n" + publish)
        return '#include "../server-2a/authority.h"\n' + source
    if unit == 7:
        return instrument_replay(source, read_pe, 7).replace(
            '"server_1c_state.h"', '"../server-2a/authority.h"').replace(
            "server_1c::observeReplayDecode", "server_2a::observeDecode")
    if unit == 30:
        source = instrument_replay(source, read_pe, 30).replace(
            '"server_1c_state.h"', '"../server-2a/exports.h"').replace(
            "server_1c::inputSource", "server_2a::inputSource")
        for site, raw, hook in ((0x4c48d0, "53", "server_2a::Scope authTick(app);"),
                                 (0x4c4abb, "c3", "authTick.returned();")):
            marker = f"    // {site:08x}  {raw} "
            if source.count(marker) != 1 or read_pe(site, 1).hex() != raw:
                raise ValueError(f"unexpected authority tick site {site:x}")
            source = source.replace(marker, f"    {hook}\n" + marker)
        return source
    marker = "    // 004a3ee8  31d2 "
    if source.count(marker) != 1 or read_pe(0x4a3ee8, 2) != bytes.fromhex("31d2"):
        raise ValueError("unexpected native frontend dispatch")
    return '#include "../server-2a/authority.h"\n' + source.replace(
        marker, "    server_2a::observeLaunch(app, cpu);\n" + marker)


def instrument_local_restore(source, read_pe, unit):
    sites = {
        7: [(0x42ce8f, "8aa189000000", "if (server_2c::skipSharedCar(app, cpu)) goto L_0x0042cfdb;"),
            (0x42cfe1, "e8fa030000", "if (!server_2c::skipSharedSort(app, cpu)) {"),
            (0x42cfe6, "89ec", "}")],
        26: [
            (0x4a2e20, "53", "server_2c::Orientation orientation(app, cpu);"),
            (0x4a2f03, "c3", "orientation.returned();"),
            (0x4a2885, "e816f9ffff", "server_2c::observeTerrain(app, cpu);"),
        ],
        29: [],
        30: [
            (0x4c48d0, "53", """server_2c::setCommands();
    server_2c::captureLocalCheckpoint(app, cpu);
#ifdef SERVER_2C_EMBED_KERNEL
    if (server_2c::directStep) server_2c::probeDetachedKernel(app, cpu);
#endif
#ifdef SERVER_2C_CHECKPOINT_WITNESS
    server_2c::witnessCheckpoint(app, cpu, server_2c::command);
#endif
    if (server_2c::runDirectStep(app, cpu)) {
        if (!cpu.terminate) {
            authTick.returned();
            serverTick.returned();
            cpu.esp += 4;
        }
        return;
    }"""),
            (0x4c4abb, "c3", """#ifdef SERVER_2C_CHECKPOINT_WITNESS
    server_2c::witnessCheckpointReturn(app);
#endif"""),
            (0x4c4c07, "e8b46ef8ff", "server_2c::observePause(app, cpu, 0x4c4c07);"),
            (0x4c4c0c, "e80f0b0000", "server_2c::observePause(app, cpu, 0x4c4c0c);"),
        ],
    }[unit]
    for site, raw, hook in sites:
        marker = f"    // {site:08x}  {raw} "
        if source.count(marker) != 1 or read_pe(site, len(raw) // 2).hex() != raw:
            raise ValueError(f"unexpected local car replay observation site {site:x}")
        source = source.replace(marker, f"    {hook}\n" + marker)
    prefix = '#include "../server-2c/local_dispatch_probe.h"\n'
    if unit == 29:
        call = (
            "    // 004be3c1  ff530c                 -call dword ptr [ebx + 0xc]\n"
            "    cpu.ip = app->getMemory<x86::reg32>(cpu.ebx + x86::reg32(12) /* 0xc */);\n"
            "    cpu.esp -= 4;\n    app->dynamic_call(cpu.ip, cpu);\n    if (cpu.terminate) return;"
        )
        if source.count(call) != 1 or read_pe(0x4be3c1, 3).hex() != "ff530c":
            raise ValueError("unexpected native physics dispatch")
        source = source.replace(call, """
    {
        const server_2c::DispatchProbe dispatch(app, cpu);
        if (!dispatch.skip()) {
""" + call + """
            dispatch.returned(cpu);
        }
    }""")
    calls = {7: (0x430cbd, "e8bee5ffff", 0x42f280, "CarContact"),
             26: (0x4a2b5c, "e87ff1ffff", 0x4a1ce0, "GroundContact")}
    if unit in calls:
        site, raw, dest, observer = calls[unit]
        call = (f"    // {site:08x}  {raw}             -call 0x{dest:x}\n"
                f"    cpu.esp -= 4;\n    sub_{dest:x}(app, cpu);\n    if (cpu.terminate) return;")
        if source.count(call) != 1 or read_pe(site, 5).hex() != raw:
            raise ValueError(f"unexpected contact CALL {site:x}")
        source = source.replace(call, f"    {{\n    const server_2c::{observer} contact(app, cpu);\n"
                                + call + "\n    contact.returned();\n    }")
    if unit == 30:
        prefix += """
#include "server_1c_state.h"
#include "../server-2c/native_local_step.h"
#ifdef SERVER_2C_EMBED_KERNEL
namespace server_2c { void probeDetachedKernel(win32::WinApplication*, const x86::CPU&); }
#endif
#ifdef SERVER_2C_CHECKPOINT_WITNESS
namespace server_2c {
    void witnessCheckpoint(win32::WinApplication*, const x86::CPU&, uint32_t (*)(unsigned, unsigned));
    void witnessCheckpointReturn(win32::WinApplication*);
}
#endif
extern "C" EMSCRIPTEN_KEEPALIVE int nfs_server_2c_config(
    unsigned tick, unsigned source, unsigned steering, unsigned begin, unsigned end, unsigned peer,
    unsigned hold, unsigned capture, unsigned late, unsigned correct, unsigned shared, unsigned direct)
{
    if (server_2a::published.load() || peer > 1 || hold > 1 || capture > 1 ||
        late > capture || correct > late || shared > hold || direct > shared || direct > correct ||
        (hold && (tick || steering || peer)) || (capture && !hold) ||
        (steering && (steering > 127 || begin < 525 || end <= begin || end > 825)) ||
        ((tick || source) && (source < server_2c::first || source >= tick || tick > server_2c::last)))
        return 0;
#ifndef SERVER_2C_CORRECTION
    if (correct) return 0;
#endif
    server_1c::trialSeed.store(197);
    server_2c::restoreTick = tick;
    server_2c::sourceTick = source;
    server_2c::contactSteering = steering;
    server_2c::contactTurnBegin = begin;
    server_2c::contactTurnEnd = end;
    server_2c::peerAccelerates = peer == 1;
    server_2c::holdOtherCars = hold == 1;
    server_2c::captureCapsule = capture == 1;
    server_2c::lateThrottle = late == 1;
    server_2c::applyCapsule = correct == 1;
    server_2c::isolateShared = shared == 1;
    server_2c::directStep = direct == 1;
    return 1;
}
"""
    return prefix + source


def write_local_correction(path, output):
    observed = json.loads(path.read_text())
    if observed["tick"] != 641 or observed["model"]:
        raise ValueError("expected audited checkpoint before turn with stable model block")
    # Only numeric fields from the measured replay fixture. In particular,
    # keep the four native contact records and their live references intact.
    ranges = (
        (0x10, 0x18), (0x94, 0xec), (0x108, 0x110), (0x158, 0x158), (0x190, 0x1e0),
        (0x21c, 0x228), (0x298, 0x298), (0x2b8, 0x2b8), (0x2e8, 0x2fc),
        (0x4e0, 0x500), (0x590, 0x590), (0x5a4, 0x5d4), (0x7b8, 0x7f0),
        (0x920, 0x958), (0x978, 0x98c),
    )
    fields = []
    for row in observed["car"]:
        offset, old, value = (int(row[key], 16) for key in ("offset", "stale", "official"))
        if not any(first <= offset <= last for first, last in ranges):
            continue
        if offset % 4 or not (0 <= old <= 0xffffffff and 0 <= value <= 0xffffffff) or old == value:
            raise ValueError(f"invalid replay word at {offset:#x}")
        if offset not in (0x10, 0x14, 0x18, 0x978, 0x97c, 0x980, 0x984, 0x988, 0x98c):
            if any(0x400000 <= word < 0x10000000 for word in (old, value)):
                raise ValueError(f"possible reference in correction at {offset:#x}")
        fields.append((offset, old, value))
    if len(fields) != 87 or len({offset for offset, _, _ in fields}) != len(fields):
        raise ValueError("unexpected number of audited scalar words")
    output.write_text(
        "constexpr unsigned correctionTick = 641;\n"
        f"constexpr std::array<CorrectionWord, {len(fields)}> correction{{{{\n"
        + "".join(f"    {{{offset:#x}, {old:#010x}u, {value:#010x}u}},\n" for offset, old, value in fields)
        + "}};\n"
    )


def instrument_replay(source, read_pe, unit):
    if unit == 30:
        site, raw = 0x4c685d, "f2a5"
        old = ("    // 004c685d  f2a5                   -movsd dword ptr es:[edi], dword ptr [esi]\n"
               "    while (cpu.ecx)\n    {\n"
               "        app->getMemory<x86::reg32>(cpu.ees + cpu.edi) = app->getMemory<x86::reg32>(cpu.esi);")
        new = old.replace("= app->getMemory<x86::reg32>(cpu.esi)", "= server_1c::inputSource(app, cpu)")
    elif unit == 7:
        site, raw = 0x431462, "a0a9c47900"
        old = "    // 00431462  a0a9c47900 "
        new = "    server_1c::observeReplayDecode(app, cpu);\n" + old
    else:
        raise ValueError(f"unexpected replay unit: {unit}")
    if read_pe(site, len(raw) // 2).hex() != raw or source.count(old) != 1:
        raise ValueError(f"unexpected native replay site {site:x}")
    return '#include "server_1c_state.h"\n' + source.replace(old, new)


def instrument_comparison_setup(source, read_pe, unit):
    sites = {
        20: [(0x472431, "a3b4d36f00", 2), (0x472af0, "a3b4d36f00", 2),
             (0x473274, "a3b4d36f00", 1)],
        21: [(0x474cc2, "e827c10600", 1), (0x474c81, "5d", 1)],
        25: [(0x49ab0b, "a310f97900", 1), (0x49a893, "a3b4d36f00", 1)],
        26: [(0x4a36c1, "e828d70300", 2)],
        30: [(0x4c46be, "e80d2bf7ff", 1), (0x4c61ce, "e80dfffdff", 1)],
    }[unit]
    for site, raw, count in sites:
        marker = f"    // {site:08x}  {raw} "
        if read_pe(site, len(raw) // 2).hex() != raw or source.count(marker) != count:
            raise ValueError(f"unexpected comparison setup site {site:x}")
        if unit == 20:
            hook = f"seedSource(cpu, {site:#x})"
        elif site == 0x4c61ce:
            hook = "observeInputSubmission(app, cpu)"
        else:
            hook = f"observeSeed(app, cpu, {site:#x})"
        source = source.replace(marker, f"    server_1c::{hook};\n" + marker)
    return '#include "server_1c_state.h"\n' + source


def instrument_comparison_callbacks(source, read_pe):
    marker = "    // 004be3c1  ff530c "
    if read_pe(0x4be3c1, 3).hex() != "ff530c" or source.count(marker) != 1:
        raise ValueError("unexpected simulation callback dispatch")
    return '#include "server_1c_state.h"\n' + source.replace(
        marker, "    server_1c::observeCallback(app, cpu);\n" + marker)


def instrument_world_loop(source, read_pe, rng_replay=False, forecast=False):
    opening = "void Application::sub_4c4e40(WinApplication* app, x86::CPU& cpu)\n{\n"
    condition = ("!server_3a::allowCommittedTick(app,committedBudget,cpu.flags.sf == cpu.flags.of)" if forecast
                 else "cpu.flags.sf != cpu.flags.of")
    due = ("    // 004c52cc  0f8c9c010000           -jl 0x4c546e\n"
           f"    if ({condition})\n")
    if source.count(opening)!=1 or source.count(due)!=1 or read_pe(0x4c52cc,6).hex()!="0f8c9c010000":
        raise ValueError("unexpected world timer branch")
    implementation = "WorldForecast" if forecast else "LoopTrial"
    source = source.replace(opening,opening+f"    server_3a::{implementation} loopTrial(app,cpu);\n")
    source = source.replace(due,due.replace(f"if ({condition}", f"if (!loopTrial.active() && {condition}"))
    hooks = (
        (0x4c52c0, "8b1dac367d00", "enter()"),
        (0x4c545c, "ff05b0367d00", "tail()"),
        (0x4c530c, "833d4cd97c0000", 'beforeExternal("alternate-world-mode")'),
        (0x4c53a7, "e8f433f5ff", 'beforeExternal("native-mode-change")'),
        (0x4c540a, "31d2", 'beforeExternal("result-transition")'),
        (0x4c5467, "31c0", 'beforeExternal("world-mode-exit")'),
        (0x4c546e, "833d74367d0000", 'beforeExternal("presentation-boundary")'),
    )
    if rng_replay:
        hooks += ((0x4c53d7, "e8e42d0000", "worldEntry()"),)
    for site, raw, body in hooks:
        marker = f"    // {site:08x}  {raw} "
        if source.count(marker)!=1 or read_pe(site,len(raw)//2).hex()!=raw:
            raise ValueError(f"unexpected world loop site {site:x}")
        source = source.replace(marker,f"    loopTrial.{body};\n"+marker)
    if forecast:
        audio = ("    // 004c4ab0  e85bc9f4ff             -call 0x411410\n"
                 "    cpu.esp -= 4;\n    sub_411410(app, cpu);\n    if (cpu.terminate) return;")
        if source.count(audio)!=1 or read_pe(0x4c4ab0,5).hex()!="e85bc9f4ff":
            raise ValueError("unexpected forecast audio-tail site")
        source = source.replace(audio,"    if (!server_3a::replayingTrial) {\n"+audio+"\n    }")
        begin = source.index(opening)
        end = source.index("\n}",begin)
        loop = source[begin:end]
        # The translated calls already propagate CPU termination. Consume the
        # private cancellation before it can return from the real world loop.
        for site,raw in ((0x4c52d4,"e807fbffff"), (0x4c52f1,"e8aa140000"),
                         (0x4c53d7,"e8e42d0000"), (0x4c53e1,"e8eaf4ffff")):
            marker = f"    // {site:08x}  {raw} "
            if loop.count(marker)!=1 or read_pe(site,len(raw)//2).hex()!=raw:
                raise ValueError(f"unexpected forecast cancellation boundary {site:x}")
        loop = loop.replace("    if (cpu.terminate) return;",
                            "    if (cpu.terminate) {\n"
                            "        if (loopTrial.cancelled()) goto L_0x004c52c0;\n"
                            "        return;\n    }")
        source = source[:begin]+loop+source[end:]
        return '#include "../server-3a/world_forecast.h"\n' + source
    return '#include "../server-3a/world_loop_trial.h"\n' + source


def instrument_world_playback(source, read_pe):
    opening = "void Application::sub_4c4e40(WinApplication* app, x86::CPU& cpu)\n{\n"
    outer = "    // 004c4e84  833d9c367d0000         +cmp dword ptr [0x7d369c], 0\n"
    branch = ("    // 004c52cc  0f8c9c010000           -jl 0x4c546e\n"
              "    if (cpu.flags.sf != cpu.flags.of)\n")
    first_view = ("    // 004c5475  7517                   -jne 0x4c548e\n"
                  "    if (!cpu.flags.zf)\n")
    for marker,address,raw in ((outer,0x4c4e84,"833d9c367d0000"), (branch,0x4c52cc,"0f8c9c010000"),
                               (first_view,0x4c5475,"7517")):
        if source.count(marker)!=1 or read_pe(address,len(raw)//2).hex()!=raw:
            raise ValueError(f"unexpected committed playback boundary {address:x}")
    if source.count(opening)!=1:
        raise ValueError("unexpected committed playback entry")
    source = source.replace(opening,opening+"    unsigned committedBudget;\n")
    # EA jumps back here after each outer pass without returning to the caller.
    source = source.replace(outer,"    committedBudget = 8;\n"+outer)
    # A pending first row must not run the view in an otherwise unstarted race.
    source = source.replace(first_view,first_view.replace("!cpu.flags.zf)",
        "!cpu.flags.zf || server_3a::holdFirstView(app))"))
    return source.replace(branch,branch.replace("cpu.flags.sf != cpu.flags.of",
        "!server_3a::allowCommittedTick(app,committedBudget,cpu.flags.sf == cpu.flags.of)"))


def instrument_world_audio_tail(source, read_pe):
    # This call runs after collision handling, registered callbacks, the tick
    # increment and 0x4cde00. Keep it in the original committed execution.
    call = ("    // 004c4ab0  e85bc9f4ff             -call 0x411410\n"
            "    cpu.esp -= 4;\n    sub_411410(app, cpu);\n    if (cpu.terminate) return;")
    if source.count(call)!=1 or read_pe(0x4c4ab0,5).hex()!="e85bc9f4ff":
        raise ValueError("unexpected per-tick audio tail")
    source = source.replace(call, """#ifdef SERVER_3A_RNG_REPLAY
    server_3a::visitBeforeFixtureAudio(app);
#endif
    if (!server_3a::replayingTrial) {
        const server_3a::RngPhase rngPhase("audio-tail");
        const server_3a::AudioTailTrial audioTail(app,cpu);
""" + call + "\n        audioTail.returned();\n    }")
    for site, raw, callee, phase in ((0x4c53e1,"e8eaf4ffff",0x4c48d0,"physics"),
                                     (0x4c547c,"e8ff71ffff",0x4bc680,"race-view")):
        call = (f"    // {site:08x}  {raw}             -call 0x{callee:x}\n"
                f"    cpu.esp -= 4;\n    sub_{callee:x}(app, cpu);")
        if source.count(call)!=1 or read_pe(site,5).hex()!=raw:
            raise ValueError(f"unexpected RNG phase caller at {site:x}")
        source = source.replace(call,
            f'    {{\n    const server_3a::RngPhase rngPhase("{phase}");\n'+call+"\n    }")
    return ('#include "../server-3a/world_audio_trial.h"\n#include "../server-3a/world_rng_trace.h"\n'
            '#ifdef SERVER_3A_RNG_REPLAY\n#include "../server-3a/world_rng_replay.h"\n#endif\n' + source)


def instrument_dedicated_command_clock(source, read_pe):
    def edit(pc, raw, before="", original=None, replacement=None):
        nonlocal source
        marker = f"    // {pc:08x}  {raw} "
        if source.count(marker) != 1 or read_pe(pc, len(raw)//2).hex() != raw:
            raise ValueError(f"unexpected dedicated command clock instruction at {pc:x}")
        if original is None:
            source = source.replace(marker, before + marker)
            return
        start = source.index("\n", source.index(marker))
        end = source.index("    // ", start + 1)
        block = source[start:end]
        if block.count(original) != 1:
            raise ValueError(f"unexpected translation of command clock instruction at {pc:x}")
        source = source[:start] + block.replace(original, replacement) + source[end:]

    edit(0x4c64ac, "e88ff0ffff", "    ipx17a::initializeHostCommandClock(app, cpu);\n")
    frame = "    cpu.esp -= 4;\n    sub_4c6530(app, cpu);\n    if (cpu.terminate) return;"
    edit(0x4c60fd, "e82e040000", original=frame, replacement=(
        "    {\n"
        "        ipx17a::HostClockWriteScope clock(ipx17a::useHostCommandClock(app, cpu) ? &cpu : nullptr);\n"
        + frame + "\n    }"))
    edit(0x4c6546, "8bb818577d00",
         original="cpu.edi = app->getMemory",
         replacement="if (ipx17a::hostClockWriter == &cpu) cpu.edi = ipx17a::hostClock.cursor;\n"
                     "    else cpu.edi = app->getMemory")
    # This is the native gate's producer/receiver discriminator. The caller's
    # own EBX remains -1 throughout 4c6530.
    edit(0x4c656b, "e870050000",
         "    if (ipx17a::hostClockWriter == &cpu) cpu.eax = 0;\n")
    edit(0x4c6b3f, "833df4d46f0000",
         original="tmp1 = app->getMemory<x86::reg32>(x86::reg32(7329012) /* 0x6fd4f4 */);",
         replacement=("tmp1 = ipx17a::hostClockWriter == &cpu || ipx17a::hostClockReceiver == &cpu "
                      "? 0u : uint32_t(app->getMemory<x86::reg32>(0x6fd4f4));"))
    edit(0x4c6b4c, "833d0c01560000",
         "    if (ipx17a::hostClockReceiver == &cpu) cpu.eax = 1; // Native remote branch.\n")
    edit(0x4c6b83, "8b1518577d00",
         original="cpu.edx = app->getMemory",
         replacement="if (ipx17a::hostClockWriter == &cpu || ipx17a::hostClockReceiver == &cpu)\n"
                     "        cpu.edx = ipx17a::hostClock.cursor;\n"
                     "    else cpu.edx = app->getMemory")
    # On native admission, advance exactly one period in the original
    # producer epilogue. A clock with no car has no command ring entry.
    edit(0x4c657e, "89d8",
         "    if (ipx17a::hostClockWriter == &cpu) {\n"
         "        cpu.edi = 1;\n"
         "        goto L_0x004c65ea;\n"
         "    }\n")
    edit(0x4c65ed, "01b818577d00",
         original="    (app->getMemory",
         replacement="    if (ipx17a::hostClockWriter == &cpu) ipx17a::hostClock.cursor += uint32_t(cpu.edi);\n"
                     "    else (app->getMemory")
    edit(0x4c687e, "8b1d18577d00",
         original="cpu.ebx = app->getMemory",
         replacement="if (ipx17a::useHostCommandClock(app, cpu)) cpu.ebx = ipx17a::hostClock.cursor;\n"
                     "    else cpu.ebx = app->getMemory")
    edit(0x4c613b, "a1d8367d00", "    ipx17a::recordHostClockCredit(app, cpu);\n")
    frame = "    cpu.esp -= 4;\n    sub_4c66a0(app, cpu);\n    if (cpu.terminate) return;"
    edit(0x4c625b, "e840040000", original=frame, replacement=(
        "    if (ipx17a::testCommandReceive && ipx17a::useHostCommandClock(app, cpu)) {\n"
        "        const int row = ipx17a::dedicatedCommandRow(app, cpu);\n"
        "        if (row < 0) ::stopDedicatedRacePrefix(app, cpu, 0x4c625b);\n"
        "        ipx17a::HostClockReceiveScope scope(cpu, uint16_t(cpu.eax));\n"
        "        cpu.eax = uint32_t(row);\n" + frame + "\n    } else {\n" + frame + "\n    }"))
    for pc, raw, register in ((0x4c66e6, "a118577d00", "eax"), (0x4c6700, "8b1518577d00", "edx")):
        edit(pc, raw, original=f"cpu.{register} = app->getMemory",
             replacement=f"if (ipx17a::hostClockReceiver == &cpu) cpu.{register} = ipx17a::hostClock.cursor;\n"
                         f"    else cpu.{register} = app->getMemory")
    edit(0x4c6790, "013c9d18577d00", "    ipx17a::recordRemoteCommand(app, cpu);\n")
    frame = "    cpu.esp -= 4;\n    sub_4a60e0(app, cpu);\n    if (cpu.terminate) return;"
    edit(0x4c61ce, "e80dfffdff", original=frame,
         replacement=frame + "\n    if (ipx17a::completedClockProbe(app, cpu))\n"
                             "        ::stopDedicatedRacePrefix(app, cpu, 0x4c61d3);")
    edit(0x4c4ab5, "5d", "    ::observeDedicatedVoicePresence(app, cpu);\n"
                         "    if (ipx17a::observeActiveWorld(app, cpu))\n"
                         "        ::stopDedicatedRacePrefix(app, cpu, 0x4c4ab5);\n")
    edit(0x4c54ae, "66833ddc227a0000", "    ipx17a::observeRaceVacancy(app, cpu);\n")
    # A vacant running race uses the native action handler without opening
    # the pause frontend. The normal frontend and action checks stay intact.
    edit(0x4c4fab, "7407", original="if (cpu.flags.zf)",
         replacement="if (cpu.flags.zf && !ipx17a::canCloseActiveVacantRace(app, cpu))")
    frame = "    cpu.esp -= 4;\n    sub_44bac0(app, cpu);\n    if (cpu.terminate) return;"
    edit(0x4c4c07, "e8b46ef8ff", original=frame,
         replacement="    if (!ipx17a::supplyActiveVacantRoomAction(app, cpu)) {\n" + frame + "\n    }")
    frame = "    cpu.esp -= 4;\n    sub_4c5720(app, cpu);\n    if (cpu.terminate) return;"
    edit(0x4c4c0c, "e80f0b0000", original=frame, replacement=(
        "    {\n        const bool restart = ::supplyCreatorRoomPause(app, cpu);\n"
        "        netipx1::DedicatedRestartScope scope(cpu, restart);\n"
        "#ifdef NFS_NETIPX_TOUCH_ROOM_AI\n        ::continueAfterCreatorQuit(app, cpu);\n#endif\n"
        "        ipx17a::supplyVacantRoomAction(app, cpu);\n" + frame + "\n    }"))
    edit(0x4c5475, "7517", original="if (!cpu.flags.zf)",
         replacement="if (!cpu.flags.zf || ipx17a::skipVacantFinalFrame(app, cpu))")
    frame = "    cpu.esp -= 4;\n    sub_4ceae0(app, cpu);\n    if (cpu.terminate) return;"
    edit(0x4c4a8d, "e84ea00000", original=frame, replacement=(
        "    {\n        const bool observeResult = ipx17a::watchControlledResult(app, cpu);\n" + frame +
        "\n        if (observeResult) ipx17a::observeControlledResult(app, cpu);\n    }"))
    frame = "    cpu.esp -= 4;\n    sub_4c6970(app, cpu);\n    if (cpu.terminate) return;"
    for site, opcode in ((0x4c5650, "e81b130000"), (0x4c5b3d, "e82e0e0000")):
        edit(site, opcode, original=frame, replacement=(
            "    {\n"
            "        const bool dedicated = ipx17a::testActiveRace && ipx17a::useHostCommandClock(app, cpu);\n"
            "        if (dedicated) {\n"
            "            NFS2_ASSERT(!ipx17a::hostPauseClock);\n"
            "            ipx17a::hostPauseClock = &cpu;\n"
            "        }\n"
            "        cpu.esp -= 4;\n"
            "        sub_4c6970(app, cpu);\n"
            "        if (dedicated) {\n"
            "            ipx17a::hostPauseClock = nullptr;\n"
            f"            std::printf(\"[ipx17a-pause-frontier] pc={site:x} cursor=%u target=%u\\n\",\n"
            "                        ipx17a::hostClock.cursor, uint32_t(cpu.eax));\n"
            "        }\n"
            "        if (cpu.terminate) return;\n"
            "    }"))
    edit(0x4c6973, "833df4d46f0000",
         original="tmp1 = app->getMemory<x86::reg32>(x86::reg32(7329012) /* 0x6fd4f4 */);",
         replacement="tmp1 = ipx17a::hostPauseClock == &cpu ? 0u : "
                     "uint32_t(app->getMemory<x86::reg32>(0x6fd4f4));")
    edit(0x4c6989, "a118577d00", original="cpu.eax = app->getMemory",
         replacement="if (ipx17a::hostPauseClock == &cpu) cpu.eax = ipx17a::hostClock.cursor;\n"
                     "    else cpu.eax = app->getMemory")
    return '#include "ipx17a_command_clock.h"\n' + source


def instrument_native_pause(source, read_pe):
    for site, raw in (
        (0x4c62a0, "53"), (0x4c63f0, "53"), (0x4c58d1, "e82a7ff6ff"),
        (0x4c5911, "e8ea7ef6ff"), (0x4c5573, "31d2"),
        (0x4c56c7, "e84413feff"), (0x4c4dc4, "e877c1faff"),
        (0x4c4c07, "e8b46ef8ff"), (0x4c4c0c, "e80f0b0000"), (0x4c4c37, "e844c3faff"),
    ):
        marker = f"    // {site:08x}  "
        if not read_pe(site, len(raw) // 2).hex() == raw or source.count(marker) != 1:
            raise ValueError(f"unexpected native pause site {site:x}")
        source = source.replace(marker, f"    frdprobe::observePauseNative(app, cpu, {site:#x});\n" + marker)
    return '#include "pause_surface_observer.h"\n' + source


def wrap_pause_presentation(source, read_pe):
    call = ("    // 004bc7ab  e820f6f8ff             -call 0x44bdd0\n"
            "    cpu.esp -= 4;\n    sub_44bdd0(app, cpu);\n    if (cpu.terminate) return;")
    if read_pe(0x4bc7ab, 5).hex() != "e820f6f8ff" or source.count(call) != 2:
        raise ValueError("unexpected pause presentation callsites")
    return '#include "scene_emission_scope.h"\n' + source.replace(call, """    {
    const bool paused = app->getMemory<uint32_t>(0x7d36a0) == 1;
    frdprobe::WorldSceneEmission shapes(app, cpu, paused);
    frdprobe::WorldHudEmission text(app, cpu, paused);
""" + call + "\n    }")


def wrap_frontend_presentation(source, read_pe):
    call = ("    // 0044b397  e854f1ffff             -call 0x44a4f0\n"
            "    cpu.esp -= 4;\n    sub_44a4f0(app, cpu);\n    if (cpu.terminate) return;")
    publish = "L_0x0044b3d4:\n    // 0044b3d4  e867dd0800             -call 0x4d9140"
    returned = "L_0x0044b3d9:\n    // 0044b3d9  837df000 "
    if (read_pe(0x44b397, 5).hex() != "e854f1ffff" or source.count(call) != 1
            or read_pe(0x44b3d4, 5).hex() != "e867dd0800" or source.count(publish) != 1
            or read_pe(0x44b3d9, 4).hex() != "837df000" or source.count(returned) != 1):
        raise ValueError("unexpected frontend presentation callsite or publication")
    source = source.replace(call, "    {\n    frdprobe::FrontendSceneEmission frontend(app, cpu);\n" + call)
    source = source.replace(returned, "L_0x0044b3d9:\n"
        "    frdprobe::observeFrontendProgress(app, cpu);\n    // 0044b3d9  837df000 ")
    return '#include "scene_emission_scope.h"\n' + source.replace(publish, "    }\n" + publish)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("archive", type=Path, help="checkout containing the existing headless experiment")
    cli.add_argument("pe", type=Path, help="original Modern Patch PE")
    cli.add_argument("output", type=Path, help="new isolated build directory")
    cli.add_argument('--headless-generation', type=Path, help='Fresh prepare-headless-probe.py output')
    cli.add_argument('--headless-objects', type=Path, help='Fresh headless object target output')
    cli.add_argument("--collision", action="store_true", help="exercise the original COL loader and its resources")
    cli.add_argument("--frd", action="store_true", help="continue COL into the original FRD prerequisites")
    cli.add_argument("--exact-x87-copy", action="store_true",
                     help="preserve 64-bit integer transfers in the isolated FRD probe")
    cli.add_argument("--cpu-textures", action="store_true", help="use the isolated CPU THRASH resource provider")
    cli.add_argument("--sfx-material", action="store_true", help="trace the original alternate material initialization")
    cli.add_argument("--live-ipx", action="store_true", help="link the existing IPX provider for the native Create probe")
    cli.add_argument("--ipx17a-core", type=Path, metavar="ARCHIVED_1B_CORE",
                     help="combine the 16B guest layout with the pinned headless core and inspect the role boundary")
    cli.add_argument("--separate-scene-emission", type=Path, metavar="MODERN_DRIVER_TRANSLATION",
                     help="retain Modern scene preparation and omit its final Glide submission")
    cli.add_argument("--separate-hud-emission", action="store_true",
                     help="retain the audited race HUD mesh producers and omit their Glide submission")
    cli.add_argument("--separate-overlay-emission", action="store_true",
                     help="retain the audited race overlay producers and omit their Glide submission")
    cli.add_argument("--native-race-input", action="store_true", help="enable the isolated race input and tick evidence")
    cli.add_argument("--native-pause-input", action="store_true", help="enable SDL keyboard events and pause evidence")
    cli.add_argument("--separate-pause-emission", action="store_true",
                     help="retain the original pause view and omit its audited Glide submissions")
    cli.add_argument("--separate-frontend-emission", action="store_true",
                     help="retain the Game Setup menu callbacks and separate the audited 640x480 view")
    cli.add_argument("--simulation-compare", action="store_true",
                     help="record NET-SERVER-1C and link the same core archive as the browser arm")
    cli.add_argument("--simulation-replay", type=Path, metavar="TAPE_DIRECTORY")
    cli.add_argument("--authority-offline", action="store_true")
    cli.add_argument("--authority-visual", action="store_true")
    cli.add_argument("--decoded-receipts", action="store_true")
    cli.add_argument("--checkpoint-layout", type=Path, action="append")
    cli.add_argument("--driving-checkpoint-layout", action="store_true")
    cli.add_argument("--world-playback", action="store_true")
    cli.add_argument("--world-forecast", action="store_true")
    cli.add_argument("--world-entry-journal", action="store_true")
    cli.add_argument("--world-rng-replay", action="store_true")
    cli.add_argument("--world-audio-tail-trial", action="store_true")
    cli.add_argument("--world-loop-trial", action="store_true")
    cli.add_argument("--world-page-restore", action="store_true")
    cli.add_argument("--world-thread-maps", action="store_true")
    cli.add_argument("--world-rewind-trial", action="store_true")
    cli.add_argument("--world-footprint", action="store_true")
    cli.add_argument("--browser-world-probe", type=Path, nargs=2, metavar=("STEERING", "WALL"))
    cli.add_argument("--driving-witness", action="store_true")
    cli.add_argument("--driving-tape", type=Path)
    cli.add_argument("--local-car-restore-probe", action="store_true")
    cli.add_argument("--local-car-correction", type=Path)
    cli.add_argument("--local-kernel-closure", type=Path)
    cli.add_argument("--checkpoint-witness", action="store_true")
    cli.add_argument('--ipx17a-lobby-capacity', action='store_true')
    cli.add_argument('--trace-ipx17a-shutdown', action='store_true')
    cli.add_argument("--ipx17b", action="store_true")
    cli.add_argument("--ipx-traffic-storage", action="store_true")
    cli.add_argument("--conversion-grid", action="store_true")
    cli.add_argument("--ipx18a-grid", action="store_true")
    cli.add_argument("--ipx18b-room-options", action="store_true")
    cli.add_argument("--touch-room-ai", action="store_true")
    cli.add_argument("--ipx17b-view-watch", action="store_true")
    cli.add_argument("--ipx17c-clock-trace", action="store_true")
    args = cli.parse_args()
    if args.ipx17a_lobby_capacity and not args.ipx17a_core:
        cli.error('--ipx17a-lobby-capacity requires --ipx17a-core')
    if args.trace_ipx17a_shutdown and not args.ipx17a_lobby_capacity:
        cli.error('--trace-ipx17a-shutdown requires the dedicated lobby profile')
    if args.ipx17a_core and not (args.live_ipx and args.sfx_material and not args.simulation_compare):
        cli.error("17A requires the original live IPX and CPU lobby profile")
    if args.local_car_correction and not args.local_car_restore_probe:
        cli.error("--local-car-correction requires the separate restore probe")
    if args.local_kernel_closure and not args.local_car_restore_probe:
        cli.error("--local-kernel-closure requires the separate restore probe")
    if args.checkpoint_witness and not args.local_kernel_closure:
        cli.error("--checkpoint-witness requires --local-kernel-closure")
    if args.local_car_restore_probe and (not args.authority_offline or args.simulation_compare):
        cli.error("--local-car-restore-probe requires the offline authority baseline")
    if args.authority_visual and not args.authority_offline:
        cli.error("--authority-visual requires --authority-offline")
    if args.decoded_receipts and not args.authority_offline:
        cli.error("--decoded-receipts requires --authority-offline")
    if args.checkpoint_layout and (not args.decoded_receipts or not args.authority_visual
                                   or args.local_car_restore_probe):
        cli.error("--checkpoint-layout requires the visual authority and receipt profiles")
    if args.world_playback and (not args.browser_world_probe or
                                (args.world_rewind_trial and not args.world_forecast) or args.world_entry_journal):
        cli.error("--world-playback requires the browser world without recording or stand-alone rewind probes")
    if args.world_forecast and (not (args.world_playback and args.world_rewind_trial and args.world_page_restore)
                                or args.world_loop_trial):
        cli.error("--world-forecast requires playback and the isolated page restore profile")
    if args.world_entry_journal and (not args.browser_world_probe or args.world_rewind_trial):
        cli.error("--world-entry-journal requires the original world profile without a private trial")
    if args.world_rng_replay and not args.world_audio_tail_trial:
        cli.error("--world-rng-replay requires the private audio-tail trial")
    if args.world_audio_tail_trial and not args.world_loop_trial:
        cli.error("--world-audio-tail-trial requires the private loop trial")
    if args.world_loop_trial and not args.world_page_restore:
        cli.error("--world-loop-trial requires the isolated page restore probe")
    if args.world_page_restore and not args.world_thread_maps:
        cli.error("--world-page-restore requires the observed thread mappings")
    if args.world_thread_maps and not args.world_rewind_trial:
        cli.error("--world-thread-maps requires the local rewind trial")
    if args.world_rewind_trial and (not args.world_footprint or args.decoded_receipts or args.checkpoint_layout):
        cli.error("--world-rewind-trial requires the isolated footprint without receipts or checkpoints")
    if args.world_footprint and not args.browser_world_probe:
        cli.error("--world-footprint requires --browser-world-probe")
    if args.browser_world_probe and not (args.authority_offline and args.authority_visual
                                           and args.driving_witness and not args.local_car_restore_probe):
        cli.error("--browser-world-probe requires the visual authority and driving witness")
    if args.driving_checkpoint_layout and not (args.checkpoint_layout and args.driving_witness):
        cli.error("--driving-checkpoint-layout requires a checkpoint layout and driving witness")
    if args.driving_witness and not args.authority_offline:
        cli.error("--driving-witness requires the authority profile")
    if args.driving_tape and not (args.checkpoint_witness and args.driving_witness):
        cli.error("--driving-tape requires checkpoint and driving witnesses")
    if args.authority_offline and not (args.live_ipx and args.native_pause_input):
        cli.error("--authority-offline requires the complete CPU loading profile")
    if args.simulation_replay and not args.simulation_compare:
        cli.error("--simulation-replay requires the known paired simulation build")
    if args.simulation_compare and not (args.native_race_input and args.exact_x87_copy):
        cli.error("--simulation-compare requires native race input and the verified x87 copy")
    if args.separate_hud_emission and not args.separate_scene_emission:
        cli.error("--separate-hud-emission requires --separate-scene-emission")
    if args.separate_overlay_emission and not args.separate_hud_emission:
        cli.error("--separate-overlay-emission requires --separate-hud-emission")
    if args.native_race_input and not args.live_ipx:
        cli.error("--native-race-input requires --live-ipx")
    if args.native_pause_input and not args.native_race_input:
        cli.error("--native-pause-input requires --native-race-input")
    if args.separate_pause_emission and not (args.separate_hud_emission and args.native_pause_input):
        cli.error("--separate-pause-emission requires the HUD split and native pause evidence")
    if args.separate_frontend_emission and not (args.separate_scene_emission and args.native_pause_input):
        cli.error("--separate-frontend-emission requires the scene split and native menu evidence")
    if args.exact_x87_copy and not args.frd:
        cli.error("--exact-x87-copy requires --frd")
    if args.cpu_textures and not (args.frd and args.exact_x87_copy):
        cli.error("--cpu-textures requires --frd --exact-x87-copy")
    if args.sfx_material and not args.cpu_textures:
        cli.error("--sfx-material requires --cpu-textures")
    if args.live_ipx and not args.sfx_material:
        cli.error("--live-ipx requires the frontend probe")
    if args.separate_scene_emission and not args.live_ipx:
        cli.error("--separate-scene-emission requires --live-ipx")
    if args.ipx_traffic_storage and not (args.ipx17b and args.live_ipx and args.frd and args.sfx_material):
        cli.error("--ipx-traffic-storage is for the dedicated HOST Loading component")
    if args.ipx18a_grid and not args.ipx17b:
        cli.error("--ipx18a-grid requires the dedicated HOST profile")
    if args.conversion_grid and not (args.ipx_traffic_storage and args.ipx18a_grid and args.ipx18b_room_options):
        cli.error("--conversion-grid requires the expanded dedicated race grid")
    if args.ipx17b and not args.ipx17a_lobby_capacity:
        cli.error("--ipx17b requires --ipx17a-lobby-capacity")
    if args.ipx17b_view_watch and not args.ipx17b:
        cli.error("--ipx17b-view-watch requires --ipx17b")
    if args.ipx17c_clock_trace and not (args.ipx17b and args.live_ipx):
        cli.error("--ipx17c-clock-trace requires the isolated 17B HOST")
    archive = args.archive.resolve()
    if bool(args.headless_generation) != bool(args.headless_objects):
        cli.error('--headless-generation and --headless-objects must be supplied together')
    generation = (args.headless_generation or archive / 'build/headless-bootstrap-generation-v1').resolve()
    object_directory = (args.headless_objects or archive /
        'build/headless-bootstrap-wasm-v1/CMakeFiles/nfs3_headless_probe.dir').resolve()
    checkout = Path(__file__).resolve().parents[3]
    # Match the transport's existing resource-mutex and audit ABI.
    core = (checkout / ("build/server-1b-loop/libnfs_core.a" if args.simulation_compare else
                        "build/server-1b/libnfs_core.a") if args.live_ipx
            else archive / "build/web-glide3-1080-v1/libnfs_core.a")
    if args.ipx17a_core:
        core = args.ipx17a_core.resolve(strict=True)
    pe_hash = sha256(args.pe)
    if pe_hash != "240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6":
        raise ValueError("unexpected Modern PE identity")
    headless_checkout = checkout if args.headless_generation else archive
    subprocess.run([sys.executable, "-B", headless_checkout / "scripts/prepare-headless-probe.py",
                    "--verify", generation], check=True)
    collision = args.collision or args.frd
    units = {5, 36, 49}
    if collision:
        units.update((4, 7))
    if args.frd:
        units.update((33, 38, 41, 46, 50))
    if args.sfx_material:
        units.update((6, 8, 10, 20, 21, 23, 24, 25, 26, 27, 30, 31, 32, 34, 35, 54))
    texts = {unit: (generation / f"nfs3hp.{unit}.cpp").read_text() for unit in units}
    read_pe = pe_reader(args.pe)

    def body(unit, entry, end="\n}"):
        source = texts[unit]
        start = source.index("{", source.index(f"void Application::sub_{entry:x}(")) + 1
        fragment = source[start:source.index(end, start)]
        rows = re.findall(r"// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]", fragment)
        if not rows or any(read_pe(int(pc, 16), len(raw) // 2) != bytes.fromhex(raw) for pc, raw in rows):
            raise ValueError(f"native body mismatch at 0x{entry:x}")
        print(f"[simhts-pe] entry=0x{entry:x} instructions={len(rows)}", flush=True)
        return fragment

    for unit, entry in ((5, 0x41e2f0), (5, 0x41e340), (36, 0x4e0ec0), (36, 0x4e1890)):
        body(unit, entry)
    if collision:
        for unit, entries in (
            (4, (0x41d8a0,)),
            (5, (0x41dcc0, 0x41de10, 0x41e180, 0x41e370, 0x41e3b0)),
            (7, (0x431320, 0x4313e0, 0x431420)),
        ):
            for entry in entries:
                body(unit, entry)
    prefix = body(49, 0x5158a0, "    // 005158e5 ")
    prefix = re.sub(r"(?<!::)sub_([0-9a-f]+)\(app, cpu\)", r"nfs3hp::Application::sub_\1(app, cpu)", prefix)
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    if args.separate_scene_emission:
        subprocess.run([sys.executable, "-B", str(Path(__file__).with_name("audit_emission_producer.py")),
                        str(args.pe.parent / "drivers/nglide/voodoo2a.dll"), "--fragments",
                        str(args.separate_scene_emission.resolve()), str(output / "scene_producer_fragments.h")],
                       check=True)
    (output / "simhts_crt_prefix.h").write_text(
        "// Original CRT caller prefix up to the call to WinMain.\n"
        "inline void enterSimhtsCrt(win32::WinApplication* app, x86::CPU& cpu) {"
        + prefix + "}\n"
    )
    objects = [obj for obj in sorted(object_directory.rglob("*.o"))
               if obj.name != "headless_main.cpp.o"]
    if not any(obj.name == "nfs3hp.5.cpp.o" for obj in objects):
        raise ValueError("original loader object unavailable")
    (output / "inputs.sha256").write_text("".join(f"{sha256(p)}  {p}\n" for p in [args.pe, core, *objects]))
    diagnostics = os.environ.get('NFS_DIAGNOSTICS') != 'OFF'
    options = ["-std=c++17", "-O2", "-pthread", "-msimd128", "-msse2", "-sUSE_SDL=3"]
    options.extend(["-g2"] if diagnostics else ["-DNFS_DIAGNOSTICS=0"])
    if args.driving_tape:
        subprocess.run([sys.executable,"-B",str(Path(__file__).resolve().parent.parent/
                        "server-2e/prepare_drive_tape.py"),str(args.driving_tape),str(output)],check=True)
        options += ["-DSERVER_2E_DRIVE_TAPE=1",f"-I{output}"]
    if args.browser_world_probe:
        subprocess.run([sys.executable, "-B", str(Path(__file__).resolve().parent.parent /
                        "server-3a/prepare_reference.py"), str(output), *map(str,args.browser_world_probe)],
                       check=True)
        options += ["-DSERVER_3A_BROWSER_WORLD_PROBE=1", f"-I{output}"]
    if args.world_footprint:
        base = (generation / "nfs3hp.cpp").read_text()
        imports = [int(address,16) for address in re.findall(r'registerMethod\((0x00400[0-9a-f]{3}),', base)]
        if len(imports) != len(set(imports)) or len(imports)<200:
            raise ValueError("unexpected platform import table")
        calls = "".join(f"    PlatformObserver<{address:#x}>::install(app);\n" for address in imports)
        (output/"server_3a_platform.generated.h").write_text(
            "inline void installPlatformObservers(win32::WinApplication* app)\n{\n"+calls+"}\n")
        options.append("-DSERVER_3A_WORLD_FOOTPRINT=1")
    if args.world_rewind_trial:
        options.append("-DSERVER_3A_REWIND_TRIAL=1")
    if args.world_rng_replay:
        options.append("-DSERVER_3A_RNG_REPLAY=1")
    if args.world_entry_journal:
        options.append("-DSERVER_3A_ENTRY_JOURNAL=1")
    if args.world_playback:
        options.append("-DSERVER_3A_WORLD_PLAYBACK=1")
    if args.world_forecast:
        options.append("-DSERVER_3A_LIVE_FORECAST=1")
    if args.world_thread_maps:
        options.append("-DSERVER_3A_THREAD_MAPS=1")
    if args.world_page_restore:
        options.append("-DSERVER_3A_PAGE_RESTORE=1")
    if args.local_car_correction:
        write_local_correction(args.local_car_correction, output / "server_2c_correction.generated.h")
        options.append("-DSERVER_2C_CORRECTION=1")
    if args.local_kernel_closure:
        kernel = args.local_kernel_closure.resolve()
        metadata = json.loads((kernel / "kernel-build.json").read_text())
        if (metadata["peSHA256"] != pe_hash or
                sha256(kernel / "server_2c_kernel.generated.h") != metadata["translatedSHA256"]):
            raise ValueError("isolated kernel generation identity mismatch")
        options += ["-DSERVER_2C_EMBED_KERNEL=1", "-fexceptions", "-fno-fast-math", f"-I{kernel}"]
    if args.checkpoint_witness:
        options.append("-DSERVER_2C_CHECKPOINT_WITNESS=1")
    if args.simulation_compare:
        options += ["-O3", "-DNDEBUG", "-DWITH_MMX", "-fno-fast-math", "-ffp-contract=off",
                    "-DSERVER_1C_COMPARE=1"]
    if args.authority_offline:
        options.append("-DSERVER_2A_AUTHORITY=1")
    if args.authority_visual:
        options.append("-DSERVER_2B_VISUAL=1")
    if args.decoded_receipts:
        options.append("-DSERVER_2C_DECODE_RECEIPTS=1")
    if args.checkpoint_layout:
        subprocess.run([sys.executable, "-B", str(Path(__file__).resolve().parent.parent /
                        "server-2c/build_checkpoint_ranges.py"), str(output), *map(str,args.checkpoint_layout),
                        *(["--driving-evidence"] if args.driving_checkpoint_layout else [])],
                       check=True)
        options.append("-DSERVER_2C_LIVE_CHECKPOINT=1")
        if args.driving_checkpoint_layout:
            options.append("-DSERVER_2E_CHECKPOINT_LAYOUT=1")
    if args.simulation_replay:
        tape = args.simulation_replay.resolve() / "server_1c_tape.generated.h"
        if not tape.is_file():
            raise ValueError("missing replay tape")
        options += ["-DSERVER_1C_REPLAY=1", f"-I{tape.parent}"]
    if collision:
        options.append("-DSERVER_1B_COL_PROBE=1")
    observed_sources = []
    if args.frd:
        for unit, entries in (
            (4, (0x41dbc0, 0x41dae0, 0x419b60, 0x41db10, 0x419c20, 0x419ab0)),
            (5, (0x41dc60, 0x41e420)),
            (33, (0x4d4080, 0x4d3f50, 0x4d3f66, 0x4d37a0, 0x4d3852)),
            (38, (0x4ea4f0,)),
            (41, (0x4f2e20, 0x4f2710, 0x4f26a0, 0x4f2620)),
            (46, (0x503281,)),
            (50, (0x517de0, 0x517f10, 0x518040)),
        ):
            for entry in entries:
                body(unit, entry)
        observed = texts[33]
        if args.sfx_material:
            def capture_fragment(unit, entry, begin, end):
                fragment = body(unit, entry, f"    // 00{end:x} ")
                fragment = fragment[fragment.index(f"    // 00{begin:x} "):]
                return re.sub(r"(?<!::)sub_([0-9a-f]+)\(app, cpu\)",
                              r"nfs3hp::Application::sub_\1(app, cpu)", fragment)

            roster = capture_fragment(25, 0x49acd0, 0x49acef, 0x49adf1)
            scene = capture_fragment(21, 0x474ca0, 0x474cb3, 0x474cd4)
            scene_tail = capture_fragment(21, 0x474ca0, 0x474cfa, 0x474d1c)
            track_tail = capture_fragment(34, 0x4dbbe0, 0x4dbc10, 0x4dbc45)
            car_prefix = capture_fragment(26, 0x4a33f0, 0x4a34c7, 0x4a34f2)
            world_prefix = capture_fragment(26, 0x4a33f0, 0x4a34f2, 0x4a3527)
            frontend_prefix = capture_fragment(26, 0x4a33f0, 0x4a33f0, 0x4a3470)
            module = capture_fragment(26, 0x4a3db0, 0x4a3de5, 0x4a3df2)
            for unit, entry in ((24, 0x494fa0), (24, 0x494fcc), (24, 0x494cb0),
                                (24, 0x495230), (30, 0x4beeb0), (30, 0x4bef9d), (30, 0x4c5e80),
                                (31, 0x4cc970),
                                (32, 0x4cdbd0), (32, 0x4cdb10), (32, 0x4cd6c0),
                                (32, 0x4cd350), (32, 0x4cd4e0), (32, 0x4cdaa0),
                                (35, 0x4df7a0), (54, 0x5246a0)):
                body(unit, entry)
            loading_flag = "    // 00494cf2 "
            if texts[24].count(loading_flag) != 2:
                raise ValueError("ambiguous native Loading flag producer")
            flag_path = output / "nfs3hp.24.observed.cpp"
            frontend_source = texts[24].replace(
                loading_flag, "    frdprobe::observeLoadingFlag(app, cpu);\n" + loading_flag)
            for site, witness in (("494e73", "observeLoadingBitmaps(app, cpu)"),
                                  ("494e78", "finishLoadingSlideTile()"),
                                  ("494e87", "observeLoadingSlideSite(0x494e87)"),
                                  ("494e8c", "forgetLoadingBitmap(0)"),
                                  ("494e99", "forgetLoadingBitmap(1)"),
                                  ("494ea4", "observeLoadingSlideSite(0x494ea4)"),
                                  ("494ec0", "observeLoadingSlideSite(0x494ec0)"),
                                  ("494ef0", "observeLoadingSlideSite(0x494ef0)"),
                                  ("494ef5", "observeLoadingSlideSite(0x494ef5)")):
                marker = f"    // 00{site} "
                if frontend_source.count(marker) != 2:
                    raise ValueError(f"ambiguous native Loading bitmap lifetime at {site}")
                frontend_source = frontend_source.replace(marker, f"    frdprobe::{witness};\n" + marker)
            flag_path.write_text('#include "world_init_observer.h"\n' + frontend_source)
            objects = [obj for obj in objects if obj.name != "nfs3hp.24.cpp.o"]
            observed_sources.append(flag_path)
            loading_source = texts[30]
            for site, hook in (("4beee3", "observeLoadingModeGuard(app, cpu)"),
                               ("4c5f05", "observeLoadingBarrier3(app, cpu)")):
                marker = f"    // 00{site} "
                if loading_source.count(marker) != 1:
                    raise ValueError(f"ambiguous native Loading witness {site}")
                loading_source = loading_source.replace(marker, f"    frdprobe::{hook};\n" + marker)
            loading_path = output / "nfs3hp.30.observed.cpp"
            loading_path.write_text('#include "world_init_observer.h"\n' + loading_source)
            objects = [obj for obj in objects if obj.name != "nfs3hp.30.cpp.o"]
            observed_sources.append(loading_path)
            queue_marker = "    // 004cc986 "
            if texts[31].count(queue_marker) != 1:
                raise ValueError("ambiguous native Loading input queue acquisition")
            queue_path = output / "nfs3hp.31.observed.cpp"
            queue_path.write_text('#include "world_init_observer.h"\n' + texts[31].replace(
                queue_marker, "    frdprobe::observeLoadingInputQueue(app, cpu);\n" + queue_marker))
            objects = [obj for obj in objects if obj.name != "nfs3hp.31.cpp.o"]
            observed_sources.append(queue_path)
            window_call = "    // 004cdb33 "
            if texts[32].count(window_call) != 1:
                raise ValueError("ambiguous native Loading window call at 0x4cdb33")
            window_source = texts[32].replace(window_call,
                "    frdprobe::checkLoadingWindowStyle(app, cpu);\n" + window_call)
            for site, count, call in (
                ("4cd520", 2, "frdprobe::observeLogicalHandle(app, cpu);"),
                ("4cdbc7", 1, "frdprobe::observeLogicalGeometry(app, cpu);"),
            ):
                marker = f"    // 00{site} "
                if window_source.count(marker) != count:
                    raise ValueError(f"ambiguous logical window witness {site}")
                window_source = window_source.replace(marker, f"    {call}\n" + marker)
            geometry_path = output / "nfs3hp.32.observed.cpp"
            if args.native_pause_input:
                marker = "    // 004cd2d0  53 "
                if window_source.count(marker) != 1 or read_pe(0x4cd2d0, 1).hex() != "53":
                    raise ValueError("unexpected native WndProc entry")
                window_source = '#include "pause_surface_observer.h"\n' + window_source.replace(
                    marker, "    frdprobe::observePauseWindowKey(app, cpu);\n" + marker)
            geometry_path.write_text('#include "world_init_observer.h"\n' + window_source)
            objects = [obj for obj in objects if obj.name != "nfs3hp.32.cpp.o"]
            observed_sources.append(geometry_path)
            body(34, 0x4d9140)
            present_source = texts[34]
            for site, hook in (("4d916b", "observeLoadingPresentWait(app, cpu)"),
                               ("4d9172", "observeLoadingPresentReturn(app, cpu)")):
                marker = f"    // 00{site} "
                if present_source.count(marker) != 1:
                    raise ValueError(f"ambiguous native Loading presentation witness {site}")
                present_source = present_source.replace(marker, f"    frdprobe::{hook};\n" + marker)
            present_path = output / "nfs3hp.34.observed.cpp"
            present_path.write_text('#include "world_init_observer.h"\n' + present_source)
            objects = [obj for obj in objects if obj.name != "nfs3hp.34.cpp.o"]
            observed_sources.append(present_path)
            for entry in (0x48eb90, 0x48ed30, 0x48ef50, 0x48eff0):
                body(23, entry)
            timer_source = texts[23]
            for site, hook in (("48eb90", "observeLoadingTimerEntry(app, cpu, 0x48eb90)"),
                               ("48ed30", "observeLoadingTimerEntry(app, cpu, 0x48ed30)"),
                               ("48ee00", "observeLoadingTimerSignal(cpu)"),
                               ("48ebde", "observeLoadingTimerWrite(app, cpu)")):
                marker = f"    // 00{site} "
                if timer_source.count(marker) != 1:
                    raise ValueError(f"ambiguous native Loading timer witness {site}")
                timer_source = timer_source.replace(marker, f"    frdprobe::{hook};\n" + marker)
            timer_path = output / "nfs3hp.23.observed.cpp"
            if args.native_race_input:
                timer_source = instrument_native_race(timer_source, read_pe, 23, args.simulation_compare)
            timer_path.write_text('#include "world_init_observer.h"\n' + timer_source)
            objects = [obj for obj in objects if obj.name != "nfs3hp.23.cpp.o"]
            observed_sources.append(timer_path)
            (output / "session_init_fragments.h").write_text(
                "// Original post-barrier calculation only. No transport or readiness state.\n"
                "inline void convertCapturedRoster(win32::WinApplication* app, x86::CPU& cpu) {\n"
                "    const auto saved = cpu;\n"
                "    cpu.ebp = cpu.esp;\n"
                "    cpu.esp -= 4;\n" + roster +
                "    cpu = saved;\n}\n"
                "inline void prepareCapturedScene(win32::WinApplication* app, x86::CPU& cpu) {\n" +
                scene + "}\n"
                "inline void finishCapturedScene(win32::WinApplication* app, x86::CPU& cpu) {\n" +
                scene_tail + "}\n"
                "inline void finishTrackComponent(win32::WinApplication* app, x86::CPU& cpu) {\n" +
                track_tail + "    return;\n}\n"
                "inline void initializeLoadingModule(win32::WinApplication* app, x86::CPU& cpu) {\n" +
                module + "}\n"
                "inline void probeLoadingMode(win32::WinApplication* app, x86::CPU& cpu) {\n" +
                frontend_prefix + "}\n"
                "inline bool loadRaceCars(win32::WinApplication* app, x86::CPU& cpu) {\n" +
                car_prefix.replace("if (cpu.terminate) return;", "if (cpu.terminate) return false;") +
                "    return cpu.eax == 0;\nL_0x004a3532:\n    return false;\n}\n"
                "inline bool requestWorldInitialization(win32::WinApplication* app, x86::CPU& cpu) {\n" +
                world_prefix.replace("if (cpu.terminate) return;", "if (cpu.terminate) return false;") +
                "    return cpu.eax != 0;\nL_0x004a3532:\n    return false;\n}\n")
            for unit, entries in (
                (10, (0x43bcf0, 0x439d90, 0x439990, 0x43a580)),
                (21, (0x473bf0,)),
                (27, (0x4a6690,)),
                (6, (0x4283d0, 0x428700)),
            ):
                for entry in entries:
                    body(unit, entry)
            for unit, entries in (
                (4, (0x41a100, 0x419750, 0x419720, 0x419660, 0x419870, 0x41d900)),
                (20, (0x470b90,)),
                (21, (0x478340, 0x47ac30)),
            ):
                for entry in entries:
                    body(unit, entry)
            body(8, 0x431900)
            state_source = texts[8]
            for address, witness in (
                ("431a7b", "frdprobe::checkSfxStateCall(app, cpu);"),
                ("431a81", "frdprobe::observeSfxStateReturn(cpu);"),
                ("4319c5", "frdprobe::observeWorldFogCall(app, cpu);"),
            ):
                marker = f"    // 00{address} "
                if state_source.count(marker) != 1:
                    raise ValueError(f"ambiguous SFX state observation at {address}")
                state_source = state_source.replace(marker, f"    {witness}\n" + marker)
            state_path = output / "nfs3hp.8.observed.cpp"
            state_path.write_text('#include "frd_sfx_observer.h"\n#include "world_init_observer.h"\n' + state_source)
            objects = [obj for obj in objects if obj.name != "nfs3hp.8.cpp.o"]
            observed_sources.append(state_path)
            sky_source = texts[21]
            for address, witness in (
                ("47ac65", "frdprobe::observeSkyArchive(app, cpu);"),
                ("47ada9", "frdprobe::observeSkyReleased(app, cpu);"),
                ("473e9f", 'frdprobe::observeSessionStage(app, "native-slot-and-grid-stores");'),
            ):
                marker = f"    // 00{address} "
                if sky_source.count(marker) != 1:
                    raise ValueError(f"ambiguous horizon observation at {address}")
                sky_source = sky_source.replace(marker, f"    {witness}\n" + marker)
            sky_path = output / "nfs3hp.21.observed.cpp"
            sky_path.write_text('#include "world_init_observer.h"\n' + sky_source)
            objects = [obj for obj in objects if obj.name != "nfs3hp.21.cpp.o"]
            observed_sources.append(sky_path)
            car_site = "    // 0042876a "
            car_source = texts[6]
            if car_source.count(car_site) != 1:
                raise ValueError("ambiguous native car registration")
            car_path = output / "nfs3hp.6.observed.cpp"
            car_path.write_text('#include "world_init_observer.h"\n' + car_source.replace(
                car_site, '    frdprobe::observeSessionStage(app, "native-car-registration");\n' + car_site))
            objects = [obj for obj in objects if obj.name != "nfs3hp.6.cpp.o"]
            observed_sources.append(car_path)
            for entry in (0x4d5370, 0x4d56f0, 0x4d1950, 0x4d5c40, 0x4d27e0):
                body(33, entry)
            for address, expected, witness in (
                ("4d53a6", 1, "frdprobe::observeSfxOpen(app, cpu);"),
                ("4d5427", 1, "frdprobe::observeSfxSlot(app, cpu, cpu.edi - 1, 0x4d5420);"),
                ("4d547d", 1, "frdprobe::observeSfxSlot(app, cpu, 10, 0x4d5477);"),
                ("4d54a5", 1, "frdprobe::observeSfxSlot(app, cpu, 11, 0x4d549f);"),
                ("4d54c5", 1, "frdprobe::observeSfxSlot(app, cpu, 12, 0x4d54c0);"),
                ("4d54e6", 1, "frdprobe::observeSfxSlot(app, cpu, 13, 0x4d54e0);"),
                ("4d3a8d", 3, "frdprobe::checkSfxAlphaFormat(app, cpu);"),
                ("4d566d", 1, "frdprobe::sfxArchive = 0;"),
            ):
                marker = f"    // 00{address} "
                if observed.count(marker) != expected:
                    raise ValueError(f"ambiguous SFX witness at {address}")
                observed = observed.replace(marker, f"    {witness}\n" + marker)
            observed = '#include "frd_sfx_observer.h"\n' + observed
        for address, expected, witness in (
            ("4d4099", 1, "frdprobe::textureInput(app, cpu);"),
            ("4d3f97", 2, "frdprobe::textureConvert(app, cpu, true);"),
            ("4d3f9c", 2, "frdprobe::textureConvert(app, cpu, false);"),
            ("4d37f3", 1, "frdprobe::textureBounds(app, cpu);"),
            ("4d386c", 3, "frdprobe::textureCapabilities(app, cpu);"),
            ("4d3876", 3, "frdprobe::textureFormatCleared(app, cpu);"),
        ):
            pattern = rf"    // 00{address} [^\n]*\n"
            observed, count = re.subn(pattern, lambda m: f"    {witness}\n" + m[0], observed)
            if count != expected:
                raise ValueError(f"unexpected texture witnesses at {address}: {count}")
        for site in ("4d3fbf", "4d3fe5"):
            pattern = rf"(// 00{site} [^\n]+\n[^\n]*cpu.ip = [^\n]+\n[^\n]*cpu.esp -= 4;\n)"
            witness = (
                f"    if (!cpu.ip) frdUnavailable(app, cpu, 0x{site});\n"
            )
            observed, count = re.subn(pattern, lambda match: match[1] + witness, observed)
            if count != 2:
                raise ValueError(f"expected both translated copies of the native CALL at {site}, found {count}")
        observed_path = output / "nfs3hp.33.observed.cpp"
        observed_path.write_text(
            '#include "headless_observer.h"\n'
            '#include "frd_texture_observer.h"\n'
            'static void frdUnavailable(win32::WinApplication* app, x86::CPU& cpu, unsigned site) {\n'
            '    int windows = 0;\n'
            '    SDL_free(SDL_GetWindows(&windows));\n'
            '    const auto read = [&](uint32_t p) { return uint32_t(app->getMemory<uint32_t>(p)); };\n'
            '    std::printf("[frd-boundary] site=0x%x slot=0x9ef968 target=0x%x qfsEntries=%u arenaUsed=%u lastBlock=%u sdlVideoAudio=%u windows=%d glContext=%p\\n",\n'
            '                site, read(0x9ef968), read(0x5dd854), read(0x552e00), read(0x5dd83c),\n'
            '                SDL_WasInit(SDL_INIT_VIDEO | SDL_INIT_AUDIO), windows, SDL_GL_GetCurrentContext());\n'
            '    if (win32::MemMap::containsRange(cpu.esp + 4, 20))\n'
            '        std::printf("[frd-texture-arguments] %u,%u,%u,%u,%u\\n", read(cpu.esp+4), read(cpu.esp+8),\n'
            '                    read(cpu.esp+12), read(cpu.esp+16), read(cpu.esp+20));\n'
            '    headless::unavailable(app, cpu, "original THRASH texture entry 0x9ef968 is unbound");\n'
            '}\n' + observed)
        objects = [obj for obj in objects if obj.name != "nfs3hp.33.cpp.o"]
        observed_sources.append(observed_path)
        for unit, changes in (
            (38, [("4ea50d", "", 'frdprobe::route(app, cpu, 0x4ea50d);'),
                  ("4ea52b", "", 'frdprobe::route(app, cpu, 0x4ea52b);'),
                  ("4ea533", "", 'frdprobe::route(app, cpu, 0x4ea533);'),
                  ("4ea540", "", 'frdprobe::route(app, cpu, 0x4ea540);')]),
            (46, [("503295", r"[^\n]*cpu\.fpu\.push[^\n]*\n",
                   'frdprobe::traceLoad(app, cpu, 0x503295);'),
                  ("5032ad", "", 'frdprobe::traceStore(app, cpu, 0x5032ad, "before");'),
                  ("5032ad", r"[^\n]*app->getMemory[^\n]*\n",
                   'frdprobe::traceStore(app, cpu, 0x5032ad, "after");')]),
        ):
            observed = texts[unit]
            if unit == 46:
                prefix, observed = observed.split("void Application::sub_503281(", 1)
                routine, suffix = observed.split("\n}", 1)
                observed = routine
            for site, instruction, witness in changes:
                marker = rf"    // 00{site} [^\n]*\n"
                if instruction:
                    expression = rf"({marker}{instruction})"
                    observed, count = re.subn(expression, lambda m: m[1] + f"    {witness}\n", observed)
                else:
                    observed, count = re.subn(marker, lambda m: f"    {witness}\n" + m[0], observed)
                if count != 1:
                    raise ValueError(f"expected one copy witness at {site}, found {count}")
            if unit == 46:
                if args.exact_x87_copy:
                    observed = preserve_x87_copy_integers(observed)
                observed = prefix + "void Application::sub_503281(" + observed + "\n}" + suffix
            observed_path = output / f"nfs3hp.{unit}.observed.cpp"
            observed_path.write_text('#include "frd_copy_observer.h"\n#include <utility>\n' + observed)
            objects = [obj for obj in objects if obj.name != f"nfs3hp.{unit}.cpp.o"]
            observed_sources.append(observed_path)
        archive_source = texts[41]
        for site, probe in (
            ("4f2e50", 'std::printf("[frd-refpack-detect] bytes=%u src=0x%x\\n", unsigned(cpu.eax), unsigned(cpu.ecx));'),
            ("4f2e7a", 'std::printf("[frd-refpack-source] allocatedBytes=%u\\n", unsigned(cpu.eax));'),
            ("4f2eb8", 'frdArchiveCopy(app, cpu, copySrc, copyDst, copyBytes);\n    }'),
            ("4f2efd", 'std::printf("[frd-refpack-decode] result=%u\\n", unsigned(cpu.eax));'),
        ):
            pattern = rf"(// 00{site} [^\n]+\n[^\n]*cpu.esp -= 4;\n[^\n]*sub_[^\n]+\n[^\n]*if \(cpu.terminate\) return;\n)"
            archive_source, count = re.subn(pattern, lambda match: match[1] + f"    {probe}\n", archive_source)
            if count != 1:
                raise ValueError(f"expected one RefPack observation at {site}, found {count}")
        for site, probe in (
            ("4f2eb8", '{\n    const frdprobe::CopyScope copyScope(app, cpu);\n    const auto [copySrc, copyDst, copyBytes] = frdprobe::watched;\n    frdArchiveHeader(app, "before-copy", copySrc, copyDst, copyBytes);'),
        ):
            marker = f"    // 00{site} "
            if archive_source.count(marker) != 1:
                raise ValueError(f"ambiguous archive boundary at {site}")
            archive_source = archive_source.replace(marker, f"    {probe}\n" + marker)
        decoder_entry = "void Application::sub_4f2620(WinApplication* app, x86::CPU& cpu)\n{\n"
        if archive_source.count(decoder_entry) != 1:
            raise ValueError("ambiguous RefPack entry")
        archive_source = archive_source.replace(decoder_entry,
            decoder_entry + '    frdArchiveHeader(app, "refpack-entry", cpu.eax, cpu.edx, 0);\n')
        archive_path = output / "nfs3hp.41.observed.cpp"
        archive_path.write_text(
            '#include "headless_observer.h"\n'
            '#include "frd_copy_observer.h"\n'
            'static void frdArchiveHeader(win32::WinApplication* app, const char* stage, uint32_t src, uint32_t dst, uint32_t bytes) {\n'
            '    const auto word = win32::MemMap::containsRange(src, 4) ? uint32_t(app->getMemory<uint32_t>(src)) : 0;\n'
            '    std::printf("[frd-refpack-buffer] stage=%s src=0x%x dst=0x%x bytes=%u word=0x%x\\n", stage, src, dst, bytes, word);\n'
            '}\n'
            'static void frdArchiveCopy(win32::WinApplication* app, const x86::CPU& cpu, uint32_t src, uint32_t dst, uint32_t bytes) {\n'
            '    if (!win32::MemMap::containsRange(src, bytes) || !win32::MemMap::containsRange(dst, bytes)) return;\n'
            '    frdArchiveHeader(app, "after-copy-source", src, dst, bytes);\n'
            '    frdArchiveHeader(app, "after-copy-destination", dst, 0, bytes);\n'
            '    auto* first = &app->getMemory<uint8_t>(src);\n'
            '    auto* second = &app->getMemory<uint8_t>(dst);\n'
            '    uint32_t mismatch = 0;\n'
            '    while (mismatch < bytes && first[mismatch] == second[mismatch]) ++mismatch;\n'
            '    std::printf("[frd-refpack-copy] matchingPrefix=%u bytes=%u\\n", mismatch, bytes);\n'
            '    std::printf("[qfs-copy-out] fpuCount=%u fpuControl=0x%x fpuStatus=0x%x fs=0x%x esp=0x%x\\n",\n'
            '                cpu.fpu.count, cpu.fpu.control.word, cpu.fpu.status.word, cpu.efs, cpu.esp);\n'
            '}\n' + archive_source)
        objects = [obj for obj in objects if obj.name != "nfs3hp.41.cpp.o"]
        observed_sources.append(archive_path)
        options.append("-DSERVER_1B_FRD_PROBE=1")
    if args.cpu_textures:
        options.append("-DSERVER_1B_CPU_TEXTURES=1")
        if args.sfx_material:
            options.append("-DSERVER_1B_FRD_SFX=1")
        for unit, site, source, witness in (
            (4, "419b2a", texts[4],
             "if (!cpu.eax || !win32::MemMap::containsRange(cpu.eax, 8)) frdprobe::stopMaterial(app, cpu, 0x419b2a, cpu.eax);"),
            (5, "41e44f", texts[5],
             'if (!frdprobe::liveNativeRace) EM_ASM({ Module["frdObserveLink"]($0, $1); }, uint32_t(app->getMemory<uint32_t>(cpu.ecx + 16)), uint32_t(app->getMemory<uint32_t>(cpu.ecx)));'),
        ):
            marker = f"    // 00{site} "
            if source.count(marker) != 1:
                raise ValueError(f"ambiguous native observation at {site}")
            observed = output / f"nfs3hp.{unit}.observed.cpp"
            includes = '#include "frd_block_observer.h"\n'
            if unit == 4:
                primary = "    // 00419b2f "
                if source.count(primary) != 1:
                    raise ValueError("ambiguous FRD primary material access")
                check_primary = ("frdprobe::checkPrimaryMaterial(app, cpu);" if args.sfx_material else
                    "if (cpu.ebx >= uint32_t(app->getMemory<uint32_t>(0x5dd854)))"
                    " frdprobe::stopMaterial(app, cpu, 0x419b2f, 0);")
                source = source.replace(primary, f"    {check_primary}\n" + primary)
                if args.sfx_material:
                    assoc = "    // 00419b50 "
                    if source.count(assoc) != 1:
                        raise ValueError("ambiguous native FRD material assignment")
                    source = source.replace(assoc, "    frdprobe::observeLin5Assignment(app, cpu);\n" + assoc)
                    includes += '#include "frd_sfx_observer.h"\n'
            if unit == 5 and args.sfx_material:
                finish_shpi = "    // 0041dc90  a154d85d00"
                if (source.count(finish_shpi) != 1 or read_pe(0x41dc8b, 5).hex() != "e880feffff" or
                        read_pe(0x41dc90, 5).hex() != "a154d85d00"):
                    raise ValueError("unexpected end of Hometown SHPI descriptor initialization")
                source = source.replace(finish_shpi,
                                        "    frdprobe::initializeUnusedHometownDescriptors(app, cpu);\n" +
                                        finish_shpi)
            observed.write_text(includes + source.replace(marker, f"    {witness}\n" + marker))
            objects = [obj for obj in objects if obj.name != f"nfs3hp.{unit}.cpp.o"]
            observed_sources.append(observed)
    command = ["em++", *options, "-fno-access-control", f"-I{checkout / 'include'}",
               f"-I{headless_checkout / 'experiments/headless'}", f"-I{generation}", f"-I{output}",
               f"-I{Path(__file__).resolve().parent}",
               Path(__file__).with_name("simhts_probe.cpp"), *observed_sources, *objects, core,
               "-sENVIRONMENT=node", "-sINVOKE_RUN=0", "-sEXIT_RUNTIME=1", "-sASSERTIONS=2",
               "-sINITIAL_MEMORY=268435456", "-sALLOW_MEMORY_GROWTH=1", "-sPTHREAD_POOL_SIZE=4",
               "-sSTACK_SIZE=4194304", "-sDEFAULT_PTHREAD_STACK_SIZE=4194304",
               "-sMIN_WEBGL_VERSION=2", "-sMAX_WEBGL_VERSION=2", "-sGL_ENABLE_GET_PROC_ADDRESS=1",
               "-sOFFSCREEN_FRAMEBUFFER=1", "-sEXPORTED_RUNTIME_METHODS=callMain,FS,HEAPU8",
               *([] if diagnostics else ["--pre-js", Path(__file__).with_name("production-logging.js")]),
               *(["-Wl,--wrap=emscripten_wait_for_call_v",
                  "-Wl,--wrap=emscripten_async_run_in_main_thread"] if diagnostics else []),
               "-o", output / "simhts_probe.js"]
    if args.world_thread_maps:
        command[-2:-2] = [
            Path(__file__).resolve().parent.parent / "server-3a/thread_maps.cpp",
            "-Wl,--wrap=_ZN5win326MemMapC1Ej",
            "-Wl,--wrap=_ZN5win3214WinApplication9runThreadERN3x863CPUEjjb",
        ]
    if args.browser_world_probe:
        command.remove("-sENVIRONMENT=node")
        command[-1] = output / "simhts_probe.mjs"
        command[-2:-2] = ["-sENVIRONMENT=web,worker,node", "-sMODULARIZE=1", "-sEXPORT_ES6=1"]
    if args.sfx_material:
        # The two preserved core archives have different profiling ABIs.
        symbol = "_ZN5win327webperf8timerDueEdd" if args.live_ipx else "_ZN5win327webperf8timerDueEd"
        command.insert(-2, f"-Wl,--wrap={symbol}")
    if args.live_ipx:
        exports = []
        for address in range(0x4f8390, 0x4f84a8, 8):
            name_pointer, slot = struct.unpack("<II", read_pe(address, 8))
            if not name_pointer:
                break
            name = read_pe(name_pointer, 48).split(b"\0", 1)[0].decode("ascii")
            if not re.fullmatch(r"_THRASH_[a-z]+@(?:0|4|8|12|16|20)", name):
                raise ValueError(f"unexpected native THRASH export at 0x{address:x}")
            exports.append((slot, name))
        if len(exports) != 34 or len(set(exports)) != len(exports):
            raise ValueError("unexpected native THRASH export table")
        (output / "native_thrash_exports.h").write_text(
            "".join(f'    {{0x{slot:x}, "{name}"}},\n' for slot, name in exports))
        for slot, name in exports:
            print(f"[cpu-thrash-ea-export] slot=0x{slot:x} name={name}")
        for unit, entry in ((11, 0x440730), (12, 0x444c10), (14, 0x44af90), (18, 0x461270),
                            (25, 0x49a520), (25, 0x49ab60), (25, 0x49abd0), (25, 0x49acd0),
                            (25, 0x49e360), (25, 0x49e5f0), (26, 0x49eae0),
                            (26, 0x49f150), (37, 0x4e7720), (42, 0x4f5850), (42, 0x4f5c10),
                            (42, 0x4f5fd0), (51, 0x51d270)):
            if unit not in texts:
                texts[unit] = (generation / f"nfs3hp.{unit}.cpp").read_text()
            body(unit, entry)
        body(26, 0x4a3db0)
        body(26, 0x4a3690)
        if read_pe(0x537900, 4) != b"ipx\0":
            raise ValueError("unexpected original IPX frontend choice")
        ipx_action = capture_fragment(11, 0x440730, 0x4407b8, 0x4407cb)
        start_action = capture_fragment(18, 0x461270, 0x4612ce, 0x4612e5)
        start_return = capture_fragment(12, 0x441040, 0x441635, 0x44163f)
        if args.ipx17a_core:
            if 16 not in texts:
                texts[16] = (generation / 'nfs3hp.16.cpp').read_text()
            body(16, 0x452ac0)
            if read_pe(0x452aa0, 8) != struct.pack('<II', 0x452afa, 0x452b11):
                raise ValueError('unexpected native multiplayer race mode choices')
            if 14 not in texts:
                texts[14] = (generation / 'nfs3hp.14.cpp').read_text()
            track_choice = capture_fragment(14, 0x44be60, 0x44c273, 0x44c278)
            (output / 'native_room_settings.h').write_text(
                'inline void commitNativeTrackChoice(win32::WinApplication* app, x86::CPU& cpu) {\n'
                + track_choice + '}\n')
        (output / "native_start_fragments.h").write_text(
            "// Native frontend maps the selected ipx control to the EA network mode.\n"
            "inline void selectIpxMode(win32::WinApplication* app, x86::CPU& cpu) {\n"
            + ipx_action + "    return;\n}\n"
            "// Native Start action after the racenow control has been selected.\n"
            "inline bool requestRaceStart(win32::WinApplication* app, x86::CPU& cpu) {\n"
            + start_action.replace("if (cpu.terminate) return;", "if (cpu.terminate) return false;")
            + "    return true;\nL_0x004613d2:\n    return false;\n}\n"
            "// Start call and next-screen value from the lobby. This scope owns no menu widgets.\n"
            "inline void prepareRaceStart(win32::WinApplication* app, x86::CPU& cpu) {\n"
            + start_return + "}\n")
        menu_call = "    // 004a3ec6  e805f2fcff             -call 0x4730d0"
        menu_dispatch = menu_call + "\n    cpu.esp -= 4;\n    sub_4730d0(app, cpu);"
        if (read_pe(0x4a3ec6, 5) != bytes.fromhex("e805f2fcff")
                or read_pe(0x4a3d94, 4) != struct.pack("<I", 0x4a3ee8)
                or texts[26].count(menu_dispatch) != 1):
            raise ValueError("unexpected native Game Setup dispatch")
        lobby_source = output / "nfs3hp.26.native_lobby.cpp"
        source = texts[26].replace(menu_dispatch, "    if (!nativeLobbyBeforeSetup(app, cpu)) {\n"
            "    frdprobe::OriginalFrontend frontend(app, cpu);\n" + menu_dispatch + "\n    }")
        if args.ipx17a_core and args.ipx17a_lobby_capacity and args.ipx17b:
            join_copy = ("    // 0049eb7a  e8b10b0000             -call 0x49f730\n"
                         "    cpu.esp -= 4;\n    sub_49f730(app, cpu);\n    if (cpu.terminate) return;")
            if (source.count(join_copy) != 1 or source.count("L_0x0049ec44:") != 1 or
                    read_pe(0x49eb7a, 7).hex() != "e8b10b000031d2"):
                raise ValueError("unexpected native lobby Join copy boundary")
            source = ('#include "ipx17a_role_boundary.h"\n' + source.replace(
                join_copy, join_copy +
                "\n    if (ipx17a::duplicatePendingLobbyNode(app, cpu)) goto L_0x0049ec44;"))
            failed_setup = "    // 0049ec16  ff0de0017a00 "
            if (source.count(failed_setup) != 1 or source.count("L_0x0049ec35:") != 1 or
                    read_pe(0x49ec16, 8).hex() != "ff0de0017a00eb17"):
                raise ValueError("unexpected native failed lobby peer setup boundary")
            failure_return = "    // 0049ec1c  eb17 "
            if source.count(failure_return) != 1:
                raise ValueError("unexpected failed lobby peer return")
            source = source.replace(failure_return,
                "    ipx17a::retireFailedLobbyPeerSetup(app, cpu);\n" + failure_return)
        if args.separate_frontend_emission:
            race_exit = "    // 004a3ef9  8945e0 "
            if source.count(race_exit) != 1 or read_pe(0x4a3ef9, 3).hex() != "8945e0":
                raise ValueError("unexpected native race exit")
            source = ("void observeNativeRaceExit(win32::WinApplication*, x86::CPU&);\n"
                      + source.replace(race_exit, "    observeNativeRaceExit(app, cpu);\n"
                                       "    if (cpu.terminate) return;\n" + race_exit))
        if args.simulation_compare:
            source = instrument_comparison_setup(source, read_pe, 26)
            seed_unit = output / "nfs3hp.20.comparison.cpp"
            seed_unit.write_text(instrument_comparison_setup(texts[20], read_pe, 20))
            command.remove(next(obj for obj in objects if obj.name == "nfs3hp.20.cpp.o"))
            command.insert(-2, seed_unit)
        if args.authority_offline:
            source = instrument_authority(source, read_pe, 26)
        if args.browser_world_probe:
            seed_input = instrument_comparison_setup(texts[20], read_pe, 20)
            seed_input = seed_input.replace('#include "server_1c_state.h"',
                                            '#include "../server-3a/reference_input.h"')
            seed_input = seed_input.replace("server_1c::seedSource(cpu,", "server_3a::seedSource(app, cpu,")
            seed_unit = output / "nfs3hp.20.world_seed.cpp"
            seed_unit.write_text(seed_input)
            command.remove(next(obj for obj in objects if obj.name == "nfs3hp.20.cpp.o"))
            command.insert(-2, seed_unit)
            marker = "    // 004a36c1  e828d70300 "
            if source.count(marker) != 2 or read_pe(0x4a36c1,5).hex() != "e828d70300":
                raise ValueError("unexpected original world seed")
            source = source.replace(marker, "    server_3a::observeSceneSeed(app, cpu);\n" + marker)
        if args.local_car_restore_probe:
            source = instrument_local_restore(source, read_pe, 26)
            seed_unit = output / "nfs3hp.20.restore_seed.cpp"
            seed_unit.write_text(instrument_comparison_setup(texts[20], read_pe, 20))
            command.remove(next(obj for obj in objects if obj.name == "nfs3hp.20.cpp.o"))
            command.insert(-2, seed_unit)
        for site, raw in ((0x4a3ed7, 'e8d4f3fcff'), (0x4a3edc, '8945e0'), (0x4a3ef9, '8945e0')):
            marker = f"    // {site:08x}  {raw} "
            if source.count(marker) != 1 or read_pe(site, len(raw) // 2).hex() != raw:
                raise ValueError(f"Unexpected Results probe frontend boundary {site:x}")
            source = source.replace(marker, f"    observeVoiceNativeResults(app, cpu, {site:#x});\n" + marker)
        results_call = ("    // 004a3ed7  e8d4f3fcff             -call 0x4732b0\n"
                        "    cpu.esp -= 4;\n    sub_4732b0(app, cpu);")
        if source.count(results_call) != 1:
            raise ValueError("Unexpected Results frontend call")
        source = source.replace(results_call, "    {\n    frdprobe::OriginalFrontend frontend(app, cpu);\n"
                                "    frdprobe::ResultsFrontendProbe results(cpu);\n"
                                + results_call + "\n    }")
        source = 'void observeVoiceNativeResults(win32::WinApplication*, const x86::CPU&, unsigned);\n' + source
        lobby_source.write_text(
            '#include <nfs3hp.h>\n'
            '#include "scene_emission_scope.h"\n'
            'bool nativeLobbyBeforeSetup(win32::WinApplication*, x86::CPU&);\n'
            + source)
        command.remove(next(obj for obj in objects if obj.name == "nfs3hp.26.cpp.o"))
        command.insert(-2, lobby_source)
        if args.native_pause_input:
            for unit, site, raw, copies in ((14, 0x44a2d0, "60", 2),
                    (15, 0x451a08, "891d54466600", 1), (18, 0x4613cd, "ff5664", 1)):
                part = f"nfs3hp.{unit}.cpp"
                source = texts[unit] if unit in texts else (generation / part).read_text()
                marker = f"    // {site:08x}  {raw} "
                if source.count(marker) != copies or read_pe(site, len(raw) // 2).hex() != raw:
                    raise ValueError(f"unexpected pause key use at {site:x}")
                patched = output / f"nfs3hp.{unit}.pause_keys.cpp"
                source = '#include "pause_surface_observer.h"\n' + source.replace(
                    marker, f"    frdprobe::observePauseKeyPath(app, cpu, {site:#x});\n" + marker)
                if unit == 15:
                    # Results group zero has 16 scratch pointers and 16 output WORDs.
                    for site, raw in ((0x44e1c0, '31c0'), (0x44e1c5, 'e8467a0000'),
                                      (0x455c16, '83ec40'), (0x455c1f, '83f810'),
                                      (0x455c29, 'c1e105'), (0x455c2e, '66c781d8955500ffff'),
                                      (0x455c73, '8b14b5307d6700'), (0x455cb4, '66898451d8955500')):
                        if read_pe(site, len(raw) // 2).hex() != raw:
                            raise ValueError(f'Unexpected native Results capacity boundary {site:x}')
                    for site, raw in ((0x44e1ca, '31ff'), (0x44e4f4, 'e817850500'), (0x44e4f9, '5d'), (0x44e600, '55'), (0x44e62c, '85c0'), (0x44e635, 'b80b000000'), (0x44e550, '53'), (0x44e510, '55'), (0x44e53b, 'e880ffffff')):
                        marker = f"    // {site:08x}  {raw} "
                        if source.count(marker) != 1 or read_pe(site, len(raw) // 2).hex() != raw:
                            raise ValueError(f"Unexpected Results summary boundary {site:x}")
                        source = source.replace(marker, f"    observeVoiceNativeResults(app, cpu, {site:#x});\n" + marker)
                    source = source.replace('#include "pause_surface_observer.h"\n',
                        '#include "pause_surface_observer.h"\n'
                        'void observeVoiceNativeResults(win32::WinApplication*, const x86::CPU&, unsigned);\n', 1)
                if unit == 15:
                    summary = ("    // 0044e4f4  e817850500             -call 0x4a6a10\n"
                               "    cpu.esp -= 4;\n    sub_4a6a10(app, cpu);\n    if (cpu.terminate) return;")
                    if source.count(summary) != 1 or read_pe(0x44e4f4, 5).hex() != "e817850500":
                        raise ValueError("Expected the original HOST Summary33 call")
                    source = '#include "guest.h"\n' + source.replace(summary,
                        "    {\n    netipx1::BarrierScope scope(app, cpu, 0x44e4f4);\n" + summary + "\n    }")
                if args.separate_frontend_emission and unit == 14:
                    source = wrap_frontend_presentation(source, read_pe)
                    for site, encoding in ((0x44b224, "2bb74400"), (0x44b740, "e8ebf2ffff"),
                                           (0x44aa9b, "e850faffff"), (0x44aaa0, "e89be60800")):
                        if read_pe(site, len(encoding) // 2).hex() != encoding:
                            raise ValueError(f"Unexpected Results fade opcode at {site:x}")
                    fade = ("    // 0044b740  e8ebf2ffff             -call 0x44aa30\n"
                            "    cpu.esp -= 4;\n    sub_44aa30(app, cpu);\n    if (cpu.terminate) return;")
                    draw = ("    // 0044aa9b  e850faffff             -call 0x44a4f0\n"
                            "    cpu.esp -= 4;\n    sub_44a4f0(app, cpu);\n    if (cpu.terminate) return;")
                    if source.count(fade) != 1 or source.count(draw) != 1:
                        raise ValueError("Expected one native Results fade and draw")
                    source = source.replace(fade, "    {\n    frdprobe::ResultsExitFade fade(app, cpu);\n"
                                            + fade + "\n    }")
                    source = source.replace(draw, r"""    {
    frdprobe::FrontendSceneEmission frontend(app, cpu,
        frdprobe::resultsFadingOut && frdprobe::resultsFrontendCpu == &cpu);
    static thread_local unsigned reports = 0;
    const bool witnessed = frdprobe::resultsFadingOut && reports < 4;
    if (witnessed)
        std::printf("[voice-results-exit-fade] site=44aa9b active=%u page=%x at=%.3f\n",
                    unsigned(frontend.active), uint32_t(cpu.eax), emscripten_get_now());
""" + draw + r"""
    if (witnessed) {
        ++reports;
        std::printf("[voice-results-exit-fade] site=44aaa0 triangles=%u phase=%u at=%.3f\n",
                    frdprobe::preparedTriangles, uint32_t(app->getMemory<uint32_t>(0x7a22e4)),
                    emscripten_get_now());
    }
    }""")
                    for site, raw in ((0x44b452, "b801000000"), (0x44a35d, "ff5730"),
                                      (0x44b483, "8945f0"), (0x44f433, "e80836ffff")):
                        if read_pe(site, len(raw) // 2).hex() != raw:
                            raise ValueError(f"Unexpected Results input {site:x}")
                    marker = "    // 0044b452  b801000000 "
                    if source.count(marker) != 1:
                        raise ValueError("Expected the original Results menu input")
                    for site, raw in ((0x44b46f, "e8eca9ffff"), (0x445ed7, "ff15188b5500"),
                                      (0x44e579, "6810e54400"), (0x444938, "663d004b"),
                                      (0x445e6d, "8b1d34925500"), (0x445e7e, "813d64106600ff000000")):
                        if read_pe(site, len(raw) // 2).hex() != raw:
                            raise ValueError(f"Unexpected Results modal input {site:x}")
                    source = source.replace(marker, '    if (frdprobe::resultsFrontendCpu == &cpu && frdprobe::resultsGameSetupAttempted &&\n        !frdprobe::resultsModalConfirmed && !cpu.terminate && app->executionContextHeld(cpu) &&\n        app->getMemory<uint16_t>(0x7a22da) != 0 &&\n        app->getMemory<uint32_t>(0x7a22e0) == 3 &&\n        app->getMemory<uint16_t>(0x7a2276) == frdprobe::resultsRoomPopulation + 1 &&\n        app->getMemory<uint32_t>(0x7a01e0) == frdprobe::resultsRoomPopulation &&\n        app->getMemory<uint8_t>(0x558b10) == 1 &&\n        app->getMemory<uint32_t>(0x558b14) == 1 &&\n        app->getMemory<uint32_t>(0x558b18) == 0x44e510 &&\n        app->getMemory<uint32_t>(0x558b20) == 0x6644b4 &&\n        app->getMemory<uint32_t>(0x558b30) == 2 &&\n        app->getMemory<uint32_t>(0x558b34) == 0x6644ac) {\n        const uint32_t immediate = app->getMemory<uint32_t>(0x559234);\n        const int32_t fade = int32_t(app->getMemory<uint32_t>(0x661064));\n        if (immediate || fade >= 255) {\n            const uint32_t selection = app->getMemory<uint32_t>(0x558b3c);\n            // The observed modal has Ok at index 0 and Cancel at index 1.\n            // Let EA process Left as a separate native input before Enter.\n            const uint32_t key = selection == 0 ? 0x0d :\n                (selection == 1 && !frdprobe::resultsModalMoved ? 0x4b00 : 0);\n            if (key) {\n                frdprobe::resultsModalMoved |= key == 0x4b00;\n                frdprobe::resultsModalConfirmed = key == 0x0d;\n                std::printf("[voice-results-dialog] selection=%u key=%x immediate=%u fade=%d at=%.3f\\n",\n                            selection, key, immediate, fade, emscripten_get_now());\n                const auto esp = cpu.esp;\n                cpu.eax = key;\n                cpu.esp -= 4;\n                sub_445e60(app, cpu);\n                if (cpu.terminate) return;\n                NFS2_ASSERT(cpu.esp == esp);\n                if (cpu.eax == 11 && key == 0x0d) frdprobe::resultsReturningToSetup = true;\n                std::printf("[voice-results-dialog] returned=%u nextSelection=%u at=%.3f\\n",\n                            uint32_t(cpu.eax), uint32_t(app->getMemory<uint32_t>(0x558b3c)), emscripten_get_now());\n                goto L_0x0044b483;\n            }\n        } else {\n            static thread_local bool reportedWaiting = false;\n            if (!reportedWaiting) {\n                reportedWaiting = true;\n                std::printf("[voice-results-dialog] waiting for native input immediate=%u fade=%d at=%.3f\\n",\n                            immediate, fade, emscripten_get_now());\n            }\n        }\n    }\n    // The diagnostic fixture activates EA\'s real Game Setup widget. The\n    // original return flows into the menu and its normal transition handler.\n    if (frdprobe::resultsFrontendCpu == &cpu && !frdprobe::resultsGameSetupAttempted &&\n        !cpu.terminate && app->executionContextHeld(cpu) &&\n        app->getMemory<uint16_t>(0x7a22da) != 0 &&\n        app->getMemory<uint32_t>(0x7a22e0) == 3 &&\n        app->getMemory<uint16_t>(0x7a2276) == frdprobe::resultsRoomPopulation + 1 &&\n        app->getMemory<uint32_t>(0x7a01e0) == frdprobe::resultsRoomPopulation) {\n        const uint32_t page = app->getMemory<uint32_t>(0x559230);\n        if (page == 0x6040d0) {\n            const auto eax = cpu.eax, ebx = cpu.ebx, ecx = cpu.ecx, edx = cpu.edx;\n            const auto esi = cpu.esi, edi = cpu.edi, ebp = cpu.ebp, ip = cpu.ip, esp = cpu.esp;\n            const auto flags = cpu.flags;\n            // This is the lookup used by the postgame initializer at 0x44f433.\n            cpu.eax = page;\n            cpu.edx = 0x539564;  // "Main_Menu"\n            cpu.esp -= 4;\n            sub_442a40(app, cpu);\n            if (cpu.terminate) return;\n            NFS2_ASSERT(cpu.esp == esp);\n            const auto widget = uint32_t(cpu.eax);\n            uint32_t dispatcher = 0;\n            uint32_t action = 0;\n            if (widget && win32::MemMap::containsRange(widget, 0xbc)) {\n                dispatcher = app->getMemory<uint32_t>(widget + 0x30);\n                action = app->getMemory<uint32_t>(widget + 0x64);\n            }\n            const bool valid = dispatcher == 0x461270 && action == 0x44e600;\n            uint32_t result = 0;\n            if (valid) {\n                frdprobe::resultsGameSetupAttempted = true;\n                std::printf("[voice-results-game-setup] entered page=%x widget=%x dispatcher=%x action=%x at=%.3f\\n",\n                            page, widget, dispatcher, action, emscripten_get_now());\n                // Use the same register arguments as the selected-widget CALL\n                // at 0x44a35d. EA owns the callback, eligibility and result.\n                cpu.eax = widget;\n                cpu.edx = page;\n                cpu.ebx = 0x0d;\n                cpu.ip = dispatcher;\n                cpu.esp -= 4;\n                app->dynamic_call(cpu.ip, cpu);\n                if (cpu.terminate) return;\n                NFS2_ASSERT(cpu.esp == esp);\n                result = cpu.eax;\n                std::printf("[voice-results-game-setup] returned result=%u at=%.3f\\n", result, emscripten_get_now());\n            } else if (widget) {\n                frdprobe::resultsGameSetupAttempted = true;\n                std::printf("[voice-results-game-setup] unexpected widget=%x dispatcher=%x action=%x at=%.3f\\n",\n                            widget, dispatcher, action, emscripten_get_now());\n            }\n            cpu.eax = eax;\n            cpu.ebx = ebx;\n            cpu.ecx = ecx;\n            cpu.edx = edx;\n            cpu.esi = esi;\n            cpu.edi = edi;\n            cpu.ebp = ebp;\n            cpu.ip = ip;\n            cpu.flags = flags;\n            if (result) {\n                cpu.eax = result;\n                goto L_0x0044b483;\n            }\n        }\n    }\n' + marker)
                if args.conversion_grid and unit == 14:
                    gate = '        if (page == 0x6040d0) {\n            const auto eax = cpu.eax'
                    if source.count(gate) != 1:
                        raise ValueError('Unexpected dedicated Results action gate')
                    source = ('bool allowDedicatedResultsReturn(win32::WinApplication*, const x86::CPU&);\n' +
                              source.replace(gate, '        if (page == 0x6040d0 && allowDedicatedResultsReturn(app, cpu)) {\n'
                                                   '            const auto eax = cpu.eax'))
                if args.authority_offline and unit == 14:
                    source = instrument_authority(source, read_pe, unit)
                patched.write_text(source)
                command.remove(next(obj for obj in objects if obj.name == part + ".o"))
                command.insert(-2, patched)
        if args.simulation_replay or args.authority_offline:
            unit = 7
            part = f"nfs3hp.{unit}.cpp"
            old = next((path for path in observed_sources if path.name.startswith(f"nfs3hp.{unit}.")), None)
            original = old if old is not None else generation / part
            patched = output / "nfs3hp.7.replay.cpp"
            instrument = instrument_authority if args.authority_offline else instrument_replay
            source = instrument(original.read_text(), read_pe, unit)
            if args.driving_witness:
                marker = '    // 00431462  a0a9c47900 '
                if source.count(marker) != 1 or read_pe(0x431462,5).hex() != 'a0a9c47900':
                    raise ValueError('unexpected EA drive decoder')
                source = '#include "../server-2e/stable_drive_witness.h"\n' + source.replace(
                    marker, '    drive_witness::decode(app,cpu);\n'+marker)
            if args.local_car_restore_probe:
                source = instrument_local_restore(source, read_pe, 7)
            if args.checkpoint_layout:
                call = ("    // 00430cbd  e8bee5ffff             -call 0x42f280\n"
                        "    cpu.esp -= 4;\n    sub_42f280(app, cpu);\n    if (cpu.terminate) return;")
                if source.count(call) != 1 or read_pe(0x430cbd, 5).hex() != "e8bee5ffff":
                    raise ValueError("unexpected native contact resolver")
                source = source.replace(call, "    {\n    const server_2c::ContactWitness contact(app,cpu);\n"
                                        + call + "\n    contact.returned();\n    }")
            if args.authority_visual:
                site = 0x42c9f6
                marker = "    // 0042c9f6  50 "
                if (source.count(marker) != 1 or read_pe(0x42c9f1, 6).hex() != "e8bac8000050"
                        or read_pe(site, 1) != b"P"):
                    raise ValueError("unexpected stock EA car resource lookup")
                source = source.replace(marker, "    server_2a::observeVisualModel(app, cpu);\n" + marker)
            patched.write_text(source)
            command.remove(old if old is not None else next(obj for obj in objects if obj.name == part + ".o"))
            command.insert(-2, patched)
        # Reuse NET-IPX-2's checked FIONBIO/FIONREAD translations, as Safari does.
        sys.path.insert(0, str(checkout / "scripts"))
        profile = runpy.run_path(str(checkout / "scripts/prepare-net-ipx2-profile.py"))
        for unit in (21, 25, 27, 30):
            part = f"nfs3hp.{unit}.cpp"
            observed = output / f"nfs3hp.{unit}.observed.cpp"
            source = observed.read_text() if observed in observed_sources else texts[unit]
            source = profile["admit_barriers"](source, part)
            if args.simulation_compare and unit != 27:
                source = instrument_comparison_setup(source, read_pe, unit)
            if args.separate_overlay_emission and unit == 21:
                source = wrap_scene_draws(source, read_pe, {0x4761a1, 0x476ee0})
            if args.separate_hud_emission and unit in (25, 30):
                source = wrap_hud_emission(source, read_pe, unit)
            if unit == 27:
                source = profile["observe_barrier_wait"](profile["observe_discovery"](source, part))
            if unit == 30:
                for site, raw in ((0x4c594c, 'e8bf10feff'), (0x4c5951, 'e8aa7ef6ff'),
                                  (0x4c556e, 'e89d14feff'), (0x4c5573, '31d2')):
                    marker = f"    // {site:08x}  {raw} "
                    if source.count(marker) != 1 or read_pe(site, len(raw) // 2).hex() != raw:
                        raise ValueError(f"Unexpected Results probe barrier boundary {site:x}")
                    source = source.replace(marker, f"    observeVoiceNativeResults(app, cpu, {site:#x});\n" + marker)
                source = 'void observeVoiceNativeResults(win32::WinApplication*, const x86::CPU&, unsigned);\n' + source
                if args.authority_offline:
                    source = instrument_authority(source, read_pe, 30)
                if args.world_playback:
                    source = instrument_world_playback(source, read_pe)
                if args.world_footprint:
                    first = "    // 004c53d7  e8e42d0000 "
                    last = "    // 004c53e6  f6052eeb550020 "
                    if (source.count(first)!=1 or source.count(last)!=1
                            or read_pe(0x4c53d7,5).hex()!="e8e42d0000"
                            or read_pe(0x4c53e1,5).hex()!="e8eaf4ffff"
                            or read_pe(0x4c53e6,7).hex()!="f6052eeb550020"):
                        raise ValueError("unexpected complete native tick boundary")
                    source = '#include "../server-3a/world_footprint.h"\n' + source.replace(
                        first,"    {\n    server_3a::Footprint stepFootprint(app,cpu);\n"+first).replace(last,"    }\n"+last)
                    if args.world_forecast:
                        source = instrument_world_loop(source, read_pe,forecast=True)
                    elif args.world_loop_trial:
                        source = instrument_world_loop(source, read_pe,args.world_rng_replay)
                        if args.world_audio_tail_trial:
                            source = instrument_world_audio_tail(source, read_pe)
                    elif args.world_rewind_trial:
                        begin = source.index(first)
                        end = source.index("    }\n"+last,begin)
                        calls = source[begin:end].replace("if (cpu.terminate) return;", "if (cpu.terminate) return false;")
                        if calls.count("return false;") != 2:
                            raise ValueError("unexpected world return paths")
                        source = ('#include "../server-3a/world_rewind_trial.h"\n'
                                  +source[:begin]+"    const auto runWorld = [&]() {\n"+calls+
                                  "        return true;\n    };\n"
                                  "    if (!server_3a::runRewindTrial(app,cpu,runWorld)) return;\n"+source[end:])
                if args.driving_witness:
                    for site, raw, hook in ((0x4c48d0,'53','drive_witness::Scope driveTrace(app);'),
                                            (0x4c4abb,'c3','driveTrace.returned();')):
                        marker = f'    // {site:08x}  {raw} '
                        if source.count(marker) != 1 or read_pe(site,len(raw)//2).hex() != raw:
                            raise ValueError('unexpected EA drive step')
                        if args.world_forecast and site==0x4c4abb:
                            hook = "if (!server_3a::replayingTrial) "+hook
                        source = source.replace(marker,'    '+hook+'\n'+marker)
                    source = '#include "../server-2e/drive_exports.h"\n' + source
                if args.checkpoint_layout or args.browser_world_probe:
                    observe_pause = ("server_2c::observeQuitMenu" if args.checkpoint_layout
                                     else "server_3a::observePauseMenu")
                    for site, raw in ((0x4c4c07, "e8b46ef8ff"), (0x4c4c0c, "e80f0b0000")):
                        marker = f"    // {site:08x}  {raw} "
                        if source.count(marker) != 1 or read_pe(site, len(raw) // 2).hex() != raw:
                            raise ValueError("unexpected preview Quit menu capture")
                        source = source.replace(marker,
                            f"    {observe_pause}(app, cpu, {site:#x});\n" + marker)
                if args.simulation_replay:
                    source = instrument_replay(source, read_pe, 30)
                if args.native_race_input:
                    source = instrument_native_race(source, read_pe, 30)
                if args.native_pause_input:
                    source = instrument_native_pause(source, read_pe)
                if args.local_car_restore_probe:
                    source = instrument_local_restore(source, read_pe, 30)
                call = ("    // 004c547c  e8ff71ffff             -call 0x4bc680\n"
                        "    cpu.esp -= 4;\n    sub_4bc680(app, cpu);")
                if source.count(call) != 1 or read_pe(0x4c547c, 5).hex() != "e8ff71ffff":
                    raise ValueError("unexpected race view caller")
                source = '#include "world_presentation_observer.h"\n' + source.replace(call,
                    "    {\n    frdprobe::WorldViewObservation view(app, cpu);\n" + call + "\n    }")
                fan_raw = bytes.fromhex("68b0db7c008d47fe50ff1560f99e00")
                begin, end = "    // 004c3aa5 ", "    // 004c3ab4 "
                if (source.count(begin) != 1 or source.count(end) != 1
                        or read_pe(0x4c3aa5, len(fan_raw)) != fan_raw):
                    raise ValueError("unexpected clipped scene fan")
                left, right = source.index(begin), source.index(end)
                if args.separate_scene_emission:
                    source = wrap_scene_draws(source, read_pe)
                    for site in (0x4c0cc7, 0x4c0f45):
                        raw = "ff1528f99e00"
                        line = (f"    // {site:08x}  {raw}           -call dword ptr [0x9ef928]\n"
                                "    cpu.ip = app->getMemory<x86::reg32>(x86::reg32(10418472) /* 0x9ef928 */);\n"
                                "    cpu.esp -= 4;\n    app->dynamic_call(cpu.ip, cpu);\n"
                                "    if (cpu.terminate) return;")
                        if source.count(line) != 1 or read_pe(site, 6).hex() != raw:
                            raise ValueError(f"Unexpected native line draw call at {site:#x}")
                        source = source.replace(line,
                            "    {\n    frdprobe::ResultsFadeLine scope(app, cpu);\n" + line + "\n    }")
                else:
                    source = (source[:left] + "    if (!frdprobe::omitWorldFan(app, cpu)) {\n"
                              + source[left:right] + "    }\n" + source[right:])
            patched = output / f"nfs3hp.{unit}.start.cpp"
            patched.write_text('#include "guest.h"\n' + source)
            if observed in command:
                command.remove(observed)
            else:
                command.remove(next(obj for obj in objects if obj.name == part + ".o"))
            command.insert(-2, patched)
        for unit, hooks in (
            (8, {0x434979: ("ff9280075f00", "observeWorldViewNode(app, cpu)")}),
            (29, {site: (raw, f"observeWorldViewPass(cpu, 0x{site:x})") for site, raw in (
                (0x4bc046, "e88589f7ff"), (0x4bc085, "e84689f7ff"),
                (0x4bc0db, "e8f088f7ff"), (0x4bc520, "e8ab84f7ff"))}),
        ):
            original = generation / f"nfs3hp.{unit}.cpp"
            previous = output / f"nfs3hp.{unit}.observed.cpp"
            source = (previous if previous in command else original).read_text()
            for site, (raw, witness) in hooks.items():
                marker = f"    // 00{site:x}  {raw}"
                if source.count(marker) < 1 or read_pe(site, len(raw) // 2).hex() != raw:
                    raise ValueError(f"unexpected view pass or dispatcher at 0x{site:x}")
                source = source.replace(marker, f"    frdprobe::{witness};\n" + marker)
            if args.simulation_compare and unit == 29:
                source = instrument_comparison_callbacks(source, read_pe)
            if args.local_car_restore_probe and unit == 29:
                source = instrument_local_restore(source, read_pe, unit)
            if args.separate_scene_emission and unit == 8:
                source = wrap_scene_draws(source, read_pe)
            if args.separate_scene_emission and unit == 29:
                source = wrap_scene_calls(source, read_pe, args.separate_overlay_emission)
                if args.separate_hud_emission:
                    source = wrap_hud_emission(source, read_pe, unit)
                if args.separate_pause_emission:
                    source = wrap_pause_presentation(source, read_pe)
            patched = output / f"nfs3hp.{unit}.view.cpp"
            patched.write_text('#include "world_presentation_observer.h"\n' + source)
            command.remove(previous if previous in command else next(
                obj for obj in objects if obj.name == original.name + ".o"))
            command.insert(-2, patched)
        unit = 34
        part = f"nfs3hp.{unit}.cpp"
        candidates = [path for path in command if isinstance(path, Path) and
                      (path.name == part + ".o" or path.name.startswith(f"nfs3hp.{unit}."))]
        if len(candidates) != 1:
            raise ValueError("Need one live translation for Results decoration")
        current, = candidates
        source = ((generation / part) if current.suffix == ".o" else current).read_text()
        call = ("    // 004d6c51  e88aa6feff             -call 0x4c12e0\n"
                "    cpu.esp -= 4;\n    sub_4c12e0(app, cpu);\n    if (cpu.terminate) return;")
        if (not (args.separate_scene_emission and args.separate_frontend_emission) or
                source.count(call) != 1 or read_pe(0x4d6c51, 5).hex() != "e88aa6feff"):
            raise ValueError("Unexpected Results decoration call")
        patched = output / "nfs3hp.34.results.cpp"
        exit_fan = ("    // 004d714d  e88ea1feff             -call 0x4c12e0\n"
                    "    cpu.esp -= 4;\n    sub_4c12e0(app, cpu);\n    if (cpu.terminate) return;")
        if (source.count(exit_fan) != 1 or read_pe(0x4d714d, 5).hex() != "e88ea1feff" or
            read_pe(0x4d7530, 5).hex() != "e8bbfbffff" or read_pe(0x4c3aae, 6).hex() != "ff1560f99e00"):
            raise ValueError("Unexpected Results exit geometry")
        source = source.replace(exit_fan, "    {\n    frdprobe::ResultsExitFan scope(app, cpu);\n" + exit_fan + "\n    }")
        patched.write_text('#include "scene_emission_scope.h"\n'
            + source.replace(call, "    {\n    frdprobe::ResultsDecoration scope(app, cpu);\n"
                             + call + "\n    }"))
        command.remove(current)
        command.insert(-2, patched)
        for unit in (37, 42, 51):
            source = texts[unit]
            part = f"nfs3hp.{unit}.cpp"
            if unit == 42:
                source = profile["observe_receiver"](profile["adapt_socket_controls"](source))
            source = profile["observe_tick_wait"](profile["observe_discovery"](source, part), part)
            if unit == 51 and args.ipx17a_core and args.ipx17a_lobby_capacity and args.ipx17b:
                queue_read = "    // 0051d827  8b7010 "
                if (source.count(queue_read) != 1 or source.count("L_0x0051d820:") != 1 or
                        read_pe(0x51d827, 11).hex() != "8b70108d4638e82e07ffff"):
                    raise ValueError("unexpected dedicated lobby peer queue boundary")
                source = '#include "ipx17a_role_boundary.h"\n' + source.replace(
                    queue_read,
                    "    if (ipx17a::unavailableLobbyPeerQueue(app, cpu)) goto L_0x0051d820;\n"
                    + queue_read)
            if unit == 37:
                # A producer may queue Prepare (0x14) and its stop (0x0f)
                # after the worker cleared pending work but before it takes
                # the audio lock to dequeue. Let EA consume the stop while
                # Prepare still belongs to the queue.
                for pc, raw in ((0x4e54e9, "ff15b8445300"), (0x4e54ef, "8b0db8455600"),
                                (0x4e5417, "c7402007000000"), (0x4e5548, "ff1588455300")):
                    if read_pe(pc, len(raw) // 2).hex() != raw:
                        raise ValueError(f"Unexpected native audio ordering boundary {pc:x}")
                marker = "    // 004e54ef  8b0db8455600 "
                if source.count(marker) != 1 or source.count("L_0x004e553c:") != 1:
                    raise ValueError("Unexpected native audio dequeue or loop")
                source = source.replace(marker, """    {
        const uint32_t audio = app->getMemory<uint32_t>(0x5645b8);
        const uint32_t command = app->getMemory<uint32_t>(audio + 0x78);
        if (command && app->getMemory<uint32_t>(audio + 0x24) == 0xf &&
            app->getMemory<uint32_t>(command + 0x94) == 0x14)
            goto L_0x004e553c; // Original unlock, then pending-command dispatch.
    }
""" + marker)
            observed = output / f"nfs3hp.{unit}.ipx.cpp"
            observed.write_text(source)
            command.remove(next(obj for obj in objects if obj.name == part + ".o"))
            command.insert(-2, observed)
        command[1:1] = ["-DSERVER_1B_LIVE_IPX=1", checkout / "experiments/netipx1/guest.cpp"]
        if args.native_race_input:
            command.insert(1, "-DSERVER_1B_NATIVE_RACE_INPUT=1")
        if args.native_pause_input:
            command.insert(1, "-DSERVER_1B_NATIVE_PAUSE_INPUT=1")
        command.insert(1, f"-I{checkout / 'experiments/netipx1'}")
    if args.local_kernel_closure:
        command.insert(-2, checkout / "experiments/netipx1/server-2c/native_kernel.cpp")
    if args.world_audio_tail_trial:
        source = texts[36]
        for site in (0x4e0de8,0x4e0df3):
            marker = f"    // {site:08x}  a3e0445600 "
            if source.count(marker)!=1 or read_pe(site,5).hex()!="a3e0445600":
                raise ValueError(f"unexpected original RNG store at {site:x}")
            source = source.replace(marker,f"    server_3a::observeRngWrite(app,cpu,{site:#x});\n"+marker)
        patched = output / "nfs3hp.36.rng.cpp"
        patched.write_text('#include "../server-3a/world_rng_trace.h"\n' + source)
        command.remove(next(obj for obj in objects if obj.name == "nfs3hp.36.cpp.o"))
        command.insert(-2,patched)
    if args.ipx17a_core:
        sys.path.insert(0, str(checkout / "scripts"))
        from netipx16b_profile import PARTS, instrument
        from netipx17a_race_profile import PARTS as race_parts, instrument as instrument_race

        command[1:1] = ["-DNFS_NETIPX16B=1", "-DSERVER_IPX17A_ROLE_PROBE=1"]
        if args.ipx17a_lobby_capacity:
            command.insert(1, "-DNFS_NETIPX17A_LOBBY_CAPACITY=1")
        if args.ipx17b:
            command.insert(1, "-DNFS_NETIPX17B=1")
        if args.ipx18a_grid:
            from netipx18a_grid_profile import instrument as instrument_grid
            command.insert(1, "-DNFS_NETIPX18A_GRID=1")
        if args.ipx18b_room_options:
            command.insert(1, "-DNFS_NETIPX18B_ROOM_OPTIONS=1")
        if args.touch_room_ai:
            if not (args.ipx17b and args.ipx18b_room_options and args.ipx_traffic_storage):
                cli.error('--touch-room-ai requires the dedicated lobby and traffic profile')
            command.insert(1, "-DNFS_NETIPX_TOUCH_ROOM_AI=1")
        if args.ipx17b_view_watch:
            command.insert(1, "-DNFS_NETIPX17B_VIEW_WATCH=1")
        for part in sorted(PARTS | race_parts | {"nfs3hp.3.cpp", "nfs3hp.4.cpp", "nfs3hp.5.cpp", "nfs3hp.22.cpp"}):
            candidates = [x for x in command if isinstance(x, Path) and
                          (x.name == part + ".o" or x.name.startswith(part.removesuffix(".cpp") + "."))]
            if len(candidates) != 1:
                raise ValueError(f"expected one live translation for {part}, found {candidates}")
            old, = candidates
            source = (generation / part).read_text() if old.suffix == ".o" else old.read_text()
            source = instrument_race(instrument(source, part, extended=args.ipx17b), part, read_pe,
                                     wide_start=args.ipx17a_lobby_capacity, extended=args.ipx17b)
            if args.ipx18a_grid:
                source = instrument_grid(source, part, read_pe, host=True)
            if part == "nfs3hp.3.cpp":
                start = source.index("void Application::sub_413bc0(")
                end = source.index("\nvoid Application::", start + 1)
                speech = source[start:end]
                car = "    // 00413ed7  8b15f4d46f00 "
                if (speech.count(car) != 1 or speech.count("L_0x00413ed0:") != 1 or
                        read_pe(0x413ed7, 6).hex() != "8b15f4d46f00" or
                        read_pe(0x413ed0, 7).hex() != "31d2e98c010000"):
                    raise ValueError("unexpected dedicated race speech selector")
                speech = speech.replace(car,
                    "    if (ipx17a::useGenericRaceSpeech(app, cpu)) {\n"
                    "        std::puts(\"[ipx17a-race-speech] pc=413ed7 fallback=413ed0 localRow=-1\");\n"
                    "        goto L_0x00413ed0;\n"
                    "    }\n" + car)
                source = '#include "ipx17a_role_boundary.h"\n' + source[:start] + speech + source[end:]
            if part == "nfs3hp.4.cpp":
                scene = "void Application::sub_41cdc0(WinApplication* app, x86::CPU& cpu)\n{\n"
                if (source.count(scene) != 1 or read_pe(0x41cdc0, 1).hex() != "51" or
                        read_pe(0x41babd, 5).hex() != "e8fe120000"):
                    raise ValueError("unexpected dedicated native scene pipeline")
                source = '#include "ipx17a_command_clock.h"\n' + source.replace(
                    scene, scene + "    ipx17a::SceneCostScope sceneCost(app, cpu);\n")
            if part == "nfs3hp.5.cpp":
                bound = "    // 00422d14  894dfc "
                if source.count(bound) != 1 or read_pe(0x422d14, 3).hex() != "894dfc":
                    raise ValueError("unexpected dedicated camera loop bound")
                source = '#include "ipx17a_role_boundary.h"\n' + source.replace(bound,
                    "    if (ipx17a::viewCpu == &cpu && cpu.ecx == 0 && ipx17a::omitDedicatedPresentation(app, cpu)) {\n"
                    "        cpu.ecx = uint32_t(-1); // Native signed, inclusive last-view index.\n"
                    "        std::puts(\"[ipx17a-local-view] pc=422d14 count=0 original camera setup retained\");\n"
                    "    }\n" + bound)
            if part == "nfs3hp.22.cpp":
                gauge = ("    // 0047f5f3  e848fdffff             -call 0x47f340\n"
                         "    cpu.esp -= 4;\n    sub_47f340(app, cpu);\n    if (cpu.terminate) return;\n")
                if source.count(gauge) != 1 or read_pe(0x47f5f3, 5).hex() != "e848fdffff":
                    raise ValueError("unexpected dedicated car-specific gauge call")
                source = '#include "ipx17a_role_boundary.h"\n' + source.replace(gauge,
                    "    if (!ipx17a::omitDedicatedPresentation(app, cpu)) {\n" + gauge +
                    "    } else {\n"
                    "        std::puts(\"[ipx17a-local-gauge] pc=47f5f3 car-specific gauge omitted\");\n"
                    "    }\n")
            if part == "nfs3hp.30.cpp":
                speech = ("    // 004c6316  e8a5d8f4ff             -call 0x413bc0\n"
                          "    cpu.esp -= 4;\n    sub_413bc0(app, cpu);\n    if (cpu.terminate) return;\n")
                if source.count(speech) != 1 or read_pe(0x4c6316, 5).hex() != "e8a5d8f4ff":
                    raise ValueError("unexpected race speech call")
                source = ('#include "ipx17a_role_boundary.h"\n'
                          'void stopDedicatedRacePrefix(win32::WinApplication*, x86::CPU&, uint32_t);\n'
                          'void observeDedicatedVoicePresence(win32::WinApplication*, const x86::CPU&);\n'
                          'bool supplyCreatorRoomPause(win32::WinApplication*, x86::CPU&);\n'
                          '#ifdef NFS_NETIPX_TOUCH_ROOM_AI\n'
                          'void continueAfterCreatorQuit(win32::WinApplication*, x86::CPU&);\n#endif\n'
                          + source.replace(speech, "    {\n        ipx17a::RaceSpeechScope scope(cpu);\n"
                                           + speech + "    }\n"))
                for pc, raw in ((0x4c60f6, "a1f4d46f00"), (0x4c6253, "e8f803feff"),
                                (0x4c638f, "e86cf8ffff"), (0x4c64cd, "893508015600")):
                    marker = f"    // {pc:08x}  {raw} "
                    if source.count(marker) != 1 or read_pe(pc, len(raw)//2).hex() != raw:
                        raise ValueError(f"unexpected dedicated race guard at {pc:x}")
                    source = source.replace(marker, f"    ::stopDedicatedRacePrefix(app, cpu, {pc:#x});\n" + marker)
                for pc, raw in ((0x4c4e40, "53"), (0x4c51ca, "8b15f4d46f00"), (0x4c51e5, "8b0495c8fa5e00")):
                    marker = f"    // {pc:08x}  {raw} "
                    if source.count(marker) != 1 or read_pe(pc, len(raw)//2).hex() != raw:
                        raise ValueError(f"unexpected dedicated world entry guard at {pc:x}")
                    source = source.replace(marker, "    if (ipx17a::testCreditBoundary)\n"
                                            f"        ::stopDedicatedRacePrefix(app, cpu, {pc:#x});\n" + marker)
                source = instrument_dedicated_command_clock(source, read_pe)
            if part == "nfs3hp.25.cpp":
                source = '#include "ipx17a_role_boundary.h"\n' + source
                if args.ipx17b:
                    forward_profile = ("    // 0049b3d3  e808ad0000             -call 0x4a60e0\n"
                                       "    cpu.esp -= 4;\n    sub_4a60e0(app, cpu);\n"
                                       "    if (cpu.terminate) return;")
                    if source.count(forward_profile) != 1 or read_pe(0x49b3d3, 5).hex() != "e808ad0000":
                        raise ValueError("unexpected dedicated lobby profile fanout")
                    source = '#include "lobby_profile_fanout.h"\n' + source.replace(forward_profile,
                        "    if (!ipx17a::queueLobbyProfileFanout(app, cpu)) {\n" + forward_profile + "\n    }")
                # This is limited to the Create prefix while the relay-facing
                # provider has still to open. A machine remains at index zero.
                create_writes = (
                    (0x49e64e, "6689157a227a00", " = cpu.dx;",
                     " = ipx17a::emptyRosterAtCreate(app, cpu) ? uint16_t{0xffff} : uint16_t(cpu.dx);"),
                    (0x49e655, "57", "    cpu.esp -= 4;",
                     "    cpu.esp -= 4;\n"
                     "    if (ipx17a::emptyRosterAtCreate(app, cpu)) {\n"
                     "        ipx17a::clearInitialRosterNames(app);\n"
                     "        goto L_0x0049e66e;\n    }"),
                )
                for pc, raw, original, replacement in create_writes:
                    mark = f"    // {pc:08x}  {raw} "
                    if source.count(mark) != 1 or read_pe(pc, len(raw)//2).hex() != raw:
                        raise ValueError(f"unexpected 17A roster initializer at {pc:x}")
                    start = source.index("\n", source.index(mark))
                    end = source.index("    // ", start)
                    if source[start:end].count(original) != 1:
                        raise ValueError(f"unexpected 17A roster write at {pc:x}")
                    source = source[:start] + source[start:end].replace(original, replacement) + source[end:]
                for pc, raw in ((0x49e636,"66893576227a00"), (0x49e655,"57"), (0x49e743,"e8c8650500")):
                    mark = f"    // {pc:08x}  {raw} "
                    if source.count(mark) != 1 or read_pe(pc, len(raw)//2).hex() != raw:
                        raise ValueError(f"unexpected 17A Create instruction at {pc:x}")
                    probe = f"    ipx17a::observeCreate(app, {pc:#x});\n"
                    source = source.replace(mark, probe + mark)
                if args.ipx17a_lobby_capacity:
                    read_ready = "    // 0049abb3  80b8f8f5790000 "
                    if source.count(read_ready) != 1 or read_pe(0x49abb3, 7).hex() != "80b8f8f5790000":
                        raise ValueError("unexpected dedicated Ready comparison")
                    source = source.replace(read_ready,
                        '    if (ipx16b::dedicatedLobbyCapacity(app) && cpu.ecx < ipx16b::playerCapacity)\n'
                        '        std::printf("[ipx17a-ready-row] pc=49abb3 machine=%u row=%u ready=%u\\n",\n'
                        '            uint32_t(cpu.edx), uint32_t(cpu.ecx),\n'
                        '            unsigned(app->getMemory<uint8_t>(ipx16b::readyRows + '
                        'ipx16b::readyRowSize * cpu.ecx + 8)));\n' + read_ready)
                start_loop = "L_0x0049ac04:\n    // 0049ac04  "
                if source.count(start_loop) != 1 or read_pe(0x49ac02, 2).hex() != "31d2":
                    raise ValueError("unexpected HOST Start readiness loop")
                source = source.replace(start_loop,
                    "    if (ipx17a::startAtFirstRemote(app, cpu)) {\n"
                    "        cpu.edx = 1;\n"
                    "        std::puts(\"[ipx17a-start-ready-loop] pc=49ac02 firstMachine=1\");\n"
                    "    }\n" + start_loop)
            if part == "nfs3hp.26.cpp":
                camera = ("    // 004a3500  e8ebf7f7ff             -call 0x422cf0\n"
                          "    cpu.esp -= 4;\n    sub_422cf0(app, cpu);\n    if (cpu.terminate) return;\n")
                race = "    // 004a352b  e8702d0200 "
                if (source.count(camera) != 1 or read_pe(0x4a3500, 5).hex() != "e8ebf7f7ff" or
                        source.count(race) != 1 or read_pe(0x4a352b, 5).hex() != "e8702d0200"):
                    raise ValueError("unexpected dedicated Loading camera boundary")
                source = ('#include "ipx17a_role_boundary.h"\n'
                          'void stopBeforeDedicatedCamera(win32::WinApplication*, x86::CPU&);\n'
                          'void stopBeforeDedicatedRace(win32::WinApplication*, x86::CPU&);\n'
                          + source.replace(camera, "    ::stopBeforeDedicatedCamera(app, cpu);\n"
                             "    {\n        ipx17a::ViewScope scope(cpu);\n" + camera + "    }\n")
                          .replace(race, "    ::stopBeforeDedicatedRace(app, cpu);\n" + race))
            if part == "nfs3hp.27.cpp":
                if args.ipx17b:
                    original = ("    // 004a68a1  e83af8ffff             -call 0x4a60e0\n"
                                "    cpu.esp -= 4;\n    sub_4a60e0(app, cpu);\n"
                                "    if (cpu.terminate) return;")
                    if source.count(original) != 1 or read_pe(0x4a68a1, 5).hex() != "e83af8ffff":
                        raise ValueError("unexpected native lobby roster publication")
                    source = '#include "lobby_roster_delivery.h"\n' + source.replace(
                        original, "    { ipx17a::LobbyRosterDelivery::NativeSend roster(app, cpu);\n"
                        + original + "\n    }")
                    for pc in (0x4a620a, 0x4a623d):
                        mark = f"    // {pc:08x}  85c0 "
                        if source.count(mark) != 1 or read_pe(pc, 2).hex() != "85c0":
                            raise ValueError(f"unexpected native lobby roster send result at {pc:x}")
                        source = source.replace(mark, "    ipx17a::LobbyRosterDelivery::NativeSend::observeResult(cpu);\n" + mark)
                dispatch = "    // 004a645e  ff148dbcec5500 "
                if source.count(dispatch) != 1 or read_pe(0x4a645e, 7).hex() != "ff148dbcec5500":
                    raise ValueError("unexpected native player profile dispatch")
                source = source.replace(dispatch,
                    "    if (ipx17a::discardStaleLobbyProfile(app, cpu)) goto L_0x004a6465;\n" + dispatch)
                if args.ipx17b:
                    source = 'void creatorRoomCloseBoundary(win32::WinApplication*, x86::CPU&, unsigned);\n' + source
                    for pc, raw in ((0x4a6616, "e865ec0400"), (0x4a661b, "31c0"),
                                    (0x4a6622, "e8a988ffff"), (0x4a6627, "e8c471f8ff")):
                        mark = f"    // {pc:08x}  {raw} "
                        if source.count(mark) != 1 or read_pe(pc, len(raw) // 2).hex() != raw:
                            raise ValueError(f"unexpected room release site at {pc:x}")
                        source = source.replace(mark, f"    ::creatorRoomCloseBoundary(app, cpu, {pc:#x});\n" + mark)
                source = '#include "ipx17a_role_boundary.h"\n' + source
                for pc, raw in ((0x4a66ea, "66891578227a00"), (0x4a67f6, "66893d7a227a00"),
                                (0x4a67fd, "66893dca227a00")):
                    mark = f"    // {pc:08x}  {raw} "
                    if source.count(mark) != 1 or read_pe(pc, len(raw)//2).hex() != raw:
                        raise ValueError(f"unexpected 17A roster publication at {pc:x}")
                    probe = f"    if (ipx17a::observeFirstJoin) ipx17a::observeCreate(app, {pc:#x});\n"
                    source = source.replace(mark, probe + mark)
                roster_code = "L_0x004a684a:\n    std::memcpy(&app->getMemory<void>(ipx16b::legacyRosterNames),"
                if source.count(roster_code) != 1 or read_pe(0x4a684a, 5).hex() != "b97c000000":
                    raise ValueError("unexpected 17A roster serialization boundary")
                source = source.replace(roster_code, roster_code.replace("\n", "\n"
                    "    if (ipx17a::dedicatedLobby) ipx17a::separateLobbySlots(app);\n", 1))
                if args.ipx17a_lobby_capacity:
                    # 4a6840 writes the temporary HOST row plus the remote
                    # row. A ninth remote would make it hit 7a228c (topology).
                    temporary_row = ('    // 004a6840  6689044d78227a00'
                        '       -mov word ptr [ecx*2 + 0x7a2278], ax\n'
                        '    app->getMemory<x86::reg16>(x86::reg32(8004216) /* 0x7a2278 */ + cpu.ecx * 2) = cpu.ax;')
                    if source.count(temporary_row) != 1 or read_pe(0x4a6840, 8).hex() != '6689044d78227a00':
                        raise ValueError('unexpected temporary roster row')
                    source = source.replace(temporary_row,
                        '    if (!ipx16b::dedicatedLobbyCapacity(app)) {\n' + temporary_row + '\n    }')
            patched = output / part
            patched.write_text(source)
            command[command.index(old)] = patched

        constructor = (generation / "nfs3hp.cpp").read_text()
        end = "{ voodoo2a::s__rsrcSegment, 0xab8200, 1024 } })"
        if constructor.count(end) != 1:
            raise ValueError("unexpected headless image section layout")
        constructor = constructor.replace(end, "{ voodoo2a::s__rsrcSegment, 0xab8200, 1024 }, { nullptr, ipx16b::sectionBase, ipx16b::sectionSize } })")
        patched = output / "nfs3hp.cpp"
        patched.write_text('#include "ipx16b_layout.h"\n' + constructor)
        original_object, = [x for x in command if isinstance(x, Path) and x.name == "nfs3hp.cpp.o"]
        command[command.index(original_object)] = patched
    if args.trace_ipx17a_shutdown:
        compile_db = json.loads((core.parent / 'compile_commands.json').read_text())
        winapp, = [row for row in compile_db if row['file'].endswith('/src/lib/winapp.cpp')]
        original = Path(winapp['file']).read_text()
        start = original.index('WinApplication::~WinApplication()')
        end = original.index('\n}\n', start)
        destructor = original[start:end]

        def trace(anchor, before, after=''):
            nonlocal destructor
            if destructor.count(anchor) != 1:
                raise ValueError(f'unexpected WinApplication teardown, missing {anchor!r}')
            destructor = destructor.replace(anchor, before + anchor + after)

        trace('    Timer::shutdown();', '    std::puts("[ipx17a-app-cleanup] timer-enter");\n',
              '\n    std::puts("[ipx17a-app-cleanup] timer-return");')
        trace('    m_resourceContext->lock();', '    std::puts("[ipx17a-app-cleanup] resource-lock-enter");\n',
              '\n    unsigned observedResources = 0;\n    std::puts("[ipx17a-app-cleanup] resource-lock-return");')
        trace('        delete it->second;',
              '        if (++observedResources <= 256) std::printf("[ipx17a-app-cleanup] resource=%x thread=%u enter\\n",\n'
              '            unsigned(it->first), unsigned(dynamic_cast<Thread*>(it->second) != nullptr));\n',
              '\n        if (observedResources <= 256) std::printf("[ipx17a-app-cleanup] resource=%x returned\\n", unsigned(it->first));')
        trace('    m_resourceContext->unlock();', '', '\n    std::puts("[ipx17a-app-cleanup] resources-retired");')
        observed = output / 'winapp.room_exit.cpp'
        observed.write_text('#include <cstdio>\n' + original[:start] + destructor + original[end:])
        obj = output / 'winapp.room_exit.cpp.o'
        compile_cmd = shlex.split(winapp['command'])
        compile_cmd[compile_cmd.index('-o') + 1] = str(obj.resolve())
        compile_cmd[compile_cmd.index(winapp['file'])] = str(observed.resolve())
        subprocess.run(compile_cmd, cwd=winapp['directory'], check=True)
        command.insert(command.index(core), obj)
    if args.ipx17c_clock_trace:
        command[1:1] = ["-DNFS_NETIPX17C_TRACE=1", "-Wl,--wrap=_ZN5win3210pauseaudit8acquiredEdyj"]
        points = {
            7: [(0x42dc6b, "a100fe5e00",
                 "ipx17c::onSignal(app->getMemory<uint32_t>(0x5efdf4), app->getMemory<uint32_t>(0x55e2d0))")],
            30: [(pc, raw, f"ipx17a::traceCreditStage(ipx17c::Stage::{stage}, app, cpu)")
                 for pc, raw, stage in [
                     (0x4c60fd, "e82e040000", "producerEnter"), (0x4c6102, "85c0", "producerResult"),
                     (0x4c61ce, "e80dfffdff", "fanoutEnter"), (0x4c61d3, "89ec", "fanoutReturn")]],
        }
        for part, sites in points.items():
            path, = [arg for arg in command if isinstance(arg, Path) and arg.parent == output
                     and arg.name.startswith(f"nfs3hp.{part}.") and arg.suffix == ".cpp"]
            source = path.read_text()
            for pc, raw, observer in sites:
                marker = f"    // {pc:08x}  {raw} "
                if source.count(marker) != 1 or read_pe(pc, len(raw) // 2).hex() != raw:
                    raise ValueError(f"unexpected timing witness at {pc:x}")
                source = source.replace(marker, f"    {observer};\n{marker}")
                if pc == 0x4c61ce:
                    pos = source.index(marker)
                    tail = source.index("    if (cpu.terminate) return;", pos) + len("    if (cpu.terminate) return;")
                    source = (source[:pos] +
                              "    {\n    const ipx17c::FanoutScope timing(ipx17c::active.load(std::memory_order_relaxed) &&\n"
                              "        ipx17a::useHostCommandClock(app, cpu) ? uint32_t(app->getMemory<uint32_t>(0x560104)) : 0u);\n" +
                              source[pos:tail] + "\n    }" + source[tail:])
            path.write_text('#include "ipx17a_command_clock.h"\n' + source)
    if args.ipx_traffic_storage:
        from netipx17d_traffic_storage_profile import load_sites, instrument as relocate_traffic_storage

        traffic_sites = load_sites(generation, read_pe)
        command.insert(1, "-DNFS_NETIPX17D_TRAFFIC_STORAGE=1")
        for part, sites in traffic_sites.items():
            candidates = [arg for arg in command if isinstance(arg, Path) and
                          (arg.name == part + ".o" or arg.name.startswith(part.removesuffix(".cpp") + "."))]
            if len(candidates) != 1:
                raise ValueError(f"expected one live traffic storage unit for {part}, found {candidates}")
            old, = candidates
            source = (generation / part).read_text() if old.suffix == ".o" else old.read_text()
            patched = output / part.replace(".cpp", ".traffic_storage.cpp")
            patched.write_text(relocate_traffic_storage(source, sites))
            command[command.index(old)] = patched
        # The captured-session helper contains native excerpts of 49acd0.
        # Patch their operands against the same stock manifest as the full unit.
        capture = output / "session_init_fragments.h"
        capture_source = capture.read_text()
        from netipx17d_traffic_storage_profile import collect
        capture_sites = collect(capture_source)
        capture_pinned = {
            **traffic_sites["nfs3hp.25.cpp"],
            **traffic_sites["nfs3hp.26.cpp"],
        }
        capture_expected = {0x49ad3f, 0x49ad6e, 0x49ad7c, 0x49ad88, 0x49ad94, 0x49ada0,
                            0x49adac, 0x49adba, 0x49adc8, 0x49add0, 0x49ade2, 0x4a341e}
        if set(capture_sites) != capture_expected or any(
                capture_pinned.get(pc) != site for pc, site in capture_sites.items()):
            raise ValueError("unexpected captured-session traffic references")
        capture.write_text(relocate_traffic_storage(capture_source, capture_sites))

        for pc, raw in ((0x473e2e, "891528d56f00"), (0x42c7bf, "31d2")):
            if read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f"unexpected traffic component boundary at {pc:#x}")
        constructor = output / "nfs3hp.cpp"
        source = constructor.read_text()
        end = "{ nullptr, ipx16b::sectionBase, ipx16b::sectionSize } })"
        if source.count(end) != 1:
            raise ValueError("unexpected map for isolated traffic storage")
        arena = "{ nullptr, ipx17d::arenaBase, ipx17d::arenaSize }"
        constructor.write_text('#include "ipx17d_traffic_layout.h"\n' +
            source.replace(end, "{ nullptr, ipx16b::sectionBase, ipx16b::sectionSize }, " + arena + " })"))
        print(f"[traffic-storage] {sum(map(len, traffic_sites.values()))} PE operands checked "
              f"across {len(traffic_sites)} native units", flush=True)
    if args.ipx_traffic_storage:
        from sc32_profile import apply_host as apply_schedulers
        from netipx_pursuit_audio_profile import apply_host as apply_audio
        apply_schedulers(command, output, read_pe)
        apply_audio(command, generation, output, read_pe)
    from voice_results_session_audit import instrument
    instrument(command, generation, output, read_pe, same_room=True, return_only=True)
    if args.conversion_grid:
        adapter = runpy.run_path(str(checkout / "scripts/prepare-conversion-asset-trial.py"))
        for unit in (0, 2, 7, 21, 30, 32):
            part = f"nfs3hp.{unit}.cpp"
            original, = [arg for arg in command if isinstance(arg, Path) and
                         (arg.name == part + ".o" or
                          arg.name.startswith(part.removesuffix(".cpp") + ".") and arg.suffix == ".cpp")]
            text = (generation / part).read_text() if original.suffix == ".o" else original.read_text()
            patched = output / f"nfs3hp.{unit}.conversion.cpp"
            patched.write_text(adapter["apply_hooks"](part, text, args.pe, host_grid=True))
            command[command.index(original)] = patched
        command[1:1] = ["-DNFS_CONVERSION_ROOM=1", f"-I{checkout / 'experiments/modern-glide3'}"]
    if (args.pe.parent / 'car-catalogue.tsv').is_file():
        constructor = output / 'nfs3hp.cpp'
        source = constructor.read_text()
        end = '{ nullptr, ipx17d::arenaBase, ipx17d::arenaSize } })'
        if source.count(end) != 1:
            raise ValueError('catalogue requires the dedicated HOST image layout')
        extra = '{ nullptr, car_catalogue::sectionBase, car_catalogue::sectionSize }'
        constructor.write_text('#include <lib/car_catalogue.h>\n' + source.replace(end,
            '{ nullptr, ipx17d::arenaBase, ipx17d::arenaSize }, ' + extra + ' })'))
    if args.ipx17b:
        # Traffic/audio profiles can replace the constructor translation unit.
        constructor, = (part for part in command if isinstance(part, Path) and
                        part.name in ('nfs3hp.cpp', 'nfs3hp.pursuit_audio.cpp'))
        constructor.write_text(compact_host_method_registration(constructor.read_text()))
    subprocess.run(command, check=True)


if __name__ == "__main__":
    main()
