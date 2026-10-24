#!/usr/bin/env python3
"""Record exact generated artifacts after a successful build."""
import argparse
import hashlib
import json
import re
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    root = args.directory.resolve()
    build_id = (root / "web-build-id.txt").read_text().strip()
    artifacts = {}
    for name in ("nfs3hp.html", "nfs3hp.js", "nfs3hp.wasm", "nfs3hp.data"):
        file = root / name
        with file.open("rb") as stream:
            digest = hashlib.file_digest(stream, "sha256").hexdigest()
        if not file.stat().st_size:
            raise ValueError(f"Empty build artifact: {file}")
        artifacts[name] = {"size": file.stat().st_size, "sha256": digest}
    if build_id not in (root / "nfs3hp.html").read_text():
        raise ValueError("Generated HTML build ID mismatch")
    cache = {}
    for line in (root / 'CMakeCache.txt').read_text().splitlines():
        if line.startswith('//') or ':' not in line or '=' not in line:
            continue
        key, value = line.split('=', 1)
        cache[key.split(':', 1)[0]] = value
    commands = json.loads((root / 'compile_commands.json').read_text()) if (root / 'compile_commands.json').exists() else []
    representative = [entry for entry in commands if entry['file'].endswith(('/nfs3hp_main.cpp', '/nfs3hp.10.cpp'))]
    link_flags = re.search(r'^  LINK_FLAGS = (.+)$', (root / 'build.ninja').read_text(), re.M)
    info = {"id": build_id, "artifacts": artifacts, "configuration": {
        "buildType": cache.get('CMAKE_BUILD_TYPE'), "profile": cache.get('NFS_WEB_FLAVOR'),
        "mmx": cache.get('WITH_MMX'), "pedanticFpu": cache.get('WITH_PEDANTIC_FPU'),
        "performance": cache.get('NFS_WEB_PERFORMANCE'),
        "compileCommands": representative, "linkFlags": link_flags.group(1) if link_flags else None}}
    temporary = root / "build-info.json.tmp"
    temporary.write_text(json.dumps(info, indent=2) + "\n")
    temporary.replace(root / "build-info.json")
    print(f"Build {build_id}: generated artifact hashes recorded in {root / 'build-info.json'}")


if __name__ == "__main__":
    main()
