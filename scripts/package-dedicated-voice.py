#!/usr/bin/env python3
"""Package the three builds with locally prepared game resources."""

import argparse
from hashlib import file_digest
import json
from pathlib import Path
import re
import shutil
import subprocess

from production_settings import DEFAULT_FILE, settings


ROOT = Path(__file__).resolve().parents[1]
VOICE = ROOT / 'experiments/netipx1/voice'
RUNTIMES = {
    'macos-arm64': {
        'node': '27db838bb204ef7c21df2931f5656e4c8fb32e6e947f363a402b49714d32b5b1',
        'livekit-server': '0312fdc14765754d900ab103eebcdf06c28499c6244870a4e3c9234074e0a401',
    },
    'linux-x64': {
        'node': 'bc17c508ffeed0ec622934f9b7fa72f8e78da65350e63c3eceb56fa688aa5e12',
        'livekit-server': '85a58024d9b36542712514e0e926c0adb74f6182bcb19a664b9d9eb98ad01b52',
    },
}


def digest(file):
    with file.open('rb') as stream:
        return file_digest(stream, 'sha256').hexdigest()


def read(file):
    return json.loads(file.read_text())


def write(file, value):
    file.write_text(json.dumps(value, indent=2) + '\n')


def check_room_files(root, contract):
    required = [*contract['sources'], *contract['runtime']]
    for name in required:
        if not (root / name).is_file():
            raise ValueError(f'Missing room package file: {name}')
    for row in read(root / 'assets/game/asset-manifest.json'):
        name = 'assets/game/' + row['path']
        if not (root / name).is_file():
            raise ValueError(f'Missing room asset: {name}')


def copy_artifacts(source, destination, revision):
    info = read(source / 'build-info.json')
    destination.mkdir(parents=True)
    for name, record in info['artifacts'].items():
        file = source / name
        if file.stat().st_size != record['size'] or digest(file) != record['sha256']:
            raise ValueError(f'Build manifest mismatch at {file}')
        shutil.copy2(file, destination / name)
    info['revision'] = revision
    write(destination / 'build-info.json', info)
    shutil.copy2(source / 'web-build-id.txt', destination)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('target', choices=RUNTIMES)
    parser.add_argument('destination', type=Path)
    parser.add_argument('--resources', type=Path, required=True,
                        help='Consolidated base assets containing game/ and hometown/')
    parser.add_argument('--runtime', type=Path, required=True,
                        help='Local folder containing bin/ and licenses/ for this target')
    parser.add_argument('--preview', action='store_true')
    parser.add_argument('--settings', type=Path, help='Validated settings snapshot from build.sh')
    parser.add_argument('--preview-main-port', type=int,
                        help='Alternative isolated principal HTTP port for the preview package')
    parser.add_argument('--build-tag', metavar='disc-YYYYMMDDHHMMSS-PID',
                        help='Package the fresh outputs of build.sh')
    args = parser.parse_args()
    if args.preview_main_port is not None and (not args.preview or args.settings):
        parser.error('--preview-main-port requires a preview without a settings snapshot')
    profile = ('preview' if args.build_tag else 'archivePreview') if args.preview else 'production'
    try:
        configuration = (read(args.settings) if args.settings else
                         settings(DEFAULT_FILE, profile, True, args.preview_main_port))
    except (ValueError, OSError) as error:
        parser.error(str(error))
    modified = bool(subprocess.check_output(['git', 'status', '--porcelain'], cwd=ROOT))
    if args.build_tag and not re.fullmatch(r'disc-[0-9]{14}-[0-9]+', args.build_tag):
        parser.error('Invalid disc build tag')
    if not args.build_tag and modified:
        parser.error('Package from a clean, committed checkout')
    revision = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
    version = args.build_tag or f'voice-{revision[:12]}'
    build = ROOT / 'build'
    if (build / f'{version}.revision').read_text().strip() != revision:
        parser.error('Builds were not produced from this revision')
    for name, expected in RUNTIMES[args.target].items():
        if digest(args.runtime / 'bin' / name) != expected:
            parser.error(f'Unexpected {name} digest for {args.target}')

    contract = read(VOICE / 'room-package-files.json')
    destination = args.destination
    destination.mkdir()
    copy_artifacts(build / f'main-{version}', destination / 'main', revision)
    file = destination / 'main/build-info.json'
    manifest = read(file)
    if manifest.get('unified') is not True:
        raise ValueError('The package requires the unified browser build')
    addon_file = args.resources / 'game/vehicle-addons.json'
    if addon_file.is_file():
        manifest['vehicleDataSha256'] = read(addon_file)['sha256']
    tracks = args.resources / 'tracks/catalogue.json'
    if tracks.is_file():
        manifest['trackCatalogue'] = {'sha256': digest(tracks), 'size': tracks.stat().st_size}
    write(file, manifest)
    host = destination / 'build/ipx17b-host-release'
    host.mkdir(parents=True)
    for name in ('simhts_probe.js', 'simhts_probe.wasm'):
        shutil.copy2(build / f'ipx17b-host-{version}' / name, host / name)
    for name in contract['sources']:
        target = destination / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / name, target)
    for name in ('service', 'service.cjs', 'check.cjs', 'probe-lobby.cjs'):
        shutil.copy2(VOICE / name, destination / name)
    shutil.copy2(ROOT / 'docs/dedicated-ipx-livekit.md', destination / 'README.md')
    for name in ('node', 'livekit-server'):
        (destination / 'bin').mkdir(exist_ok=True)
        shutil.copy2(args.runtime / 'bin' / name, destination / 'bin' / name)
    for name in ('node.txt', 'livekit-server.txt', 'livekit-client.txt'):
        (destination / 'licenses').mkdir(exist_ok=True)
        shutil.copy2(args.runtime / 'licenses' / name, destination / 'licenses' / name)
    for name in ('game', 'hometown'):
        shutil.copytree(args.resources / name, destination / 'assets' / name)
    if (args.resources / 'track-stock').is_dir():
        shutil.copytree(args.resources / 'track-stock', destination / 'assets/track-stock')
    if (args.resources / 'tracks').is_dir():
        shutil.copytree(args.resources / 'tracks', destination / 'assets/tracks')
    if args.settings and configuration['diagnostics'] != manifest['diagnostics']:
        raise ValueError('Package diagnostics differ from the compiled browser')
    configuration['diagnostics'] = manifest['diagnostics']
    write(destination / 'settings.json', configuration)
    subprocess.run([str(destination / 'bin/node'), str(ROOT / 'scripts/prepare-startup-assets.cjs'),
                    str(destination / 'main')], check=True)
    check_room_files(destination, contract)
    write(destination / 'release.json', {
        'target': args.target, 'revision': revision, 'sourceModified': modified,
        'files': {p.relative_to(destination).as_posix(): digest(p)
                  for p in sorted(destination.rglob('*')) if p.is_file()},
    })
    print(destination)


if __name__ == '__main__':
    main()
