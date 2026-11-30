#!/usr/bin/env python3
"""Stage reviewed texture files from the local NFS_TRACKS_UPDATE collection."""

import argparse
import json
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory

from track_addons import texture_names


PACKS = {
    'Hometown HD': ('trk000', ''),
    'Redrock Ridge HD': ('trk001', 'gamedata/tracks/trk001'),
    'Atlantica HD': ('trk002', 'gamedata/tracks/trk002'),
    'Lost Canyons HD': ('trk005', 'gamedata/tracks/trk005'),
    'Summit HD': ('trk007', 'tracks/trk007'),
    'Empire City HD': ('trk008', 'gamedata/tracks/trk008'),
}


def exclude(path):
    if path.suffix.lower() == '.txt':
        return 'mod instructions and credits'
    if path.name.endswith('_8.qfs'):
        return '8-bit compatibility archive; this profile uses the 16-bit archives'
    if path.name.endswith('.t3ed'):
        return 'editor settings'
    if path.suffix.lower() in ('.frd', '.col', '.ccm', '.dat', '.bin', '.can', '.hrz'):
        return 'original geometry, race data, camera or horizon configuration retained'
    return 'unknown extra; no reviewed texture mapping'


def stage(source, destination):
    packages = {}
    for folder in source.iterdir():
        if not folder.is_dir() or folder.is_symlink():
            continue
        name = folder.name.strip()
        if name in packages:
            raise ValueError(f'multiple copies of {name}; leave only the intended package')
        packages[name] = folder
    missing = PACKS.keys() - packages.keys()
    if missing:
        raise ValueError('missing collection packages: ' + ', '.join(sorted(missing)))
    if destination.is_symlink():
        raise ValueError('inputs/addons must not be a symbolic link')
    # Refuse conflicts before copying, including manually named folders.
    expected_targets = {target for target, _ in PACKS.values()}
    for spec_path in destination.glob('*/addon.json'):
        spec = json.loads(spec_path.read_text())
        if isinstance(spec, dict) and spec.get('type') == 'replace-track' and spec.get('target') in expected_targets:
            raise ValueError(f'{spec_path}: replacement already exists for {spec["target"]}')
    destination.mkdir(parents=True, exist_ok=True)
    if any((destination / ('track-' + target)).exists() for target in expected_targets):
        raise ValueError('a destination folder is already occupied')
    with TemporaryDirectory(prefix='track-addon-stage-', dir=destination.parent) as temporary:
        staged = Path(temporary)
        for name, (track, relative) in PACKS.items():
            package = packages[name]
            output = staged / ('track-' + track)
            output.mkdir()
            installed = set()
            for filename in texture_names(track):
                asset = package / relative / filename
                if not asset.is_file() or asset.is_symlink() or package not in asset.resolve().parents:
                    raise ValueError(f'{asset}: expected a local track texture archive')
                shutil.copyfile(asset, output / filename)
                installed.add(asset)
                print(f'{track}/{filename} <- {asset.relative_to(source)}')
            for asset in sorted(package.rglob('*')):
                if asset.is_file() and asset not in installed and not asset.name.startswith('.'):
                    print(f'Not staged: {asset.relative_to(source)}: {exclude(asset)}')
            (output / 'addon.json').write_text(json.dumps(
                {'schema': 1, 'type': 'replace-track', 'target': track}) + '\n')
        for folder in sorted(staged.iterdir()):
            folder.rename(destination / folder.name)
    for name in sorted(packages.keys() - PACKS.keys()):
        print(f'Not staged: {name}: unrecognized package; review its original track ID or use new-track')
    print(f'Prepared {len(PACKS)} track replacements in {destination}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, help='local NFS_TRACKS_UPDATE directory')
    parser.add_argument('--destination', type=Path, default=Path('inputs/addons'))
    args = parser.parse_args()
    try:
        stage(args.source.resolve(), args.destination.absolute())
    except (OSError, ValueError) as error:
        parser.exit(1, f'Could not stage the collection: {error}\n')


if __name__ == '__main__':
    main()
