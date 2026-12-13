#!/usr/bin/env python3
"""Derive the IPX-only socket setup call from the verified Modern translation."""

import argparse
import runpy
import sys
from pathlib import Path

from modern_inputs import LAYOUT, PROJECT, fingerprint, verify_generation

CHECKPOINTS = {
    'nfs3hp.11.cpp': (0x43f24c, 0x43f258, 0x43f26c, 0x43f287, 0x43f2d1, 0x43f30a, 0x43f314),
    'nfs3hp.15.cpp': (0x44e4f4, 0x44e4f9),
    'nfs3hp.21.cpp': (0x474cae, 0x474cb3),
    'nfs3hp.25.cpp': (0x49ac7f, 0x49acb1, 0x49acc0, 0x49acc5, 0x49acd0, 0x49acea, 0x49acef, 0x49bab0,
                      0x49bb07, 0x49bb0c, 0x49bb83, 0x49bb88, 0x49bc3b, 0x49bc40, 0x49bc5c, 0x49bc61,
                      0x49e457, 0x49e45c, 0x49e49c, 0x49e4a1, 0x49e4b2, 0x49e4c5,
                      0x49e4ca, 0x49e5e3, 0x49e613, 0x49e618,
                      0x49e6e3, 0x49e6e8, 0x49e70c, 0x49e800, 0x49e876, 0x49e89b, 0x49e8b7,
                      0x49e8cd, 0x49e8d7, 0x49e8dc, 0x49e91f, 0x49e929, 0x49e92e, 0x49e970, 0x49e9c2),
    'nfs3hp.27.cpp': (0x4a66c0, 0x4a68d0, 0x4a69be, 0x4a6a10, 0x4a6b60, 0x4a6c33, 0x4a6c38, 0x4a6c40,
                      0x4a6c8b, 0x4a6ccd),
    'nfs3hp.30.cpp': (0x4c4c37, 0x4c556e, 0x4c5573, 0x4c56c7, 0x4c56cc,
                      0x4c588d, 0x4c5892, 0x4c58af, 0x4c58b4, 0x4c58cc, 0x4c58d1, 0x4c590c, 0x4c5911,
                      0x4c594c, 0x4c5951, 0x4c59f5, 0x4c5a0c,
                      0x4c5a11, 0x4c5f05, 0x4c5f0a, 0x4c5f9e, 0x4c5fa3, 0x4c6429, 0x4c642e, 0x4c64c8, 0x4c64cd),
    'nfs3hp.37.cpp': (),
    'nfs3hp.41.cpp': (0x4f4eb0, 0x4f4ec3, 0x4f4ec6, 0x4f4ec8),
    'nfs3hp.42.cpp': (0x4f5130, 0x4f51d7, 0x4f51da, 0x4f520d, 0x4f5212, 0x4f586d, 0x4f5870,
                      0x4f5b22, 0x4f5b4c, 0x4f5b51, 0x4f5b69, 0x4f5e06, 0x4f5e17, 0x4f5e20,
                      0x4f5e73, 0x4f5ebc, 0x4f5ec1, 0x4f5f79, 0x4f5f7e, 0x4f5fa0,
                      0x4f5fb4, 0x4f5fb9, 0x4f5fbb, 0x4f6060),
    'nfs3hp.49.cpp': (0x5127d0, 0x51283d, 0x512843, 0x512854, 0x512859, 0x512868,
                      0x5129e0, 0x512a84, 0x512ad0, 0x512b03, 0x512b08,
                      0x512b6d, 0x512b72, 0x512c80, 0x512ca5, 0x512d1f,
                      0x513190, 0x513256, 0x513267, 0x51328e, 0x513293,
                      0x5143d0, 0x514444, 0x51444d, 0x514453, 0x514458,
                      0x51446f, 0x514474, 0x514478, 0x514551, 0x514556, 0x514601,
                      0x514c38, 0x514ca4, 0x514d44, 0x514ec0, 0x514f4d, 0x514f52),
    'nfs3hp.51.cpp': (0x51d270, 0x51d434, 0x51d560, 0x51d5ff, 0x51d601, 0x51d62d, 0x51d632,
                      0x51d63f, 0x51d644, 0x51d64a, 0x51d64d, 0x51d6a0),
}


def adapt_socket_controls(source):
    # Both native callers pass (SOCKET, command, u_long*) to the
    # one-argument inet_ntoa thunk. ioctlsocket pops all 12 argument bytes.
    for pc, encoding, command in (
        (0x4f5d69, 'e8e2e00300', 'FIONBIO'),
        (0x4f6060, 'e8ebdd0300', 'FIONREAD'),
    ):
        anchor = (f'    // {pc:08x}  {encoding}             -call 0x533e50\n'
                  '    cpu.esp -= 4;\n'
                  '    sub_533e50(app, cpu);')
        if source.count(anchor) != 1:
            raise ValueError(f'Pinned IPX {command} call changed')
        source = source.replace(anchor, anchor.replace('sub_533e50(', 'sub_533dfc('))
    return source


def observe_discovery(source, part):
    for pc in CHECKPOINTS[part]:
        marker = f'    // {pc:08x}  '
        if source.count(marker) != 1:
            raise ValueError(f'Pinned IPX discovery checkpoint changed: {pc:x}')
        limit = 384 if pc in (0x4a6b60, 0x4a6c33, 0x4a6c8b, 0x4a6ccd) else 4
        limit_decl = (f'        constexpr unsigned logLimit = {limit};\n')
        if pc in (0x4a6b60, 0x4a6c8b):
            limit_decl = ('#ifdef NFS_NETIPX17B\n'
                          '        constexpr unsigned logLimit = 1024;\n'
                          '#else\n' + limit_decl + '#endif\n')
        source = source.replace(marker,
            '    {\n'
            + limit_decl +
            '        static std::atomic<unsigned> observed{0};\n'
            '        if (observed.fetch_add(1, std::memory_order_relaxed) < logLimit)\n'
            f'            netipx1::discoveryCheckpoint(app, cpu, 0x{pc:x});\n'
            '    }\n' + marker)
    return '#include <atomic>\n#include "guest.h"\n' + source


def observe_tick_wait(source, part):
    scoped_calls = {
        'nfs3hp.49.cpp': (
                (0x51446f, 'e8ac32fdff', 0x4e7720, 'DiscoveryWaitScope trace(app, cpu, netipx1::IpxWaitPurpose::Discovery)'),
                (0x51328e, 'e88d44fdff', 0x4e7720, 'DiscoveryWaitScope trace(app, cpu, netipx1::IpxWaitPurpose::Connect)'),
                (0x514551, 'e83aecffff', 0x513190, 'ClientJoinScope trace(app, cpu)')),
        'nfs3hp.51.cpp': (
                (0x51d63f, 'e8dca0fcff', 0x4e7720, 'DiscoveryWaitScope trace(app, cpu, netipx1::IpxWaitPurpose::PeerSetup)'),),
    }
    if part in scoped_calls:
        for pc, encoding, callee, scope in scoped_calls[part]:
            call = f'    // {pc:08x}  {encoding}             -call 0x{callee:x}\n'
            anchor = call + f'    cpu.esp -= 4;\n    sub_{callee:x}(app, cpu);'
            witness = (call + '    {\n'
                       f'        netipx1::{scope};\n'
                       '        cpu.esp -= 4;\n'
                       f'        sub_{callee:x}(app, cpu);\n'
                       '    }')
            if source.count(anchor) != 1:
                raise ValueError(f'Pinned IPX tick wait CALL changed: {pc:x}')
            source = source.replace(anchor, witness)
        return source
    elif part == 'nfs3hp.37.cpp':
        anchor = '    // 004e772d  a1a4c17900             -mov eax, dword ptr [0x79c1a4]'
        witness = '    netipx1::discoveryWaitCheckpoint(app, cpu, 0x4e772d);\n' + anchor
    else:
        return source
    if source.count(anchor) != 1:
        raise ValueError('Pinned IPX tick wait boundary changed')
    return source.replace(anchor, witness)


def admit_lobby_join(source):
    marker = '    // 0049e929  e8827c0000             -call 0x4a65b0\n'
    anchor = marker + '    cpu.esp -= 4;\n    sub_4a65b0(app, cpu);'
    if source.count(anchor) != 1:
        raise ValueError('Pinned IPX lobby Join CALL changed')
    return source.replace(anchor, '    netipx1::lobbyJoinCheckpoint(app, cpu);\n' + anchor)

def admit_barriers(source, part):
    calls = {
        'nfs3hp.15.cpp': ((0x44e4f4, 'e817850500'),),
        'nfs3hp.21.cpp': ((0x474cae, 'e85d1d0300'),),
        'nfs3hp.25.cpp': ((0x49acb1, 'e85abd0000'), (0x49acc0, 'e84bbd0000'),
                         (0x49bb07, 'e804af0000'), (0x49bb83, 'e888ae0000'),
                         (0x49bc3b, 'e8d0ad0000'), (0x49bc5c, 'e8afad0000'),
                         (0x49acea, 'e821bd0000')),
        'nfs3hp.30.cpp': ((0x4c556e, 'e89d14feff'), (0x4c56c7, 'e84413feff'), (0x4c588d, 'e87e11feff'),
                         (0x4c58af, 'e85c11feff'), (0x4c58cc, 'e83f11feff'), (0x4c590c, 'e8ff10feff'),
                         (0x4c594c, 'e8bf10feff'), (0x4c5a0c, 'e8ff0ffeff'),
                         (0x4c5f05, 'e8060bfeff'), (0x4c5f9e, 'e86d0afeff'),
                         (0x4c6429, 'e8e205feff'), (0x4c64c8, 'e84305feff')),
    }
    for pc, encoding in calls.get(part, ()):
        call = f'    // {pc:08x}  {encoding}             -call 0x4a6a10\n'
        anchor = call + '    cpu.esp -= 4;\n    sub_4a6a10(app, cpu);'
        replacement = (call + '    {\n'
                       f'        netipx1::BarrierScope scope(app, cpu, 0x{pc:x});\n'
                       '        cpu.esp -= 4;\n'
                       '        sub_4a6a10(app, cpu);\n    }')
        if source.count(anchor) != 1:
            raise ValueError(f'Pinned IPX Start CALL changed: {pc:x}')
        source = source.replace(anchor, replacement)
    return source


def observe_barrier_wait(source):
    for pc, encoding in ((0x4a6ab0, '8d1436'), (0x4a6b87, 'a19a227a00')):
        marker = f'    // {pc:08x}  {encoding} '
        if source.count(marker) != 1:
            raise ValueError(f'Pinned IPX barrier wait changed: {pc:x}')
        witness = (
            '    {\n'
            '        static thread_local unsigned observations = 0;\n'
            '        if (observations < 1048576) {\n'
            '            const unsigned iteration = ++observations;\n'
            '            if (iteration == 1 || iteration == 2 || iteration == 65536 || iteration == 1048576)\n'
            f'                netipx1::discoveryCheckpoint(app, cpu, 0x{pc:x});\n'
            '        }\n'
            '    }\n'
        )
        admission = f'    netipx1::barrierCheckpoint(app, cpu, 0x{pc:x});\n'
        source = source.replace(marker, witness + admission + marker)
    return source


def observe_race_input(source, ipx16b=False):
    # The original guest owns these cursors. Each sample runs before its pinned
    # instruction while the same translated execution still owns the VM.
    callsites = (
        (0x4c61c6, '5f', 31, 'local', 'u32(0x7d5718)', '0x7d36e6'),
        (0x4c6790, '013c9d18577d00', 32, 'uint32_t(cpu.ebx)', 'cursor', 'u32(cpu.ebp - 4)'),
        (0x4c6945, '57', 33, 'uint32_t(cpu.edx)', 'u32(0x7d5718) - 1', 'uint32_t(cpu.esi)'),
        (0x4c65ea, '8b45fc', 34, 'uint32_t(cpu.ebx)', 'cursor', '0x7d3714 + 512 * slot + 4 * (cursor & 127)'),
        (0x4c680e, '5f', 37, 'uint32_t(cpu.edx)', 'u32(0x7d5714)', '0x7d36f0 + 4 * slot'),
    )
    cursors = 'ipx16b::slotCursors' if ipx16b else '0x7d5718'
    slot_limit = 'ipx16b::machines' if ipx16b else '8'
    for pc, encoding, stage, slot, frame, address in callsites:
        marker = f'    // {pc:08x}  {encoding} '
        if source.count(marker) != 1:
            raise ValueError(f'Pinned IPX input observation changed: {pc:x}')
        host = '!= 0' if stage in (32, 33, 37) else '== 0'
        if ipx16b:
            frame = frame.replace('0x7d5718', cursors)
            address = address.replace('0x7d3714', 'ipx16b::ringData').replace('0x7d36f0', 'ipx16b::activeCommands')
        witness = (
            '    if (win32::pauseaudit::drivingInput()) {\n'
            '        const auto u32 = [&](uint32_t addr) { return app->getMemory<uint32_t>(addr); };\n'
            f'        if (u32(0x6fd3b0) > 1 && u32(0x7a22e4) == 1 && app->getMemory<uint16_t>(0x7a22da) {host}) {{\n'
            + ('            const auto local = u32(0x6fd4f4);\n' if stage == 31 else '')
            + f'            const auto slot = {slot};\n'
            f'            if (slot < {slot_limit} && slot < u32(0x6fd514)) {{\n'
            + (f'                const auto cursor = u32({cursors} + 4 * slot);\n' if stage in (32, 34) else '')
            + f'                const uint32_t address = {address};\n'
            '                if (win32::MemMap::containsRange(address, 4))\n'
            f'                    win32::pauseaudit::ipxInputSample({stage}, slot, {frame}, u32(address), u32(0x7d5714));\n'
            '            }\n'
            '        }\n'
            '    }\n'
        )
        source = source.replace(marker, witness + marker)
    return '#include <lib/pauseaudit.h>\n' + source


def observe_vm_owner(source):
    # The coarse race-loop time can include graphics calls outside 41cdc0.
    # Wrap only exact translated CALLs and preserve their instruction order.
    sites = ((0x4c4e93, 'e898270200', '4e7630'),
             (0x4c50fd, 'e87eeaf5ff', '423b80'), (0x4c5128, 'e853eaf5ff', '423b80'),
             (0x4c5227, 'e894c3f5ff', '4215c0'), (0x4c522e, 'e80d04fcff', '485640'),
             (0x4c52f1, 'e8aa140000', '4c67a0'),
             (0x4c5392, 'e8e912f6ff', '426680'), (0x4c5469, 'e81212f6ff', '426680'),
             (0x4c5481, 'e8faefffff', '4c4480'))
    for pc, encoding, target in sites:
        call = (f'    // {pc:08x}  {encoding}             -call 0x{target}\n'
                f'    cpu.esp -= 4;\n    sub_{target}(app, cpu);\n')
        if source.count(call) != 1:
            raise ValueError(f'Pinned VM owner observation changed: {pc:x}')
        scope = ('#ifdef NFS_GLIDE3_GAME_PREVIEW\n'
                 '    {\n'
                 f'        win32::webperf::OwnerScope work(win32::webperf::OwnerWork::Call{target});\n'
                 '#endif\n' + call +
                 '#ifdef NFS_GLIDE3_GAME_PREVIEW\n    }\n#endif\n')
        source = source.replace(call, scope)
    return '#include <lib/webperformance.h>\n' + source


def observe_receiver(source):
    sites = ((0x4f5b3b, '89f0', 0), (0x4f5b42, '89c1', 1), (0x4f5b51, '85c0', 2),
             (0x4f5b5e, '833b00', 3), (0x4f5b6b, '837b2000', 4),
             (0x4f5b91, '8b431c', 5), (0x4f5b99, 'ebd0', 6))
    for pc, encoding, stage in sites:
        marker = f'    // {pc:08x}  {encoding} '
        if source.count(marker) != 1:
            raise ValueError(f'Pinned IPX receiver observation changed: {pc:x}')
        source = source.replace(marker, f'    netipx1::receiverCheckpoint(app, cpu, {stage});\n' + marker)
    dispatch = ('    // 004f5b69  ff13                   -call dword ptr [ebx]\n'
                '    cpu.ip = app->getMemory<x86::reg32>(cpu.ebx);\n'
                '    cpu.esp -= 4;\n'
                '    app->dynamic_call(cpu.ip, cpu);')
    if source.count(dispatch) != 1:
        raise ValueError('Pinned IPX receiver callback changed: 4f5b69')
    return source.replace(dispatch, dispatch.replace('app->dynamic_call(cpu.ip, cpu);',
                                                     'netipx1::dispatchReceivedPacket(app, cpu);'))


def bind_car_catalogue(source, pe):
    if fingerprint(pe) != LAYOUT['binaries']['nfs3.exe']:
        raise ValueError('IPX car catalogue requires the verified Modern executable')
    script = PROJECT / 'experiments/netipx1/server-1b/build_simhts_probe.py'
    read_pe = runpy.run_path(str(script))['pe_reader'](pe)
    # The native descriptor and ID checks precede this progress-only test.
    # Reuse the native "not locked" epilogue. The list builder subsequently
    # applies class, mode and interceptor restrictions as usual.
    for pc, encoding, prefix in (
            (0x439c1d, '31c0', 'L_ipx_car_unlocked:\n'),
            (0x439c3d, '833da8d26f0000',
             '    if (netipx1::lobbyIgnoresCarProgress(app, cpu)) goto L_ipx_car_unlocked;\n'),
            (0x43a789, '7425',
             '    if (cpu.flags.zf) netipx1::refreshLobbyCarAppearance(app, cpu, cpu.edx);\n')):
        marker = f'    // {pc:08x}  {encoding} '
        if source.count(marker) != 1 or read_pe(pc, len(encoding) // 2).hex() != encoding:
            raise ValueError(f'Unexpected native car availability boundary {pc:#x}')
        source = source.replace(marker, prefix + marker)
    return '#include "guest.h"\n' + source


def bind_menu_mouse(source, pe):
    if fingerprint(pe) != LAYOUT['binaries']['nfs3.exe']:
        raise ValueError('Menu mouse requires the verified Modern executable')
    script = PROJECT / 'experiments/netipx1/server-1b/build_simhts_probe.py'
    read_pe = runpy.run_path(str(script))['pe_reader'](pe)
    for pc, encoding in ((0x49c01b, 'e8e054fbff'), (0x435355, 'ff5128'),
                         (0x435419, '8b0df0385f00'), (0x435458, '8b0df4385f00')):
        if read_pe(pc, len(encoding) // 2).hex() != encoding:
            raise ValueError(f'Unexpected native mouse input boundary {pc:#x}')
    marker = '    // 0049c01b  e8e054fbff             -call 0x451500\n'
    body = '    cpu.esp -= 4;\n    sub_451500(app, cpu);\n    if (cpu.terminate) return;\n'
    if source.count(marker + body) != 1:
        raise ValueError('Unexpected translated native frontend mouse poll')
    return '#include <lib/web_menu_mouse.h>\n' + source.replace(marker + body,
        marker + '    {\n        web_menu_mouse::Poll mouse;\n'
        '        cpu.esp -= 4;\n        sub_451500(app, cpu);\n'
        '        if (cpu.terminate) return;\n    }\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('generation', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--mc1-hp', action='store_true')
    parser.add_argument('--mc1-wire', action='store_true')
    parser.add_argument('--ipx16b', action='store_true')
    parser.add_argument('--ipx17a', action='store_true')
    parser.add_argument('--ipx17a-wide-start', action='store_true')
    parser.add_argument("--ipx17b", action="store_true")
    parser.add_argument('--ipx17d-traffic-pe', type=Path)
    parser.add_argument('--ipx18a-grid-pe', type=Path)
    parser.add_argument('--ipx18b-native-lobby-pe', type=Path)
    parser.add_argument('--web-menu-mouse-pe', type=Path)
    parser.add_argument('--ipx-car-catalogue-pe', type=Path)
    args = parser.parse_args()
    if args.ipx17d_traffic_pe and not args.ipx17b:
        parser.error('traffic storage requires the dedicated 17B profile')
    if args.ipx18a_grid_pe and not args.ipx17b:
        parser.error('NET-IPX-18A requires the dedicated 17B profile')
    if args.ipx18b_native_lobby_pe and not args.ipx18a_grid_pe:
        parser.error('NET-IPX-18B requires the isolated 18A profile')
    if args.ipx17b and not args.ipx17a_wide_start:
        parser.error("--ipx17b requires --ipx17a-wide-start")
    if args.ipx17a and not args.ipx16b:
        parser.error('NET-IPX-17A requires NET-IPX-16B')
    if args.ipx17a_wide_start and not args.ipx17a:
        parser.error('ten-machine Start requires NET-IPX-17A')
    output = args.output.resolve()
    source = args.generation.resolve() / output.name
    profile_parts = ('nfs3hp.0.cpp', 'nfs3hp.29.cpp') if args.mc1_hp else ()
    if args.ipx_car_catalogue_pe:
        profile_parts += ('nfs3hp.10.cpp',)
    if args.mc1_wire:
        profile_parts += ('nfs3hp.7.cpp', 'nfs3hp.35.cpp', 'nfs3hp.36.cpp', 'nfs3hp.38.cpp', 'nfs3hp.48.cpp')
    if args.ipx16b:
        from netipx16b_profile import PARTS
        profile_parts += tuple(PARTS)
    if args.ipx17a_wide_start:
        from netipx17a_race_profile import OPTION_WRITES
        profile_parts += tuple(OPTION_WRITES)
    if args.ipx18b_native_lobby_pe:
        from netipx18b_lobby_profile import PARTS as native_lobby_parts
        profile_parts += native_lobby_parts
    storage_sites = {}
    if args.ipx17d_traffic_pe:
        from netipx17d_traffic_storage_profile import load_sites
        host_builder = PROJECT / 'experiments/netipx1/server-1b/build_simhts_probe.py'
        pe_reader = runpy.run_path(str(host_builder))['pe_reader']
        storage_sites = load_sites(source.parent, pe_reader(args.ipx17d_traffic_pe))
        from netipx_pursuit_audio_profile import UNITS
        profile_parts += tuple(storage_sites)
        profile_parts += tuple("nfs3hp.cpp" if unit is None else f"nfs3hp.{unit}.cpp" for unit in UNITS)
    if ((output.name not in CHECKPOINTS and output.name not in profile_parts) or output.parent.name != 'net-ipx2' or
            not output.is_relative_to(PROJECT / 'build') or output.parent == source.parent):
        parser.error('Use a separate build/<name>/net-ipx2/ translation destination')
    verify_generation(source.parent)
    translation = source.read_text()
    if output.name in CHECKPOINTS:
        if source.name == 'nfs3hp.42.cpp':
            translation = observe_receiver(adapt_socket_controls(translation))
        translation = observe_tick_wait(observe_discovery(translation, source.name), source.name)
        translation = admit_barriers(translation, source.name)
        if source.name == 'nfs3hp.25.cpp':
            translation = admit_lobby_join(translation)
        elif source.name == 'nfs3hp.27.cpp':
            translation = observe_barrier_wait(translation)
        elif source.name == 'nfs3hp.30.cpp':
            translation = observe_vm_owner(observe_race_input(translation, args.ipx16b))
    if args.mc1_hp:
        from netipx_mc1_hp_profile import instrument
        translation = instrument(translation, output.name)
    if args.mc1_wire:
        from netipx_mc1_wire_profile import instrument
        translation = instrument(translation, output.name)
    if args.ipx16b:
        from netipx16b_profile import instrument
        translation = instrument(translation, output.name, extended=args.ipx17b)
    if args.ipx17a:
        from netipx17a_race_profile import instrument
        translation = instrument(translation, output.name, client_credit=True, wide_start=args.ipx17a_wide_start, extended=args.ipx17b)
    if args.ipx17b and output.name == 'nfs3hp.11.cpp':
        clear = '    // 0044087b  31c0                   -xor eax, eax\n    cpu.eax ^= x86::reg32(x86::sreg32(cpu.eax));\n'
        create = '    // 00440046  b80e000000             -mov eax, 0xe\n'
        return_create = '    // 0044009c  31c0                   -xor eax, eax\n'
        join = 'L_entry_0x0043fdd0:\n    // 0043fdd0  51                     -push ecx\n'
        if (any(translation.count(site) != 1 for site in (clear, create, return_create, join)) or
                '    // 004408c8  c7406440004400 ' not in translation or
                '    // 0043fe22  e8d9e90500 ' not in translation):
            raise ValueError('unexpected native IPX Games Available or Join boundary')
        translation = translation.replace(create,
            '    if (netipx1::requestRoomName(app, cpu)) goto L_0x0044009c;\n' + create)
        translation = translation.replace(return_create, 'L_0x0044009c:\n' + return_create)
        translation = translation.replace(join,
            'L_entry_0x0043fdd0:\n'
            '    if (netipx1::requestRoomChoice(app, cpu)) {\n'
            '        cpu.eax = 0;\n'
            '        cpu.esp += 4;\n'
            '        return;\n'
            '    }\n' + join.split('\n', 1)[1])
        translation = translation.replace(clear,
            '    if (netipx1::selectNamedRoom(app, cpu)) {\n'
            '        cpu.esp -= 4;\n'
            '        sub_43fdd0(app, cpu);\n'
            '        if (cpu.terminate) return;\n'
            '    } else {\n' + clear + '    }\n')
    if output.name in storage_sites:
        from netipx17d_traffic_storage_profile import instrument
        translation = instrument(translation, storage_sites[output.name])
    if args.ipx18a_grid_pe and output.name == 'nfs3hp.7.cpp':
        from netipx18a_grid_profile import instrument
        host_builder = PROJECT / 'experiments/netipx1/server-1b/build_simhts_probe.py'
        pe_reader = runpy.run_path(str(host_builder))['pe_reader']
        translation = instrument(translation, output.name, pe_reader(args.ipx18a_grid_pe))
    if args.ipx18b_native_lobby_pe and output.name in native_lobby_parts:
        from netipx18b_lobby_profile import instrument
        host_builder = PROJECT / 'experiments/netipx1/server-1b/build_simhts_probe.py'
        pe_reader = runpy.run_path(str(host_builder))['pe_reader']
        translation = instrument(translation, output.name, pe_reader(args.ipx18b_native_lobby_pe))
    if args.ipx17d_traffic_pe:
        from netipx_pursuit_audio_profile import patch_client, unit_for
        original = pe_reader(args.ipx17d_traffic_pe)
        unit = unit_for(output)
        if unit in (29, 30):
            sys.path.insert(0, str(PROJECT / "experiments/netipx1/server-1b"))
            from sc32_profile import instrument
            translation = instrument(translation, unit, original)
            translation = translation.replace('#include "sc32_capacity.h"', '#include "server-1b/sc32_capacity.h"', 1)
        translation = patch_client(translation, unit, original)
    if args.ipx18b_native_lobby_pe and output.name == 'nfs3hp.11.cpp':
        host_builder = PROJECT / 'experiments/netipx1/server-1b/build_simhts_probe.py'
        read_pe = runpy.run_path(str(host_builder))['pe_reader'](args.ipx18b_native_lobby_pe)
        marker = '    // 0044061c  e83fdd0500             -call 0x49e360\n'
        # Connect Players runs this real provider check before drawing its menu.
        if translation.count(marker) != 2 or read_pe(0x44061c, 5).hex() != 'e83fdd0500':
            raise ValueError('Unexpected native Connect Players provider check')
        translation = translation.replace(marker, '    netipx1::prepareUnifiedTransport(app, cpu);\n'
            '    if (cpu.terminate) return;\n' + marker)
    if args.web_menu_mouse_pe and output.name == 'nfs3hp.25.cpp':
        translation = bind_menu_mouse(translation, args.web_menu_mouse_pe)
    if args.ipx_car_catalogue_pe and output.name == 'nfs3hp.10.cpp':
        translation = bind_car_catalogue(translation, args.ipx_car_catalogue_pe)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(translation)


if __name__ == '__main__':
    main()
