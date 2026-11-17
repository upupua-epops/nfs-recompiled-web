#!/usr/bin/env python3
"""Test-only N-VM lobby and complete original Start preflight; no ready writes."""
import importlib.util
import argparse
import json
from pathlib import Path
from modern_inputs import fingerprint
from net2i_profile import scope_sites, pending_hooks

ROOT = Path(__file__).resolve().parents[1]
START_HOOKS = {0x49abd0, 0x49ac1e, 0x49ac38, 0x49ac78,
               0x49acb1, 0x49acc0, 0x4a6ab0, 0x4a6b87}

if __name__ == '__main__':
    spec = importlib.util.spec_from_file_location(
        'lobby_fixture', ROOT / 'scripts/prepare-net4b-lobby-fixture.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    # Whole routines, including their real failure branches. Metadata lookup is
    # safe with an uninitialized catalog; the player builder is NOT bypassed.
    module.main(extra_functions={0x49abd0, 0x439a50, 0x438a80, 0x438aa0},
                extra_hooks=START_HOOKS)
    parser = argparse.ArgumentParser()
    for name in ['game', 'binary', 'output']:
        parser.add_argument('--'+name, type=Path, required=True)
    args = parser.parse_args()
    header = args.output / 'net2h_fixture.h'
    text = scope_sites(header.read_text(), [0x49acb1, 0x49acc0])
    header.write_text(pending_hooks(text))
    info_path = args.output / 'evidence.json'
    info = json.loads(info_path.read_text())
    info.update(generatedHeader=fingerprint(header), wrapper=fingerprint(Path(__file__)),
                scope='Whole native Create/Join/Start preflight; current production admission; no frontend readiness fabrication')
    info_path.write_text(json.dumps(info, indent=2)+'\n')
