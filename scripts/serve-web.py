#!/usr/bin/env python3
"""Serve only the generated web build on loopback, with pthread isolation headers."""
import argparse
import hashlib
import json
import os
import re
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit


from production_settings import DEFAULT_FILE, settings


GAME_FILES = ('nfs3hp.html', 'nfs3hp.js', 'nfs3hp.wasm', 'nfs3hp.data')
MAIN_FILES = (*GAME_FILES, 'nfs3hp.html.symbols', 'build-info.json')
MAIN_PREFIX = '/glide3-main/'


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, build_id, main_build=None, **kwargs):
        self.response_build_id = build_id
        self.main_build = main_build
        super().__init__(*args, **kwargs)

    def do_GET(self):
        if self.path.startswith('/modern-preview/'):
            self.send_response(308)
            self.send_header('Location', self.path[len('/modern-preview'):])
            self.end_headers()
            return
        super().do_GET()

    def send_head(self):
        if self.main_build:
            _, build_id = self.main_build
            request = urlsplit(self.path)
            if request.path == '/nfs3hp.html' and parse_qs(request.query).get('profile') != ['glide2']:
                self.response_build_id = build_id
                location = f'{MAIN_PREFIX}{build_id}/nfs3hp.html'
                if request.query:
                    location += '?' + request.query
                self.send_response(307)
                self.send_header('Location', location)
                self.end_headers()
                return None
            if request.path.startswith(MAIN_PREFIX):
                name = request.path.removeprefix(f'{MAIN_PREFIX}{build_id}/')
                if name not in MAIN_FILES:
                    self.send_error(404)
                    return None
                self.response_build_id = build_id
        return super().send_head()

    def translate_path(self, path):
        if self.main_build:
            root, build_id = self.main_build
            name = urlsplit(path).path.removeprefix(f'{MAIN_PREFIX}{build_id}/')
            if name in MAIN_FILES:
                return str(root / name)
        return super().translate_path(path)

    def end_headers(self):
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Cross-Origin-Resource-Policy", "same-origin")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Pragma", "no-cache")
        self.send_header("Expires", "0")
        self.send_header("X-NFS-Build-ID", self.response_build_id)
        super().end_headers()


def verify_build(root, files=GAME_FILES):
    info = json.loads((root / 'build-info.json').read_text())
    for name in files:
        expected = info['artifacts'][name]
        file = root / name
        with file.open('rb') as stream:
            digest = hashlib.file_digest(stream, 'sha256').hexdigest()
        if file.stat().st_size != expected['size'] or digest != expected['sha256']:
            raise ValueError(f'Build artifact mismatch: {file}; rebuild before serving')
    return info


def verify_main_build(root, legacy_root):
    if root.is_relative_to(legacy_root) or legacy_root.is_relative_to(root):
        raise ValueError('Main Glide3 and legacy Glide2 build directories must be separate')
    if any(not (root / name).is_file() or (root / name).is_symlink() for name in MAIN_FILES):
        raise ValueError('Main Glide3 build must contain its own manifest and artifacts')
    info = verify_build(root, MAIN_FILES[:-1])
    config = info['configuration']
    network = info.get('netIpx1', {})
    if (not re.fullmatch(r'nfs3-glide3-fullhd-ipx-main-[0-9]{8}T[0-9]{6}Z', info['id'])
            or config.get('variant') != 'modern' or config.get('persistentStorageEnabled') is not True
            or config.get('profile') != 'glide3-fullhd-ipx-main'
            or info.get('storage') != 'isolated-IDBFS-glide3' or info.get('storageRoot') != '/nfs3-glide3-user'
            or network.get('nativeProvider') != 'IPX' or network.get('defaultProvider') != 'IPX'
            or network.get('tcpInMenu') is not False
            or network.get('url') != 'ws://127.0.0.1:8016/netipx1/ipx2' or 'net1' in info):
        raise ValueError('Expected the persistent FullHD + IPX main build')
    return root, info['id']


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    default_port = settings(Path(os.environ.get('NFS_PORTS_FILE', DEFAULT_FILE)), 'production', False)['mainPort']
    parser.add_argument("--port", type=int, default=default_port)
    parser.add_argument("--directory", type=Path, default=Path(__file__).resolve().parents[1] / "build/web-modern-perf")
    parser.add_argument("--main-build", type=Path, help="Route nfs3hp.html to this verified FullHD + IPX build")
    parser.add_argument("--main-only", action="store_true",
                        help="Keep the asset directory available when its legacy game build has been retired")
    args = parser.parse_args()
    if not 1024 <= args.port <= 65535:
        parser.error("--port must be from 1024 to 65535")
    root = args.directory.resolve()
    if args.main_only and (not args.main_build or any((root / name).exists() for name in GAME_FILES)):
        parser.error("--main-only requires --main-build and an asset directory without legacy game files")
    if not args.main_only and not (root / "nfs3hp.html").is_file():
        parser.error(f"Build nfs3hp.html first: {root}")
    if not (root / "build-info.json").is_file():
        parser.error("Build metadata missing; run scripts/build-web.sh before serving")
    info = json.loads((root / "build-info.json").read_text()) if args.main_only else verify_build(root)
    if info['configuration'].get('variant') != 'modern':
        parser.error('Only Modern builds may be served; the base version remains in Git history')
    main_build = verify_main_build(args.main_build.resolve(), root) if args.main_build else None
    print(f"Serving {'retained assets' if args.main_only else 'build ' + info['id']} from {root}", flush=True)
    if main_build:
        print(f"Main entry selects {main_build[1]} from {main_build[0]}", flush=True)
    handler = partial(Handler, directory=str(root), build_id=info["id"], main_build=main_build)
    with ThreadingHTTPServer(("127.0.0.1", args.port), handler) as server:
        print(f"Open http://127.0.0.1:{server.server_port}/nfs3hp.html", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
