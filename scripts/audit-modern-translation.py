#!/usr/bin/env python3
"""Inventory unresolved generated instructions and verify pinned PE evidence.

Writes JSON only under local/ or build/. It inventories static sites without
claiming that any conditional CRT path has actually executed.
"""
import argparse
import json
from pathlib import Path
import re
import struct
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT/'disasm'), str(ROOT/'scripts')]
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from disasm import pefile
from modern_inputs import verify_inputs, verify_generation


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generated', required=True, type=Path)
    parser.add_argument('--patch-directory', required=True, type=Path)
    parser.add_argument('--dll-directory', type=Path, default=ROOT/'nfs3hp')
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    output = args.output.resolve()
    if not any(output.is_relative_to(ROOT/root) for root in ('local','build')) or output.exists():
        parser.error('Choose a NEW output under local/ or build/')
    info = verify_generation(args.generated)
    paths = verify_inputs(args.patch_directory, args.dll_directory)
    pe = pefile.PE(str(paths['nfs3.exe']))
    images = {'nfs3hp': (pe, 0x400000)}
    for module, base in zip(('eacsnd','softtria','voodoo2a'),info['dllBases']):
        images[module]=(pefile.PE(str(paths[module+'.dll'])),int(base,0))
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    rows = []
    comments = re.compile(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[+-](.*)$')
    for file in sorted(args.generated.glob('*.cpp')):
        function = ''
        previous = ''
        for line in file.read_text().splitlines():
            if line.startswith('void ') and ('(WinApplication*' in line or '(win32::WinApplication*' in line):
                function = line
            match = comments.search(previous)
            if ('NFS2_ASSERT(false);' in line or 'x86::unsupportedInstruction(' in line) and match:
                address, blob, instruction = match.groups()
                if instruction.split()[0] in info['unsupportedInstructions']:
                    decoded = next(decoder.disasm(bytes.fromhex(blob), int(address,16)))
                    source, base = images[file.name.split('.')[0]]
                    if source.get_data(int(address,16)-base,len(bytes.fromhex(blob))) != bytes.fromhex(blob):
                        raise ValueError('Instruction bytes differ from pinned PE at '+address)
                    rows.append(dict(file=file.name, function=function, address='0x'+address,
                                     bytes=blob, instruction=instruction,
                                     decoded=decoded.mnemonic+' '+decoded.op_str,
                                     classification='real CRT instruction; dynamic reachability unproven'))
            previous = line
    unique = { (r['address'],r['bytes']):r for r in rows }
    if {r['instruction'].split()[0] for r in unique.values()} != set(info['unsupportedInstructions']):
        raise ValueError('Inventory does not cover every unsupported category; inspect the generated diagnostic format')
    def raw(address, count):
        return pe.get_data(address-pe.OPTIONAL_HEADER.ImageBase,count)
    evidence = []
    for jump, table, count, external in [(0x441d0a,0x441c90,6,0x437820),(0x44928e,0x449218,7,0x449371)]:
        i = next(decoder.disasm(raw(jump,15), jump))
        targets = list(struct.unpack('<'+'I'*count, raw(table,4*count)))
        assert external in targets, (hex(jump), targets)
        # Extents are verified by CMP EDX,5 / JA and CMP EDX,6 / JA
        # immediately before the two indirect jumps in the pinned executable.
        evidence.append(dict(jump=hex(jump), decoded=i.mnemonic+' '+i.op_str, indexMaximum=count-1,
                             table=hex(table), inspectedSlots=[hex(x) for x in targets],
                             external=hex(external), targetInstructions=[f'{j.address:08x} {j.mnemonic} {j.op_str}'
                                 for j in decoder.disasm(raw(external,24),external)]))
    data = []
    for start,end in [(0x47bbb8,0x47bc20),(0x4ca480,0x4ca4b0)]:
        data.append(dict(start=hex(start),end=hex(end), bytes=raw(start,end-start).hex()))
    result = dict(inputs=info['inputs'], unsupportedCategories=info['unsupportedInstructions'],
                  unresolved=list(unique.values()), jumpEvidence=evidence, dataEvidence=data,
                  caveat='Registration/direct references do not prove execution; no destinations removed.')
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_text(json.dumps(result,indent=2)+'\n')
    print(f'{len(unique)} distinct unresolved instructions; categories={info["unsupportedInstructions"]}')

if __name__ == '__main__':
    main()
