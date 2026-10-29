"""Pinned Modern Graphics, Advanced and pause menu boundaries; no guest instructions replaced."""
POINTS={0x448440:'push ebx',0x448610:'push ebx',0x44d2a0:'push ebx',
        0x4484e8:'mov esi, 0x6627b0',0x4487b1:'mov ecx, 0x10',0x44d466:'mov ecx, dword ptr [0x662da0]',
        0x44854f:'popal',0x4487c8:'pop ebp',0x44d4b7:'xor eax, eax',0x431c21:'and eax, dword ptr [0x6fd1d4]',
        0x4d1850:'cmp eax, 0x7a2'}
def verify_points(pe,decoder):
    for pc,want in POINTS.items():
        ins=next(decoder.disasm(pe.get_data(pc-0x400000,16),pc))
        if (ins.mnemonic+' '+ins.op_str).strip()!=want:raise ValueError(f'Fog menu instruction differs: {pc:x}')
def emit_checkpoint(pc):
    if pc==0x4d1850:
        return ('#if defined(__EMSCRIPTEN__) && defined(NFS3_MODERN_PATCH)\n'
                '    if(nfs3hp::resolveWebFogText(*app,cpu)) return;\n#endif\n')
    return ('#if defined(__EMSCRIPTEN__) && defined(NFS3_MODERN_PATCH)\n'
            f'    if (nfs3hp::fogMenuEvent(*app,cpu,0x{pc:x})) {{\n'
            f'      nfs3hp::saveModernConfiguration(*app,cpu,&Application::sub_472820,0x{pc:x},"graphics-fog-Done");\n'
            '      if(cpu.terminate) return;\n    }\n#endif\n')
