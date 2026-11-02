#!/usr/bin/env python3
"""Generate ONLY the pinned Modern Glide3 THRASH DLL in a new ignored folder.

Does not load or run any DLL, stage game data, or change the active renderer.
"""
import argparse
import contextlib
import json
import os
from pathlib import Path
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT/'scripts'), str(ROOT/'disasm')]
import capstone
from modern_inputs import fingerprint, require_ignored_destination
from modern_glide3 import PROFILE, inspect, source_inputs, translated_inventory, verify_generation
from disasm import disassembler, dll, module


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dll', type=Path)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--verify-generation', type=Path)
    parser.add_argument('--harness-control-generation', type=Path,
        help='Verify the operational layout and emit isolated loader/ABI bindings')
    args = parser.parse_args()
    if args.verify_generation:
        verify_generation(args.verify_generation.resolve())
        print('GLIDE3-GENERATION-VERIFIED: profile, generator and generated hashes')
        return
    if not args.dll or not args.output:
        parser.error('--dll and --output are required for generation')
    if capstone.__version__ != '5.0.7':
        parser.error('Use the approved local Capstone 5.0.7 environment; no automatic installation')
    binary = args.dll.resolve()
    report = inspect(binary)
    out = require_ignored_destination(args.output)
    out.mkdir(parents=True)
    base = PROFILE['guestBase']

    class ExperimentalDLL(dll.DLL):
        def __init__(self, name, path, unused):
            super().__init__(name, path, base)

    previous = Path.cwd()
    previous_token=module.address
    try:
        module.address=PROFILE['importTokenBase']
        os.chdir(out)
        with (out/'translation.log').open('w') as log, contextlib.redirect_stdout(log):
            app = disassembler.disassemble(PROFILE['namespace'], str(binary),
                data_segments=[(base+a, base+b) for a,b,_ in PROFILE['dataRangesRVA']],
                known_subroutines=[base+int(rva,16) for rva in report['exports'].values()] +
                    [base+rva for rva in PROFILE['callbacksRVA']+[PROFILE['entryRVA']]] +
                    [base+int(row['targetRVA'],16) for row in report['initializers']+report['finalizers']],
                split_instructions=[base+rva for rva in PROFILE['splitInstructionsRVA']],
                type=ExperimentalDLL)
            app.write(PROFILE['owner'])
        if args.harness_control_generation:
            from glide3_harness import emit
            # Resolve relative CLI paths against the caller, not the generated output.
            control=args.harness_control_generation
            if not control.is_absolute(): control=previous/control
            report['collisionAudit']=emit(out,app,report,control.resolve())
        inventory = translated_inventory(app)
    finally:
        os.chdir(previous)
        module.address=previous_token
    report.update(inventory)
    for lookup in report['glide3']:
        lookup['directCallRVAs'] = sorted({hex(i.address-base)
            for sub in app.subroutines for i in sub.instructions
            if i.mnemonic == 'call' and i.operands[0].type == 3 and
               i.operands[0].mem.disp == base+int(lookup['slotRVA'],16)}, key=lambda s:int(s,16))
    report['unregisteredCodePointerTargetsRVA'] = sorted({r['targetRVA']
        for r in report['codePointerRelocations']
        if r['targetRVA'] not in inventory['registeredFunctionRVAs']}, key=lambda s:int(s,16))
    report['guestImportTokens'] = {name.decode(): {method.decode(): hex(address)
        for method,address in methods} for name,methods in app.dll_imports}
    report['runtimeBinding'] = 'NOT INSTALLED in operational application; optional harness bindings map/register the isolated image explicitly'
    report['guestBase'] = hex(base)
    report['generatorInputs'] = source_inputs()
    report['files'] = {str(p.relative_to(out)): fingerprint(p) for p in sorted((out/'src').rglob('*')) if p.is_file()}
    report['generation'] = 'Complete source emission; unsupported instructions remain fatal'
    report['compilation'] = 'Not checked by generation'
    report['link'] = 'Not checked by generation'
    (out/'generation-info.json').write_text(json.dumps(report, indent=2)+'\n')
    if fingerprint(binary) != report['input']:
        raise RuntimeError('Input changed during generation')
    print(f'GLIDE3-GENERATED: {out}; {len(report["files"])} files, {len(inventory["pending"])} unique unsupported PCs; not executable validation')


if __name__ == '__main__':
    main()
