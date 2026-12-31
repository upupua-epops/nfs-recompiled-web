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


def safe_tournament_points(body):
    native = '    cpu.dx = app->getMemory<x86::reg16>(x86::reg32(4542224) /* 0x454f10 */ + cpu.esi * 2);\n'
    if body != native:
        raise ValueError('unexpected native Tournament point read')
    return ('#ifdef NFS_ADDON_CAREER\n'
            '    cpu.dx = custom_event::tournamentPoints(app, unsigned(cpu.esi));\n'
            '#else\n' + body + '#endif\n')


def safe_tournament_track_label(body):
    native = '    cpu.ebx = app->getMemory<x86::reg32>(x86::reg32(5623812) /* 0x55d004 */ + cpu.eax * 4);\n'
    if body != native:
        raise ValueError('unexpected native Tournament track caption read')
    return ('#ifdef NFS_ADDON_CAREER\n'
            '    cpu.ebx = custom_event::tournamentTrackLabel(app, unsigned(cpu.eax));\n'
            '#else\n' + body + '#endif\n')


def patch_player_selector(source, read_pe):
    # EA stores the catalogue ordinal in its selection descriptor. Only the
    # open widget uses display rows, including the hover and scroll positions.
    for name_offset, draw_flags, input_flags, sites in (
            (0x60, 0x30, 4, (
                (0x461f68, '01d2', 'Draw', 'edx', 'edx', 'Native'),
                (0x461fbb, 'c1e002', 'Draw', 'eax', 'eax', 'Native'),
                (0x461fe6, 'a1b0d26f00', 'Draw', 'cl', 'cl', 'Native'),
                (0x46201b, '8b15aed26f00', 'Draw', 'cl', 'cl', 'Native'),
                (0x462531, '66894352', 'Input', 'ax', 'ax', 'Display'),
                (0x46264e, '01c0', 'Input', 'eax', 'eax', 'Native'),
                (0x46265e, '8b55f0', 'Input', 'eax', 'eax', 'Native'),
            )),
            (0x64, 0x3c, 8, (
                (0x46379e, '01d2', 'Draw', 'edx', 'edx', 'Native'),
                (0x4637f1, 'c1e002', 'Draw', 'eax', 'eax', 'Native'),
                (0x46382d, '8b15b0d26f00', 'Draw', 'cl', 'cl', 'Native'),
                (0x463861, '8b15aed26f00', 'Draw', 'cl', 'cl', 'Native'),
                (0x464187, '66894356', 'Input', 'ax', 'ax', 'Display'),
                (0x46428a, '01c0', 'Input', 'eax', 'eax', 'Native'),
                (0x46429a, '8b55f0', 'Input', 'eax', 'eax', 'Native'),
            ))):
        for pc, raw, phase, target, row, result in sites:
            if read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f'unexpected native player car selector at {pc:#x}')
            widget, flags = ('esi', draw_flags) if phase == 'Draw' else ('ebx', input_flags)
            source = patch_instruction(source, pc, raw, lambda body:
                f'    cpu.{target} = car_catalogue::playerCarMenuRow(app,'
                f' app->getMemory<uint32_t>(cpu.{widget} + {name_offset:#x}),\n'
                f'        app->getMemory<uint32_t>(cpu.ebp - {flags:#x}),'
                f' int32_t(cpu.{row}), car_catalogue::CarMenuOrder::{result});\n' + body)
    return source


def patch_code(generation, pe, *, loading_slides=False):
    if fingerprint(pe) != LAYOUT['binaries']['nfs3.exe']:
        raise ValueError('catalogue requires the verified Modern PE')
    read_pe = run_path(str(PROJECT / 'experiments/netipx1/server-1b/build_simhts_probe.py'))['pe_reader'](pe)
    info = verify_generation(generation)
    counts = {addr: set() for addr in RELOCATIONS}
    edits = {}
    loading_sites = 0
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
        if unit.name == 'nfs3hp.18.cpp':
            changed = True
            source = patch_player_selector(source, read_pe)
        if '    // 00439a60  7e04 ' in source:
            changed = True
            if read_pe(0x439a60, 2).hex() != '7e04':
                raise ValueError('changed native catalogue index branch at 0x439a60')
            source = patch_instruction(source, 0x439a60, '7e04', unsigned_catalogue_branch)
        if '    // 00439d90  53 ' in source:
            changed = True
            source = patch_instruction(source, 0x439d90, '53',
                lambda body: '    car_catalogue::initialize(app);\n' + body)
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
        if '    // 004dc6bf  8b45fc ' in source:
            changed = True
            for pc, raw, skip in ((0x4dc6bf, '8b45fc', 'L_0x004dc6ea'),
                                  (0x4dc79c, '8b45fc', 'L_0x004dc7e4')):
                if read_pe(pc, len(raw) // 2).hex() != raw:
                    raise ValueError(f'unexpected car specification boundary at {pc:#x}')
                source = patch_instruction(source, pc, raw,
                    lambda body: '    if (!car_catalogue::fromGuid(app, uint32_t(cpu.eax) + 0x31c).empty()) '
                                 f'goto {skip};\n' + body)
        slide_site = '    // 004950a0  83c410 '
        if loading_slides and slide_site in source:
            # The preceding cdecl sprintf leaves its first argument (basename
            # destination) at ESP until EA removes the four arguments.
            if read_pe(0x49509a, 9).hex() != '50e8f0a5040083c410':
                raise ValueError('unexpected native loading-slide formatter')
            loading_sites += source.count(slide_site)
            source = patch_instruction(source, 0x4950a0, '83c410', lambda body:
                '    car_catalogue::loadingSlide(app, cpu.ebp + 0x7e,'
                ' app->getMemory<uint32_t>(cpu.esp));\n' + body)
            changed = True
        if sites or changed:
            edits[unit] = '#include <lib/car_catalogue.h>\n' + source
    if loading_slides and not loading_sites:
        raise ValueError('missing native loading-slide formatter')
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

def patch_results(generation, pe):
    """Install read-only observations on the verified native result/award paths."""
    if fingerprint(pe) != LAYOUT['binaries']['nfs3.exe']:
        raise ValueError('career observations require the verified Modern PE')
    read_pe = run_path(str(PROJECT / 'experiments/netipx1/server-1b/build_simhts_probe.py'))['pe_reader'](pe)
    info = verify_generation(generation)
    sites = {
        0x439d90: ('53', 'start(app)'),
        0x44e1ca: ('31ff', 'observeCompetitive(app)'),
        0x44e27d: ('800da8d26f0001', 'observeTrophy(app, 0)'),
        0x44e344: ('800da8d26f0002', 'observeTrophy(app, 1)'),
        0x44e310: ('881da8d26f00', 'observeTrophy(app, 2)'),
        0x44e397: ('668915b0d26f00', "observePursuit(app, 'Q')"),
        0x44e41b: ('668915b2d26f00', "observePursuit(app, 'E')"),
        0x44e3b7: ('800da8d26f0008', 'observeTrophy(app, 3)'),
        0x44e43b: ('800da8d26f0010', 'observeTrophy(app, 4)'),
    }
    found = set()
    for unit in sorted(generation.glob('nfs3hp.[0-9]*.cpp')):
        source = unit.read_text()
        original = source
        for pc, (raw, call) in sites.items():
            if f'    // {pc:08x}  {raw} ' not in source:
                continue
            if read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f'unexpected career boundary at {pc:#x}')
            custom_gate = '    if (custom_event::customResults()) goto L_0x0044e453;\n' if pc == 0x44e1ca else ''
            source = patch_instruction(source, pc, raw, lambda body:
                f'#ifdef NFS_ADDON_CAREER\n{custom_gate}    addon_career::{call};\n#endif\n' + body)
            found.add(pc)
        if source != original:
            unit.write_text('#ifdef NFS_ADDON_CAREER\n#include <lib/addon_career.h>\n'
                            '#include <lib/custom_event.h>\n#endif\n' + source)
            info['files'][unit.name] = fingerprint(unit)
    if found != sites.keys():
        raise ValueError(f'missing career observation sites: {sorted(sites.keys() - found)}')
    info['addonCareer'] = {'adapter': fingerprint(Path(__file__)), 'sites': sorted(found)}
    patch_garage(generation, read_pe, info)
    (generation / 'generation-info.json').write_text(json.dumps(info, indent=2) + '\n')
    verify_generation(generation)


def guard_tournament_lap_default(source, read_pe):
    pc, encoding = 0x44c269, 'a3b0d46f00'
    if read_pe(pc, len(encoding) // 2).hex() != encoding:
        raise ValueError(f'Unexpected Tournament lap default at {pc:#x}')
    # EA refreshes its original Tournament default during menu updates.
    def guard(body):
        native = '    app->getMemory<x86::reg32>(x86::reg32(7328944) /* 0x6fd4b0 */) = cpu.eax;\n'
        if body != native:
            raise ValueError('Unexpected translated Tournament lap default')
        return ('#ifdef NFS_ADDON_CAREER\n'
                '    if (custom_event::useNativeTournamentLapDefault(app))\n'
                '#endif\n    ' + body)
    return patch_instruction(source, pc, encoding, guard)


def patch_garage(generation, read_pe, info):
    for pc in (0x442be1, 0x442be8, 0x442c41, 0x442c48, 0x442cdb, 0x442cf5, 0x4d185c, 0x4d188e):
        if read_pe(pc, 1) != b'\xc3':
            raise ValueError(f'Unexpected return instruction for Custom Event at {pc:#x}')
    for pc, encoding in ((0x44f510, '5351525589e5'), (0x44f5f0, '5351525589e5'),
                         (0x44f59a, 'e86d110900'), (0x44f5a4, 'c70010000000'),
                         (0x461270, '5156575589e5')):
        original = bytes.fromhex(encoding)
        if read_pe(pc, len(original)) != original:
            raise ValueError(f'Unexpected native records boundary for Custom Event at {pc:#x}')
    units = {
        13: (
            (0x446317, '8b1c8504d05500', 'custom_event::tournamentTrackLabel'),
        ),
        12: (
            (0x442b90, '53', 'if (custom_event::list(app, cpu, addon_garage::List::Colour) ||'
             ' addon_garage::list(app, cpu, addon_garage::List::Colour)) return;'),
            (0x442bf0, '53', 'if (custom_event::list(app, cpu, addon_garage::List::Enabled) ||'
             ' addon_garage::list(app, cpu, addon_garage::List::Enabled)) return;'),
            (0x442c80, '53', 'if (custom_event::list(app, cpu, addon_garage::List::Labels) ||'
             ' addon_garage::list(app, cpu, addon_garage::List::Labels)) return;'),
        ),
        14: (
            (0x449676, 'e86d490a00', 'addon_garage::setupResource(app, cpu.eax);'),
            (0x44b392, 'a130925500', 'custom_event::frame(app, cpu);\n    if (cpu.terminate) return;\n'
             '#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_GLIDE3_TOUCH_PREVIEW)\n'
             '    custom_event::roomEditorFrame(app, netipx1::nativeRoomMayEdit(app, cpu) &&'
             ' custom_event::roomEditorMode(app));\n#endif\n'
             '    addon_garage::beforeInput(app);'),
            (0x44b3ba, 'e8d1f70800', 'addon_garage::render(app, cpu);\n    custom_event::render(app, cpu);'),
            (0x44b3d9, '837df000', '#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_GLIDE3_TOUCH_PREVIEW)\n'
             '    if (custom_event::roomEditorTransition(app, netipx1::nativeRoomMayEdit(app, cpu) &&'
             ' custom_event::roomEditorMode(app))) {\n'
             '        app->getMemory<uint32_t>(cpu.ebp - 0x10) = 5;\n'
             '    }\n#endif'),
            # A standard action 5 goes through the player-name prompt before
            # opening its nextmenu. Read-only Garage navigation needs no name.
            (0x44b515, '803dfcd26f0000',
             'if (addon_garage::garageNavigation(app)) goto L_0x0044b65e;'),
            (0x44b683, '8b152c925500',
             'if (!custom_event::acceptRace(app, app->getMemory<uint32_t>(cpu.ebp - 0x10))) {\n'
             '        app->getMemory<uint32_t>(cpu.ebp - 0x10) = 0;\n'
             '        goto L_0x0044b360;\n    }'),
            (0x44b87d, 'e88ef6ffff', 'addon_garage::changeGroup(app, cpu.eax)'),
            (0x44c269, 'a3b0d46f00', 'custom_event::useNativeTournamentLapDefault(app)'),
        ),
        15: (
            (0x44e92f, '0f850f010000', 'if (int last = custom_event::roundEnds(app, 1); last >= 0) cpu.flags.zf = last;'),
            (0x44e9ce, '7539', 'if (int last = custom_event::roundEnds(app, 2); last >= 0) cpu.flags.zf = last;'),
            (0x44ea23, '7513', 'if (int last = custom_event::roundEnds(app, 2, 1); last >= 0) cpu.flags.zf = last;'),
            (0x44efec, 'ba9c945300', 'addon_garage::finish(app);'),
            (0x45078c, 'e87fedffff', 'custom_event::prepareRoomRecords(app);'),
            (0x452020, '53', 'cpu.eax = custom_opponents::expand(*app, cpu.eax);'),
            (0x452190, '56', 'cpu.eax = custom_opponents::expand(*app, cpu.eax);'),
        ),
        16: (
            (0x4550b5, '668b1475104f4500', 'custom_event::tournamentPoints'),
            (0x45542d, 'e8dea0ffff', 'custom_event::prepareRoomRecords(app);'),
        ),
        18: (
            (0x461270, '51', '#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_GLIDE3_TOUCH_PREVIEW)\n'
             '    if (custom_event::roomEditorAction(app, cpu, netipx1::nativeRoomMayEdit(app, cpu) &&'
             ' custom_event::roomEditorMode(app))) return;\n#endif'),
            (0x461ceb, '83c414', 'custom_event::fitRoomTrackCaption(app, cpu);'),
        ),
        19: (
            (0x467cdd, 'e83effffff', 'custom_event::selectArtwork(app, cpu.ecx);'),
            (0x467cea, 'e939010000', 'cpu.ax = custom_event::artworkKey(app, cpu.ax);'),
            (0x467d8d, '8b91b8000000', 'cpu.eax = addon_garage::previewModel(app, cpu.eax);'),
            (0x467d9d, 'e85e15fdff', 'cpu.eax = addon_garage::previewModel(app, cpu.eax);'),
            (0x467daa, 'e979000000', 'cpu.ax = addon_garage::previewModel(app, cpu.ax);'),
            (0x468726, '39f0', 'cpu.esi = custom_event::artworkKey(app, cpu.esi);'),
            (0x468753, 'c1f810', 'cpu.edi = addon_garage::previewModel(app, cpu.edi);'),
            (0x468e89, '31d2', 'cpu.eax = addon_garage::previewModel(app, cpu.eax);'),
            (0x468ea6, 'eb28', 'cpu.esi = addon_garage::previewModel(app, cpu.esi);'),
        ),
        21: (
            (0x4739b2, 'f6052eeb550020',
             'custom_opponents::nameRival(*app, app->getMemory<uint32_t>(cpu.ebp - 0x14));'),
            (0x473ddb, '31c9', 'custom_event::setSingleRaceRivals(app);'),
            (0x47421e, 'a118d56f00', 'custom_event::setKnockoutGridSize(app, cpu);'),
            (0x4742d6, '8b0445fcd36f00', 'custom_event::boundNativeRoundLookup(app, cpu, 2);'),
            (0x4742ee, 'a3acd46f00', 'custom_event::selectRoundTrack(app, cpu, 2);'),
            (0x47432e, '8b048504d05500', 'custom_event::boundNativeRoundLookup(app, cpu, 1);'),
            (0x47433a, 'a3acd46f00', 'custom_event::selectRoundTrack(app, cpu, 1);'),
            (0x4745a3, '8b1518d56f00', 'custom_event::setTournamentGridSize(app, cpu);'),
        ),
        26: (
            (0x4a36f8, 'e8f3fcffff', 'custom_event::configureRace(app);'),
        ),
        32: (
            # Both branches of the native best-lap query can supply the HUD.
            # Isolate records before EA checks whether its table is live.
            (0x4cef23, 'e8a806f8ff', 'custom_event::prepareRoomRecords(app);'),
            (0x4cf0bb, '7502', 'if (int last = custom_event::roundEnds(app, 2); last >= 0) cpu.flags.zf = last;'),
            (0x4cf0e1, '7502', 'if (int last = custom_event::roundEnds(app, 1); last >= 0) cpu.flags.zf = last;'),
        ),
        33: (
            (0x4d1000, '51', 'cpu.eax = custom_opponents::expand(*app, cpu.eax);'),
            (0x4d1850, '3da2070000', 'if (custom_event::text(app, cpu) || addon_garage::text(app, cpu)) return;'),
        ),
    }
    summary_checkpoints = {
        12: ((0x4415bd, '66833d9c227a0021'), (0x4415d1, 'e83a540600'), (0x4415d6, 'e835490000')),
        15: ((0x44e1ca, '31ff'), (0x44e635, 'b80b000000')),
        26: ((0x4a3ec6, 'e805f2fcff'), (0x4a3ed7, 'e8d4f3fcff'), (0x4a3edc, '8945e0'), (0x4a3ef9, '8945e0')),
    }
    for number, checkpoints in summary_checkpoints.items():
        units[number] += tuple((pc, raw, f'#if NFS_DIAGNOSTICS\n'
            f'    custom_event::traceRoomSummary(app, cpu, {pc:#x}, {index});\n#endif')
            for index, (pc, raw) in enumerate(checkpoints, number))
    for part, sites in units.items():
        unit = generation / f'nfs3hp.{part}.cpp'
        source = unit.read_text()
        for pc, raw, call in sites:
            if read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f'Unexpected native Garage boundary at {pc:#x}')
            if pc == 0x44c269:
                source = guard_tournament_lap_default(source, read_pe)
            elif pc == 0x44b87d:
                source = patch_instruction(source, pc, raw, lambda body:
                    f'#ifdef NFS_ADDON_CAREER\n    if (!{call})\n#endif\n    {{\n' +
                    ''.join('    ' + line for line in body.splitlines(keepends=True)) + '    }\n')
            elif pc == 0x4550b5:
                source = patch_instruction(source, pc, raw, safe_tournament_points)
            elif pc == 0x446317:
                source = patch_instruction(source, pc, raw, safe_tournament_track_label)
            else:
                source = patch_instruction(source, pc, raw, lambda body:
                    f'#ifdef NFS_ADDON_CAREER\n    {call}\n#endif\n' + body)
        unit.write_text('#ifdef NFS_ADDON_CAREER\n#include <lib/custom_event.h>\n'
                        '#include <lib/custom_opponent_names.h>\n'
                        '#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_GLIDE3_TOUCH_PREVIEW)\n'
                        '#include "guest.h"\n#endif\n#endif\n' + source)
        info['files'][unit.name] = fingerprint(unit)
    info['addonGarage'] = {'sites': [pc for sites in units.values() for pc, _, _ in sites]}
