#!/usr/bin/env python3
"""Derive an isolated Glide3 first-run-defaults profile; never rewrite inputs."""
import argparse
import json
from pathlib import Path
import shutil
from modern_inputs import fingerprint, require_ignored_destination, verify_generation

ANCHOR = '    // 00472adc  e89f2d0100             -call 0x485880\n'
HOOK = '    nfs3hp::applyGlide3GraphicsDefaults(*app); // graphics-defaults-profile\n'
INCLUDE = '#include "web_graphics_defaults.h"\n'


def adapt(source):
    # Both original entry points (47295a and 472980) share this loader tail.
    if source.count(ANCHOR) != 2 or 'graphics-defaults-profile' in source:
        raise ValueError('Pinned Modern loader aliases changed or already adapted')
    for pc, raw in (('00472acb', 'eb1e'), ('00472ad7', 'e834020000')):
        if source.count('    // ' + pc + '  ' + raw) != 2:
            raise ValueError('Native valid-record bypass/default branch changed')
    return INCLUDE + source.replace(ANCHOR, HOOK + ANCHOR)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    source = args.source.resolve()
    info = verify_generation(source)
    integration = json.loads((source / 'glide3-integration.json').read_text())
    output = require_ignored_destination(args.output)
    name = 'nfs3hp.20.cpp'
    before = (source / name).read_text()
    after = adapt(before)
    assert after.removeprefix(INCLUDE).replace(HOOK, '') == before
    shutil.copytree(source, output)
    (output / name).write_text(after)
    info['files'][name] = fingerprint(output / name)
    (output / 'generation-info.json').write_text(json.dumps(info, indent=2) + '\n')
    integration['graphicsDefaults'] = {
        'scope': 'Glide3 native missing/incompatible config branch only; no startup save',
        'source': str(source), 'sourceManifest': fingerprint(source / 'generation-info.json'),
        'adapter': fingerprint(Path(__file__)), 'before': fingerprint(source / name),
        'after': fingerprint(output / name), 'pc': '0x472adc', 'aliases': 2}
    (output / 'glide3-integration.json').write_text(json.dumps(integration, indent=2) + '\n')
    verify_generation(output)
    print('GRAPHICS-DEFAULTS-PROFILE:', output)


if __name__ == '__main__':
    main()
