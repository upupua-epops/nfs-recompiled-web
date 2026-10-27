#!/usr/bin/env python3
"""Check CRT dispatch evidence against pinned, relocated PE inputs.

This is static analysis, not an interrupt/segment/x87 implementation. Reports
contain addresses and decoded instruction metadata, never embedded game bytes.
"""
import argparse
import json
from pathlib import Path
import struct
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / 'disasm'), str(ROOT / 'scripts')]
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86_const import X86_OP_IMM, X86_OP_MEM, X86_OP_REG, X86_REG_EAX, X86_REG_ESP
from disasm import pefile
from modern_inputs import verify_generation, verify_inputs


def instruction(decoder, read, address):
    result = next(decoder.disasm(read(address, 15), address), None)
    if result is None:
        raise ValueError(f'Cannot decode instruction at {address:#x}')
    return result


def register_immediate(i, mnemonic, register, value):
    return (i.mnemonic == mnemonic and len(i.operands) == 2
            and i.operands[0].type == X86_OP_REG and i.operands[0].reg == register
            and i.operands[1].type == X86_OP_IMM and i.operands[1].imm == value)


def inspect_dispatch(decoder, read, entry, callers):
    """Verify the observed 64-slot FDIV tables, including their fatal entries.

    `callers` are MOV EAX,immediate / CALL pairs at known instruction boundaries.
    Their proof is deliberately local: neither an indirect caller nor arbitrary
    EAX values are excluded by examining these pairs.
    """
    prologue = instruction(decoder, read, entry)
    if not register_immediate(prologue, 'sub', X86_REG_ESP, 0x2c):
        raise ValueError('Unexpected dispatch stack reservation')
    jump = instruction(decoder, read, entry + prologue.size)
    if jump.mnemonic != 'jmp' or len(jump.operands) != 1 or jump.operands[0].type != X86_OP_MEM:
        raise ValueError('Expected indexed dispatch jump')
    operand = jump.operands[0]
    if operand.size != 4 or operand.mem.base or operand.mem.index != X86_REG_EAX or operand.mem.scale != 4:
        raise ValueError('Unexpected dispatch index/addressing')
    table = operand.mem.disp
    raw = read(table, 64 * 4)
    if len(raw) != 64 * 4:
        raise ValueError('Truncated dispatch table')
    targets = struct.unpack('<64I', raw)
    slots = []
    for selector, target in enumerate(targets):
        first = instruction(decoder, read, target)
        slot = {'selector': selector, 'target': hex(target)}
        if register_immediate(first, 'add', X86_REG_ESP, 0x2c):
            second = instruction(decoder, read, target + first.size)
            if second.mnemonic != 'int' or second.operands[0].type != X86_OP_IMM or second.operands[0].imm != 6:
                raise ValueError('Unexpected fatal dispatch entry')
            slot.update(interrupt=hex(second.address), softwareVector=second.operands[0].imm,
                        stackReservationReleased=0x2c)
        slots.append(slot)
    verified = []
    for move_address, call_address in callers:
        move = instruction(decoder, read, move_address)
        call = instruction(decoder, read, call_address)
        if not (move.mnemonic == 'mov' and len(move.operands) == 2
                and move.operands[0].type == X86_OP_REG and move.operands[0].reg == X86_REG_EAX
                and move.operands[1].type == X86_OP_IMM
                and move.address + move.size == call.address
                and call.mnemonic == 'call' and call.operands[0].type == X86_OP_IMM
                and call.operands[0].imm == entry):
            raise ValueError('Unverified selector/call pair')
        selector = move.operands[1].imm
        if not 0 <= selector < len(slots):
            raise ValueError('Selector outside verified table')
        verified.append({'call': hex(call_address), **slots[selector]})
    return {'entry': hex(entry), 'table': hex(table), 'slots': slots,
            'verifiedDirectCalls': verified,
            'reachability': 'Local selector proof only; indirect callers and other inputs remain unproven.'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generated', type=Path, required=True)
    parser.add_argument('--patch-directory', type=Path, required=True)
    parser.add_argument('--dll-directory', type=Path, default=ROOT / 'nfs3hp')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    output = args.output.resolve()
    if output.exists() or not any(output.is_relative_to(ROOT / root) for root in ('local', 'build')):
        parser.error('Choose a NEW report under local/ or build/')
    info = verify_generation(args.generated)
    paths = verify_inputs(args.patch_directory, args.dll_directory)
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    dispatches = []
    specifications = [
        ('nfs3.exe', 0x400000, 0x526aeb, [(0x51f3b1, 0x51f3b6), (0x51f3ea, 0x51f3ef), (0x523407, 0x52340c)]),
        ('voodoo2a.dll', int(info['dllBases'][2], 0), 0xaa827f, [(0xaa7977, 0xaa797c)])]
    for name, base, entry, callers in specifications:
        image = pefile.PE(str(paths[name]))
        try:
            # Match the translator's PE relocation, including absolute table VAs.
            # This mutates only the in-memory PE object, never the reference file.
            image.relocate_image(base)
            report = inspect_dispatch(decoder, lambda a, n: image.get_data(a-base, n), entry, callers)
            report['module'] = name
            dispatches.append(report)
        finally:
            image.close()
    inventory = json.loads((ROOT / 'docs/modern-crt-inventory.json').read_text())
    if inventory['inputs'] != info['inputs']:
        raise ValueError('Inventory input fingerprints differ')
    sites = inventory['sites']
    found = {s['interrupt'] for d in dispatches for s in d['slots'] if 'interrupt' in s}
    expected = {hex(int(s['address'], 16)) for s in sites if s['instruction'].startswith('int ')}
    if found != expected:
        raise ValueError('Dispatch analysis does not account for every inventoried INT')
    report = {'inputs': info['inputs'], 'dispatches': dispatches,
              'resolved': 0, 'pending': len(sites), 'dataReclassifications': 0,
              'caveat': 'No CPU semantics changed. Software vector 6 is not proof of hardware #UD delivery.'}
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, indent=2) + '\n')
    print('Verified 128 table slots, 32 INT sites and 4 immediate-selector calls; 0 sites resolved.')


if __name__ == '__main__':
    main()
