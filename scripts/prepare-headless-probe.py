#!/usr/bin/env python3
"""Derive a NEW, observation-only Modern bootstrap for the Node headless probe."""
import argparse
import json
from pathlib import Path
import re
import shutil
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from modern_inputs import fingerprint, require_ignored_destination, verify_generation

OBSERVED = (0x4f7fa0, 0x4c62a0, 0x4c45f0, 0x4c4e40, 0x4c48d0,
            0x48ed30, 0x42dc60, 0x4be3a0, 0x431430, 0x4a2c60)
# Boundaries, not service implementations. Never create a fake window, audio
# device, surface or capability answer to get past an unresolved dependency.
BLOCKED = {'GetDesktopWindow', 'GetDC', 'GetDeviceCaps', 'GetSystemMetrics',
           'CreateWindowExA', 'CreateWindowExW', 'EnumDisplaySettingsA',
           'ChangeDisplaySettingsA', 'DirectDrawCreate', 'DirectSoundCreate',
           'MessageBoxA', 'MessageBoxW'}


def observe(source, addresses):
    for address in addresses:
        entry = f'void Application::sub_{address:x}(WinApplication* app, x86::CPU& cpu)\n{{\n'
        if source.count(entry) != 1:
            raise ValueError(f'Expected exactly one native entry: {address:x}')
        source = source.replace(entry, entry +
            f'    headless::Scope headlessObservation(app,cpu,0x{address:x});\n', 1)
    return '#include "headless_observer.h"\n' + source


def bindings(constructor):
    rows = re.findall(r'registerMethod\(0x([0-9a-f]+), \{"<([^>]+)>([^" ]+)"', constructor)
    guards = [(int(pointer, 16), library, name) for pointer, library, name in rows if name in BLOCKED]
    if not guards or not {'GetDesktopWindow', 'GetDeviceCaps', 'CreateWindowExA',
                          'DirectDrawCreate', 'DirectSoundCreate'}.issubset({r[2] for r in guards}):
        raise ValueError('Missing pinned external-service registrations')
    if len({r[0] for r in guards}) != len(guards):
        raise ValueError('Duplicate service token')
    out = ['// Generated service boundaries; no successful replacement APIs.\n']
    for pointer, library, name in guards:
        out.append(f'static void boundary_{pointer:x}(win32::WinApplication* app,x86::CPU& cpu)'
                   f'{{headless::unavailable(app,cpu,"{library}.{name}");}}\n')
    out.append('static void installHeadlessBoundaries(win32::WinApplication& app){\n')
    for pointer, library, name in guards:
        out.append(f'    app.replaceMethod(0x{pointer:x},{{"headless boundary {library}.{name}",&boundary_{pointer:x}}});\n')
    out.append('}\n')
    return ''.join(out), guards


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--generation', type=Path)
    p.add_argument('--output', type=Path)
    p.add_argument('--verify', type=Path)
    a = p.parse_args()
    if a.verify:
        directory = a.verify.resolve()
        info = verify_generation(directory)
        meta = info.get('headlessProbe', {})
        if meta.get('adapter') != fingerprint(Path(__file__)):
            raise ValueError('Stale headless adapter')
        original = Path(meta['source'])
        prior = verify_generation(original)
        if fingerprint(original / 'generation-info.json') != meta['sourceManifest']:
            raise ValueError('Original generation manifest changed')
        header, _ = bindings((original / 'nfs3hp.cpp').read_text())
        if (directory / 'headless_bindings.h').read_text() != header:
            raise ValueError('Headless boundaries changed')
        for name in prior['files']:
            text = (original / name).read_bytes()
            if name.startswith('nfs3hp.') and name.endswith('.cpp'):
                source = text.decode()
                addresses = [v for v in OBSERVED if f'void Application::sub_{v:x}(' in source]
                if addresses:
                    text = observe(source, addresses).encode()
            if (directory / name).read_bytes() != text:
                raise ValueError(f'Unexpected derived source change: {name}')
        print('HEADLESS-GENERATION-VERIFIED: exact original sources plus declared observations/boundaries')
        return
    if not a.generation or not a.output:
        p.error('--generation and --output are required')
    original = a.generation.resolve()
    info = verify_generation(original)
    output = require_ignored_destination(a.output)
    header, guards = bindings((original / 'nfs3hp.cpp').read_text())
    edits = {}
    remaining = set(OBSERVED)
    for path in original.glob('nfs3hp.*.cpp'):
        source = path.read_text()
        addresses = [v for v in OBSERVED if f'void Application::sub_{v:x}(' in source]
        if addresses:
            edits[path.name] = observe(source, addresses)
            remaining.difference_update(addresses)
    if remaining:
        raise ValueError(f'Unobserved entries: {remaining}')
    shutil.copytree(original, output)
    for name, source in edits.items():
        (output / name).write_text(source)
        info['files'][name] = fingerprint(output / name)
    (output / 'headless_bindings.h').write_text(header)
    info['files']['headless_bindings.h'] = fingerprint(output / 'headless_bindings.h')
    info['headlessProbe'] = {'scope': 'Passive bootstrap/dependency probe, not a server or simulation acceptance',
        'source': str(original), 'sourceManifest': fingerprint(original / 'generation-info.json'),
        'adapter': fingerprint(Path(__file__)), 'observed': [hex(v) for v in OBSERVED],
        'boundaries': [{'token': hex(v), 'library': lib, 'name': name} for v, lib, name in guards]}
    (output / 'generation-info.json').write_text(json.dumps(info, indent=2) + '\n')
    verify_generation(output)
    print(f'HEADLESS-PREPARED: {output}; {len(OBSERVED)} observed entries, {len(guards)} explicit service boundaries')


if __name__ == '__main__':
    main()
