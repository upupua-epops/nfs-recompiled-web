"""Keep the native lobby widgets while routing dedicated room actions to the HOST."""


PARTS = ('nfs3hp.11.cpp', 'nfs3hp.18.cpp', 'nfs3hp.14.cpp', 'nfs3hp.30.cpp', 'nfs3hp.25.cpp')


def instrument(source, part, read_pe):
    def edit(pc, encoding, prefix='', original=None):
        nonlocal source
        marker = f'    // {pc:08x}  {encoding} '
        if marker not in source or read_pe(pc, len(encoding) // 2).hex() != encoding:
            raise ValueError(f'NET-IPX-18B unexpected lobby boundary {pc:#x}')
        if original:
            current, replacement = original
            old = next(line for line in source.splitlines() if line.startswith(marker)) + '\n'
            if source.count(old) != source.count(old + current):
                raise ValueError(f'NET-IPX-18B unexpected translated store at {pc:#x}')
            source = source.replace(old + current, old + replacement)
        else:
            source = source.replace(marker, prefix + marker)

    if part == 'nfs3hp.25.cpp':
        # EDI still contains the native local player row at this boundary.
        edit(0x49a589, 'a02cf97900',
             '    if (netipx1::nativeRoomProfileMoved(app, cpu)) goto L_0x0049a63e;\n')
        edit(0x49e49c, 'e80f6a0500',
             '    if (netipx1::useRoomDirectory(app, cpu)) goto L_0x0049e4bc;\n')
        return source

    if part == PARTS[0]:
        edit(0x43f247, 'e884f10500', original=(
            '    cpu.esp -= 4;\n    sub_49e3d0(app, cpu);\n    if (cpu.terminate) return;\n',
            '    {\n        netipx1::RoomDirectoryScope directory(cpu);\n'
            '        cpu.esp -= 4;\n        sub_49e3d0(app, cpu);\n'
            '        if (cpu.terminate) return;\n    }\n'))
        edit(0x43f2fc, '8b5670', '    cpu.eax = netipx1::roomDirectoryEmptyText(app, cpu.eax);\n')
        edit(0x43f2c3, '891cc1', original=(
            '    app->getMemory<x86::reg32>(cpu.ecx + cpu.eax * 8) = cpu.ebx;\n',
            '    app->getMemory<x86::reg32>(cpu.ecx + cpu.eax * 8) =\n'
            '        netipx1::roomDirectoryRowLabel(app, cpu.esi, cpu.eax, cpu.ebx);\n'))
        edit(0x43f308, '89f0', '    netipx1::restoreRoomDirectorySelection(app, cpu.esi);\n')
        edit(0x43f220, '53', '    netipx1::createdRoomSearchEntered(app, cpu);\n')
        edit(0x440960, '55', '    netipx1::leaveCreatedRoomMenu();\n' '    netipx1::leaveRoomDirectory();\n')
        edit(0x440829, '7e26', original=(
            '    if (cpu.flags.zf || (cpu.flags.sf != cpu.flags.of))\n',
            '    if ((cpu.flags.zf || (cpu.flags.sf != cpu.flags.of)) &&\n'
            '        !netipx1::roomDirectoryReady(app, cpu) &&\n' '        !netipx1::createdRoomRefreshDue(app, cpu))\n'))
        edit(0x43f643, 'c60200', '    netipx1::traceNativeRoomName(app, cpu);\n')
        for pc, encoding in ((0x440498, '833d0cd56f0000'), (0x440890, '53'), (0x440960, '55')):
            edit(pc, encoding, f'    netipx1::traceNativeRoomMenu(app, cpu, {pc:#x});\n')
        boundary = '    if (netipx1::selectNamedRoom(app, cpu)) {\n'
        if (source.count(boundary) != 1 or
                read_pe(0x440858, 5).hex() != 'e8e3210000' or
                read_pe(0x44a470, 13).hex() != '5351525589e589c3a130925500' or
                read_pe(0x44b20c, 4).hex() != 'ecb74400'):
            raise ValueError('NET-IPX-18B unexpected native Join focus or menu dispatch')
        # The update callback receives the Join widget from 442a40. The
        # menu dispatcher follows the focused widget after Join returns 5.
        source = source.replace(boundary,
            '    if (netipx1::nativeRoomJoinWidget(app, cpu) && netipx1::selectNamedRoom(app, cpu)) {\n'
            '        cpu.esp -= 4;\n'
            '        sub_44a470(app, cpu);\n'
            '        if (cpu.terminate) return;\n')
        joined = ('        sub_43fdd0(app, cpu);\n'
                  '        if (cpu.terminate) return;\n'
                  '    } else {\n'
                  '    // 0044087b ')
        if source.count(joined) != 1:
            raise ValueError('NET-IPX-18B expected the existing named auto-Join boundary')
        source = source.replace(joined, '        sub_43fdd0(app, cpu);\n'
            '        if (cpu.terminate) return;\n'
            '        netipx1::traceNativeRoomMenu(app, cpu, 0x44087b);\n'
            '    } else {\n'
            '    // 0044087b ')
        edit(0x43f65f, 'e8bcfcffff', original=(
            '    cpu.esp -= 4;\n    sub_43f320(app, cpu);\n    if (cpu.terminate) return;\n',
            '    if (netipx1::confirmNativeRoomName(app, cpu)) goto L_0x0043f668;\n'
            '    cpu.esp -= 4;\n    sub_43f320(app, cpu);\n    if (cpu.terminate) return;\n'))
        # The lobby refresh reapplies host-only disabled bits to Location
        # and its native cascade independently of the widget renderers.
        for pc, enabled in ((0x4401f9, 0x440219), (0x44022f, 0x44024f)):
            edit(pc, '66833dda227a0000',
                 f'    if (netipx1::nativeRoomMayEdit(app, cpu)) goto L_0x{enabled:08x};\n')
        for pc, enabled in ((0x440265, 0x440285), (0x44029b, 0x4402bb)):
            edit(pc, '66833dda227a0000',
                 ('#ifdef NFS_GLIDE3_TOUCH_PREVIEW\n'
                  f'    if (netipx1::nativeRoomMayViewOpponent(app, cpu)) goto L_0x{enabled:08x};\n'
                  '#endif\n' if pc == 0x440265 else '') +
                 '    if (netipx1::nativeRoomMayEdit(app, cpu) &&\n'
                 '        (app->getMemory<x86::reg32>(0x6fd3b8) == 0 ||\n'
                 '         app->getMemory<x86::reg32>(0x6fd3b8) == 3))\n'
                 f'        goto L_0x{enabled:08x};\n')
        edit(0x4402cf, '833db8d36f0000',
             '    if (netipx1::refreshNativeRoomTrafficButton(app, cpu, cpu.eax)) goto L_0x004402e2;\n')
        edit(0x4402f8, '833db8d36f0000',
             '    if (netipx1::refreshNativeRoomTrafficValue(app, cpu, cpu.ecx)) goto L_0x00440369;\n')
        edit(0x440413, '740d', original=(
            '    if (cpu.flags.zf)\n',
            '    if (cpu.flags.zf && !netipx1::applyNativeRoomAssistState(app, cpu) &&\n'
            '        !netipx1::nativeRoomTrafficNeedsRefresh(app, cpu))\n'))
        return source  # The dedicated profile already includes guest.h.

    if part == 'nfs3hp.14.cpp':
        edit(0x44bef0, '8b3d58925500',
             '#ifdef NFS_GLIDE3_TOUCH_PREVIEW\n'
             '    if (netipx1::keepNativeRoomOpponentModel(app, cpu)) goto L_0x0044bfde;\n'
             '#endif\n')
        # EA's original pause button, including the native confirmation dialog.
        edit(0x44cf32, '668148040110',
             '    if (netipx1::showNativeRoomRestart(app, cpu, cpu.eax)) goto L_0x0044cf47;\n')
        return '#include "guest.h"\n' + source

    if part == 'nfs3hp.30.cpp':
        edit(0x4c4c0c, 'e80f0b0000', '    netipx1::routeNativeRoomRestart(app, cpu);\n')
        return '#include "guest.h"\n' + source

    # The button and both list renderers get the actual live widget. Its
    # original disabled bit controls focus, hover, and input dispatch.
    for pc, offset in ((0x4607c0, 0x10), (0x461d00, 0x60), (0x4634d0, 0x64)):
        edit(pc, '53', f'    netipx1::refreshNativeRoomControl(app, cpu, cpu.eax, {offset:#x});\n')
    for pc, offset in ((0x461270, 0x10), (0x4624a0, 0x60), (0x463ff0, 0x64)):
        edit(pc, '51', f'    netipx1::traceNativeRoomControl(app, cpu, cpu.eax, {offset:#x}, cpu.bx);\n')

    # Substitute only the title in the button's native text buffer, and
    # intercept its Enter action before it can open the Driving Assist menu.
    edit(0x45fdcf, '668b4644', '    netipx1::refreshNativeRoomVoiceValue(app, cpu, cpu.esi);\n')
    edit(0x4609c0, '8b45ec',
         '    netipx1::drawNativeRoomVoice(app, cpu,\n'
         '        app->getMemory<x86::reg32>(cpu.ebp - 0x14), cpu.ebp - 0x14c);\n'
         '    netipx1::drawNativeRoomTraffic(app, cpu,\n'
         '        app->getMemory<x86::reg32>(cpu.ebp - 0x14), cpu.ebp - 0x14c);\n'
         '    netipx1::drawNativeRoomRestart(app, cpu,\n'
         '        app->getMemory<x86::reg32>(cpu.ebp - 0x14), cpu.ebp - 0x14c);\n')
    edit(0x461279, '89c1',
         '    if (netipx1::handleNativeRoomVoice(app, cpu, cpu.eax, cpu.bx) ||\n'
         '        netipx1::handleNativeRoomTraffic(app, cpu, cpu.eax, cpu.bx)) {\n'
         '        cpu.ebx = 0;\n'
         '        goto L_0x004613d2;\n'
         '    }\n')

    # The native racenow drawer already has a Start label and an enabled
    # branch. Reuse them with dedicated room readiness instead of host role.
    edit(0x460ef2, '66833dda227a0000',
         '    if (netipx1::nativeRoomCanStart(app, cpu)) goto L_native_room_start_label;\n')
    edit(0x460f1b, '8b45ec', 'L_native_room_start_label:\n')
    edit(0x4612c4, '66833dda227a0000',
         '    if (netipx1::requestNativeRoomStart(app, cpu)) goto L_0x004613d2;\n')
    edit(0x461368, '8b45f0',
         '    if (netipx1::cycleNativeRoomChoice(app, cpu,\n'
         '            app->getMemory<x86::reg32>(cpu.ebp - 16),\n'
         '            app->getMemory<x86::reg32>(cpu.ebp - 4), cpu.edx)) {\n'
         '        cpu.ebx = 2;\n'
         '        goto L_0x004613d2;\n'
         '    }\n')

    for pc, encoding, address, value in (
            (0x462661, '8902', 'edx', 'eax'),
            (0x4640eb, '8910', 'eax', 'edx'),
            (0x464161, '8902', 'edx', 'eax'),
            (0x46429d, '8902', 'edx', 'eax')):
        store = f'    app->getMemory<x86::reg32>(cpu.{address}) = cpu.{value};\n'
        edit(pc, encoding, original=(store,
             f'    if (!netipx1::requestNativeRoomChoice(app, cpu, cpu.{address}, cpu.{value}))\n'
             '    ' + store))

    return '#include "guest.h"\n' + source
