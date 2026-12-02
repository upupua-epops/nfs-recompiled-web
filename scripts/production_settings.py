"""Select and validate the public package endpoints before compiling."""
import argparse
import json
from pathlib import Path

PORT_KEYS = ('mainPort', 'roomsPort', 'livekitHttpPort', 'livekitUdpPort')
LAN_KEYS = ('httpsPort', 'turnPort', 'relayStart', 'relayEnd')
PROFILES = ('production', 'preview', 'archivePreview')
DEFAULT_FILE = Path(__file__).resolve().parents[1] / 'production-ports.json'


def ports(block, keys):
    if not isinstance(block, dict) or set(block) != set(keys):
        raise ValueError(f'Expected ports: {", ".join(keys)}')
    values = [block[key] for key in keys]
    if not all(type(port) is int and 1024 <= port <= 65535 for port in values):
        raise ValueError('Ports must be integers from 1024 to 65535')
    return values


def settings(file, profile, diagnostics, main_override=None):
    config = json.loads(file.read_text())
    if not isinstance(config, dict) or set(config) != {*PROFILES, 'lanVoice'}:
        raise ValueError('Expected production, preview, archivePreview and lanVoice')
    lan = config['lanVoice']
    https, turn, first, last = ports(lan, LAN_KEYS)
    if not (0 <= last - first <= 127):
        raise ValueError('Invalid TURN relay range')
    lan_ports = {https, turn, *range(first, last + 1)}
    if len(lan_ports) != last - first + 3:
        raise ValueError('LAN ports and TURN range must be distinct')
    for name in PROFILES:
        values = ports(config[name], PORT_KEYS)
        if len(set(values)) != len(values) or lan_ports.intersection(values):
            raise ValueError(f'Overlapping ports in {name}')
    if set(config['production'].values()).intersection(config['preview'].values()):
        raise ValueError('The preview and production profiles must use separate ports')
    selected = config[profile].copy()
    if main_override is not None:
        occupied = lan_ports.union(*(config[name].values() for name in PROFILES))
        if not 1024 <= main_override <= 65535 or main_override in occupied:
            raise ValueError('Preview main override must use a distinct unprivileged port')
        selected['mainPort'] = main_override
    return {**selected, 'lanVoice': lan, 'voiceStartupMs': 12000, 'diagnostics': diagnostics}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--file', type=Path, default=DEFAULT_FILE)
    parser.add_argument('--profile', choices=PROFILES, default='production')
    parser.add_argument('--diagnostics', action='store_true')
    args = parser.parse_args()
    try:
        print(json.dumps(settings(args.file, args.profile, args.diagnostics), indent=2))
    except (ValueError, OSError) as error:
        parser.error(str(error))
