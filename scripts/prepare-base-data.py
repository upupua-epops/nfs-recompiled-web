#!/usr/bin/env python3
"""Copy original CD assets into a new ignored staging directory, without installers."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import tempfile


# Ordered entries reconstructed from the original SETUP/ENGLISH/SETUP.INS
# path literals and the translated parser sub_4a6e10 (128-byte path slots).
# The first browser baseline uses English, with both data roots pointing here.
INSTALL_LINES = [
    "english", "local", ".\\gamedata\\", ".\\gamedata\\tracks\\",
    ".\\gamedata\\tracks\\tutor\\", ".\\gamedata\\carmodel\\",
    ".\\gamedata\\render\\pc\\", ".\\gamedata\\dashhud\\",
    ".\\gamedata\\audio\\pc\\", ".\\gamedata\\audio\\sfx\\",
    ".\\gamedata\\audio\\speech\\english\\",
    ".\\gamedata\\audio\\speech\\german\\",
    ".\\gamedata\\audio\\speech\\french\\",
    ".\\gamedata\\audio\\speech\\spanish\\",
    ".\\gamedata\\audio\\speech\\italian\\",
    # SETUP.INS writes two text roots (offsets 41098 and 41129). The game
    # loads TEXT.ENG from slot 17; omitting the second root shifts save/config,
    # movies and every subsequent slot. Keep both even with one shared root.
    ".\\fedata\\art\\", ".\\fedata\\text\\", ".\\fedata\\text\\", ".\\fedata\\save\\",
    ".\\fedata\\stats\\", ".\\fedata\\config\\", ".\\fedata\\audio\\",
    ".\\fedata\\art\\slides\\", ".\\fedata\\art\\track\\",
    ".\\fedata\\art\\showcase\\", ".\\fedata\\movies\\",
    ".\\fedata\\stats\\prh\\",
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Extracted, unpatched original CD directory")
    parser.add_argument("--output", type=Path, default=Path("local/web-data"))
    args = parser.parse_args()
    project = Path(__file__).resolve().parents[1]
    source, output = args.source.resolve(), args.output.resolve()
    if not output.is_relative_to(project / "local"):
        parser.error("Output must be inside this project's ignored local/ directory")
    if output.exists():
        parser.error(f"Refusing to overwrite existing destination: {output}")
    required = ["FEDATA/MENUS/MAIN.MNU", "FEDATA/TEXT/TEXT.ENG",
                "GAMEDATA/CARMODEL/DIAB/CAR.VIV", "GAMEDATA/TRACKS/TRK000",
                "GAMEDATA/AUDIO/SPEECH/ENGLISH", "NFS3.EXE"]
    for name in required:
        if not (source / name).exists():
            parser.error(f"Original CD resource missing: {name}")
    if (source / "nfs3.ini").exists():
        parser.error("Source appears to contain Modern Patch; use the unpatched CD extraction")
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = Path(tempfile.mkdtemp(prefix="web-data-staging-", dir=output.parent))
    manifest = []
    try:
        for original_root in (source / "FEDATA", source / "GAMEDATA", source / "NFS3.EXE"):
            originals = sorted(original_root.rglob("*")) if original_root.is_dir() else [original_root]
            for original in originals:
                if original.is_symlink():
                    raise ValueError(f"Unexpected symlink: {original}")
                relative = original.relative_to(source).as_posix().lower()
                target = temporary / relative
                if original.is_dir():
                    target.mkdir(parents=True, exist_ok=True)
                else:
                    target.parent.mkdir(parents=True, exist_ok=True)
                    with original.open("rb") as src, target.open("xb") as dst:
                        shutil.copyfileobj(src, dst)
                    with target.open("rb") as stream:
                        digest = hashlib.file_digest(stream, "sha256").hexdigest()
                    manifest.append({"path": relative, "size": target.stat().st_size, "sha256": digest})
        # The original translated CD check queries D:NFS3.EXE. This unmodified
        # PE is packaged as data only; game logic comes from generated C++.
        for name in ("fedata/save", "fedata/speeds", "fedata/stats/prh"):
            (temporary / name).mkdir(parents=True, exist_ok=True)
        with (temporary / "install.win").open("x", newline="") as stream:
            stream.write("\r\n".join(INSTALL_LINES) + "\r\n")
        with (temporary / "asset-manifest.json").open("x") as stream:
            json.dump(manifest, stream, indent=2)
            stream.write("\n")
        temporary.rename(output)
    except BaseException:
        shutil.rmtree(temporary)
        raise
    print(f"Prepared {len(manifest)} original assets ({sum(p['size'] for p in manifest):,} bytes) in {output}")
    print("install.win is reconstructed; browser startup and race validation are still pending.")


if __name__ == "__main__":
    main()
