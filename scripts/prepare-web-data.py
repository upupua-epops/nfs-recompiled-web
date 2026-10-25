#!/usr/bin/env python3
"""Prepare a NEW Modern layer from the original CD and an extracted patch tree."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, help='Unmodified extracted original CD')
    parser.add_argument('--patch-directory', required=True, type=Path)
    parser.add_argument('--output', type=Path, default=root/'local/web-data-modern')
    args = parser.parse_args()
    output = args.output.resolve()
    if not output.is_relative_to(root/'local') or output.exists():
        parser.error('Choose a NEW output inside local/; existing resources are never overwritten')
    (root/'local').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='modern-base-', dir=root/'local') as temporary:
        base = Path(temporary)/'base'
        subprocess.run([sys.executable, str(root/'scripts/prepare-base-data.py'),
                        str(args.source.resolve()), '--output', str(base)], check=True)
        subprocess.run([sys.executable, str(root/'scripts/prepare-modern-web-data.py'),
                        '--original-directory', str(base), '--patch-directory', str(args.patch_directory.resolve()),
                        '--output', str(output)], check=True)


if __name__ == '__main__':
    main()
