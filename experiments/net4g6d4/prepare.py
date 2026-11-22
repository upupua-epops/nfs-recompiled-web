#!/usr/bin/env python3
"""Derive an E2A fixture with read-only checkpoints at PE-verified instructions."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct


HERE = Path(__file__).resolve().parent
PE_SHA = '240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6'
CHECKPOINTS = {
    0x4B5D5A: 'input-worker-create', 0x41D7E4: 'input-worker-enter',
    0x41D801: 'input-worker-sample-call', 0x42DCB0: 'input-timer-register',
    0x42DC60: 'input-timer-dispatch', 0x49ACDB: 'whole-loading-call',
    0x49BAC9: 'loading-ui-call', 0x431A20: 'thrash-state-call',
    0x4A36F3: 'scene-create', 0x4A352B: 'world-setup',
    0x4C62FA: 'world-input-registration', 0x4A37DE: 'world-input-setup',
    0x4A37E3: 'world-loop-call', 0x4C52F1: 'world-consumer-call',
    0x4C682D: 'consumer-advance', 0x4C4E1B: 'world-action-read',
    0x4C4E20: 'world-pause-call', 0x4C55A0: 'pause-coordinate',
    0x4C5602: 'pause-cursor-test', 0x4C567F: 'pause-poll',
    0x4C564A: 'host-enter-input-cs', 0x4C566D: 'host-pause-broadcast',
    0x4C56C7: 'runtime8-call', 0x4C4DBE: 'native-paused',
}
REQUIRED = {0x41D7E4, 0x49ACDB, 0x49BAC9, 0x4C682D, 0x4C5602, 0x4C56C7}


def fingerprint(path):
    with path.open('rb') as source:
        sha = hashlib.file_digest(source, 'sha256').hexdigest()
    return {'size': path.stat().st_size, 'sha256': sha}


def original_bytes(image, pc, length):
    pe, = struct.unpack_from('<I', image, 0x3C)
    assert image[pe:pe + 4] == b'PE\0\0'
    machine, count = struct.unpack_from('<HH', image, pe + 4)
    optional_length, = struct.unpack_from('<H', image, pe + 20)
    base, = struct.unpack_from('<I', image, pe + 52)
    assert machine == 0x14C and base == 0x400000
    for i in range(count):
        start = pe + 24 + optional_length + 40 * i
        _, rva, raw_size, offset = struct.unpack_from('<4I', image, start + 8)
        relative = pc - base - rva
        if 0 <= relative <= raw_size - length:
            return image[offset + relative:offset + relative + length]
    raise ValueError(f'0x{pc:x} not file-backed')


def derive(source, binary, output):
    manifest = json.loads((source / 'evidence.json').read_text())
    inputs = {'generatedHeader': 'net2h_fixture.h', 'mappedImage': 'guest-image.bin',
              'control': 'net4d4a_control.h'}
    for key, filename in inputs.items():
        assert fingerprint(source / filename)['sha256'] == manifest[key]['sha256'], filename
    image = binary.read_bytes()
    assert hashlib.sha256(image).hexdigest() == PE_SHA
    translated = (source / inputs['generatedHeader']).read_text()
    trace = {}
    for pc, event in CHECKPOINTS.items():
        matches = list(re.finditer(rf'^    // {pc:08x}  ([0-9a-f]+) ', translated, re.M))
        if not matches:
            assert pc not in REQUIRED, event
            trace[f'{pc:06x}'] = {'event': event, 'inFixture': False}
            continue
        match, = matches
        encoding = bytes.fromhex(match[1])
        assert original_bytes(image, pc, len(encoding)) == encoding, event
        hook = f'    net4g6d4::observe<0x{pc:x}>(app,cpu,"{event}");\n'
        translated = translated[:match.start()] + hook + translated[match.start():]
        trace[f'{pc:06x}'] = {'event': event, 'inFixture': True, 'bytes': encoding.hex()}
    include = '#include "net4g6d4_observer.h"\n'
    output.mkdir(parents=True, exist_ok=False)
    header = output / inputs['generatedHeader']
    header.write_text(include + translated)
    for filename in (inputs['mappedImage'], inputs['control']):
        shutil.copyfile(source / filename, output / filename)
    shutil.copyfile(HERE / 'observer.h', output / 'net4g6d4_observer.h')
    manifest['net4g6d4'] = dict(baseHeader=manifest['generatedHeader']['sha256'],
                               pe=PE_SHA, checkpoints=trace)
    manifest['generatedHeader'] = fingerprint(header)
    (output / 'evidence.json').write_text(json.dumps(manifest, indent=2) + '\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('binary', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    derive(args.source, args.binary, args.output)
