#!/usr/bin/env python3
"""Stage the default variants of the optional Update_models collection."""

import argparse
import json
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory
import unicodedata


# Paths below their respective packages. Each ID has one chosen source.
# CAR.VIV is the installed variant according to the included switch.bat.
PACKS = {
    'AM DB7 HD': {'amd7': 'CAR.VIV'},
    'Chevrolet Corvette C5 HD': {'corv': 'CORV/CAR.VIV', 'vcop': 'VCOP/CAR.VIV'},
    'El Niño HD': {'elni': 'GAMEDATA/CARMODEL/ELNI/CAR.VIV',
                    'peln': 'GAMEDATA/CARMODEL/PELN/CAR.VIV'},
    'Ferrari 355 F1 Spider HD': {'f355': 'CAR.VIV'},
    'Ferrari 550 Maranello HD': {'fm50': 'CAR.VIV'},
    'HD Traffic pack': {f'traffic/{i:04}': f'{i:04}/CAR.VIV' for i in range(17)},
    'Italdesign Scighera HD': {'scig': 'GAMEDATA/CARMODEL/SCIG/CAR.VIV'},
    'Jaguar XJR-15 HD': {'jxjr': 'CAR.VIV'},
    'Jaguar XK8 HD': {'jxk8': 'CAR.VIV'},
    'Lamborghini Countach HD': {'cout': 'CAR.VIV'},
    'Lamborghini Diablo SV HD': {'diab': 'DIAB/CAR.VIV', 'lcop': 'LCOP/CAR.VIV'},
    'Mercedes-Benz CLK-GTR HD': {'merc': 'Standard/GAMEDATA/CARMODEL/MERC/CAR.VIV'},
    'Mercedes-Benz SL600 HD': {'sl60': 'CAR.VIV'},
    'nfsaddons HQ Police Pack': {f'traffic/pursuit/{i:04}': f'{i:04}/CAR.VIV' for i in range(6)},
}


def menu_assets(root, target):
    if target == 'merc':
        # The Standard variant does not ship the Race variant's exclusive art.
        return {}
    paths = {'elni': ('FEDATA/ART/SLIDES/39_00.QFS', 'FEDATA/ART/SLIDES/49_00.QFS'),
             'scig': ('FEDATA/ART/SLIDES/30_00.QFS', 'FEDATA/ART/SHOWCASE/SHSCIG.QFS',
                      *(f'FEDATA/ART/SHOWCASE/SLSCIG{i:02}.QFS' for i in range(1, 13)))}
    return {name.lower(): root / name for name in paths.get(target, ())}


def explain_unused(p):
    names = {part.casefold() for part in p.parts}
    if p.suffix.lower() in ('.pdn', '.tga', '.z3d', '.bat'):
        return 'editing source or variant switch; runtime texture resides in CAR.VIV'
    if 'walm' in names:
        return 'WALM is absent from the original catalog'
    if 'faildash.qfs' in names:
        return 'alternative dashboard; the installed dash.qfs is inside CAR.VIV'
    if 'extra' in names or p.name.upper() == 'CAR2.VIV':
        return 'alternate livery/model for an ID with a default source'
    if 'legacy' in names:
        return 'Legacy variant; HQ pack default is selected'
    if 'race' in names or 'clk-gtr' in names:
        return 'CLK-GTR Race variant or duplicate tree; canonical Standard is selected'
    if {'traffic', 'pursuit', '0001'} <= names and p.name.upper() == 'CAR.VIV':
        return 'duplicate of HQ Police Pack default traffic/pursuit/0001'
    return 'unrecognized gameplay path; no authoritative target mapping'


def stage(source, destination):
    directories = {unicodedata.normalize('NFC', p.name): p for p in source.iterdir()
                   if p.is_dir() and not p.is_symlink()}
    existing = list(destination.iterdir()) if destination.exists() else []
    if destination.is_symlink() or existing:
        raise ValueError(f'{destination}: stage into an empty directory')
    missing = PACKS.keys() - directories.keys()
    if missing:
        raise ValueError('missing collection packages: ' + ', '.join(sorted(missing)))
    destination.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix='addon-stage-', dir=destination.parent) as temp:
        staging = Path(temp) / 'addons'
        staging.mkdir()
        chosen = set()
        for package, targets in PACKS.items():
            original = directories[package]
            for target, archive in targets.items():
                archive = original / archive
                assets = {'CAR.VIV': archive, **{
                    'overlay/' + name: file for name, file in menu_assets(original, target).items()}}
                folder = staging / target.replace('/', '-')
                folder.mkdir()
                for name, path in assets.items():
                    if not path.is_file() or path.is_symlink() or original not in path.resolve().parents:
                        raise ValueError(f'{path}: required local asset is absent or outside the package')
                    output = folder / name
                    output.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copyfile(path, output)
                    chosen.add(path)
                (folder / 'addon.json').write_text(json.dumps(
                    {'schema': 1, 'type': 'replace-car', 'target': target}, ensure_ascii=False) + '\n')
                print(f'{target} <- {archive.relative_to(source)}')
        for file in sorted(source.rglob('*')):
            if file.is_file() and file not in chosen and not file.name.startswith('.'):
                if file.suffix.lower() in ('.pdn', '.tga', '.z3d'):
                    continue
                print(f'Not staged: {file.relative_to(source)}: {explain_unused(file.relative_to(source))}')
        staging.rename(destination)
    print(f'Prepared {sum(map(len, PACKS.values()))} vehicle replacements in {destination}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, help='local Update_models directory')
    parser.add_argument("--destination", type=Path, default=Path('inputs/addons'))
    args = parser.parse_args()
    try:
        stage(args.source.resolve(), args.destination.absolute())
    except (OSError, ValueError) as error:
        parser.exit(1, f'Could not stage the collection: {error}\n')


if __name__ == '__main__':
    main()
