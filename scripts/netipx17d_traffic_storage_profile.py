"""Redirect the enlarged storage in the isolated 24-entity dedicated profile."""
from collections import defaultdict
from pathlib import Path
import json
import re

from netipx16b_profile import change_operand

# The classification and pointer tables have explicit +/- one-entry operands.
# Resolve by instruction role, not by whichever adjacent arena owns the number.
ranges = (
    (0x6fd52c, 16 * 108, 'configRows'),
    (0x5e1120, 1, 'carObjects'), (0x5eabe0, 1, 'carWorkspace'),
    (0x5efac8, 16 * 4, 'allCars'),
    (0x5efb08, 16 * 4, 'sharedActors'),
    (0x5efb48, 16 * 4, 'traffic'),
    (0x5efc88, 16 * 4, 'classified'),
    (0x5efcc8, 16 * 4, 'previousClassification'),
    (0x5efd48, 16 * 4, 'teardown'),
    (0x5efe10, 20 * 4, 'collisionCandidates'),
)
aliases = {0x5efac4: 'allCars', 0x5efc84: 'classified', 0x5efcc4: 'previousClassification'}
expanded_sizes = {
    0x42c6e0: ('83f810', 16, 'capacity'),
    0x42c729: ('bac09a0000', 0x9ac0, 'capacity * ipx17d::carStride'),
    0x42c738: ('bac04a0000', 0x4ac0, 'capacity * ipx17d::workspaceStride'),
}
# 40c4f0 keeps one DWORD per human in its traffic-partition chooser.
# Native uses both one-based and zero-based forms of the same stack array.
# The 16th write otherwise lands on saved EBP. The epilogue resets ESP from EBP.
traffic_partition_frame = (
    (0x40c4f8, '83ec3c', 0x3c, '4 * ipx16b::playerCapacity'),
    (0x40c510, '895485c0', -0x40, '-4 - 4 * ipx16b::playerCapacity'),
    (0x40c54b, 'ff4429c4', -0x3c, '-4 * ipx16b::playerCapacity'),
    (0x40c567, '8b742ac4', -0x3c, '-4 * ipx16b::playerCapacity'),
)
# The Loading type-5 transfer uses a logical source/destination cursor
# through the stock race settings block. Preserve its wire format.
configuration_transfer = (
    (0x4c5f66, 'f2a5', '32', 'read'),
    (0x4c5f6d, 'f2a4', '8', 'read'),
    (0x4c60a2, 'f2a5', '32', 'write'),
    (0x4c60a9, 'f2a4', '8', 'write'),
)
# 474d17 calls 4781b0 with the live settings image. Reading a model and
# copying its original four resource words uses this same image argument.
# Leave the independently passed legacy replay images as they were.
resource_records = (
    (0x4781f6, '8bb8001a0000', 'cpu.eax + x86::reg32(6656) /* 0x1a00 */', 'read'),
    (0x47821b, '81c2ec190000', 'cpu.edx', 'pointer'),
    (0x47824c, '8b86001a0000', 'cpu.esi + x86::reg32(6656) /* 0x1a00 */', 'read'),
    (0x47825b, '8dbeec190000', 'cpu.edi', 'pointer'),
)
traffic_file_witnesses = (
    (0x40e01c, 'e8aff80000', 'beforeTrafficFile'),
    (0x40e021, '89c1', 'afterTrafficPath'),
    (0x41d8eb, 'e8a01d0c00', 'beforeTrackPathFormat'),
)
instruction = re.compile(r'^    // (00[0-9a-f]{6})  ([a-f0-9]+) +([^\n]+)', re.M)
address = re.compile(r'\b0x([0-9a-f]{6,8})\b')


def collect(source):
    sites = {}
    for pc, code, assembly in instruction.findall(source):
        pc = int(pc, 16)
        for old in {int(operand, 16) for operand in address.findall(assembly)}:
            if old in aliases:
                dest = aliases[old] + ' - 4'
            else:
                dest = next((f'{name} + {old - base}' for base, size, name in ranges
                             if base <= old < base + size), None)
            if dest is not None:
                if pc in sites and sites[pc] != (code, old, dest):
                    raise ValueError(f'ambiguous relocated operand at {pc:#x}')
                sites[pc] = (code, old, dest)
        if pc in expanded_sizes:
            expected, old, dest = expanded_sizes[pc]
            if code != expected or pc in sites:
                raise ValueError(f'changed capacity instruction at {pc:#x}')
            sites[pc] = (code, old, dest)
    return sites


def load_sites(generation, read_pe):
    manifest = json.loads(Path(__file__).with_name('netipx17d-traffic-storage-sites.json').read_text())
    actual = {}
    for source in sorted(generation.glob('nfs3hp.[0-9]*.cpp')):
        sites = collect(source.read_text())
        if sites:
            actual[source.name] = {f'{k:08x}': list(v) for k, v in sorted(sites.items())}
    if actual != manifest:
        raise ValueError('The native traffic storage translation inventory changed')
    result = defaultdict(dict)
    for part, sites in actual.items():
        for pc, (raw, old, dest) in sites.items():
            pc = int(pc, 16)
            if read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f'unexpected PE bytes at {pc:#x}')
            result[part][pc] = raw, old, dest
    for pc, raw, *_ in (*traffic_partition_frame, *configuration_transfer, *resource_records,
                         *traffic_file_witnesses,
                         (0x40c501, '8b1dc8fa5e00'), (0x4781cf, '8b45fc'),
                         (0x474d12, 'b840bb6f00'), (0x474d17, 'e894340000'),
                         (0x478263, 'a5')):
        if read_pe(pc, len(raw) // 2).hex() != raw:
            raise ValueError(f'unexpected traffic partition frame at {pc:#x}')
    return result


def instrument(source, sites):
    if collect(source) != sites:
        raise ValueError('Translation differs from the traffic relocation inventory')
    for pc, (raw, old, dest) in sites.items():
        # Some translated jump targets occur in more than one function body.
        # The manifest pins the original instruction in each copy.
        marker = f'    // {pc:08x}  {raw} '
        first, *copies = source.split(marker)
        if not copies:
            raise ValueError(f'missing storage instruction at {pc:#x}')
        source = first + ''.join(change_operand(marker + body, pc, raw, old, 'ipx17d::' + dest)
                                 for body in copies)
    partition = '    // 0040c501  8b1dc8fa5e00 '
    if 0x40c501 in sites:
        if source.count(partition) != 1:
            raise ValueError('unexpected traffic partition guard boundary')
        for pc, raw, old, expanded in traffic_partition_frame:
            source = change_operand(source, pc, raw, old, expanded)
        source = source.replace(partition,
            '    if (uint32_t(cpu.edi) > ipx16b::playerCapacity) {\n'
            '        std::fputs("[traffic-layout-overflow] traffic partition human count\\n", stderr);\n'
            '        std::abort();\n'
            '    }\n' + partition)
    if '    // 00473e2e  891528d56f00 ' in source:
        record_base = 'uint32_t(app->getMemory<uint32_t>(cpu.ebp - 4))'
        loop = '    // 004781cf  8b45fc '
        if source.count(loop) != 1:
            raise ValueError('unexpected settings image loop')
        source = source.replace(loop,
            '    if (' + record_base + ' == 0x6fbb40 && '
            'app->getMemory<uint32_t>(0x6fd510) > ipx17d::capacity) std::abort();\n' + loop)
        for pc, raw, operand, kind in resource_records:
            marker = f'    // {pc:08x}  {raw} '
            if source.count(marker) != 1:
                raise ValueError(f'changed settings image access at {pc:#x}')
            start = source.index(marker)
            end = source.index('    // ', start + len(marker))
            body = source[start:end]
            remapped = f'ipx17d::liveRaceRecordAddress({record_base}, {operand})'
            if kind == 'read':
                access = f'getMemory<x86::reg32>({operand})'
                if body.count(access) != 1:
                    raise ValueError(f'changed resource descriptor operand at {pc:#x}')
                body = body.replace(access, f'getMemory<x86::reg32>({remapped})')
            else:
                body += f'    {operand} = {remapped};\n'
            source = source[:start] + body + source[end:]
    if 0x4c5eee in sites:
        for pc, raw, bits, direction in configuration_transfer:
            marker = f'    // {pc:08x}  {raw} '
            if source.count(marker) != 1:
                raise ValueError(f'changed type-5 transfer boundary at {pc:#x}')
            start = source.index(marker)
            end = source.index('    // ', start + len(marker))
            body = source[start:end]
            operand = 'cpu.esi' if direction == 'read' else 'cpu.ees + cpu.edi'
            access = f'getMemory<x86::reg{bits}>({operand})'
            if body.count(access) != 1:
                raise ValueError(f'changed type-5 guest memory operand at {pc:#x}')
            relocated = f'getMemory<x86::reg{bits}>(ipx17d::configurationTransferAddress({operand}))'
            source = source[:start] + body.replace(access, relocated) + source[end:]
    collision = '    // 004310d2  890c8510fe5e00 '
    if 0x4310d2 in sites:
        if source.count(collision) != 1:
            raise ValueError('unexpected collision candidate guard boundary')
        source = source.replace(collision,
            '    if (uint32_t(cpu.eax) >= ipx17d::capacity) {\n'
            '        std::fprintf(stderr, "[traffic-layout-overflow] collision candidate pc=4310d2 index=%u\\n", uint32_t(cpu.eax));\n'
            '        std::abort();\n'
            '    }\n' + collision)
    for pc, raw in ((0x42c746, '3b0d10d56f00'), (0x428719, 'a19cfd5e00')):
        marker = f'    // {pc:08x}  {raw} '
        if source.count(marker) > 1:
            raise ValueError(f'ambiguous native storage guard at {pc:#x}')
        if marker in source:
            # Both guards precede indexing. The registration loop must leave
            # one usable slot for the current vehicle.
            registration = pc == 0x428719
            pointer = '0x5efd9c' if registration else '0x6fd510'
            op = '>=' if registration else '>'
            source = source.replace(marker,
                f'    if (uint32_t(app->getMemory<uint32_t>({pointer})) {op} ipx17d::capacity) {{\n'
                f'        std::fprintf(stderr, "[traffic-layout-overflow] pc={pc:x}\\n");\n'
                '        std::abort();\n'
                f'    }}\n{marker}')
    for pc, raw, witness in (
        (0x473e2e, '891528d56f00', 'applyTrafficConstructorLimit'),
        (0x42c7bf, '31d2', 'inspectTrafficStorage'),
        (0x4c4ab5, '5d', 'observeTrafficWorld'),
    ):
        marker = f'    // {pc:08x}  {raw} '
        if source.count(marker) > 1:
            raise ValueError(f'ambiguous traffic component boundary at {pc:#x}')
        if marker in source:
            source = source.replace(marker, f'    ipx17d::{witness}(app, cpu);\n{marker}')
    for pc, raw, witness in traffic_file_witnesses:
        marker = f'    // {pc:08x}  {raw} '
        if source.count(marker) > 1:
            raise ValueError(f'ambiguous traffic file witness at {pc:#x}')
        source = source.replace(marker, f'    ipx17d::{witness}(app, cpu, 0x{pc:x});\n{marker}')
    return '#include <cstdio>\n#include <cstdlib>\n#include "server-1b/ipx17d_traffic_probe.h"\n' + source
