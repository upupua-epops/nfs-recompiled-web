#!/usr/bin/env python3
"""NET-2P: whole original teardown7, critical cleanup and paired EA traffic."""
import argparse
import importlib.util
import json
from pathlib import Path
import re
from modern_inputs import fingerprint

ROOT = Path(__file__).resolve().parents[1]


def generate(game, binary, output, production=False, outcomes=False):
    source = ROOT / 'scripts/prepare-net2h-paired-fixture.py'
    spec = importlib.util.spec_from_file_location('net2h_fixture', source)
    module = importlib.util.module_from_spec(spec); spec.loader.exec_module(module)
    module.FUNCTIONS |= {0x4c5560, 0x4eb360}
    if outcomes:
        module.HOOKS |= {0x4a6a10,0x4a6b60,0x4a6b13,0x4a6af9,0x4a6ad8,0x4a6bd5,0x4a6bb2}
    module.CALLS = [('worldTeardown', 0x4c5564, 0x4c5573, 7, 0)]
    module.CLIENT_CALLS = {}
    module.generate(game, binary, output)
    header = output / 'net2h_fixture.h'; text = header.read_text()
    # Execute the whole original caller, including its prologue, post-barrier
    # native input disable, critical deletion/free-list and original epilogue.
    for role in ['host', 'client']:
        pattern = rf'inline void call_{role}_0\(WinApplication\* app,x86::CPU& cpu\) {{.*?\n}}'
        text, count = re.subn(pattern,
            f'inline void call_{role}_0(WinApplication* app,x86::CPU& cpu) {{\n'
            '    cpu.esp-=4; Methods::sub_4c5560(app,cpu);\n}', text, flags=re.S)
        assert count == 1
    for pc in [0x4c5573, 0x4c559d]:
        marker = f'    // {pc:08x}  '
        assert text.count(marker) == 1
        text = text.replace(marker, f'    observe(app,cpu,0x{pc:x});\n' + marker)
    if production:
        from net2i_profile import scope_sites
        text = scope_sites(text, [0x4c556e], finish_admission=True)
        marker = '    // 004a6c40  '
        assert text.count(marker) == 1
        text = text.replace(marker, '    observe(app,cpu,0x4a6c40);\n' + marker)
    header.write_text(text)
    p = output / 'evidence.json'; data = json.loads(p.read_text())
    data.update(finishBarrier=True, runtimeBarrierPhase=7,
        commonAdmission=production, finishAdmission=production, outcomeCheckpoints=outcomes,
        scope=('NET-2R bilateral production teardown7 component' if production and outcomes else
               'NET-2P HOST-only production teardown7 component' if production else
               'NET-2P test-only teardown7 admission component'),
        finishRoles=['HOST','CLIENT'] if production and outcomes else ['HOST'],
        generatedHeader=fingerprint(header), wrapper=fingerprint(Path(__file__)),
        coverage='whole original 4c5560/4eb360, barriers/EA callbacks/TCP framing; established session and input critical fixtures; not a race/results replay')
    p.write_text(json.dumps(data, indent=2) + '\n')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for key in ['game', 'binary', 'output']: p.add_argument('--' + key, type=Path, required=True)
    p.add_argument('--production', action='store_true')
    p.add_argument('--outcomes', action='store_true', help='Include NET-2R exact ACK/timeout/closed checkpoints')
    a = p.parse_args(); generate(a.game, a.binary, a.output, a.production, a.outcomes)
