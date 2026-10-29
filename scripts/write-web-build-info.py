#!/usr/bin/env python3
"""Record exact generated artifacts after a successful build."""
import argparse
import hashlib
import json
import re
from pathlib import Path
from modern_inputs import LAYOUT, fingerprint, verify_generation


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--allow-incomplete-modern-preview", action="store_true",
                        help="Legacy option; Modern limitations are always recorded")
    args = parser.parse_args()
    root = args.directory.resolve()
    build_id = (root / "web-build-id.txt").read_text().strip()
    cache = {}
    for line in (root / 'CMakeCache.txt').read_text().splitlines():
        if line.startswith('//') or ':' not in line or '=' not in line:
            continue
        key, value = line.split('=', 1)
        cache[key.split(':', 1)[0]] = value
    variant = cache.get('NFS3_VARIANT')
    if variant != 'modern':
        parser.error('Only Modern is an active build target')
    preview = None
    if args.allow_incomplete_modern_preview and variant != 'modern':
        parser.error('Incomplete previews are only available for Modern')
    if variant == 'modern':
        generated = Path(cache['NFS3_MODERN_DISASSEMBLY_DIR'])
        generation = verify_generation(generated)
        data = Path(cache['NFS3_WEB_DATA_DIR'])
        for name, relative in {'eacsnd.dll': 'eacsnd.dll',
                              'voodoo2a.dll': 'drivers/webglide2/voodoo2a.dll',
                              'softtria.dll': 'drivers/softtri/softtria.dll'}.items():
            if fingerprint(data / relative) != LAYOUT['binaries'][name]:
                raise ValueError('Staged DLL does not match translated input: ' + relative)
        if generation['status'] == 'incomplete' or generation['unsupportedInstructions']:
            preview = {'generationStatus': generation['status'],
                       'unsupportedInstructions': generation['unsupportedInstructions'],
                       'unsupportedInstructionSites': len({address for name in generation['files'] if name.endswith('.cpp')
                           for address in re.findall(r'x86::unsupportedInstruction\((0x[0-9a-f]+),', (generated / name).read_text())}),
                       'playSoundA': 'Async PCM WAVE in resident resource memory supported; file/resource-ID/alias/sync/loop forms unsupported. Audible validation required.',
                       'purpose': 'Active Modern build; unresolved paths remain fatal. New builds require manual race and audible validation.'}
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
    commands = json.loads((root / 'compile_commands.json').read_text()) if (root / 'compile_commands.json').exists() else []
    representative = [entry for entry in commands if entry['file'].endswith(('/nfs3hp_main.cpp', '/nfs3hp.10.cpp'))]
    link_flags = re.search(r'^  LINK_FLAGS = (.+)$', (root / 'build.ninja').read_text(), re.M)
    info = {"id": build_id, "artifacts": artifacts, "configuration": {
        "buildType": cache.get('CMAKE_BUILD_TYPE'), "profile": cache.get('NFS_WEB_FLAVOR'),
        "variant": variant,
        "mmx": cache.get('WITH_MMX'), "pedanticFpu": cache.get('WITH_PEDANTIC_FPU'),
        "performance": cache.get('NFS_WEB_PERFORMANCE'),
        "visibilityTrace": cache.get('NFS_WEB_VISIBILITY_TRACE'),
        "textureTrace": cache.get('NFS_WEB_TEXTURE_TRACE'),
        "stackTrace": cache.get('NFS_WEB_STACK_TRACE'),
        "compileCommands": representative, "linkFlags": link_flags.group(1) if link_flags else None}}
    if preview:
        info['limitations'] = preview
    info['manualValidationReference'] = {'build': 'nfs3-modern-stack-fixed-20261025T132916Z',
        'browser': 'Safari 26.2', 'observer': 'user', 'scope': 'One manually completed race; configuration unspecified. Does not validate this rebuilt artifact or every audio path.'}
    temporary = root / "build-info.json.tmp"
    temporary.write_text(json.dumps(info, indent=2) + "\n")
    temporary.replace(root / "build-info.json")
    print(f"Build {build_id}: generated artifact hashes recorded in {root / 'build-info.json'}")


if __name__ == "__main__":
    main()
