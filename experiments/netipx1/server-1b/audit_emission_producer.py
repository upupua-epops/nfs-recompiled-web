"""Prove the stack-only writes of the Modern producer before its Glide calls."""

import argparse
from pathlib import Path
import re
import sys

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_AC_WRITE, CS_OP_IMM, CS_OP_MEM, CS_OP_REG

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root / "scripts"))
from glide3_draw_scope_reference import inspect


def inspect_writes(pe, scope):
    base = pe.OPTIONAL_HEADER.ImageBase
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    rsp = "esp"
    start = base + int(scope["rva"], 16)
    pending = [(start, frozenset({rsp}))]
    seen, stores, calls = set(), set(), set()
    while pending:
        pc, stack_pointers = pending.pop()
        if (pc, stack_pointers) in seen:
            continue
        seen.add((pc, stack_pointers))
        instruction = next(decoder.disasm(pe.get_data(pc - base, 16), pc, count=1))
        operands = instruction.operands
        mode = instruction.mnemonic
        for operand in operands:
            if operand.type != CS_OP_MEM or not operand.access & CS_AC_WRITE:
                continue
            memory = operand.mem
            if memory.index or decoder.reg_name(memory.base) not in stack_pointers:
                raise ValueError(f"non-stack write at {pc:x}: {instruction.op_str}")
            stores.add(pc)

        outgoing = set(stack_pointers)
        _, written = instruction.regs_access()
        for register in written:
            name = decoder.reg_name(register)
            if name in {"al", "ah", "ax", "bl", "bh", "bx", "cl", "ch", "cx", "dl", "dh", "dx"}:
                name = "e" + name[0] + "x"
            outgoing.discard(name)
        if mode in {"push", "pop", "call"} or (mode in {"add", "sub"} and
                operands[0].type == CS_OP_REG and decoder.reg_name(operands[0].reg) == rsp and
                operands[1].type == CS_OP_IMM):
            if rsp not in stack_pointers:
                raise ValueError(f"unknown stack pointer at {pc:x}")
            outgoing.add(rsp)
        if mode == "mov" and operands[0].type == operands[1].type == CS_OP_REG:
            if decoder.reg_name(operands[1].reg) in stack_pointers:
                outgoing.add(decoder.reg_name(operands[0].reg))
        if mode == "lea" and operands[1].type == CS_OP_MEM and not operands[1].mem.index:
            if decoder.reg_name(operands[1].mem.base) in stack_pointers:
                outgoing.add(decoder.reg_name(operands[0].reg))
        if mode == "call":
            # The verified void Glide import consumes stack arguments. Its C++
            # adapter does not produce guest register values.
            calls.add(pc)
        if mode == "ret":
            continue
        next_state = frozenset(outgoing)
        if mode.startswith(("j", "loop")):
            pending.append((operands[0].imm, next_state))
            if mode == "jmp":
                continue
        pending.append((pc + instruction.size, next_state))
    if len({pc for pc, _ in seen}) != scope["reachableInstructions"]:
        raise ValueError(f"coverage changed in {scope['name']}")
    return sorted(stores), sorted(calls)


def producer_fragments(pe, source, scopes):
    """Keep the verified translation up to the actual submission boundary."""
    translated_base = 0x1000000
    native_base = pe.OPTIONAL_HEADER.ImageBase
    fragments = []
    for scope in scopes:
        name = scope["name"]
        submission, = scope["onlyCallSlots"]
        native_slot = int(submission, 16)
        argument_bytes = {0x600114e8: 8, 0x600114f8: 12}[native_slot]
        translated_slot = translated_base + native_slot - native_base
        native_call = b"\xff\x15" + native_slot.to_bytes(4, "little")
        translated_call = b"\xff\x15" + translated_slot.to_bytes(4, "little")
        entry = translated_base + int(scope["rva"], 16)
        prefix = f"void sub_{entry:x}(win32::WinApplication* app, x86::CPU& cpu)"
        if source.count(prefix) != 1:
            raise ValueError(f"unexpected producer entry {entry:x}")
        start = source.index(prefix) + len(prefix)
        fragment = source[start:source.index("\n}", start)+2]
        _, calls = inspect_writes(pe, scope)
        for pc, raw in re.findall(r"// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]", fragment):
            rva = int(pc, 16) - translated_base
            actual = bytes.fromhex(raw)
            if rva + native_base in calls:
                expected = native_call
                if actual != translated_call:
                    raise ValueError(f"unexpected relocated import at {pc}")
            else:
                expected = actual
            if pe.get_data(rva, len(actual)) != expected:
                raise ValueError(f"producer PE mismatch at {pc}")
        fragments.append(f"inline void original_{name}(win32::WinApplication* app, x86::CPU& cpu)" + fragment)
        for pc in calls:
            site = pc - native_base + translated_base
            native = (f"    // {site:08x}  {translated_call.hex()}           -call dword ptr [{translated_slot:#x}]\n"
                      f"    cpu.ip = app->getMemory<x86::reg32>(x86::reg32({translated_slot}) /* {translated_slot:#x} */);\n"
                      "    cpu.esp -= 4;\n"
                      "    app->dynamic_call(cpu.ip, cpu);\n"
                      "    if (cpu.terminate) return;")
            if fragment.count(native) != 1:
                raise ValueError(f"unexpected translated import sequence at {site:x}")
            fragment = fragment.replace(native,
                f"    if (!consume(app, cpu.esp)) return;\n    cpu.esp += {argument_bytes};")
        if "app->dynamic_call" in fragment:
            raise ValueError(f"unexpected dynamic call in {name}")
        fragments.append(f"template <class Consume>\ninline void prepare_{name}"
                         "(win32::WinApplication* app, x86::CPU& cpu, Consume&& consume)" + fragment)
    return ("#pragma once\n#include <lib/winapp.h>\nnamespace frdprobe {\n" +
            "\n\n".join(fragments) + "\n}\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dll", type=Path)
    parser.add_argument("--fragments", nargs=2, type=Path, metavar=("TRANSLATION", "OUTPUT"))
    args = parser.parse_args()
    # Existing analysis verifies the DLL hash, open control-flow edges,
    # stdcall pop counts and exact Glide targets before following writes.
    report = inspect(args.dll)
    pe = pefile.PE(str(args.dll))
    try:
        scopes = [scope for scope in report["scopes"]
                  if scope["name"] in {"drawquad", "drawtri", "drawtrifan", "drawlinemesh", "drawquadmesh"}]
        for scope in scopes:
            stores, calls = inspect_writes(pe, scope)
            print(f"{scope['name']} stack stores={len(stores)} outer-pop={scope['stdcallPop']} "
                  f"Glide calls={','.join(hex(call) for call in calls)}")
        if args.fragments:
            source, output = args.fragments
            with output.open("x") as stream:
                stream.write(producer_fragments(pe, source.read_text(), scopes))
    finally:
        pe.close()


if __name__ == "__main__":
    main()
