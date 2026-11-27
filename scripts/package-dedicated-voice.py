#!/usr/bin/env python3
"""Package the three builds from a committed checkout with local licensed inputs."""

import argparse
from hashlib import file_digest
import json
from pathlib import Path
import shutil
import subprocess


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
SOURCES = (
    'experiments/net1/relay.cjs',
    'experiments/net4d1b/resources.cjs',
    'experiments/netipx1/relay.cjs',
    'experiments/netipx1/server-1b/col_validation.cjs',
    'experiments/netipx1/server-1b/ipx17c_clock_trace.cjs',
    'experiments/netipx1/server-1b/simhts_probe.cjs',
    'experiments/netipx1/voice/native-voice-bridge.cjs',
    'experiments/netipx1/voice/voice-proximity.cjs',
    'experiments/netipx1/voice/voice-routing.cjs',
    'experiments/netipx1/voice/voice.cjs',
    'tests/netipx17a_room_frames.cjs',
    'tests/netipx17d_host_service.cjs',
    'tests/netipx17d_named_rooms.cjs',
    'tests/netipx7_loopback.cjs',
    'tests/netipx8d_preview.cjs',
)


def digest(file):
    with file.open('rb') as stream:
        return file_digest(stream, 'sha256').hexdigest()


def read(file):
    return json.loads(file.read_text())


def write(file, value):
    file.write_text(json.dumps(value, indent=2) + '\n')


def copy_artifacts(source, destination, revision, shared_data=None):
    info = read(source / 'build-info.json')
    destination.mkdir(parents=True)
    for name, record in info['artifacts'].items():
        file = source / name
        if file.stat().st_size != record['size'] or digest(file) != record['sha256']:
            raise ValueError(f'Build manifest mismatch at {file}')
        if name == 'nfs3hp.data' and shared_data and digest(shared_data) == record['sha256']:
            (destination / name).hardlink_to(shared_data)
        else:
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
    args = parser.parse_args()
    if subprocess.check_output(['git', 'status', '--porcelain'], cwd=ROOT):
        parser.error('Package from a clean, committed checkout')
    revision = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
    version = f'voice-{revision[:12]}'
    build = ROOT / 'build'
    if (build / f'{version}.revision').read_text().strip() != revision:
        parser.error('Builds were not produced from this revision')
    for name, expected in RUNTIMES[args.target].items():
        if digest(args.runtime / 'bin' / name) != expected:
            parser.error(f'Unexpected {name} digest for {args.target}')

    destination = args.destination
    destination.mkdir()
    copy_artifacts(build / f'main-{version}', destination / 'main', revision)
    copy_artifacts(build / f'ipx17b-client-{version}', destination / 'build/ipx17b-client-release',
                   revision, destination / 'main/nfs3hp.data')
    host = destination / 'build/ipx17b-host-release'
    host.mkdir()
    for name in ('simhts_probe.js', 'simhts_probe.wasm'):
        shutil.copy2(build / f'ipx17b-host-{version}' / name, host / name)
    for name in SOURCES:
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
    write(destination / 'settings.json', {
        'mainPort': 8014 if args.preview else 8001,
        'roomsPort': 8078 if args.preview else 8074,
        'livekitHttpPort': 7920, 'livekitUdpPort': 7922, 'voiceStartupMs': 12000,
    })
    write(destination / 'release.json', {
        'target': args.target, 'revision': revision,
        'files': {p.relative_to(destination).as_posix(): digest(p)
                  for p in sorted(destination.rglob('*')) if p.is_file()},
    })
    print(destination)


if __name__ == '__main__':
    main()
