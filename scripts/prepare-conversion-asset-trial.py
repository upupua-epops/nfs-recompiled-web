"""Attach the diagnostic-only trial to pinned EA asset and ticket boundaries."""
import hashlib
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'disasm'))
from pefile import PE


PRESENTATION_HOOKS = {
    'nfs3hp.22.cpp': {
        0x47eebe: ('3b9abc020000', 'cmp ebx, dword ptr [edx + 0x2bc]',
                   'if (conversion_asset_trial::omitConversionTimingRow(*app, cpu.edx)) goto L_0x0047efd5;'),
        0x47eff6: ('83babc02000000', 'cmp dword ptr [edx + 0x2bc], 0',
                   'if (conversion_asset_trial::omitConversionTimingRow(*app, cpu.edx)) goto L_0x0047f06e;'),
        0x482de2: ('85c9', 'test ecx, ecx',
                   'if (conversion_asset_trial::conversionHudActive()) goto L_0x00482e25;'),
        0x483404: ('833d3452720000', 'cmp dword ptr [0x725234], 0',
                   'if (conversion_asset_trial::omitConversionTimingRow(*app, cpu.edi)) goto L_0x004834d1;'),
        0x483478: ('e8a36e0000', 'call 0x48a320',
                   'conversion_asset_trial::conversionPositionDisplay(*app, cpu, cpu.edi);'),
        0x4834cc: ('e8cf6e0000', 'call 0x48a3a0',
                   'conversion_asset_trial::conversionPositionDisplay(*app, cpu, cpu.edi);'),
        0x483632: ('85db', 'test ebx, ebx',
                   'if (conversion_asset_trial::conversionHudActive()) goto L_0x00483675;'),
    },
    'nfs3hp.23.cpp': {
        0x48e11c: ('746f', 'je 0x48e18d',
                   'cpu.flags.zf = !conversion_asset_trial::conversionPoliceMarker(*app, cpu.ebx, '
                   'app->getMemory<uint32_t>(cpu.ebp + 0x72), !cpu.flags.zf);'),
        0x48e1b1: ('39da', 'cmp edx, ebx',
                   'if (conversion_asset_trial::omitConversionRunnerMarker(*app, cpu.edx, cpu.ebx)) goto L_0x0048e315;'),
    },
}


def insert_hooks(text, binary, hooks):
    for address, (raw, assembly, hook) in hooks.items():
        instruction = bytes.fromhex(raw)
        marker = re.compile(rf'(?m)^    // {address:08x}  {raw} +[+-]{re.escape(assembly)} *\n')
        if (len(marker.findall(text)) != 1 or
                binary.get_data(address - binary.OPTIONAL_HEADER.ImageBase, len(instruction)) != instruction):
            raise ValueError(f'Unexpected instruction at {address:#x}')
        text = marker.sub(lambda match: f'    {hook}\n{match[0]}', text, count=1)
    return text


def apply_hooks(name, text, exe, *, host_grid=False):
    if hashlib.sha256(exe.read_bytes()).hexdigest() != (
        '240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6'
    ):
        raise ValueError('Unsupported Modern executable')
    binary = PE(str(exe), fast_load=True)
    asset_hooks = {
        0x42c7dd: ('89ec', 'mov esp, ebp',
                   'conversion_asset_trial::prepare(*app, cpu, sub_42c950, sub_42c2a0, '
                   'sub_4392b0, sub_439300, sub_4b7a60, sub_42ca80, sub_49d5a0, '
                   'sub_4a78d6, sub_4a0d20, sub_42c400, sub_438bd0, sub_439a50);'),
        0x42cab8: ('31c9', 'xor ecx, ecx',
                   'conversion_asset_trial::release(*app, cpu, sub_49d5a0, sub_4040e0, sub_4c9f50);'),
        0x42c530: ('53', 'push ebx',
                   'conversion_asset_trial::restoreRunner(*app, cpu, sub_4040e0, sub_4c9f50);'),
        0x42bd8f: ('8b45fc', 'mov eax, dword ptr [ebp - 4]',
                   'conversion_asset_trial::nativeBody(*app, app->getMemory<uint32_t>(cpu.ebp - 4));'),
    }
    ticket_hooks = {
        0x4018bb: ('8bb228060000', 'mov esi, dword ptr [edx + 0x628]',
                   'if (!conversion_asset_trial::localPursuitHasRoom(*app, cpu.ebx)) goto L_0x00401a0c;'),
        0x401ff0: ('53', 'push ebx',
                   'const auto conversionTicket = conversion_asset_trial::beforeFine(*app, cpu.eax);'),
        0x40209e: ('c782c402000004000000', 'mov dword ptr [edx + 0x2c4], 4',
                   'if (conversion_asset_trial::retainConversionRunner(*app, conversionTicket)) goto L_0x004020a8;'),
        0x40210a: ('c3', 'ret', 'conversion_asset_trial::afterFine(*app, conversionTicket);'),
        0x402e3d: ('a184367d00', 'mov eax, dword ptr [0x7d3684]',
                   'if (conversion_asset_trial::convertedActor(cpu.ebx)) goto L_0x00402eab;'),
        0x4031a4: ('8d9998000000', 'lea ebx, [ecx + 0x98]',
                   'if (conversion_asset_trial::convertedActor(cpu.eax)) goto conversion_next_candidate;'),
        0x4031fb: ('46', 'inc esi', 'conversion_next_candidate:'),
        0x4032e0: ('53', 'push ebx', 'conversion_asset_trial::observeAi(*app, cpu.eax);'),
        0x405064: ('ba03000000', 'mov edx, 3',
                   'if (conversion_asset_trial::convertedActor(cpu.ecx)) goto L_0x004051db;'),
        0x40524a: ('f6800002000001', 'test byte ptr [eax + 0x200], 1',
                   'if (conversion_asset_trial::convertedActor(cpu.eax)) goto L_0x0040527c;'),
        0x405302: ('f6810002000001', 'test byte ptr [ecx + 0x200], 1',
                   'if (conversion_asset_trial::convertedActor(cpu.ecx)) goto L_0x00405395;'),
    }
    activity_hooks = {
        0x40df97: ('e8847effff', 'call 0x405e20',
                   'if (conversion_asset_trial::retiredOfficer(cpu.eax)) goto L_0x0040df90;'),
        0x40dfc6: ('e8057dffff', 'call 0x405cd0',
                   'if (conversion_asset_trial::retiredOfficer(cpu.eax)) goto conversion_native_park;'),
        0x40dfcf: ('8b45fc', 'mov eax, dword ptr [ebp - 4]', 'conversion_native_park:'),
    }
    hud_hooks = {
        **PRESENTATION_HOOKS['nfs3hp.22.cpp'],
        0x483639: ('e812e6ffff', 'call 0x481c50',
                   '#ifdef NFS_GLIDE3_TOUCH_PREVIEW\n'
                   '    { std::optional<glide3_touch::TimingLayout> policeTiming;\n'
                   '    if (conversion_asset_trial::localConversionGrid)\n'
                   '        policeTiming.emplace(*app, cpu.eax, true);\n#endif'),
        0x483673: ('eb4f', 'jmp 0x4836c4',
                   '#ifdef NFS_GLIDE3_TOUCH_PREVIEW\n    }\n#endif'),
        0x4831c8: ('8b5604', 'mov edx, dword ptr [esi + 4]',
                   'if (conversion_asset_trial::localConversionGrid || '
                   'conversion_asset_trial::raceRules.generation()) goto L_0x00483229;'),
        0x48327f: ('833d98d46f0000', 'cmp dword ptr [0x6fd498], 0',
                   'conversion_asset_trial::drawHud(*app, cpu, cpu.edi, sub_4897f0);'),
        0x4835a6: ('833db8d36f0003', 'cmp dword ptr [0x6fd3b8], 3',
                   'if (conversion_asset_trial::localConversionGrid || '
                   'conversion_asset_trial::raceRules.generation()) goto L_0x00483614;'),
    }
    menu_hooks = {
        0x44b397: ('e854f1ffff', 'call 0x44a4f0',
                   '{ const conversion_asset_trial::SummarySheet conversionSheet(app);'),
        0x44b3ba: ('e8d1f70800', 'call 0x4dab90',
                   'conversion_asset_trial::drawSummary(app, cpu, conversionSheet); }'),
    }
    ipx_menu_hooks = {
        0x4609c0: ('8b45ec', 'mov eax, dword ptr [ebp - 0x14]',
                   '#if NFS_CONVERSION_ROOM\n'
                   '    custom_event::drawRoomLapsLabel(app, app->getMemory<uint32_t>(cpu.ebp - 0x14), '
                   'cpu.ebp - 0x14c);\n#endif'),
    }
    client_results_hooks = {
        0x44e620: ('b801010000', 'mov eax, 0x101',
                   '#if NFS_CONVERSION_ROOM\n'
                   '    netipx1::requestConversionResultsReturn(app, cpu);\n#endif'),
    }
    grid_hooks = {
        0x474b15: ('31c9', 'xor ecx, ecx',
                   '#if NFS_CONVERSION_ROOM\n'
                   '    conversion_asset_trial::selectRoomPolice(*app, cpu, sub_438bd0, sub_439a50);\n#endif'),
        0x474b4c: ('31c9', 'xor ecx, ecx',
                   'conversion_asset_trial::selectLocalPolice(*app, cpu, sub_438bd0, sub_439a50, '
                   'sub_42c950, sub_42c2a0, sub_42ca80, sub_473890);'),
        0x474bfd: ('a118d56f00', 'mov eax, dword ptr [0x6fd518]',
                   'conversion_asset_trial::finalizeLocalPolice(*app);'),
    }
    audio_hooks = {
        0x4182d8: ('e843180d00', 'call 0x4e9b20',
                   '#if NFS_CONVERSION_ROOM && NFS_DIAGNOSTICS\n'
                   '    conversion_asset_trial::observeConversionVoice(*app, cpu);\n#endif'),
        0x4183e3: ('8b0dfcbb6f00', 'mov ecx, dword ptr [0x6fbbfc]',
                   'conversion_asset_trial::boundConversionSpeechLevel(*app, cpu);'),
        0x4139ef: ('beb42a7a00', 'mov esi, 0x7a2ab4',
                   'if (conversion_asset_trial::loadingAlternateEngineBank) {\n'
                   '        conversion_asset_trial::call(*app, cpu, sub_43b9b0, '
                   'app->getMemory<uint32_t>(cpu.ebp - 12), cpu.ebp - 16);\n'
                   '        goto conversion_engine_bank_done;\n'
                   '    }'),
        0x413b91: ('89b22c115700', 'mov dword ptr [edx + 0x57112c], esi',
                   'if (conversion_asset_trial::keepAlternateEngineBank(cpu.eax, cpu.esi)) '
                   'goto conversion_engine_bank_done;'),
        0x413b9d: ('89ec', 'mov esp, ebp', 'conversion_engine_bank_done:'),
        0x412b8f: ('e83cdfffff', 'call 0x410ad0',
                   'conversion_asset_trial::releaseEngineBank(*app, cpu, sub_4e1890);'),
    }
    tick_hooks = {
        0x4c52e1: ('f605b0367d0001', 'test byte ptr [0x7d36b0], 1',
                   '#if NFS_CONVERSION_ROOM\n'
                   '    if (conversion_asset_trial::awaitConversionStep(*app)) goto L_0x004c546e;\n#endif'),
        0x4c631b: ('e8b0d0fdff', 'call 0x4a33d0',
                   'conversion_asset_trial::prepareEngineBank(*app, cpu, sub_4392b0, sub_4138e0);'),
        0x4c4aa2: ('e859930000', 'call 0x4cde00',
                   'conversion_asset_trial::readNativeResults(*app);\n'
                   '    conversion_asset_trial::tryFines(*app, cpu, sub_4018b0, sub_401e40, sub_401ff0);\n'
                   '    conversion_asset_trial::convert(*app, cpu);\n'
                   '    conversion_asset_trial::updateEngineBank(*app, cpu, sub_4e9670, sub_4182b0);\n'
                   '    conversion_asset_trial::retireReinforcements(*app, cpu, sub_401a80, '
                   'sub_4c9f50, sub_403830);\n'
                   '    conversion_asset_trial::observeRetirement(*app);\n'
                   '    conversion_asset_trial::reportRules(*app);\n'
                   '    conversion_asset_trial::observePoliceActivity(*app);\n'
                   '#if NFS_CONVERSION_ROOM\n'
                   '    conversion_asset_trial::reportConversionStep(*app);\n#endif'),
    }
    finish_hooks = {
        0x4ceb03: ('e858feffff', 'call 0x4ce960',
                   'if (conversion_asset_trial::raceRules.generation()) {\n'
                   '        if (conversion_asset_trial::trackedFinishReady(*app)) goto conversion_native_finish;\n'
                   '        goto L_0x004ceb3f;\n'
                   '    }'),
        0x4ceb1a: ('b901000000', 'mov ecx, 1', 'conversion_native_finish:'),
        0x4ceb2f: ('8b1da0d36f00', 'mov ebx, dword ptr [0x6fd3a0]',
                   'conversion_asset_trial::reportNativeEnd(*app);'),
    }
    if host_grid:
        hooks = {
            'nfs3hp.0.cpp': ticket_hooks,
            'nfs3hp.2.cpp': activity_hooks,
            'nfs3hp.7.cpp': asset_hooks,
            'nfs3hp.21.cpp': {0x474b15: grid_hooks[0x474b15]},
            'nfs3hp.30.cpp': {0x4c4aa2: ('e859930000', 'call 0x4cde00',
                'conversion_asset_trial::readNativeResults(*app);\n'
                '    conversion_asset_trial::tryFines(*app, cpu, sub_4018b0, sub_401e40, sub_401ff0);\n'
                '    conversion_asset_trial::convert(*app, cpu);\n'
                '    conversion_asset_trial::retireReinforcements(*app, cpu, sub_401a80, sub_4c9f50, sub_403830);\n'
                '    conversion_asset_trial::observeRetirement(*app);\n'
                '    conversion_asset_trial::reportRules(*app);\n'
                '    conversion_asset_trial::reportConversionStep(*app);')},
            'nfs3hp.32.cpp': finish_hooks,
        }[name]
    else:
        hooks = {'nfs3hp.0.cpp': ticket_hooks, 'nfs3hp.2.cpp': activity_hooks, 'nfs3hp.3.cpp': audio_hooks,
                 'nfs3hp.7.cpp': asset_hooks,
                 'nfs3hp.14.cpp': menu_hooks, 'nfs3hp.15.cpp': client_results_hooks,
                 'nfs3hp.18.cpp': ipx_menu_hooks, 'nfs3hp.21.cpp': grid_hooks,
                 'nfs3hp.22.cpp': hud_hooks, 'nfs3hp.23.cpp': PRESENTATION_HOOKS['nfs3hp.23.cpp'],
                 'nfs3hp.30.cpp': tick_hooks,
                 'nfs3hp.32.cpp': finish_hooks}[name]
    text = insert_hooks(text, binary, hooks)
    header = {'nfs3hp.3.cpp': 'conversion_local_audio.h', 'nfs3hp.14.cpp': 'conversion_results_view.h',
              'nfs3hp.21.cpp': 'conversion_local_grid.h',
              'nfs3hp.30.cpp': 'conversion_local_audio.h'}.get(name, 'conversion_asset_trial.h')
    if host_grid:
        header = 'conversion_room_grid.h' if name == 'nfs3hp.21.cpp' else 'conversion_asset_trial.h'
    includes = f'#include "{header}"\n'
    if name == 'nfs3hp.15.cpp':
        includes += '#if NFS_CONVERSION_ROOM\n#include "guest.h"\n#endif\n'
    if name == 'nfs3hp.18.cpp':
        includes += '#if NFS_CONVERSION_ROOM\n#include <lib/custom_event.h>\n#endif\n'
    if name == 'nfs3hp.21.cpp' and not host_grid:
        includes += '#include "conversion_room_grid.h"\n'
    return includes + text


def main():
    source, target, exe = map(Path, sys.argv[1:])
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(apply_hooks(source.name, source.read_text(), exe))


if __name__ == '__main__':
    main()
