"""Overlay pinned input and frontend boundaries for the MEMFS touch preview."""
import sys
from pathlib import Path

from modern_inputs import LAYOUT, fingerprint


def main():
    source, output, pe = map(Path, sys.argv[1:])
    if fingerprint(pe) != LAYOUT['binaries']['nfs3.exe']:
        raise ValueError('The touch preview requires the verified EA executable')
    edits = {
        'nfs3hp.12.cpp': ('    // 0044443a  e881460900',
                         '    glide3_touch::nameField(*app, cpu.eax, cpu.edx, cpu.ebx, cpu.ecx);\n'),
        'nfs3hp.15.cpp': ('    // 0045198c  85c0',
                         '    if (!cpu.eax) cpu.eax = glide3_touch::frontendKey(*app);\n'),
        'nfs3hp.22.cpp': ('void Application::sub_482b00(WinApplication* app, x86::CPU& cpu)\n{\n',
                         '    glide3_touch::MinimapLayout minimap(*app);\n'),
        'nfs3hp.23.cpp': ('    // 0048f68c  e87f030000',
                         '    glide3_touch::sampleDrivingInput(*app);\n'),
        'nfs3hp.25.cpp': ('    // 0049c01b  e8e054fbff',
                         '    glide3_touch::frontendPoll();\n'
                         '    const uint32_t previousCue = app->getMemory<uint32_t>(0x664754);\n'
                         '    // EA filters identical cues less than five frontend ticks apart.\n'
                         '    if (uint32_t(app->getMemory<uint32_t>(0x79c1a4)) - previousCue >= 5 &&\n'
                         '        glide3_touch::takeRoomChoiceSound()) {\n'
                         '        const auto saved = cpu;\n'
                         '        cpu.eax = 1; // Opponent Car selection at 0x4626aa.\n'
                         '        cpu.esp -= 4;\n'
                         '        sub_4181d0(app, cpu);\n'
                         '        if (cpu.terminate) return;\n'
                         '        cpu = saved;\n'
                         '        std::printf("[touch-room-choice-sound] cue=1 nativePlayed=%u ready=%u disabled=%u age=%u\\n",\n'
                         '            unsigned(app->getMemory<uint32_t>(0x664754) != previousCue),\n'
                         '            unsigned(app->getMemory<uint32_t>(0x55290c)), unsigned(app->getMemory<uint32_t>(0x559234)),\n'
                         '            unsigned(app->getMemory<uint32_t>(0x79c1a4) - previousCue));\n'
                         '    }\n'),
    }
    text = source.read_text()
    def insert(marker, code):
        nonlocal text
        anchor = f'    // {marker}'
        if anchor not in text:
            raise ValueError(f'Unexpected native list boundary {marker}')
        text = text.replace(anchor, code + anchor)

    def room_hook(code):
        return '#ifdef NFS_NETIPX18B_NATIVE_LOBBY\n' + code + '#endif\n'

    music_hooks = {
        'nfs3hp.9.cpp': [
            ('00437e00  51', 'custom_music::openOptions(app);'),
            ('00438260  53', 'custom_music::updateOptions(app);'),
            ('00438184  a160395f00', 'custom_music::closeOptions(app, true);'),
            ('00438208  bbffffffff', 'custom_music::closeOptions(app, false);'),
        ],
        'nfs3hp.12.cpp': [
            ('00442b90  53', 'if (custom_music::list(app, cpu, custom_music::List::Auxiliary)) return;'),
            ('00442bf0  53', 'if (custom_music::list(app, cpu, custom_music::List::Auxiliary)) return;'),
            ('00442c80  53', 'if (custom_music::list(app, cpu, custom_music::List::Labels)) return;'),
        ],
        'nfs3hp.25.cpp': [('0049c01b  e8e054fbff', 'custom_music::frontend(app);')],
        'nfs3hp.33.cpp': [('004d1850  3da2070000', 'if (custom_music::text(cpu)) return;')],
    }
    if source.name in music_hooks or source.name == 'nfs3hp.45.cpp':
        text = '#include <lib/custom_music.h>\n' + text
    for marker, code in music_hooks.get(source.name, []):
        insert(marker, f'    {code}\n')
    if source.name == 'nfs3hp.45.cpp':
        for marker, frames in [('005005a1', '1'), ('00500805', 'cpu.ebp')]:
            instruction = f'    // {marker}  50                     -push eax\n'
            original = instruction + '    app->getMemory<x86::reg32>(cpu.esp-4) = cpu.eax;'
            if original not in text:
                raise ValueError(f'Unexpected mixer destination at {marker}')
            text = text.replace(original, instruction +
                f'    app->getMemory<x86::reg32>(cpu.esp-4) = custom_music::mixDestination(app, cpu, {frames});')

    if source.name == 'nfs3hp.12.cpp':
        for pc, labels in [('00442b90', 'false'), ('00442bf0', 'false'), ('00442c80', 'true')]:
            insert(f'{pc}  53', room_hook(f'    if (netipx1::resolveNativeRoomList(app, cpu, {labels})) return;\n'))
    if source.name == 'nfs3hp.33.cpp':
        insert('004d1850  3da2070000', '    if (web_controls::resolve(*app, cpu)) return;\n')
        insert('004d1850  3da2070000', room_hook('    if (netipx1::resolveNativeRoomListText(app, cpu)) return;\n'))
    if source.name == 'nfs3hp.25.cpp':
        for marker, code in (
            ('    // 0049af08  31f6', '    glide3_touch::LobbyRosterLayout roster(*app, cpu,\n'
             '        app->getMemory<int32_t>(cpu.ebp - 0x1c), app->getMemory<int32_t>(cpu.ebp - 0x28));\n'
             '    roster.drawOccupancy(*app, cpu, sub_452190,\n'
             '        app->getMemory<int32_t>(cpu.ebp - 0x1c), app->getMemory<int32_t>(cpu.ebp - 0x28));\n'
             '    if (cpu.terminate) return;\n'),
            ('    // 0049af30  668945ec', '    cpu.ax = roster.nativeRow(cpu.ax);\n'),
            ('    // 0049b249  31f6', '    roster.preservePoliceCount(*app);\n'),
        ):
            if text.count(marker) != 1:
                raise ValueError(f'Unexpected native roster boundary: {marker}')
            text = text.replace(marker, code + marker)
        lamp = ('    // 0049b211  66837df800',
                'app->getMemory<x86::reg16>(cpu.ebp + x86::reg32(-8) /* -0x8 */)')
        before, after = text.split(lamp[0])
        if lamp[1] not in after[:400]:
            raise ValueError('Unexpected native ready lamp row')
        text = before + lamp[0] + after.replace(lamp[1], 'app->getMemory<x86::reg16>(cpu.ebp - 0x14)', 1)
    if source.name == 'nfs3hp.18.cpp':
        insert('0046218a  e80100ffff', room_hook('    cpu.eax = netipx1::nativeRoomListTitle(app, cpu.esi, cpu.eax);\n'))
        sound = ('    // 004626aa  e8215bfbff             -call 0x4181d0\n'
                 '    cpu.esp -= 4;\n    sub_4181d0(app, cpu);\n    if (cpu.terminate) return;')
        if not text.count(sound):
            raise ValueError('Unexpected cascade sound boundary')
        text = text.replace(sound,
                            room_hook('    if (netipx1::useNativeRoomListSound(app, cpu.ebx))\n')
                            + '    {\n' + sound + '\n    }')
        for kind, hover, rectangle, count_offset in (
            ('Setup', '00461e01  89c2', '00461f50  e86b6b0700', '0x1c'),
            ('Detail', '00463633  89c2', '00463786  e835530700', '0x30'),
        ):
            for address, code in (
                (hover, f'    cpu.eax = glide3_touch::carListScrollRow(*app, glide3_touch::CarList::{kind},\n'
                        f'        cpu.esi, cpu.eax, app->getMemory<int32_t>(cpu.ebp - {count_offset}));\n'),
                (rectangle, f'    glide3_touch::carListDraw(*app, glide3_touch::CarList::{kind},\n'
                            '        cpu.esi, cpu.eax, cpu.edx, cpu.ebx, cpu.ecx);\n'),
            ):
                marker = f'    // {address}'
                if text.count(marker) != 1:
                    raise ValueError(f'Unexpected native car list boundary: {address}')
                text = text.replace(marker, code + marker)
        for kind, marker, step in (
            ('Setup', '004620f8  e893580700', -1), ('Setup', '0046213d  e84e580700', 1),
            ('Detail', '0046393d  e84e400700', -1), ('Detail', '0046397f  e80c400700', 1),
        ):
            arrow_call = f'    // {marker}'
            if text.count(arrow_call) != 1:
                raise ValueError(f'Unexpected car list arrow draw: {marker}')
            text = text.replace(arrow_call, f'    glide3_touch::carListArrow(glide3_touch::CarList::{kind},'
                                f' cpu.esi, cpu.edx, cpu.ebx, {step});\n' + arrow_call)
    if source.name == 'nfs3hp.22.cpp':
        for panel, text_draw in (('00482e3b  e810eeffff', '00482e6a  e801800000'),
                                 ('0048368b  e8c0e5ffff', '004836bf  e8ac770000')):
            first, last = f'    // {panel}', f'    // {text_draw}'
            if text.count(first) != 1 or text.count(last) != 1:
                raise ValueError(f'Unexpected timing panel call: {panel}')
            start = text.index(first)
            end = text.index('    if (cpu.terminate) return;', text.index(last))
            end += len('    if (cpu.terminate) return;')
            text = (text[:start] + '    {\n    glide3_touch::TimingLayout timing(*app, cpu.eax);\n'
                    + text[start:end] + '\n    }' + text[end:])
        for marker, code in (
            ('00481dbc  0fafca', 'cpu.edx = glide3_touch::visibleTimingRows(cpu.edx);'),
            ('00481e52  8d04b500000000', 'glide3_touch::placeTiming(*app, cpu.esi);'),
        ):
            if text.count(f'    // {marker}') != 1:
                raise ValueError(f'Unexpected timing panel placement at {marker}')
            insert(marker, f'    {code}\n')

    if source.name == 'nfs3hp.23.cpp':
        marker = '0048af0a  3b05f8547200'
        if text.count(f'    // {marker}') != 1:
            raise ValueError('Unexpected timing text row iterator')
        # Advance the draw cursor only. EA still reads the original row for
        # text, gap, colors and hitbox identity, and counts visible rows itself.
        insert(marker, '    {\n    const auto timingRow = glide3_touch::nextTimingRow(cpu.eax);\n'
               '    if (timingRow != cpu.eax) {\n'
               '        cpu.eax = timingRow;\n'
               '        app->getMemory<x86::reg32>(cpu.ebp - 0x10) = timingRow;\n'
               '    }\n    }\n')

    if source.name in edits:
        anchor, hook = edits[source.name]
        if text.count(anchor) != 1:
            raise ValueError(f'Unexpected native boundary in {source.name}: {anchor}')
        replacement = anchor + hook if source.name == 'nfs3hp.22.cpp' else hook + anchor
        text = text.replace(anchor, replacement)
    output.parent.mkdir(parents=True, exist_ok=True)
    controls = '#include <lib/web_controls.h>\n' if source.name == 'nfs3hp.33.cpp' else ''
    output.write_text('#include "touch_preview_bridge.h"\n#include "guest.h"\n' + controls + text)


if __name__ == '__main__':
    main()
