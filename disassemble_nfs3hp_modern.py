"""Experimental Modern Patch generation using this checkout's translator.

Only the fingerprinted 1.6.1 executable and original DLLs are accepted. Address
facts are attributed in scripts/modern-layout.json; no Android implementation is
copied. Generated game bytes stay in a NEW ignored directory. Unsupported
instructions remain fatal assertions and are reported as an incomplete result.
"""
import argparse
import contextlib
import io
import json
import os
from pathlib import Path
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / 'scripts'))
sys.path.insert(0, str(ROOT / 'disasm'))
from modern_inputs import LAYOUT, fingerprint, generator_inputs, require_ignored_destination, verify_inputs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--patch-directory', type=Path, required=True)
    parser.add_argument('--dll-directory', type=Path, default=ROOT / 'nfs3hp')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    paths = verify_inputs(args.patch_directory.resolve(), args.dll_directory.resolve())
    output = require_ignored_destination(args.output)
    try:
        import capstone
    except ImportError:
        parser.error('Capstone is missing; use the approved local virtual environment. Do not install tools automatically.')
    if capstone.__version__ != '5.0.7':
        parser.error('This experimental generation is pinned to Capstone 5.0.7')
    from disasm import disassembler, dll, module, pefile
    import disassemble_nfs3hp as base

    pe = pefile.PE(str(paths['nfs3.exe']))
    from disasm.visibility import POINTS, verify_points
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    verify_points(pe, Cs(CS_ARCH_X86, CS_MODE_32))
    from disasm.fogmenu import POINTS as FOG_POINTS, verify_points as verify_fog_points
    verify_fog_points(pe, Cs(CS_ARCH_X86, CS_MODE_32))
    code = next(s for s in pe.sections if s.Name.rstrip(b'\0') == b'.code')
    if (pe.OPTIONAL_HEADER.ImageBase != 0x400000 or
        pe.OPTIONAL_HEADER.AddressOfEntryPoint + 0x400000 != int(LAYOUT['entry'], 0) or
        code.VirtualAddress + 0x400000 != int(LAYOUT['codeBase'], 0) or
        code.SizeOfRawData != LAYOUT['codeSize']):
        parser.error('PE layout is incompatible with the verified address map')

    excluded = {tuple(int(v, 0) for v in row) for row in LAYOUT['codeReplacingData']}
    extensions = {(int(a, 0), int(b, 0)): (int(c, 0), int(b, 0))
                  for a, b, c in LAYOUT['dataExtensions']}
    data = [extensions.get(row, row) for row in base.DATA_SEGMENTS if row not in excluded]
    data += [tuple(int(v, 0) for v in row) for row in LAYOUT['additionalData']]
    callbacks = base.KNOWN_SUBROUTINES + [int(v, 0) for v in LAYOUT['callbacks']]
    low, high = int(LAYOUT['codeBase'], 0), int(LAYOUT['codeBase'], 0) + LAYOUT['codeSize']
    if any(not low <= a < b <= high for a, b in data if a != b):
        parser.error('Data boundary falls outside the verified code section')
    if any(not low <= address < high for address in callbacks):
        parser.error('Callback falls outside the verified code section')
    yields = [a for a in base.THREAD_SEGMENTS if a != int(LAYOUT['removedThreadYield'], 0)]
    skips = [a for a in base.SKIP_INSTRUCTIONS if a != int(LAYOUT['removedSkippedInstruction'], 0)]
    # Patch padding splits the race loop into adjacent fragments. Preserve its
    # guest JMP/Jcc edges as local branches instead of growing the host stack.
    merges = base.MERGE_ROUTINES + [tuple(int(v, 0) for v in row)
                                    for row in LAYOUT['mergeRoutines']]

    output.parent.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix='modern-generation-', dir=output.parent))
    transcript = io.StringIO()
    before = Path.cwd()
    try:
        os.chdir(work)
        with contextlib.redirect_stdout(transcript):
            app = disassembler.disassemble('nfs3hp', str(paths['nfs3.exe']), data, callbacks,
                base.SPLIT_INSTRUCTIONS, base.THREAD_ROUTINES, yields, merges)
            # Derive the DLL shift from the actual retained end of the image.
            first_base = app.sections[-1][1] + app.sections[-1][2]
            shift = first_base - 0xa31800
            if shift != int(LAYOUT['dllShift'], 0):
                raise ValueError(f'Unexpected DLL relocation: {shift:#x}')
            def shifted(ranges):
                return [(a + shift, b + shift) for a, b in ranges]
            sound = disassembler.disassemble('eacsnd', str(paths['eacsnd.dll']), type=dll.DLL,
                data_segments=shifted([(0xa35749, 0xa3575f), (0xa372bf, 0xa372dd)]), rebase_after=app)
            software = disassembler.disassemble('softtria', str(paths['softtria.dll']), type=dll.DLL,
                data_segments=shifted([(0xa73e87, 0xa73f00), (0xa78c09, 0xa78c1f), (0xa3fc04, 0xa3fc10)]),
                rebase_after=sound)
            glide = disassembler.disassemble('voodoo2a', str(paths['voodoo2a.dll']), type=dll.DLL,
                data_segments=shifted([(0xa83204, 0xa83210), (0xa86833, 0xa868a2)]),
                known_subroutines=[0xa847d0 + shift, 0xa84810 + shift], rebase_after=software)
            # Confirmed UI commits in the pinned executable. The first point is
            # after the Single Race name copy, before setting its accepted result.
            # Audio's other branch restores CANCEL_AUDIO_OPTIONS and never reaches
            # the DONE-only predicate. Reuse the game's existing config writer.
            app.write(yields, skip_instructions=skips, dlls=[sound, software, glide],
                web_savepoints={
                    0x44aff8: ('player-name-ok', 'true'),
                    0x45ce27: ('player-name-editor-ok', 'true'),
                    0x438208: ('audio-options-done', 'nfs3hp::isModernAudioDone(*app, cpu.esi)'),
                }, web_modepoints=(0x448342,0x4483ee,0x448508,0x448524,0x44854f),
                web_visibilitypoints=tuple(POINTS),
                web_fogpoints=tuple(FOG_POINTS),
                dll_web_mode_reads={'voodoo2a': {0xaa51c9:0xab3030, 0xaa5200:0xab32e8,
                    0xaa5239:0xab3018, 0xaa5240:0xab301c, 0xaa5338:0xab32e8}})
        generated = work / 'src/nfs3hp/disassembly'
        diagnostic = transcript.getvalue()
        problems = [line for line in diagnostic.splitlines() if
                    any(token in line for token in ('Unhandled instruction:', 'Invalid instruction', 'error!'))]
        manifest = {
            'generatorInputs': generator_inputs(),
            'variant': 'modern', 'referenceCommit': LAYOUT['referenceCommit'],
            'capstone': capstone.__version__, 'inputs': {n: fingerprint(p) for n, p in paths.items()},
            'dllShift': hex(shift), 'dllBases': [hex(first_base),
                hex(software.sections[0][1] - 0x1000), hex(glide.sections[0][1] - 0x1000)],
            'unsupportedInstructions': sorted(module.unknown), 'diagnostics': problems,
            'status': 'incomplete' if problems or module.unknown else 'generated-unvalidated',
            'files': {p.name: fingerprint(p) for p in sorted(generated.iterdir()) if p.is_file()}}
        (generated / 'generation-info.json').write_text(json.dumps(manifest, indent=2) + '\n')
        (generated / 'generation.log').write_text(diagnostic)
        generated.rename(output)
        print(f'Generated {len(manifest["files"])} files into {output}')
        print(f'Generation status: {manifest["status"]}; DLL shift={shift:#x}')
        for line in problems:
            print(line)
        return 2 if manifest['status'] == 'incomplete' else 0
    finally:
        os.chdir(before)
        (work / 'translator.log').write_text(transcript.getvalue())


if __name__ == '__main__':
    raise SystemExit(main())
