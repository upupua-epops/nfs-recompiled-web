#!/usr/bin/env python3
"""Prepare the web and dedicated HOST inputs from the two user archives."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys

from modern_inputs import PROJECT, fingerprint, verify_generation, verify_inputs
from car_addons import apply_addons
from addon_rewards import MANIFEST as REWARDS_MANIFEST, compile_manifest
from garage_resources import prepare_garage
from web_controls_resources import prepare_web_controls
from track_addons import apply_track_addons
from custom_tracks import import_tracks
from custom_event_resources import prepare_custom_event
from new_car_catalogue_profile import patch_code as patch_car_catalogue, patch_results


DISC = 'NFS3.iso'
PATCH = 'nfs3_modern_patch_v1.6.1.7z'
PATCH_SHA256 = 'c023058bde17d1430d874c29dae71b61cf998a66e8a1b6994dae401205b444b3'
# Relative names, lengths and hashes emitted by prepare-base-data.py for the
# verified European PC rerelease. Independent of ISO padding and timestamps.
DISC_CONTENT = 'c225e3b8fe98b0ac74c1bfbf2028c27c6f2d69556d731eea5cc1ecf4e449c776'
KNOWN_DIAGNOSTICS = {'les', 'fnsave', 'frstor', 'int'}


def script(name, *args, check=True):
    return subprocess.run([sys.executable, '-B', PROJECT / name, *args], check=check)


def unpack(extractor, archive, destination):
    destination.mkdir()
    subprocess.run([extractor, 'x', '-y', '-bsp0', f'-o{destination}', archive], check=True)
    if any(path.is_symlink() for path in destination.rglob('*')):
        raise ValueError(f'{archive} contains an unexpected symbolic link')


def extract_inputs(inputs, work, extractor):
    iso, patch_archive = inputs / DISC, inputs / PATCH
    for path in (iso, patch_archive):
        if not path.is_file():
            raise ValueError(f'Missing {path}. Place the original PC disc ISO and the official Modern Patch 1.6.1 .7z in {inputs}.')
    with iso.open('rb') as stream:
        stream.seek(16 * 2048)
        if stream.read(7) != b'\x01CD001\x01':
            raise ValueError(f'{iso} must be a 2048-byte-sector ISO 9660 data image from the original PC disc.')
    if fingerprint(patch_archive)['sha256'] != PATCH_SHA256:
        raise ValueError(f'{patch_archive} differs from the official Modern Patch 1.6.1 archive. See README.md for the exact download.')
    disc, patch, dlls = (work / name for name in ('disc', 'patch', 'original-dlls'))
    unpack(extractor, iso, disc)
    unpack(extractor, patch_archive, patch)
    dlls.mkdir()
    for name in ('eacsnd.dll', 'softtria.dll', 'voodoo2a.dll'):
        shutil.copyfile(disc / name.upper(), dlls / name)
    verify_inputs(patch, dlls)
    return disc, patch, dlls


def prepare(inputs, work, extractor, lod_mode="auto"):
    disc, patch, dlls = extract_inputs(inputs, work, extractor)
    base, modern, original, driver, preview, game, headless, assets = (work / name for name in
        ('original-data', 'modern-data', 'original-translation', 'driver', 'glide3-translation',
         'game-translation', 'headless-translation', 'assets'))
    script('scripts/prepare-base-data.py', disc, '--output', base)
    if fingerprint(base / 'asset-manifest.json')['sha256'] != DISC_CONTENT:
        raise ValueError(f'{inputs / DISC} differs from the verified European Windows rerelease. See README.md for the supported disc.')
    script('scripts/prepare-modern-web-data.py', '--original-directory', base,
           '--patch-directory', patch, '--dll-directory', dlls, '--output', modern)
    generated = script('disassemble_nfs3hp_modern.py', '--patch-directory', patch,
                       '--dll-directory', dlls, '--output', original, check=False)
    if generated.returncode not in (0, 2):
        generated.check_returncode()
    info = verify_generation(original)
    if generated.returncode == 2 and (info['status'] != 'incomplete' or
            set(info['unsupportedInstructions']) != KNOWN_DIAGNOSTICS or
            set(info['diagnostics']) != {f'Unhandled instruction: {name}' for name in KNOWN_DIAGNOSTICS}):
        raise ValueError('Unexpected diagnostics in the Modern translation. See original-translation/generation.log.')
    nglide = patch / 'drivers/nglide'
    script('scripts/generate-modern-glide3.py', '--dll', nglide / 'voodoo2a.dll',
           '--harness-control-generation', original, '--output', driver)
    script('scripts/prepare-glide3-game-preview.py', '--game-generation', original,
           '--driver-generation', driver, '--data', modern, '--driver-resources', nglide,
           '--output', preview, '--output-data', assets / 'game')
    script('scripts/prepare-graphics-defaults-profile.py', '--source', preview, '--output', game)
    data = assets / 'game'
    stock = assets / 'track-stock'
    track_simulation_files = apply_track_addons(inputs / 'addons', data, stock, catalogue_stock=True)
    import_tracks(inputs / 'tracks', assets / 'tracks', data, stock)
    additions = apply_addons(inputs / 'addons', data, track_simulation_files, reference_disc=disc,
                           lod_cache=inputs / "lod-private", lod_mode=lod_mode)
    (data / REWARDS_MANIFEST).write_bytes(compile_manifest(additions))
    prepare_garage(data, additions)
    prepare_custom_event(data)
    prepare_web_controls(data, PROJECT / 'web/race-audio-shortcuts.json')
    patch_results(game, data / 'nfs3.exe')
    headless_source = original
    if (data / 'car-catalogue.tsv').is_file():
        headless_source = work / 'headless-catalogue-source'
        shutil.copytree(original, headless_source)
        patch_car_catalogue(game, data / 'nfs3.exe', loading_slides=True)
        patch_car_catalogue(headless_source, data / 'nfs3.exe')
    script('scripts/prepare-headless-probe.py', '--generation', headless_source, '--output', headless)
    manifest = [{'path': p.relative_to(data).as_posix(), **fingerprint(p)}
                for p in sorted(data.rglob('*')) if p.is_file() and p != data / 'asset-manifest.json']
    (data / 'asset-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    hometown = assets / 'hometown'
    hometown.mkdir()
    for name in ('SIMHTS.DAT', 'TR00.CCM', 'TR00.COL', 'TR00.FRD', 'TR000.QFS'):
        shutil.copyfile(disc / 'GAMEDATA/TRACKS/TRK000' / name, hometown / name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--inputs', required=True, type=Path)
    parser.add_argument('--work', required=True, type=Path)
    parser.add_argument('--extractor', required=True)
    parser.add_argument('--lod', choices=('auto', 'on', 'off'), default='auto')
    args = parser.parse_args()
    try:
        prepare(args.inputs.resolve(), args.work.resolve(), args.extractor, args.lod)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'Could not prepare the disc build: {error}\nSee the inputs section of README.md.\n')


if __name__ == '__main__':
    main()
