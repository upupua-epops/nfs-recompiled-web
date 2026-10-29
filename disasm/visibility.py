"""Read-only visibility checkpoints in the fingerprinted Modern executable."""
POINTS = {
    0x41cdc0: 'push ecx',
    0x41ce1d: 'cmp edi, -1',
    0x41ce26: 'lea eax, [edi*4]',
    0x41ce6a: 'jb 0x41d175',
    0x41ce85: 'jne 0x41d175',
    0x41ceb5: 'imul eax, eax, 0xc',
    0x41cf47: 'je 0x41d175',
    0x41d17d: 'cmp dword ptr [0x5dd840], 0',
}


def verify_points(pe, decoder):
    for pc, expected in POINTS.items():
        instruction = next(decoder.disasm(pe.get_data(pc - 0x400000, 16), pc))
        if (instruction.mnemonic + ' ' + instruction.op_str) != expected:
            raise ValueError(f'Visibility checkpoint does not match the PE: {pc:x}')


def emit_checkpoint(pc):
    return ('#if defined(__EMSCRIPTEN__) && defined(NFS3_MODERN_PATCH) && defined(NFS_WEB_VISIBILITY_TRACE)\n'
            f'    nfs3hp::observeModernVisibility(*app, cpu, 0x{pc:x});\n'
            '#endif\n')
