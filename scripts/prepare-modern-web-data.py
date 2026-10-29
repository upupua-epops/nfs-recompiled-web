#!/usr/bin/env python3
"""Build a NEW local Modern Patch resource layer; preserve both source trees."""
import argparse
import json
from pathlib import Path
import shutil
import tempfile

from modern_inputs import fingerprint, require_ignored_destination, verify_inputs
from fog_menu_resources import adapt_tree


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--original-directory', required=True, type=Path)
    parser.add_argument('--patch-directory', required=True, type=Path)
    parser.add_argument('--dll-directory', type=Path, default=Path(__file__).resolve().parents[1] / 'nfs3hp')
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    original, patch = args.original_directory.resolve(), args.patch_directory.resolve()
    output = require_ignored_destination(args.output)
    paths = verify_inputs(patch, args.dll_directory.resolve())
    if (original / 'modern-layer.json').exists():
        parser.error('The base must be the original variant, not an existing Modern Patch layer')
    base_assets = json.loads((original / 'asset-manifest.json').read_text())
    for row in base_assets:
        if fingerprint(original / row['path']) != {k: row[k] for k in ('size', 'sha256')}:
            parser.error(f'Original staging hash mismatch: {row["path"]}')
    if len((original / 'install.win').read_text().splitlines()) != 27:
        parser.error('The base install.win must retain the 27 verified original slots')
    output.parent.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix='modern-data-', dir=output.parent))
    changes = []
    # Copy first; replacement is allowed only in this newly created derivative.
    for source in sorted(original.rglob('*')):
        if source.is_symlink():
            raise ValueError(f'Unexpected source symlink: {source}')
        target = work / source.relative_to(original)
        if source.is_dir():
            target.mkdir(parents=True, exist_ok=True)
        elif source.name != 'asset-manifest.json':
            target.parent.mkdir(parents=True, exist_ok=True)
            with source.open('rb') as src, target.open('xb') as dst:
                shutil.copyfileobj(src, dst)
    seen = set()
    for source in sorted(patch.rglob('*')):
        if not source.is_file():
            continue
        relative = source.relative_to(patch).as_posix().lower()
        if source.is_symlink() or relative in seen:
            raise ValueError(f'Unsafe or ambiguous patch path: {source}')
        seen.add(relative)
        if relative.split('/')[0] not in ('fedata', 'gamedata') and relative != 'nfs3.exe':
            continue
        target = work / relative
        previous = fingerprint(target) if target.exists() else None
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        changes.append({'path': relative, 'base': previous, 'patch': fingerprint(source)})

    # Keep the original Glide 2 THRASH driver. Patch Glide 3 and Windows wrappers
    # are deliberately absent. No generated INI is written into either input.
    ini = (patch / 'nfs3.ini').read_text()
    ini = ini.replace('ThrashDriver=nglide', 'ThrashDriver=webglide2')
    ini = ini.replace('ScreenshoterEnabled=1', 'ScreenshoterEnabled=0')
    (work / 'nfs3.ini').write_text(ini.rstrip() + '\n')
    driver = work / 'drivers/webglide2'
    driver.mkdir(parents=True)
    (driver / 'thrash.ini').write_text('[THRASH]\nFile=voodoo2a.dll\nType=voodoo\nFogSupport=1\n')
    for name, target in [('eacsnd.dll', work / 'eacsnd.dll'),
                         ('voodoo2a.dll', driver / 'voodoo2a.dll'),
                         ('softtria.dll', work / 'drivers/softtri/softtria.dll')]:
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(paths[name], target)
    adapt_tree(work)
    assets = [{'path': p.relative_to(work).as_posix(), **fingerprint(p)}
              for p in sorted(work.rglob('*')) if p.is_file()]
    (work / 'asset-manifest.json').write_text(json.dumps(assets, indent=2) + '\n')
    layer = {'variant': 'modern', 'patchVersion': '1.6.1',
             'originalManifest': fingerprint(original / 'asset-manifest.json'),
             'originalFiles': len(base_assets), 'replacements': changes,
             'patchInputs': {p.relative_to(patch).as_posix(): fingerprint(p)
                             for p in sorted(patch.rglob('*')) if p.is_file()},
             'translationInputs': {name: fingerprint(p) for name, p in paths.items()},
             'configuration': {'driver': 'webglide2', 'glideVersion': 2, 'screenshoterEnabled': False},
             'note': 'Experimental derived layer; no browser or race validation implied.'}
    (work / 'modern-layer.json').write_text(json.dumps(layer, indent=2) + '\n')
    work.rename(output)
    print(f'Prepared modern layer in {output}: {len(changes)} patch files, {len(assets)} total files')


if __name__ == '__main__':
    main()
