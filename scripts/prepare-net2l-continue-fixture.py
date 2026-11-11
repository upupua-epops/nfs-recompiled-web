#!/usr/bin/env python3
"""NET-2L diagnostic component: original Continue barriers 9 -> 1.

Includes the real intervening queue-reset functions, with explicitly empty
object/event lists provided by the harness. Not a UI, world or race replay.
Does not enable any new production admission rule.
"""
import argparse
import importlib.util
import json
from pathlib import Path
from modern_inputs import fingerprint

ROOT = Path(__file__).resolve().parents[1]


def generate(game, binary, output, production=False):
    source = ROOT / 'scripts/prepare-net2h-paired-fixture.py'
    spec = importlib.util.spec_from_file_location('net2h_fixture', source)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.FUNCTIONS |= {0x42d800, 0x436d40, 0x42d940}
    module.CALLS = [('continue9', 0x4c5883, 0x4c5892, 9, 0),
                    ('continue1', 0x4c5892, 0x4c58b4, 1, 0)]
    module.CLIENT_CALLS = {0x4c5883: (0x4c59e6, 0x4c59f5),
                           0x4c5892: (0x4c59f5, 0x4c5a11)}
    module.generate(game, binary, output,common_admission=production,continue_admission=production)
    header = output / 'net2h_fixture.h'
    text = header.read_text()
    # Caller fragments are outside Methods; forward the additional native
    # call without altering instructions, registers or the emulated stack.
    marker = 'inline void call_host_0('
    assert text.count(marker) == 1
    text = text.replace(marker,
        'inline void sub_42d800(WinApplication* a,x86::CPU& c) '
        '{ Methods::sub_42d800(a,c); }\n' + marker, 1)
    header.write_text(text)
    manifest = output / 'evidence.json'
    data = json.loads(manifest.read_text())
    data.update(continueChain=True, runtimeBarrierPhase=9,
        scope=('NET-2M production Continue component; not a UI/race replay' if production else
               'NET-2L Continue barrier component; not a UI/race replay'),
        generatedHeader=fingerprint(header), wrapper=fingerprint(Path(__file__)),
        coverage='original four CALL fragments, whole barriers/EA callbacks/TCP framing and 42d800/436d40/42d940; empty object/event queue fixtures; no SDL, menu selection, world or GPU')
    manifest.write_text(json.dumps(data, indent=2) + '\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ['game', 'binary', 'output']:
        parser.add_argument('--' + key, type=Path, required=True)
    args = parser.parse_args()
    generate(args.game, args.binary, args.output)
