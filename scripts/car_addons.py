"""Prepare optional replacements for the existing vehicle catalog."""

from hashlib import sha256
import json
from pathlib import Path
import re
import struct


# IDs are paths below the stock car directory. Traffic and pursuit IDs have
# separate namespaces even when their numeric portions match.
CAR_ROOT = Path('gamedata/carmodel')
SHOWCASE = {f'fedata/art/showcase/slscig{i:02}.qfs' for i in range(1, 13)}
SHOWCASE.add('fedata/art/showcase/shscig.qfs')
SLIDES = {f'fedata/art/slides/{i}_00.qfs' for i in (18, 30, 39, 49)}
SOUND_BANKS = {'cardese.bnk', 'cardess.bnk', 'mandese.bnk', 'mandess.bnk',
               'ipspche.viv', 'ipspchs.viv', 'ipspchf.viv', 'ipspchg.viv', 'ipspchi.viv'}
FCE_HEADER = 0x1f04
FCE_TABLES = (12, 12, 56, 32, 12, 12)


def read_viv(path):
    if path.stat().st_size > 64 * 1024 * 1024:
        raise ValueError(f'{path.name}: VIV exceeds the supported size')
    return parse_viv(path.read_bytes(), path.name)


def parse_viv(data, label):
    if len(data) < 16:
        raise ValueError(f'{label}: incomplete VIV header')
    magic, length, count, header = struct.unpack_from('>4sIII', data)
    if magic != b'BIGF' or length != len(data) or not 16 <= header <= length or not 0 < count <= 512:
        raise ValueError(f'{label}: unsupported or invalid BIGF header')
    members = {}
    ranges = []
    cursor = 16
    for _ in range(count):
        if cursor + 8 >= header:
            raise ValueError(f'{label}: incomplete VIV directory')
        start, size = struct.unpack_from('>II', data, cursor)
        end = data.find(b'\0', cursor + 8, header)
        if end < 0 or not header <= start <= start + size <= length:
            raise ValueError(f'{label}: invalid VIV member bounds')
        name = data[cursor + 8:end].decode('ascii')
        if not name or '/' in name or '\\' in name or name.lower() in members:
            raise ValueError(f'{label}: invalid or duplicate VIV member name')
        members[name.lower()] = (name, data[start:start + size])
        ranges.append((start, start + size))
        cursor = end + 1
    ordered = sorted(ranges)
    if any(a[1] > b[0] for a, b in zip(ordered, ordered[1:])):
        raise ValueError(f'{label}: overlapping VIV members')
    return members


def write_viv(members):
    directory = bytearray()
    payload = bytearray()
    header = 16 + sum(9 + len(name) for name, _ in members.values())
    for name, data in members.values():
        directory.extend(struct.pack('>II', header + len(payload), len(data)))
        directory.extend(name.encode('ascii') + b'\0')
        payload.extend(data)
    return struct.pack('>4sIII', b'BIGF', header + len(payload), len(members), header) + directory + payload


def fce_parts(data, part_counts=(12, 13)):
    # FCE3 uses six tables, relative to the 0x1f04-byte header. Triangle
    # indices are relative to the part's own vertex range.
    if len(data) < FCE_HEADER:
        raise ValueError('incomplete FCE3 header')
    triangles, vertices, arts = struct.unpack_from('<3I', data, 4)
    count, = struct.unpack_from('<I', data, 0xf8)
    if arts != 1 or count not in part_counts or not vertices or not triangles:
        raise ValueError('unexpected FCE3 texture, geometry or part count')
    offsets = struct.unpack_from('<6I', data, 0x10)
    lengths = [stride * (triangles if i == 2 else vertices) for i, stride in enumerate(FCE_TABLES)]
    if list(offsets) != [sum(lengths[:i]) for i in range(6)] or FCE_HEADER + sum(lengths) != len(data):
        raise ValueError('unexpected FCE3 table layout')
    parts = []
    expected_vertex = expected_triangle = 0
    for part in range(count):
        first_vertex, num_vertices, first_triangle, num_triangles = (
            struct.unpack_from('<I', data, offset + part * 4)[0]
            for offset in (0x3fc, 0x4fc, 0x5fc, 0x6fc))
        if (first_vertex != expected_vertex or first_triangle != expected_triangle
                or first_vertex + num_vertices > vertices or first_triangle + num_triangles > triangles):
            raise ValueError('invalid FCE3 part ranges')
        tables = []
        for i, (offset, stride) in enumerate(zip(offsets, FCE_TABLES)):
            first, length = (first_triangle, num_triangles) if i == 2 else (first_vertex, num_vertices)
            start = FCE_HEADER + offset + first * stride
            tables.append(data[start:start + length * stride])
        for offset in range(0, len(tables[2]), 56):
            texture, *indices = struct.unpack_from('<4I', tables[2], offset)
            if texture != 0 or any(index >= num_vertices for index in indices):
                raise ValueError('invalid FCE3 triangle indices or texture page')
        parts.append((num_vertices, num_triangles, tables))
        expected_vertex += num_vertices
        expected_triangle += num_triangles
    if expected_vertex != vertices or expected_triangle != triangles:
        raise ValueError('unreferenced FCE3 entries')
    return parts


def validate_texture(data, name, edges):
    if len(data) < 18:
        raise ValueError(f'{name}: incomplete TGA')
    width, height, bpp = struct.unpack_from('<HHB', data, 12)
    if (data[:3] != b'\0\0\2' or width != height or width not in edges
            or bpp != 32 or len(data) < 18 + width * height * 4):
        raise ValueError(f'{name}: unsupported {width}x{height} {bpp}-bit TGA')


def preserve_performance_identity(original, replacement):
    # The first two CARP fields are the original serial and class. Treat
    # model performance as data, with those catalog fields kept from EA.
    def split(data):
        return re.fullmatch(rb'(Serial Number\(0\)\r?\n)([0-9]+)(\r?\nCar Classification\(1\)\r?\n)([0-9]+)(\r?\n.*)', data, re.I | re.S)
    stock, mod = split(original), split(replacement)
    if not stock or not mod:
        raise ValueError('unexpected serial/class fields in CARP')
    return mod[1] + stock[2] + mod[3] + stock[4] + mod[5]


def merge_fedata(original, replacement):
    # FEDATA v9 stores the catalog/progression fields in the first 40 bytes.
    # Keep those and the car name, and import the ratings, spec sheet and
    # names of the new FCE palette colours.
    def texts(data):
        count, header = 40, 47
        table_end = header + count * 4
        if len(data) < table_end or struct.unpack_from('<H', data, 4)[0] != 9 or \
                struct.unpack_from('<H', data, 45)[0] != count:
            raise ValueError('unsupported FEDATA version or text table')
        strings = []
        for offset in struct.unpack_from('<40I', data, header):
            if not table_end - 1 <= offset < len(data) or (offset == table_end - 1 and data[offset]):
                raise ValueError('invalid FEDATA text offset')
            end = data.find(b'\0', offset)
            if end < 0:
                raise ValueError('unterminated FEDATA text')
            strings.append(data[offset:end])
        return strings

    names, details = texts(original), texts(replacement)
    blob, offsets = bytearray(), []
    for value in names[:3] + details[3:]:
        offsets.append(207 + len(blob))
        blob.extend(value + b'\0')
    return original[:40] + replacement[40:47] + struct.pack('<40I', *offsets) + blob


def merge_archive(stock_path, mod_path):
    stock, mod = read_viv(stock_path), read_viv(mod_path)
    required = ('car.fce', 'car00.tga', 'carp.txt')
    if not all(name in stock and name in mod for name in required):
        raise ValueError('CAR.VIV must contain car.fce, car00.tga and carp.txt')
    imported, excluded = [], {}
    for name, (_, data) in mod.items():
        if name in ('car.fce', 'carm.fce'):
            fce_parts(data)
        elif name in ('car00.tga', 'cargar.tga'):
            validate_texture(data, name, (256, 512))
        elif name in ('carp.txt', 'carpsim.txt'):
            data = preserve_performance_identity(stock.get(name, stock['carp.txt'])[1], data)
        elif name in ('fedata.fsh', 'dash.qfs') or name.endswith('.bnk'):
            if not data:
                raise ValueError(f'{name}: empty gameplay asset')
        elif re.fullmatch(r'b?fedata\.[a-z]{3}', name):
            if name.startswith('b') or name not in stock:
                excluded[name] = ('backup localization' if name.startswith('b')
                                  else 'no original language entry for this vehicle')
                continue
            try:
                data = merge_fedata(stock[name][1], data)
            except ValueError as error:
                raise ValueError(f'{name}: {error}') from error
        else:
            raise ValueError(f'{name}: unrecognized member in CAR.VIV')
        stock[name] = (name, data)
        imported.append(name)
    return write_viv(stock), imported, excluded


def addon_files(package, spec, stock, car):
    archive = package / 'CAR.VIV'
    if archive.is_symlink() or not archive.is_file():
        raise ValueError('expected a local CAR.VIV file')
    data, imported, excluded = merge_archive(stock / car / 'car.viv', archive)
    files = {car / 'car.viv': data}
    for sidecar in sorted(package.iterdir()):
        if sidecar.name in ('addon.json', 'CAR.VIV', 'overlay') or sidecar.name.startswith('.'):
            continue
        name = sidecar.name.lower()
        if sidecar.is_symlink() or not sidecar.is_file() or name not in SOUND_BANKS:
            raise ValueError(f'{sidecar.name}: not a supported engine or speech sidecar')
        files[car / name] = sidecar.read_bytes()
    overlay = package / 'overlay'
    if overlay.exists():
        target = spec['target']
        allowed = {'elni': SLIDES & {'fedata/art/slides/39_00.qfs', 'fedata/art/slides/49_00.qfs'},
                   'merc': {'fedata/art/slides/18_00.qfs'},
                   'scig': SHOWCASE | {'fedata/art/slides/30_00.qfs'}}.get(target, set())
        entries = sorted(overlay.rglob('*'))
        if overlay.is_symlink() or any(path.is_symlink() for path in entries):
            raise ValueError('symbolic links in overlay are unsupported')
        for path in entries:
            if not path.is_file():
                continue
            relative = path.relative_to(overlay)
            if relative.as_posix() not in allowed or not (stock / relative).is_file():
                raise ValueError(f'{relative}: not an existing menu asset for {target}')
            files[relative] = path.read_bytes()
    return files, imported, excluded


def apply_addons(directory, prepared, track_simulation_files=(), reference_disc=None, lod_cache=None, lod_mode="auto"):
    if not directory.exists():
        return {}
    if not directory.is_dir() or directory.is_symlink():
        raise ValueError('inputs/addons must be a directory')
    from addon_identities import REGISTRY, edit_registry, resolve
    from new_car_addons import CAPACITY, read_new_car, stage_new_car, synchronize_class

    replacements, arrivals = {}, {}
    for package in sorted(directory.iterdir()):
        if package.name.startswith('.'):
            continue
        manifest = package / 'addon.json'
        if package.is_symlink() or manifest.is_symlink() or not manifest.is_file():
            print(f'Addon skipped: {package.name}: expected a directory with addon.json', flush=True)
            continue
        try:
            spec = json.loads(manifest.read_text())
        except (OSError, ValueError) as error:
            print(f'Addon skipped: {package.name}: invalid addon.json ({error})', flush=True)
            continue
        if not isinstance(spec, dict) or spec.get('schema') != 1:
            print(f'Addon skipped: {package.name}: unsupported addon.json schema', flush=True)
            continue
        kind = spec.get('type')
        if kind == 'replace-track':
            continue  # Verified and applied by the track importer.
        if kind == 'new-car':
            try:
                source, entry = read_new_car(package, spec)
            except (OSError, ValueError) as error:
                raise ValueError(f'{package.name}: {error}') from error
            serial = entry['serial']
            if serial in arrivals:
                raise ValueError(f'{package.name}: duplicate serial {serial} (also {arrivals[serial][0].name})')
            arrivals[serial] = package, source, entry, spec.get('classificationOverride')
            continue
        if kind != 'replace-car':
            reason = 'new track catalog entries are not supported yet' if kind == 'new-track' else 'unknown addon type'
            print(f'Addon skipped: {package.name}: {reason}', flush=True)
            continue
        target = spec.get('target')
        if (not isinstance(target, str) or not re.fullmatch(r'(?:[a-z0-9]{4}|traffic/(?:pursuit/)?[0-9]{4})', target)
                or not (prepared / CAR_ROOT / target / 'car.viv').is_file()):
            print(f'Addon skipped: {package.name}: replacement target {target!r} is absent from the original catalog', flush=True)
            continue
        if target in replacements:
            raise ValueError(f'duplicate replacement for {target}: {replacements[target][0].name} and {package.name}')
        replacements[target] = package, spec

    if not arrivals:
        return stage_addons(prepared, replacements, {}, track_simulation_files, lod_cache, lod_mode)

    stock = list((prepared / CAR_ROOT).iterdir())
    stock_count = sum(p.name != 'traffic' and (p / 'car.viv').is_file() for p in stock)
    if len(arrivals) > 80 or stock_count + len(arrivals) > CAPACITY:
        raise ValueError(f'catalogue has {stock_count + len(arrivals)} cars, capacity is {CAPACITY} with up to 80 addons')
    stock_ids = {car.name.lower() for car in stock}
    if reference_disc is not None:
        from addon_rewards import REFERENCE_PATH
        from car_performance import assign, factory_scale
        reference = factory_scale(reference_disc)
        published = json.loads(REFERENCE_PATH.read_text(encoding='utf-8'))
    with edit_registry(directory.parent / REGISTRY) as (assignments, classifications):
        known_serials = set(assignments)
        resolve([entry for _, _, entry, _ in arrivals.values()], stock_ids, assignments)
        additions = {}
        for serial in sorted(arrivals):
            package, source, entry, override = arrivals.pop(serial)
            serial_key = str(serial)
            car_id = assignments[serial_key]
            try:
                if reference_disc is not None:
                    prior = classifications.get(serial_key)
                    old_class = entry['class']
                    if prior is None and (serial_key in known_serials or car_id in published):
                        prior = {'class': old_class, 'reason': 'previously published catalogue', 'history': []}
                        if car_id in published and not (car_id == 'a049' and old_class == 0):
                            prior['publishedClass'] = old_class
                    record, assessment = assign(reference, source, {**entry, 'id': car_id}, prior, override)
                    source = synchronize_class(source, record['class'], old_class, car_id)
                    entry.update({'class': record['class'], 'classification': record, 'performanceAssessment': assessment})
                    classifications[serial_key] = record
                additions[car_id] = stage_new_car(package, source, entry, car_id)
            except (OSError, ValueError) as error:
                raise ValueError(f'{package.name}: {error}') from error
        return stage_addons(prepared, replacements, additions, track_simulation_files, lod_cache, lod_mode)


def stage_addons(prepared, replacements, additions, track_simulation_files, lod_cache=None, lod_mode="auto"):
    from reviewed_vehicle_lods import load_lod_review, reviewed_lod
    lod_review = load_lod_review(lod_cache)
    if not replacements and not additions and not track_simulation_files:
        return {}
    manifest, patches = {}, {}
    for target, (package, spec) in replacements.items():
        try:
            files, imported, excluded = addon_files(package, spec, prepared, CAR_ROOT / target)
        except (OSError, ValueError) as error:
            raise ValueError(f'{package.name} ({target}): {error}') from error
        for path, data in files.items():
            if path in patches:
                raise ValueError(f'duplicate add-on resource: {path}')
            patches[path] = data
        manifest[target] = {'package': package.name, 'members': imported, 'excluded': excluded,
                            'files': [p.as_posix() for p in sorted(files)]}
        print(f'Addon selected: {package.name}: {target}', flush=True)

    if lod_cache is not None:
        from automatic_vehicle_lods import prepare_lods
        for car_id, (files, entry) in additions.items():
            path = CAR_ROOT / car_id / "car.viv"
            files[path] = reviewed_lod(files[path], car_id, lod_review)
        assets = {key:(patches[CAR_ROOT / key / "car.viv"],
                       key.startswith("traffic/pursuit/") or key in ("lcop", "vcop", "peln"))
                  for key in replacements if CAR_ROOT / key / "car.viv" in patches}
        assets.update({key:(files[CAR_ROOT / key / "car.viv"], entry["police"])
                       for key, (files, entry) in additions.items()})
        assets = dict(sorted(assets.items(), key=lambda row: (not row[1][1], row[0])))
        processed, _ = prepare_lods(assets, lod_cache, lod_mode)
        for key, payload in processed.items():
            archive = CAR_ROOT / key / "car.viv"
            (additions[key][0] if key in additions else patches)[archive] = payload

    if additions:
        rows = []
        for car_id, (files, entry) in sorted(additions.items()):
            archive = CAR_ROOT / car_id / "car.viv"
            if lod_cache is None:
                files[archive] = reviewed_lod(files[archive], car_id, lod_review)
            for resource in files:
                if resource in patches or (prepared / resource).exists():
                    raise ValueError(f'duplicate add-on resource: {resource}')
            patches.update(files)
            rows.append(f"{car_id} auto\n")
            print(f'New car selected: {entry["package"]}: {entry["declaredId"]} -> {car_id} (serial {entry["serial"]})', flush=True)
        patches[Path('car-catalogue.tsv')] = ''.join(rows).encode('ascii')

    if lod_cache is None:
        from automatic_vehicle_lods import report_unprepared
        imported_vivs = {key: patches[CAR_ROOT / key / "car.viv"] for key in (*replacements, *additions)
                         if CAR_ROOT / key / "car.viv" in patches}
        report_unprepared(imported_vivs)

    ini = prepared / 'nfs3.ini'
    original_ini = ini.read_bytes()
    overrides = {b'AllowHugeTextures=0': b'AllowHugeTextures=1',
                 b'OwnHeapLimitMb=32': b'OwnHeapLimitMb=80'}
    updated_ini = original_ini
    for old, new in overrides.items():
        if original_ini.count(old) != 1:
            raise ValueError(f'expected exactly one {old.decode()} in prepared nfs3.ini')
        updated_ini = updated_ini.replace(old, new)

    # Include every vehicle resource, including fallback banks and collision
    # data. An exact resource match is conservative when only cosmetics differ.
    identities = {path.relative_to(prepared).as_posix(): sha256(path.read_bytes()).hexdigest()
                  for path in (prepared / CAR_ROOT).rglob('*') if path.is_file()}
    identities.update({p.as_posix(): sha256(d).hexdigest() for p, d in patches.items()
                       if p.is_relative_to(CAR_ROOT) or p.name == 'car-catalogue.tsv'})
    identities['nfs3.ini'] = sha256(updated_ini).hexdigest()
    for file in track_simulation_files:
        identities[file] = sha256((prepared / file).read_bytes()).hexdigest()
    packed = json.dumps(identities, sort_keys=True, separators=(',', ':')).encode('utf-8')
    digest = sha256(packed).hexdigest()

    for path, data in patches.items():
        target = prepared / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
    ini.write_bytes(updated_ini)
    (prepared / 'vehicle-addons.json').write_text(json.dumps(
        {'schema': 1, 'sha256': digest, 'files': sorted(identities), 'vehicles': manifest,
         **({'newCars': {key: entry for key, (_, entry) in sorted(additions.items())}} if additions else {})}, indent=2) + '\n')
    print(f'Addon vehicle data: {len(manifest)} replacements, {len(additions)} new cars sha256={digest}', flush=True)
    return {key: entry for key, (_, entry) in additions.items()}
