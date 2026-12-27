"""Stage texture archives for existing tracks while preserving EA's race data."""

from collections import Counter
import json
from pathlib import Path
import re
import struct

from glide3_mirror_material import refpack

TRACK_ROOT = Path('gamedata/tracks')
HOST_TRACKS = ('trk000', 'trk001')  # Dedicated HOST's existing Start profiles.
TEXTURE_BYTES = {0x78: 2, 0x7d: 4, 0x7e: 2}
MAX_RETURN = (1 << 24) - 1


def texture_names(track):
    return f'tr{track[-2:]}0.qfs', f'tr{track[-2:]}1.qfs', 'sky.fsh'


def shpi(data):
    if len(data) < 16:
        raise ValueError('truncated SHPI header')
    magic, size, count, tag = struct.unpack_from('<4sII4s', data)
    end_of_directory = 16 + 8 * count
    if magic != b'SHPI' or size != len(data) or tag != b'GIMX' or not 0 < count <= 1024 or end_of_directory > size:
        raise ValueError('unsupported SHPI archive')
    directory = [struct.unpack_from('<4sI', data, 16 + i * 8) for i in range(count)]
    positions = sorted(offset for _, offset in directory)
    if positions[0] < end_of_directory or len(set(positions)) != count or positions[-1] + 16 > size:
        raise ValueError('invalid SHPI image offsets')
    limits = dict(zip(positions, positions[1:] + [size]))
    records = []
    for name, offset in directory:
        if not name.isascii() or limits[offset] - offset < 16:
            raise ValueError(f'invalid SHPI image: {name!r}')
        item = data[offset:limits[offset]]
        code, width, height = struct.unpack_from('<IHH', item)
        # These are the original packed bitmap types used by these PC tracks.
        # Keep image headers, native color packing and attachments verbatim.
        kind = code & 255
        bytes_per_pixel = TEXTURE_BYTES.get(kind)
        if not bytes_per_pixel or width != height or not 1 <= width <= 512 or width & (width - 1):
            raise ValueError(f'{name!r}: unsupported SHPI image {kind:#04x} {width}x{height}')
        payload_end = 16 + width * height * bytes_per_pixel
        next_item = code >> 8
        if payload_end > len(item) or next_item and not payload_end <= next_item <= len(item) - 4:
            raise ValueError(f'{name!r}: invalid SHPI bitmap or attachment bounds')
        records.append((name, item))
    return records


def pack_shpi(records):
    offset = 16 + 8 * len(records)
    header = bytearray(struct.pack('<4sII4s', b'SHPI', offset + sum(len(record) for _, record in records), len(records), b'GIMX'))
    for name, record in records:
        header.extend(struct.pack('<4sI', name, offset))
        offset += len(record)
    return bytes(header) + b''.join(record for _, record in records)


def refpack_literals(data):
    """Encode ReFpack literal runs for archives whose directory needed changes."""
    if len(data) > MAX_RETURN:
        raise ValueError('merged archive exceeds the short RefPack size field')
    encoded = bytearray(b'\x10\xfb' + len(data).to_bytes(3, 'big'))
    bulk = len(data) & ~3
    for offset in range(0, bulk, 112):
        size = min(112, bulk - offset)
        encoded.append(0xe0 + (size - 4) // 4)
        encoded.extend(data[offset:offset + size])
    encoded.append(0xfc + len(data) - bulk)
    encoded.extend(data[bulk:])
    return bytes(encoded)


def merge_texture_archive(original, replacement, compressed):
    read = refpack if compressed else lambda data: data
    stock, addon = shpi(read(original)), shpi(read(replacement))
    stock_names = [name for name, _ in stock]
    addon_names = [name for name, _ in addon]
    stock_counts, addon_counts = Counter(stock_names), Counter(addon_names)
    duplicates = {name for counts in (stock_counts, addon_counts) for name in counts if counts[name] > 1}
    for name in sorted(duplicates):
        if [i for i, n in enumerate(stock_names) if n == name] != [i for i, n in enumerate(addon_names) if n == name]:
            raise ValueError(f'{name!r}: ambiguous repeated SHPI name changed slots')
    retained = sorted(name.decode('ascii') for name in stock_counts.keys() - addon_counts.keys())
    ignored = sorted(name.decode('ascii') for name in addon_counts.keys() - stock_counts.keys())
    if not stock_counts.keys() & addon_counts.keys():
        raise ValueError('no SHPI image names match the original archive')
    by_name = dict(addon)
    records = [(name, addon[i][1] if name in duplicates else by_name.get(name, item))
               for i, (name, item) in enumerate(stock)]
    # The original order is significant even when the mod kept the same set
    # of names. Never introduce entries that require a corresponding FRD edit.
    if stock_names == addon_names:
        output = replacement
    else:
        merged = pack_shpi(records)
        output = refpack_literals(merged) if compressed else merged
    dimensions = {}
    for name, record in records:
        if name in by_name:
            code, width, height = struct.unpack_from('<IHH', record)
            key = f'{code & 255:02x}:{width}x{height}'
            dimensions[key] = dimensions.get(key, 0) + 1
    return output, {'images': dict(sorted(dimensions.items())), 'stockImages': retained, 'excludedImages': ignored}


def apply_track_addons(directory, prepared, host_stock, *, catalogue_stock=False):
    """Apply only visual replacements. Return unchanged HOST/client race paths."""
    replacements = {}
    if not directory.is_dir():
        return ()
    for package in sorted(directory.iterdir()):
        manifest = package / 'addon.json'
        if package.is_symlink() or not manifest.is_file() or manifest.is_symlink():
            continue
        try:
            spec = json.loads(manifest.read_text())
        except (OSError, ValueError):
            continue  # The shared vehicle input scan reports malformed manifests.
        if not isinstance(spec, dict) or spec.get('schema') != 1 or spec.get('type') != 'replace-track':
            continue
        target = spec.get('target')
        if (not isinstance(target, str) or not re.fullmatch(r'trk[0-9]{3}', target) or
                not (prepared / TRACK_ROOT / target / f'tr{target[-2:]}.frd').is_file()):
            print(f'Addon skipped: {package.name}: track target {target!r} is absent from the original catalog', flush=True)
            continue
        if target in replacements:
            raise ValueError(f'duplicate replacement for {target}: {replacements[target].name} and {package.name}')
        replacements[target] = package

    if not replacements:
        return ()
    overlays, report = {}, {}
    for track, package in replacements.items():
        applied = {}
        for source in sorted(package.iterdir()):
            if source.name == 'addon.json' or source.name.startswith('.'):
                continue
            if source.is_symlink() or not source.is_file() or source.name not in texture_names(track):
                raise ValueError(f'{package.name}/{source.name}: not a reviewed track texture archive')
            relative = TRACK_ROOT / track / source.name
            try:
                payload, details = merge_texture_archive((prepared / relative).read_bytes(),
                    source.read_bytes(), source.suffix == '.qfs')
            except (OSError, ValueError) as error:
                raise ValueError(f'{package.name}/{source.name}: {error}') from error
            applied[source.name] = details
            overlays[relative] = payload
            if details['excludedImages'] or details['stockImages']:
                print(f'Track {track}/{source.name}: {json.dumps(details)}', flush=True)
        if not applied:
            raise ValueError(f'{package.name}: no track texture archives')
        report[track] = {'package': package.name, 'archives': applied}
        print(f'Track addon selected: {track}: {", ".join(applied)}', flush=True)

    host_originals = []
    for relative, data in overlays.items():
        destination = prepared / relative
        if catalogue_stock or relative.parent.name in HOST_TRACKS:
            original = host_stock / relative
            original.parent.mkdir(parents=True, exist_ok=True)
            original.write_bytes(destination.read_bytes())
        if relative.parent.name in HOST_TRACKS:
            host_originals.append(relative.as_posix())
        destination.write_bytes(data)
    # Hash the actual race resources, including any supplemental files in
    # both HOST-supported directories. The visual archives are client-only.
    shared = sorted(file.relative_to(prepared).as_posix() for track in HOST_TRACKS
                    for file in (prepared / TRACK_ROOT / track).iterdir() if file.is_file()
                    and file.name not in texture_names(track)
                    and file.name not in {f'tr{track[-2:]}{variant}_8.qfs' for variant in (0, 1)})
    (prepared / 'track-addons.json').write_text(json.dumps(
        {'schema': 1, 'tracks': report, 'hostOriginals': sorted(host_originals), 'simulationFiles': shared},
        indent=2) + '\n')
    return shared
