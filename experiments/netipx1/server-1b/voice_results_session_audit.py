"""Add passive marks to the exact linked EA units for the Results teardown trial."""

from pathlib import Path
import re

# Session writers, cancellation writers, and the native menu branches that
# distinguish a retained room from a new connection or a disconnection.
SITES = {
    15: ((0x44edcb, 'b814010000'),),
    16: ((0x452d62, '890de0227a00'), (0x452f3f, '891de0227a00'),
         (0x452fab, 'b814010000')),
    17: ((0x45d2cd, 'b814010000'),),
    20: ((0x4730d0, '53'), (0x473211, 'e8cabb0200'),
         (0x473239, 'e8e2af0200'), (0x47328d, 'e89e7ffdff')),
    25: ((0x49e0a0, '8915e0227a00'), (0x49e27f, '66c705dc227a000100'),
         (0x49e2b7, '668915dc227a00'), (0x49e630, '8915e0227a00'),
         (0x49e85f, '891de0227a00'), (0x49e8ef, '66893ddc227a00'),
         (0x49e902, '66a3dc227a00'), (0x49e94d, '66890ddc227a00'),
         (0x49e959, '668935dc227a00'), (0x49e999, '66893ddc227a00'),
         (0x49e9a7, '66a3dc227a00')),
    26: (),
    27: ((0x4a61d0, '668915dc227a00'), (0x4a6333, '668915dc227a00'),
         (0x4a63a4, '66891576227a00'), (0x4a63e3, '668935dc227a00'),
         (0x4a63ea, '8915e0227a00'), (0x4a649c, '66890ddc227a00'),
         (0x4a65e0, '53'), (0x4a6bc6, '668935dc227a00'),
         (0x4a6be8, '668915dc227a00'), (0x4a6caa, '668935dc227a00')),
    28: (),
    30: ((0x4c3faf, 'c705e0227a0001000000'), (0x4c3fcc, 'a3e0227a00')),
}

CALL = re.compile(r'^    // ([0-9a-f]{8})  (e8[0-9a-f]{8}) +'
                  r'-call 0x(?:4a65e0|4a6390)$', re.MULTILINE)
UNIT = re.compile(r'nfs3hp\.(\d+)\..*')


def instrument(command, generation, output, read_pe, *, same_room=False, return_only=False):
    if return_only:
        # The retained HOST restores dead glyph batches through the stock
        # initializer. Check the EAX/EDX ABI and both storage locations.
        for pc, raw in ((0x49bc84, 'c7400800000000'), (0x49bc8b, 'c7400c00000000'),
                        (0x49bc99, '8910'), (0x4d1314, 'b8c0747f00'),
                        (0x4d1324, 'b8d0b48100'), (0x484154, 'b8389a7400'),
                        (0x484159, '8b15ec1a7900'), (0x48415f, 'e81c7b0100'),
                        (0x484164, 'b848027000'), (0x484169, '8b15ec1a7900'),
                        (0x48416f, 'e80c7b0100'), (0x4439db, '8b0d389a7400')):
            if read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f'Unexpected native glyph initializer at {pc:#x}')
    count = 0
    for unit, sites in SITES.items():
        if return_only and unit != 20:
            continue
        original, = (p for p in command if isinstance(p, Path)
                     and (match := UNIT.fullmatch(p.name)) and int(match[1]) == unit)
        source = ((generation / f'nfs3hp.{unit}.cpp') if original.suffix == '.o' else original).read_text()
        expected = {0x47328d: 'e89e7ffdff'} if return_only else dict(sites)
        if not return_only:
            for pc, raw in CALL.findall(source):
                expected[int(pc, 16)] = raw
        for pc, raw in expected.items():
            marker = f'    // {pc:08x}  {raw} '
            matches = source.count(marker)
            wanted = 2 if pc in (0x4a3735, 0x4b5d3f) else 1
            if matches != wanted or read_pe(pc, len(raw) // 2).hex() != raw:
                raise ValueError(f'Unexpected Results session instruction at {pc:#x}')
            if not return_only:
                source = source.replace(marker, f'    ::observeResultsSession(app, cpu, {pc:#x});\n' + marker)
            count += matches
        if same_room and unit == 20:
            original_call = ('    // 0047328d  e89e7ffdff             -call 0x44b230\n'
                             '    cpu.esp -= 4;\n    sub_44b230(app, cpu);\n    if (cpu.terminate) return;')
            if source.count(original_call) != 1:
                raise ValueError('Unexpected original Game Setup dispatch')
            source = source.replace(original_call,
                                    '    if (!::resumeVoiceLobby(app, cpu)) {\n' + original_call +
                                    '\n    }\n    if (cpu.terminate) return;')
        patched = output / f'nfs3hp.{unit}.results_session.cpp'
        with patched.open('x') as stream:
            stream.write('#include "lib/winapp.h"\n')
            if not return_only:
                stream.write('void observeResultsSession(win32::WinApplication*, const x86::CPU&, unsigned);\n')
            if same_room and unit == 20:
                stream.write('bool resumeVoiceLobby(win32::WinApplication*, x86::CPU&);\n')
            stream.write(source)
        command[command.index(original)] = patched
    print(f'[results-session-pe] checked {count} linked anchors', flush=True)
