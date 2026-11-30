"""Relocate reviewed NFS III catalogue operands in the translated PE."""

from pathlib import Path
import json
import re
from runpy import run_path

from modern_inputs import LAYOUT, PROJECT, fingerprint, verify_generation
from netipx16b_profile import change_operand

# Car menu descriptors point into these same arrays. The initializer verifies
# their stock pointers before publishing the relocated arrays to the UI.
RELOCATIONS = {
    0x5f3c00: ('cache', 3),
    0x554fa6: ('driverLabels - 2', 1),
    0x554fa8: ('driverLabels', 2),
    0x55500a: ('driverAllowed', 23),
    0x55506c: ('driverColours', 3),
    0x555130: ('opponentLabels', 1),
    0x555132: ('opponentLabels + 2', 1),
    0x555134: ('opponentLabels + 4', 1),
    0x555136: ('opponentLabels + 6', 1),
    0x555138: ('opponentLabels + 8', 2),
    0x55519a: ('opponentAllowed', 7),
    0x55519c: ('opponentAllowed + 2', 2),
    0x55519e: ('opponentAllowed + 4', 1),
    0x5551a0: ('opponentAllowed + 6', 2),
    0x5551a2: ('opponentAllowed + 8', 17),
    0x555204: ('opponentColours', 1),
    0x555208: ('opponentColours + 4', 1),
    0x55520c: ('opponentColours + 8', 1),
    0x555210: ('opponentColours + 12', 1),
    0x555214: ('opponentColours + 16', 3),
    0x5552d4: ('categories - 4', 1),
    0x5552d8: ('categories', 4),
    0x5553a0: ('categories + car_catalogue::categoryStride', 1),
    0x555468: ('categories + 2 * car_catalogue::categoryStride', 1),
    0x555530: ('categories + 3 * car_catalogue::categoryStride', 1),
}
SIZES = {
    0x43926a: ('83f832', 50, 'capacity'),
    0x4399f5: ('bbc8000000', 200, 'capacity * 4'),
    0x439a5d: ('83f831', 49, 'capacity - 1'),
    0x43a595: ('ba20030000', 800, 'categoryStride * 4'),
}
INSTRUCTION = re.compile(r'^    // (00[0-9a-f]{6})  ([a-f0-9]+) +(.+)$', re.M)


def patch_instruction(source, pc, raw, edit):
    marker = f'    // {pc:08x}  {raw} '
    first, *copies = source.split(marker)
    if not copies:
        raise ValueError(f'missing catalogue site {pc:#x}')
    result = [first]
    for rest in copies:
        i = rest.index('\n') + 1
        j = rest.index('    // ', i)
        edited = edit(rest[i:j])
        result.append(marker + rest[:i] + edited + rest[j:])
    return ''.join(result)


def unsigned_catalogue_branch(body):
    """Keep EA's invalid-index return/ABI; exclude its negative sentinel from the cache."""
    signed_condition = 'cpu.flags.zf || (cpu.flags.sf != cpu.flags.of)'
    if body.count(signed_condition) != 1:
        raise ValueError('unexpected translated catalogue index branch at 0x439a60')
    # Compare with capacity - 1 using unsigned flags. EA's -1 sentinel then
    # follows the existing invalid-index path and returns a null descriptor.
    return body.replace(signed_condition, 'cpu.flags.cf || cpu.flags.zf')


def patch_code(generation, pe):
    if fingerprint(pe) != LAYOUT['binaries']['nfs3.exe']:
        raise ValueError('catalogue requires the verified Modern PE')
    read_pe = run_path(str(PROJECT / 'experiments/netipx1/server-1b/build_simhts_probe.py'))['pe_reader'](pe)
    info = verify_generation(generation)
    counts = {addr: set() for addr in RELOCATIONS}
    edits = {}
    for unit in sorted(generation.glob('nfs3hp.[0-9]*.cpp')):
        source = unit.read_text()
        sites = {}
        changed = False
        for pc, raw, asm in INSTRUCTION.findall(source):
            pc = int(pc, 16)
            for literal in re.findall(r'\b0x([a-f0-9]{6})\b', asm):
                old = int(literal, 16)
                if old in RELOCATIONS:
                    counts[old].add(pc)
                    sites[pc] = raw, old, RELOCATIONS[old][0]
            if pc in SIZES:
                expected, old, dest = SIZES[pc]
                if raw != expected:
                    raise ValueError(f'changed native catalogue size at {pc:#x}')
                sites[pc] = raw, old, dest
        for pc, (raw, old, dest) in sites.items():
            if read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f'changed native catalogue instruction at {pc:#x}')
            marker = f'    // {pc:08x}  {raw} '
            first, *copies = source.split(marker)
            source = first + ''.join(change_operand(marker + body, pc, raw, old, 'car_catalogue::' + dest)
                                     for body in copies)
        if '    // 00439a60  7e04 ' in source:
            changed = True
            if read_pe(0x439a60, 2).hex() != '7e04':
                raise ValueError('changed native catalogue index branch at 0x439a60')
            source = patch_instruction(source, 0x439a60, '7e04', unsigned_catalogue_branch)
        if '    // 00439d90  53 ' in source:
            changed = True
            source = patch_instruction(source, 0x439d90, '53',
                lambda body: '    car_catalogue::initialize(app);\n    car_catalogue::inheritNativeRewards(app);\n' + body)
            source = patch_instruction(source, 0x43a34a, 'e861ebffff',
                lambda body: '    car_catalogue::checkCount(cpu.eax);\n'
                             '    std::printf("[car-catalogue] native total=%u\\n", uint32_t(cpu.eax));\n' + body)
            source = patch_instruction(source, 0x439c14, 'f6808003000001',
                lambda body: '''    {
        const auto id = car_catalogue::fromGuid(app, uint32_t(cpu.eax) + 0x31c);
        if (!id.empty()) {
            if (car_catalogue::allowed(app, id)) goto L_addon_unlocked;
            goto L_0x00439cb7;
        }
    }
''' + body)
            marker = '    // 00439c1d  31c0 '
            if source.count(marker) != 1:
                raise ValueError('unexpected unlocked-car epilogue')
            source = source.replace(marker, 'L_addon_unlocked:\n' + marker)
            source = patch_instruction(source, 0x43a60a, '89b8d8525500',
                lambda body: body.replace('cpu.eax + ', 'cpu.ecx * car_catalogue::categoryStride + cpu.ebx + '))
            source = patch_instruction(source, 0x43a6c7, '8b848ad8525500',
                lambda body: body.replace('cpu.edx + ', '(cpu.edx / 200) * car_catalogue::categoryStride + '))
            source = patch_instruction(source, 0x43a789, '7425',
                lambda body: '    if (cpu.flags.zf) car_catalogue::refreshAddonColour(app, cpu.edx);\n' + body)
        for pc in (0x43a3c2, 0x43a451):
            if f'    // {pc:08x}  05bd070000 ' not in source:
                continue
            changed = True
            if read_pe(pc, 5).hex() != '05bd070000':
                raise ValueError(f'unexpected car label producer at {pc:#x}')
            source = patch_instruction(source, pc, '05bd070000',
                lambda body: body.replace('x86::sreg32(1981 /*0x7bd*/)', 'car_catalogue::labelBase'))
        if '    // 004d17ca  3dbd070000 ' in source:
            changed = True
            if read_pe(0x4d17ca, 5).hex() != '3dbd070000' or read_pe(0x4d17d8, 6).hex() != '8d9043f8ffff':
                raise ValueError('unexpected car label decoder')
            source = patch_instruction(source, 0x4d17ca, '3dbd070000',
                lambda body: """    if (uint32_t(cpu.eax) - car_catalogue::labelBase < car_catalogue::capacity) {
        cpu.edx = uint32_t(cpu.eax) - car_catalogue::labelBase;
        goto L_car_catalogue_label;
    }
""" + body)
            marker = '    // 004d17de  89d0 '
            source = source.replace(marker, 'L_car_catalogue_label:\n' + marker)
        for pc, raw, config, destination in (
                # Audio: native racer configs, never the overlapping traffic IDs.
                (0x40a0eb, '83ff31', 'car_catalogue::configurationAddress(0x6fd52c + 108 * app->getMemory<uint32_t>(cpu.ebp - 4))', '0x0040a0f4'),
                (0x413c49, '83fa31', 'car_catalogue::configurationAddress(0x6fd52c)', '0x00413cde'),
                (0x413d7c, '83fa31', 'car_catalogue::configurationAddress(0x6fd598)', '0x00413e14'),
                (0x413ec7, '83fa31', 'car_catalogue::configurationAddress(0x6fd670)', '0x00414063'),
                (0x41405c, '83fa31', 'car_catalogue::configurationAddress(0x6fd52c + 9 * uint32_t(cpu.eax))', '0x00414063'),
                (0x42b4bf, '83ff31', 'cpu.eax', '0x0042b4c4'),
                (0x42c31b, '83fe31', 'cpu.eax', '0x0042c320'),
                (0x42c9e0, '83fb31', 'cpu.edx', '0x0042c9e5'),
                # Snapshot serializer: preserve EA's GUID copy for real racers.
                (0x478200, '83ff31', 'car_catalogue::configurationAddress(uint32_t(cpu.eax) + 0x19ec)', '0x00478234'),
                (0x4b7db5, '83fe31', 'cpu.eax', '0x004b7dba'),
                (0x4c601a, '83fe31', 'cpu.eax', '0x004c5fb5')):
            if f'    // {pc:08x}  {raw} ' not in source:
                continue
            changed = True
            if read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f'unexpected runtime car classification at {pc:#x}')
            source = patch_instruction(source, pc, raw, lambda body:
                f'    if (car_catalogue::extendedRaceModel(app, {config})) goto L_{destination};\n' + body)
            found = f'    // {int(destination, 16):08x}  '
            label = f'L_{destination}:\n'
            if label not in source:
                source = source.replace(found, label + found)
        # Frontend car-name/showcase speech receives the selected catalogue ordinal.
        for pc, destination in ((0x4c9651, '0x004c9661'), (0x4c973c, '0x004c974c')):
            if f'    // {pc:08x}  83f931 ' not in source:
                continue
            changed = True
            if read_pe(pc, 3).hex() != '83f931':
                raise ValueError(f'unexpected frontend car audio classification at {pc:#x}')
            source = patch_instruction(source, pc, '83f931', lambda body:
                f'    if (car_catalogue::extendedCatalogueModel(app, cpu.ecx)) goto L_{destination};\n' + body)
            found = f'    // {int(destination, 16):08x}  '
            label = f'L_{destination}:\n'
            if label not in source:
                source = source.replace(found, label + found)
        for pc, raw, config in (
                (0x428773, 'e8380b0100', 'app->getMemory<uint32_t>(cpu.edx + 0x220)'),
                (0x42ca40, 'e86bc80000', 'cpu.edx')):
            if f'    // {pc:08x}  {raw} ' not in source:
                continue
            changed = True
            if read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f'unexpected stock traffic directory call at {pc:#x}')
            source = patch_instruction(source, pc, raw, lambda body:
                f'    if (const auto directory = car_catalogue::stockTrafficDirectory(app, {config}))\n'
                '        cpu.eax = directory;\n    else {\n' + body + '    }\n')
        if '    // 0044efe7  e8b4f1ffff ' in source:
            changed = True
            for pc, raw, hook in ((0x44e1ca, '31ff', 'recordSingleWin'),
                                  (0x44efec, 'ba9c945300', 'inheritNativeRewards')):
                if read_pe(pc, len(raw) // 2).hex() != raw:
                    raise ValueError(f'unexpected award boundary at {pc:#x}')
                source = patch_instruction(source, pc, raw,
                    lambda body: f'    car_catalogue::{hook}(app);\n' + body)
        if '    // 004dc6bf  8b45fc ' in source:
            changed = True
            for pc, raw, skip in ((0x4dc6bf, '8b45fc', 'L_0x004dc6ea'),
                                  (0x4dc79c, '8b45fc', 'L_0x004dc7e4')):
                if read_pe(pc, len(raw) // 2).hex() != raw:
                    raise ValueError(f'unexpected car specification boundary at {pc:#x}')
                source = patch_instruction(source, pc, raw,
                    lambda body: '    if (!car_catalogue::fromGuid(app, uint32_t(cpu.eax) + 0x31c).empty()) '
                                 f'goto {skip};\n' + body)
        if sites or changed:
            edits[unit] = '#include <lib/car_catalogue.h>\n' + source
    for addr, (_, n) in RELOCATIONS.items():
        if len(counts[addr]) != n:
            raise ValueError(f'unexpected catalogue references at {addr:#x}: {len(counts[addr])} != {n}')
    for unit, source in edits.items():
        unit.write_text(source)
        info['files'][unit.name] = fingerprint(unit)
    info['carCatalogue'] = {'adapter': fingerprint(Path(__file__)), 'units': sorted(p.name for p in edits)}
    (generation / 'generation-info.json').write_text(json.dumps(info, indent=2) + '\n')
    verify_generation(generation)
    print(f'Catalogue capacity profile: {sum(map(len, counts.values()))} PE-verified address operands', flush=True)
