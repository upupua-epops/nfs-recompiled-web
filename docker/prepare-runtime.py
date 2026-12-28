"""Set predictable permissions on the manifest-backed Docker runtime."""

import json
from pathlib import Path
import sys


EXECUTABLES = {'service', 'bin/node', 'bin/livekit-server'}


def prepare(root):
    root = root.resolve(strict=True)
    manifest = json.loads((root / 'release.json').read_bytes())
    names = set(manifest['files']) | {'release.json'}
    if not EXECUTABLES <= names:
        raise ValueError('The runtime manifest does not list all executables')

    files = []
    directories = {root}
    for name in sorted(names):
        relative = Path(name)
        target = root / relative
        if (not relative.parts or relative.is_absolute() or '..' in relative.parts
                or target.resolve() != target or not target.is_file()):
            raise ValueError(f'Invalid runtime manifest path: {name}')
        files.append((target, 0o755 if name in EXECUTABLES else 0o644))
        for parent in relative.parents:
            directories.add(root / parent)

    for target, mode in files:
        target.chmod(mode)
    for directory in directories:
        directory.chmod(0o755)


if __name__ == '__main__':
    prepare(Path(sys.argv[1]))
