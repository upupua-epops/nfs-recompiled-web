#!/usr/bin/env python3
"""Derive the IPX-first Connect Players menu without changing game data."""

import argparse
import json
from pathlib import Path

from modern_inputs import fingerprint


MENU = 'fedata/menus/connect.mnu'
SEPARATOR = b'\r\n\r\n'


def adapt(source):
    sections = source.split(SEPARATOR)
    providers = {}
    for index, section in enumerate(sections):
        fields = section.split(b'\r\n')
        if fields[0] != b'[button]':
            continue
        for provider, position, next_menu in ((b'tcp', b'2', b'mainmult'), (b'ipx', b'3', b'ipx')):
            if b'codelink=' + provider in fields:
                if (provider in providers or b'buttontype=tab' not in fields or
                        b'ypos=' + position not in fields or b'nextmenu=' + next_menu not in fields):
                    raise ValueError('Unexpected Connect Players provider row')
                providers[provider] = index
    if providers != {b'tcp': 0, b'ipx': 1}:
        raise ValueError('Expected the original TCP and IPX rows first in Connect Players')
    sections[1] = sections[1].replace(b'\r\nypos=3\r\n', b'\r\nypos=2\r\n', 1)
    return SEPARATOR.join(sections[1:])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    source = args.data / MENU
    if args.output.resolve().is_relative_to(args.data.resolve()):
        parser.error('Generate the menu outside the original resource tree')
    assets = json.loads((args.data / 'asset-manifest.json').read_text())
    matches = [entry for entry in assets if entry['path'] == MENU]
    if matches != [{'path': MENU, **fingerprint(source)}]:
        raise ValueError('Connect Players menu does not match the resource manifest')
    args.output.write_bytes(adapt(source.read_bytes()))


if __name__ == '__main__':
    main()
