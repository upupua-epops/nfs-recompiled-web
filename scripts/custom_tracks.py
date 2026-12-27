"""Import private NFS III track packages into a content-addressed release catalogue."""

from hashlib import file_digest, sha256
import fcntl
import json
import os
from pathlib import Path
import re
import shutil
import struct
from tempfile import NamedTemporaryFile
from unicodedata import normalize

from car_addons import fce_parts, validate_texture, write_viv
from frd_geometry import read_frd
from glide3_mirror_material import refpack

ORIGINAL_COUNT = 9
CATALOGUE_CAPACITY = 64
ID = re.compile(r'[a-z][a-z0-9-]{0,30}')
SOURCE = re.compile(r'[a-z0-9][a-z0-9_.-]{0,62}:[a-z0-9][a-z0-9_.-]{0,94}')
VARIANTS = {'reverse', 'mirror', 'night', 'weather', 'traffic', 'pursuit'}
ART = {'selection.fce', 'selection.tga', 'loading.qfs'}
ORIGINALS = (
    'Hometown', 'Redrock Ridge', 'Atlantica', 'Rocky Pass', 'Country Woods',
    'Lost Canyons', 'Aquatica', 'Summit', 'Empire City',
)


def encode(value):
    return (json.dumps(value, ensure_ascii=True, sort_keys=True, separators=(',', ':')) + '\n').encode()


def regular_files(directory, folders=()):
    for entry in sorted(directory.iterdir()):
        if entry.name.startswith('.') and not entry.is_symlink():
            continue
        if entry.is_symlink() or (not entry.is_file() and
                                 not (entry.is_dir() and entry.name in folders)):
            raise ValueError(f'{entry}: unexpected entry in track package')
        if entry.is_file():
            yield entry


def field(spec, name, limit):
    value = spec.get(name)
    if (not isinstance(value, str) or not 0 < len(value) <= limit or
            not all(character.isprintable() for character in value) or not value.strip()):
        raise ValueError(f'invalid {name}')
    return value.strip()


def check_world_file(path, name):
    with path.open('rb') as stream:
        header = stream.read(32)
    size = path.stat().st_size
    if name.endswith('.frd'):
        if len(header) != 32 or header[:4] != b'\x35\x01\xef\xbe':
            raise ValueError(f'{path}: expected the NFS III PC FRD format')
        blocks = 1 + struct.unpack_from('<I', header, 28)[0]
        if 32 + blocks * 4 > size:
            raise ValueError(f'{path}: track block table runs past end of file')
    elif name.endswith('.col'):
        if len(header) < 16 or header[:4] != b'COLL' or struct.unpack_from('<I', header, 8)[0] != size:
            raise ValueError(f'{path}: invalid NFS III collision file header or size')
    elif name.endswith('.qfs'):
        if len(header) < 16 or not (header[:4] == b'SHPI' or
                                   header[1] == 0xfb and header[0] in (0x10, 0x11, 0x30, 0x32, 0x90)):
            raise ValueError(f'{path}: expected a SHPI or RefPack texture archive')


def track_files(directory, number, donor, variants):
    source = f'{number:02x}'
    target = f'{donor:02x}'
    prefix = re.compile(rf'^(3?tr|tut){source}(?=[.0-9a-z_])')
    names = re.compile(
        rf'(?:tr{source}\.(?:frd|col|ccm)|tr{source}[01](?:_8)?\.qfs|'
        rf'tr{source}[0-9][0-9][a-z]?\.can|3tr{source}(?:n|w|nw)?\.hrz|'
        rf'tut{source}[bf]\.bin|simhts\.dat|sky\.fsh|speeds[fr]\.bin|start\.dat)')
    files = {}
    for file in regular_files(directory):
        name = file.name.lower()
        if not names.fullmatch(name):
            raise ValueError(f'{file}: unsupported circuit resource for source slot {source}')
        if name in files or not 0 < file.stat().st_size <= 128 * 1024 * 1024:
            raise ValueError(f'{file}: duplicate name or invalid resource size')
        check_world_file(file, name)
        files[name] = file
    required = {f'tr{source}.{ext}' for ext in ('frd', 'col')}
    required |= {f'tr{source}0.qfs', f'3tr{source}.hrz', 'simhts.dat', 'sky.fsh', 'speedsf.bin'}
    if 'reverse' in variants:
        required.update(('speedsr.bin', f'tut{source}b.bin'))
    if 'mirror' in variants:
        required.add(f'tr{source}1.qfs')
    if 'night' in variants:
        required.add(f'3tr{source}n.hrz')
    if 'weather' in variants:
        required.add(f'3tr{source}w.hrz')
    if {'night', 'weather'} <= variants:
        required.add(f'3tr{source}nw.hrz')
    if missing := required - files.keys():
        raise ValueError(f'{directory}: missing {", ".join(sorted(missing))}')
    return {prefix.sub(lambda match: match[1] + target, name, count=1): file
            for name, file in files.items()}


def read_package(directory):
    files = {item.name: item for item in regular_files(directory, ('world',))}
    if 'track.json' not in files or files.keys() - ART - {'track.json'}:
        raise ValueError(f'{directory}: expected track.json, world/ and optional selection art/loading.qfs')
    if files['track.json'].stat().st_size > 8192:
        raise ValueError(f'{directory}: track manifest exceeds 8 KiB')
    try:
        spec = json.loads(files.pop('track.json').read_text(encoding='utf-8'))
        if not isinstance(spec, dict) or type(spec.get('schema')) is not int or spec['schema'] != 1:
            raise ValueError('unsupported track manifest schema')
        source = field(spec, 'source', 159)
        proposed = field(spec, 'id', 31)
        if not SOURCE.fullmatch(source) or not ID.fullmatch(proposed) or re.fullmatch(r'trk[0-9a-f]{3}', proposed):
            raise ValueError('invalid source or reserved/invalid ID')
        donor = spec.get('engineProfile')
        slot = spec.get('sourceSlot')
        if type(donor) is not int or not 0 <= donor < 8 or type(slot) is not int or not 0 <= slot <= 255:
            raise ValueError('engineProfile must be an initial EA track index and sourceSlot a byte')
        variants = spec.get('variants', [])
        if (not isinstance(variants, list) or any(not isinstance(v, str) or v not in VARIANTS for v in variants)
                or len(variants) != len(set(variants))):
            raise ValueError('invalid track variants')
        assets = track_files(directory / 'world', slot, donor, set(variants))
        for name, file in files.items():
            if not 0 < file.stat().st_size <= 8 * 1024 * 1024:
                raise ValueError(f'{file}: invalid track art size')
            check_world_file(file, name)
        if ('selection.fce' in files) != ('selection.tga' in files):
            raise ValueError('selection.fce and selection.tga must be supplied together')
        if 'selection.fce' in files:
            model, texture = (files[name].read_bytes() for name in ('selection.fce', 'selection.tga'))
            fce_parts(model, range(1, 65))
            validate_texture(texture, 'selection.tga', (256, 512))
            model_name = f'go{donor:02d}.fce'
            texture_name = f'go{donor:02d}00.tga'
            assets['selection.viv'] = write_viv({model_name: (model_name, model), texture_name: (texture_name, texture)})
        if 'loading.qfs' in files:
            assets['loading.qfs'] = files['loading.qfs']
        return {
            'source': source, 'proposed': proposed, 'name': field(spec, 'name', 56),
            'author': field(spec, 'author', 100), 'license': field(spec, 'license', 100),
            'engineProfile': donor, 'variants': sorted(variants), 'assets': assets,
        }
    except (OSError, ValueError) as error:
        raise ValueError(f'{directory}: {error}') from error


def resolve(entries, assigned):
    occupied = set(assigned.values())
    for entry in sorted(entries, key=lambda e: e['source']):
        source, proposed = entry['source'], entry.pop('proposed')
        if source not in assigned:
            candidate = proposed
            for offset in range(0, 64, 10):
                if candidate not in occupied:
                    break
                candidate = proposed[:20] + '-' + sha256(source.encode()).hexdigest()[offset:offset + 10]
            else:
                raise ValueError(f'could not resolve track ID collision: {source}')
            assigned[source] = candidate
            occupied.add(candidate)
        entry['id'] = assigned[source]


def original_entries(data, stock):
    entries = []
    for index, name in enumerate(ORIGINALS):
        track_id = f'trk{index:03x}'
        directory = Path('gamedata/tracks') / track_id
        resources, sources = {}, {}
        for path in regular_files(data / directory):
            alternate = stock / directory / path.name if stock else None
            if alternate is not None and alternate.is_file():
                path = alternate
            with path.open('rb') as stream:
                resources[path.name] = {'sha256': file_digest(stream, 'sha256').hexdigest(),
                                        'size': path.stat().st_size}
            sources[path.name] = path
        entries.append({'id': track_id, 'name': name, 'engineProfile': index,
                        'revision': sha256(encode(resources)).hexdigest(),
                        'files': resources, 'headlessMaterials': headless_materials(sources, index)})
    return entries


def headless_materials(files, profile):
    prefix = f'tr{profile:02x}'
    geometry_path = files[prefix + '.frd']
    try:
        geometry = read_frd(geometry_path)
    except ValueError:
        return {}
    used = {polygon['texture'] for block in geometry['blocks']
            for group in block['terrain'] for polygon in group}
    used.update(polygon['texture'] for block in geometry['blocks'] for group in block['objects']
                for obj in group for polygon in obj['polygons'])
    used.update(polygon['texture'] for group in geometry['extras'] for obj in group for polygon in obj['polygons'])
    frd = geometry_path.read_bytes()
    variants = {}
    for variant in ('0', '1'):
        archive = files.get(prefix + variant + '.qfs')
        if not archive:
            continue
        try:
            raw = archive.read_bytes()
            decoded = raw if raw[:4] == b'SHPI' else refpack(raw)
        except ValueError:
            continue
        if len(decoded) < 16 or decoded[:4] != b'SHPI':
            continue
        size, count = struct.unpack_from('<II', decoded, 4)
        if size != len(decoded) or not 0 < count <= 2048 or 16 + 8 * count > size:
            continue
        unused = []
        for index in range(geometry['textureCount']):
            address = geometry['textureStart'] + 4 + index * 47
            flag, archive_type, slot = struct.unpack_from('<BBh', frd, address + 43)
            if archive_type or 0 <= slot < count:
                continue
            if flag != 0xff or index in used or not count <= slot < 2048 or len(unused) == 16:
                break
            unused.append([index, slot])
        else:
            variants[variant] = {'entries': count, 'unused': unused}
    return variants


def import_tracks(directory, output, data=None, stock=None):
    originals = original_entries(data, stock) if data else []
    if not directory.exists():
        if originals:
            output.mkdir()
            (output / 'catalogue.json').write_bytes(encode({'schema': 1, 'originals': originals, 'addons': []}))
        return
    if directory.is_symlink() or not directory.is_dir():
        raise ValueError(f'{directory}: expected a real track inputs directory')
    registry = directory.parent / 'track-identities.json'
    lock = os.open(registry.with_suffix('.lock'), os.O_RDWR | os.O_CREAT | os.O_NOFOLLOW, 0o600)
    with os.fdopen(lock, 'rb') as stream:
        fcntl.flock(stream, fcntl.LOCK_EX)
        import_locked(directory, output, registry, originals)


def import_locked(directory, output, registry, originals):
    if registry.is_symlink():
        raise ValueError('track identity registry must be a regular file')
    assigned = {}
    if registry.is_file():
        stored = json.loads(registry.read_text(encoding='utf-8'))
        if not isinstance(stored, dict) or stored.get('schema') != 1:
            raise ValueError('unsupported track identity registry')
        assigned = stored.get('identities')
        if (not isinstance(assigned, dict) or
                any(not SOURCE.fullmatch(key) or not isinstance(value, str) or not ID.fullmatch(value)
                    or re.fullmatch(r'trk[0-9a-f]{3}', value) for key, value in assigned.items())
                or len(set(assigned.values())) != len(assigned)):
            raise ValueError('invalid or duplicate track identity')

    folders = [p for p in sorted(directory.iterdir()) if not p.name.startswith('.')]
    if any(p.is_symlink() or not p.is_dir() for p in folders):
        raise ValueError(f'{directory}: expected one directory per track')
    if len(folders) > CATALOGUE_CAPACITY - ORIGINAL_COUNT:
        raise ValueError('track catalogue exceeds 64 circuits (9 original + at most 55 addons)')
    if not folders and not assigned and not originals:
        return
    entries = [read_package(folder) for folder in folders]
    if len({entry['source'] for entry in entries}) != len(entries):
        raise ValueError('duplicate track source identity')
    before = dict(assigned)
    resolve(entries, assigned)
    output.mkdir()
    objects = output / 'objects'
    objects.mkdir()
    material_proofs = {}
    for entry in entries:
        resources = {}
        for name, path in sorted(entry.pop('assets').items()):
            if isinstance(path, bytes):
                digest = sha256(path).hexdigest()
            else:
                with path.open('rb') as stream:
                    digest = file_digest(stream, 'sha256').hexdigest()
            blob = objects / digest
            if not blob.exists():
                if isinstance(path, bytes):
                    blob.write_bytes(path)
                else:
                    shutil.copyfile(path, blob)
            resources[name] = {'sha256': digest, 'size': blob.stat().st_size}
        entry['files'] = resources
        proof_key = (entry['engineProfile'], tuple((name, asset['sha256']) for name, asset in resources.items()
                     if name.endswith(('.frd', '.qfs'))))
        if proof_key not in material_proofs:
            material_proofs[proof_key] = headless_materials(
                {name: objects / file['sha256'] for name, file in resources.items()}, entry['engineProfile'])
        entry['headlessMaterials'] = material_proofs[proof_key]
        entry['revision'] = sha256(encode({
            'engineProfile': entry['engineProfile'], 'variants': entry['variants'], 'files': resources,
        })).hexdigest()
    entries.sort(key=lambda entry: (normalize('NFKD', entry['name'].casefold()), entry['id']))
    (output / 'catalogue.json').write_bytes(encode({'schema': 1, 'originals': originals, 'addons': entries}))
    if assigned != before:
        with NamedTemporaryFile(dir=registry.parent, prefix='.track-identities-', delete=False) as draft:
            draft.write(encode({'schema': 1, 'identities': assigned}))
            draft.flush()
            os.fsync(draft.fileno())
        try:
            Path(draft.name).replace(registry)
        finally:
            Path(draft.name).unlink(missing_ok=True)
