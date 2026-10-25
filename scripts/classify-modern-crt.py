#!/usr/bin/env python3
"""Summarize verified CRT sites without asserting dynamic reachability.

Input comes from audit-modern-translation.py, which checks the pinned PE bytes.
The report contains instruction/address metadata only, never resource payloads.
"""
import argparse
import json
from pathlib import Path


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('inventory',type=Path)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    inventory=json.loads(args.inventory.read_text())
    groups={
        'les': ('far-pointer CRT formatting/scanning branch', 'Segment selector/base/limit/exception semantics are not represented by the flat address helpers. Near-pointer branches exist; far-argument execution has not been demonstrated.'),
        'fnsave': ('x87 environment/register save and reset', '32-bit save image is 108 bytes, not the dword in Capstone display. Full tags, instruction/data pointers, opcode and raw extended-register state are not tracked.'),
        'frstor': ('x87 environment/register restore', 'Requires the architectural save image and exception semantics; copying the C++ FPU struct would not implement this instruction.'),
        'int': ('software interrupt in floating-point division dispatch', 'INT 6 is actual code selected by table entries, not padding. No guest IDT/SEH interrupt dispatcher is implemented; execution of these entries is unproven.')}
    sites=[]
    for row in inventory['unresolved']:
        family=row['instruction'].split()[0];purpose,reason=groups[family]
        sites.append({'module':row['file'].split('.')[0], 'address':row['address'],
            'instruction':row['instruction'], 'function':row['function'],
            'classification':'valid instruction code; not reclassified as data',
            'purpose':purpose,'dynamicReachability':'unproven at this instruction',
            'status':'unsupported; explicit fatal diagnostic retained','blockingSemantics':reason})
    result={'inputs':inventory['inputs'],'sites':sorted(sites,key=lambda r:int(r['address'],16)),
        'resolved':0,'pending':len(sites),'caveat':'A successful race does not prove unreachability. Direct calls and pointer/table references are static evidence only.'}
    if args.output.exists():parser.error('Refusing to overwrite an existing inventory report')
    args.output.write_text(json.dumps(result,indent=2)+'\n')
    print('Classified',len(sites),'verified sites; 0 removed or treated as NOP')

if __name__=='__main__':main()
