"""Validate the exact local PE inputs before using any Modern Patch address hints."""
import hashlib
import json
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
LAYOUT = json.loads((Path(__file__).with_name('modern-layout.json')).read_text())


def fingerprint(path):
    with path.open('rb') as stream:
        digest = hashlib.file_digest(stream, 'sha256').hexdigest()
    return {'size': path.stat().st_size, 'sha256': digest}


def generator_inputs():
    paths = list((PROJECT / 'disasm').rglob('*.py'))
    paths += [PROJECT / name for name in ('disassemble_nfs3hp.py',
              'disassemble_nfs3hp_modern.py', 'scripts/modern-layout.json')]
    return {p.relative_to(PROJECT).as_posix(): fingerprint(p) for p in sorted(paths)}


def verify_inputs(patch, dll_directory):
    paths = {'nfs3.exe': patch / 'nfs3.exe'}
    paths.update({name: dll_directory / name for name in LAYOUT['binaries'] if name != 'nfs3.exe'})
    for name, path in paths.items():
        if not path.is_file() or fingerprint(path) != LAYOUT['binaries'][name]:
            raise ValueError(f'Unsupported binary: {path}; expected {LAYOUT["binaries"][name]}')
    return paths


def require_ignored_destination(path):
    path = path.resolve()
    if not any(path.is_relative_to(PROJECT / root) for root in ('local', 'build')):
        raise ValueError('Generated files and derived resources must remain under local/ or build/')
    if path.exists():
        raise ValueError(f'Refusing to overwrite existing destination: {path}')
    return path


def verify_generation(directory):
    info = json.loads((directory / 'generation-info.json').read_text())
    if info.get('generatorInputs') != generator_inputs():
        raise ValueError('Generated translation is stale. Regenerate into a NEW ignored directory and select it with NFS_MODERN_DISASSEMBLY_DIR.')
    if info.get('variant') != 'modern' or info.get('inputs') != LAYOUT['binaries']:
        raise ValueError('Modern translation does not describe the supported input binaries')
    expected = set(info['files'])
    actual = {p.name for p in directory.iterdir() if p.suffix in ('.cpp', '.h')}
    if actual != expected:
        raise ValueError('Modern generated source set differs from its manifest')
    for name, digest in info['files'].items():
        if fingerprint(directory / name) != digest:
            raise ValueError(f'Modern generated source changed after generation: {name}')
    return info
