#!/usr/bin/env python3
"""Serve only the generated web build on loopback, with pthread isolation headers."""
import argparse
import hashlib
import json
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, build_id, preview=None, **kwargs):
        self.original_directory = kwargs['directory']
        self.original_build_id = build_id
        self.preview = preview
        self.build_id = build_id
        super().__init__(*args, **kwargs)

    def select_build(self):
        if self.preview and self.path.startswith('/modern-preview/'):
            self.directory, self.build_id = self.preview
            self.path = self.path[len('/modern-preview'):]
        else:
            self.directory, self.build_id = self.original_directory, self.original_build_id

    def do_GET(self):
        self.select_build()
        super().do_GET()

    def do_HEAD(self):
        self.select_build()
        super().do_HEAD()

    def end_headers(self):
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Cross-Origin-Resource-Policy", "same-origin")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Pragma", "no-cache")
        self.send_header("Expires", "0")
        self.send_header("X-NFS-Build-ID", self.build_id)
        super().end_headers()


def verify_build(root):
    info = json.loads((root / 'build-info.json').read_text())
    for name in ('nfs3hp.html', 'nfs3hp.js', 'nfs3hp.wasm', 'nfs3hp.data'):
        expected = info['artifacts'][name]
        file = root / name
        with file.open('rb') as stream:
            digest = hashlib.file_digest(stream, 'sha256').hexdigest()
        if file.stat().st_size != expected['size'] or digest != expected['sha256']:
            raise ValueError(f'Build artifact mismatch: {file}; rebuild before serving')
    return info


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, choices=[8001], default=8001)
    parser.add_argument("--directory", type=Path, default=Path(__file__).resolve().parents[1] / "build/web-perf")
    parser.add_argument("--preview-directory", type=Path,
                        help="Expose an explicit Modern diagnostic preview at /modern-preview/; keep the original at /")
    args = parser.parse_args()
    root = args.directory.resolve()
    if not (root / "nfs3hp.html").is_file():
        parser.error(f"Build nfs3hp.html first: {root}")
    if not (root / "build-info.json").is_file():
        parser.error("Build metadata missing; run scripts/build-web.sh before serving")
    info = verify_build(root)
    if info.get('diagnosticPreview'):
        parser.error('Keep incomplete Modern previews separate: use --preview-directory with an original root build')
    preview = None
    if args.preview_directory:
        preview_root = args.preview_directory.resolve()
        preview_info = verify_build(preview_root)
        if (info['configuration'].get('variant', 'original') != 'original' or
            preview_info['configuration']['variant'] != 'modern' or not preview_info.get('diagnosticPreview')):
            parser.error('Preview routing requires an original root and explicitly marked Modern diagnostic build')
        preview = (str(preview_root), preview_info['id'])
        print(f"Modern diagnostic preview {preview_info['id']} at /modern-preview/", flush=True)
    print(f"Serving build {info['id']} from {root}", flush=True)
    with ThreadingHTTPServer(("127.0.0.1", args.port), partial(Handler, directory=str(root), build_id=info["id"], preview=preview)) as server:
        print(f"Open http://127.0.0.1:{server.server_port}/nfs3hp.html", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
