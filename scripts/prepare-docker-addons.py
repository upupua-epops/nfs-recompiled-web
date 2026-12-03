#!/usr/bin/env python3
"""Import optional source collections into the disposable container build tree."""

from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def prepare(inputs):
    collections = (
        ('Update_models', 'prepare-vehicle-addons.py'),
        ('NFS_CARS_TO_ADD', 'prepare-new-car-addons.py'),
        ('NFS_TRACKS_UPDATE', 'prepare-track-addons.py'),
    )
    selected = [(inputs / name, script) for name, script in collections if (inputs / name).is_dir()]
    if not selected:
        return
    destination = inputs / 'addons'
    with TemporaryDirectory(prefix='docker-addons-', dir=inputs) as temporary:
        staged = Path(temporary) / 'addons'
        for source, script in selected:
            subprocess.run([sys.executable, '-B', str(Path(__file__).with_name(script)),
                            str(source), '--destination', str(staged)], check=True)
        destination.mkdir(exist_ok=True)
        for folder in sorted(staged.iterdir()):
            target = destination / folder.name
            if target.exists() or target.is_symlink():
                raise ValueError(f'Add-on already present in inputs/addons: {folder.name}')
        for folder in sorted(staged.iterdir()):
            folder.rename(destination / folder.name)


if __name__ == '__main__':
    prepare(Path(sys.argv[1]).resolve())
