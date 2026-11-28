#!/usr/bin/env python3
"""Fetch and verify the public runtime packages bundled with a disc build."""
import argparse
from hashlib import file_digest
import json
from pathlib import Path
import shutil
import subprocess
import tarfile


NODE = '24.19.0'
LIVEKIT = '1.13.11'
BROWSER_SDK = '2.25.0'
NODE_ARCHIVES = {
    'macos-arm64': ('darwin-arm64', '3f1cf157479c1480352083105e13faf9d008ede98e7e157746b6df940d197b94'),
    'linux-x64': ('linux-x64', '14b342e71204f811bde6153be8e04b62aef63c236fef92b55f9c83154b409647'),
}
MAC_BOTTLE = 'ba586eebd42a04aa93caf13f2ec639226e7b7b80687ebe1a581d48a43714c339'
LINUX_RELEASE = '1e9ee90ca301e1842b2887fc77cb122759756a9c8aeb4334ee91de3325ec43fb'
SDK_ARCHIVE = '82b45694ef402f1ad02483e101b183e728d5b0d82cf3ff33bd1dc841a2c3798f'


def digest(path):
    with path.open('rb') as data:
        return file_digest(data, 'sha256').hexdigest()


def fetch(url, out, sha256, headers=()):
    if not out.exists():
        temporary = out.with_suffix('.part')
        subprocess.run(['curl', '--fail', '--location', '--silent', '--show-error', '--retry', '2',
                        '--connect-timeout', '20', '--max-time', '600',
                        *headers, '--output', temporary, url], check=True)
        if digest(temporary) != sha256:
            raise ValueError(f'Download checksum mismatch for {url}; see {temporary}')
        temporary.rename(out)
    if digest(out) != sha256:
        raise ValueError(f'Cached download checksum mismatch for {out}')
    return out


def extract(archive, member, destination, executable=False):
    with tarfile.open(archive) as package:
        item = package.getmember(member)
        if not item.isfile():
            raise ValueError(f'{member} is not a regular file in {archive}')
        with package.extractfile(item) as source, destination.open('xb') as output:
            shutil.copyfileobj(source, output)
    if executable:
        destination.chmod(0o755)


def prepare(target, download, runtime):
    download.mkdir(parents=True, exist_ok=True)
    (runtime / 'bin').mkdir(parents=True)
    (runtime / 'licenses').mkdir()
    node_arch, node_sha = NODE_ARCHIVES[target]
    node_name = f'node-v{NODE}-{node_arch}'
    node = fetch(f'https://nodejs.org/dist/v{NODE}/{node_name}.tar.xz',
                 download / f'{node_name}.tar.xz', node_sha)
    extract(node, f'{node_name}/bin/node', runtime / 'bin/node', executable=True)
    extract(node, f'{node_name}/LICENSE', runtime / 'licenses/node.txt')

    if target == 'macos-arm64':
        bottle = download / f'livekit-{LIVEKIT}-arm64-tahoe.tar.gz'
        headers = ()
        if not bottle.exists():
            token = subprocess.check_output(['curl', '-fsS', '--connect-timeout', '20', '--max-time', '30',
                'https://ghcr.io/token?service=ghcr.io&scope=repository:homebrew/core/livekit:pull'])
            headers = ('-H', 'Authorization: Bearer ' + json.loads(token)['token'])
        server = fetch(f'https://ghcr.io/v2/homebrew/core/livekit/blobs/sha256:{MAC_BOTTLE}',
                       bottle, MAC_BOTTLE, headers)
        binary, license = f'livekit/{LIVEKIT}/bin/livekit-server', f'livekit/{LIVEKIT}/LICENSE'
    else:
        name = f'livekit_{LIVEKIT}_linux_amd64.tar.gz'
        server = fetch(f'https://github.com/livekit/livekit/releases/download/v{LIVEKIT}/{name}',
                       download / name, LINUX_RELEASE)
        binary, license = 'livekit-server', 'LICENSE'
    extract(server, binary, runtime / 'bin/livekit-server', executable=True)
    extract(server, license, runtime / 'licenses/livekit-server.txt')

    name = f'livekit-client-{BROWSER_SDK}.tgz'
    sdk = fetch(f'https://registry.npmjs.org/livekit-client/-/{name}', download / name, SDK_ARCHIVE)
    extract(sdk, 'package/dist/livekit-client.umd.js', runtime / 'livekit-client.umd.js')
    extract(sdk, 'package/LICENSE', runtime / 'licenses/livekit-client.txt')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('target', choices=NODE_ARCHIVES)
    parser.add_argument('--downloads', type=Path, required=True)
    parser.add_argument('--runtime', type=Path, required=True)
    args = parser.parse_args()
    try:
        prepare(args.target, args.downloads, args.runtime)
    except (OSError, ValueError, subprocess.CalledProcessError, tarfile.TarError, KeyError) as error:
        # A CalledProcessError can contain the transient public registry token.
        detail = 'curl failed; see the URL-specific error above' if isinstance(error, subprocess.CalledProcessError) else error
        parser.exit(1, f'Could not prepare the public Node/LiveKit runtime: {detail}\nCheck the tool and network prerequisites in README.md.\n')


if __name__ == '__main__':
    main()
