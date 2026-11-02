"""Pinned, read-only PE inspection for the isolated Modern Glide3 experiment.

This is not a backend, a resource stager, or an extension of the active driver.
Only interface facts and reviewed disassembly boundaries are recorded here.
"""
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'disasm'))
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from modern_inputs import fingerprint
from windows_graphics_reference import version_info

PROFILE_PATH = Path(__file__).with_name('modern-glide3-profile.json')
PROFILE = json.loads(PROFILE_PATH.read_text())
CONTRACT_PATH = ROOT/'experiments/modern-glide3/contracts.json'


def verify(path):
    expected = {key: PROFILE[key] for key in ('size', 'sha256')}
    if fingerprint(path) != expected:
        raise ValueError('Unsupported Modern Glide3 DLL: fingerprint differs from the reviewed profile')
    pe = pefile.PE(str(path))
    if (pe.FILE_HEADER.Machine, pe.OPTIONAL_HEADER.ImageBase,
        pe.OPTIONAL_HEADER.AddressOfEntryPoint) != (
            PROFILE['machine'], PROFILE['imageBase'], PROFILE['entryRVA']):
        pe.close()
        raise ValueError('PE architecture/base/entry differs from the reviewed profile')
    return pe


def inspect(path):
    pe = verify(path)
    base = pe.OPTIONAL_HEADER.ImageBase
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    # Separate, typed data in an executable section; do not treat these words
    # as code or drop them from the relocated image.
    lookups = []
    for rva in range(0x1120, 0x12e0, 8):
        name, slot = struct.unpack('<II', pe.get_data(rva, 8))
        name = pe.get_string_at_rva(name-base).decode('ascii')
        lookups.append({'name': name, 'slotRVA': hex(slot-base),
                        'stackBytes': int(name.rsplit('@', 1)[1]),
                        'status': 'Required by loader; no experimental Glide3 host implementation'})
    if pe.get_data(0x12e0, 8) != bytes(8) or len(lookups) != 56:
        raise ValueError('Glide loader table does not match reviewed bounds')
    contracts = json.loads(CONTRACT_PATH.read_text())
    signatures = {'_'+name+'@'+str(4*len(params)): {'result': result, 'parameters': params}
                  for name,result,params in contracts['functions']}
    if set(signatures) != {r['name'] for r in lookups}:
        raise ValueError('Glide3 ABI inventory differs from the binary loader table')
    for row in lookups:
        row['signature'] = signatures[row['name']]
        row['status'] = contracts.get('implemented',{}).get(row['name'][1:].split('@')[0],
            'Required by loader; explicit fatal boundary, not implemented')
    for rva, raw in [(0x43b6, '5589e5'), (0x48c8, '66a989cf'), (0x48fd, '66a989cf'),
                     (0x18f5, 'beb0180060')]:
        if pe.get_data(rva, len(bytes.fromhex(raw))) != bytes.fromhex(raw):
            raise ValueError(f'Boundary evidence differs at RVA {rva:x}')
    relocs = {}
    for block in pe.DIRECTORY_ENTRY_BASERELOC:
        for r in block.entries:
            relocs[str(r.type)] = relocs.get(str(r.type), 0) + 1
    result = {
        'profile': PROFILE['profile'], 'input': fingerprint(path),
        'version': version_info(pe), 'machine': hex(pe.FILE_HEADER.Machine),
        'imageBase': hex(base), 'imageSize': hex(pe.OPTIONAL_HEADER.SizeOfImage),
        'entryRVA': hex(PROFILE['entryRVA']), 'TLS': bool(getattr(pe, 'DIRECTORY_ENTRY_TLS', None)),
        'relocations': relocs,
        'relocationRVAs': [r.rva for block in pe.DIRECTORY_ENTRY_BASERELOC for r in block.entries if r.type==3],
        'initializers': [{'recordRVA': hex(r), 'state': state, 'priority': priority,
                          'targetRVA': hex(target-base)}
                         for r in range(0x10b40, 0x10b70, 6)
                         for state,priority,target in [struct.unpack('<BBI', pe.get_data(r,6))]],
        'finalizers': [{'recordRVA': hex(r), 'state': state, 'priority': priority,
                        'targetRVA': hex(target-base)}
                       for r in range(0x10b16, 0x10b40, 6)
                       for state,priority,target in [struct.unpack('<BBI', pe.get_data(r,6))]],
        'codePointerRelocations': [{'sourceRVA': hex(r.rva), 'targetRVA': hex(target-base)}
            for block in pe.DIRECTORY_ENTRY_BASERELOC for r in block.entries if r.type == 3
            for target in [struct.unpack('<I',pe.get_data(r.rva,4))[0]]
            if base+0x1000 <= target < base+0xda00],
        'sections': [{'name': s.Name.rstrip(b'\0').decode(), 'rva': hex(s.VirtualAddress),
                      'rawOffset': s.PointerToRawData, 'rawSize': s.SizeOfRawData,
                      'virtualSize': s.Misc_VirtualSize, 'flags': hex(s.Characteristics)}
                     for s in pe.sections],
        'imports': {entry.dll.decode(): [s.name.decode() if s.name else '#'+str(s.ordinal)
                    for s in entry.imports] for entry in pe.DIRECTORY_ENTRY_IMPORT},
        'importSlotsRVA': {hex(s.address-base): entry.dll.decode()+'!'+s.name.decode()
                          for entry in pe.DIRECTORY_ENTRY_IMPORT for s in entry.imports if s.name},
        'exports': {s.name.decode(): hex(s.address) for s in pe.DIRECTORY_ENTRY_EXPORT.symbols},
        'glide3': lookups,
        'dataRangesRVA': PROFILE['dataRangesRVA'],
        'alternateEntries': [{'rva': hex(rva), 'linear': 'test ax, 0xcf89',
                              'branchEntry': 'mov edi, ecx'} for rva in PROFILE['splitInstructionsRVA']],
        'limitations': 'Static inspection and translation only; loader requirements are not executed calls.'
    }
    pe.close()
    return result


def translated_inventory(app):
    """Inventory decoded instructions with callers, without asserting reachability."""
    from disasm import codegen
    pending, indirect = {}, {}
    for sub in app.subroutines:
        function = hex(sub.get_entry_point() - PROFILE['guestBase'])
        for i in sub.instructions:
            mnemonic = i.mnemonic.split()[-1]
            if not hasattr(codegen, 'cg_' + mnemonic):
                key = i.address
                row = pending.setdefault(key, {'rva': hex(key-PROFILE['guestBase']),
                    'nativeVA': hex(key-PROFILE['guestBase']+PROFILE['imageBase']),
                    'bytes': bytes(i.bytes).hex(), 'instruction': i.mnemonic+' '+i.op_str,
                    'functionRVAs': [], 'classification': 'Valid decoded CRT code; execution reachability not established; fatal if reached'})
                if function not in row['functionRVAs']:
                    row['functionRVAs'].append(function)
            if i.mnemonic in ('jmp', 'call') and i.operands[0].type != 2:
                row = indirect.setdefault(i.address, {'rva': hex(i.address-PROFILE['guestBase']),
                    'instruction': i.mnemonic+' '+i.op_str,
                    'candidateTargetsRVA': sorted({hex(t-PROFILE['guestBase']) for t in getattr(i, 'potential_destinations', [])})})
    for row in pending.values():
        functions = {PROFILE['guestBase']+int(f,16) for f in row['functionRVAs']}
        row['directCallersRVA'] = sorted({hex(pc-PROFILE['guestBase'])
            for sub in app.subroutines for pc,target in sub.calls if target in functions}, key=lambda s:int(s,16))
    # Local jump labels and table addresses need not be registered functions.
    # The relocation inventory deliberately does not label every code pointer
    # as a callback or claim that adjacent pointer candidates are a real vtable.
    return {'pending': list(pending.values()), 'indirect': list(indirect.values()),
            'registeredFunctionRVAs': sorted({hex(s.get_entry_point()-PROFILE['guestBase']) for s in app.subroutines})}


def source_inputs():
    paths = sorted((ROOT/'disasm').rglob('*.py')) + [PROFILE_PATH,
        CONTRACT_PATH, ROOT/'scripts/modern_glide3.py', ROOT/'scripts/generate-modern-glide3.py',
        ROOT/'scripts/glide3_harness.py']
    return {str(p.relative_to(ROOT)): fingerprint(p) for p in paths}


def verify_generation(directory):
    report = json.loads((directory/'generation-info.json').read_text())
    if report.get('profile') != PROFILE['profile'] or report.get('generatorInputs') != source_inputs():
        raise ValueError('Stale or wrong experimental generation; regenerate into a NEW ignored directory')
    expected = report['files']
    actual = {str(p.relative_to(directory)):fingerprint(p) for p in (directory/'src').rglob('*') if p.is_file()}
    if expected != actual:
        raise ValueError('Experimental generated source set/hash differs from its manifest')
    if 'collisionAudit' in report:
        from modern_inputs import verify_generation as verify_control
        audit=report['collisionAudit'];control=Path(audit['controlGeneration'])
        verify_control(control)
        if fingerprint(control/'generation-info.json')!=audit['controlManifest']:
            raise ValueError('Operational comparison layout changed; repeat the collision audit')
    return report
