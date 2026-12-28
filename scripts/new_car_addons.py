"""Prepare new cars with stable native IDs in the staged game tree."""

from pathlib import Path
import re
import struct
import warnings

from addon_identities import CAR_ID
from glide3_mirror_material import refpack

# Runtime catalogue indices remain unsigned and menu tags keep a spare sentinel.
CAPACITY = 96
GUID_PREFIX = b'NFS3WEBADDON'
SLIDE_ROOT = Path('fedata/art/slides')
SLIDE_BYTES = 40 + 640 * 480 * 2
LANGUAGES = {f'fedata.{lang}' for lang in ('eng', 'bri', 'fre', 'ger', 'ita', 'spa', 'swe')}
RUNTIME = {'car.fce', 'carm.fce', 'car00.tga', 'cargar.tga', 'carp.txt',
           'carpsim.txt', 'fedata.fsh', 'dash.qfs', 'cop.fce', 'cop.art',
           'car.bnk', 'scar.bnk', 'ocar.bnk', 'ocard.bnk'} | LANGUAGES
CAR_CLASSIFICATION = re.compile(
    rb'(?im)^Car Classification\(1\)[^\S\r\n]*\r?\n([^\r\n]*)')
CLASS_NAMES = ('A', 'B', 'C')


def warn_performance_class(label, content, catalogue_class):
    values = [value.strip() for value in CAR_CLASSIFICATION.findall(content)]
    if len(values) != 1 or values[0] not in (b'0', b'1', b'2'):
        warnings.warn(f'{label}: expected one Car Classification(1) value (0=A, 1=B, 2=C)',
                      stacklevel=3)
        return
    performance_class = int(values[0])
    if performance_class != catalogue_class:
        warnings.warn(f"{label}: class {CLASS_NAMES[performance_class]} disagrees with "
                      f"FEDATA class {CLASS_NAMES[catalogue_class]}", stacklevel=3)


def synchronize_class(source, grade, original_class, car_id):
    synchronized = {}
    for name, (filename, content) in source.items():
        if name in LANGUAGES:
            if len(content) < 207 or struct.unpack_from('<H', content, 4)[0] != 9:
                raise ValueError(f'{name}: invalid FEDATA version or length')
            before, = struct.unpack_from('<H', content, 10)
            if before != original_class:
                warnings.warn(f'{car_id} {name}: class disagrees with English FEDATA', stacklevel=2)
            content = content[:10] + struct.pack('<H', grade) + content[12:]
        elif name in ('carp.txt', 'carpsim.txt'):
            warn_performance_class(f'{car_id} {name}', content, original_class)
            found = list(CAR_CLASSIFICATION.finditer(content))
            if len(found) != 1 or found[0][1].strip() not in (b'0', b'1', b'2'):
                raise ValueError(f'{name}: cannot synchronize an invalid Car Classification(1) field')
            start, end = found[0].span(1)
            content = content[:start] + re.sub(rb'[012]', str(grade).encode(), content[start:end], count=1) + content[end:]
        synchronized[name] = filename, content
    return synchronized


def validate_geometry(data):
    # A complete model accepts fewer LODs than the HD part merger requires.
    # EA reads triangles relative to each part and permits unused tail bytes.
    if len(data) < 0x1f04:
        raise ValueError('incomplete FCE3 model')
    triangles, vertices, pages = struct.unpack_from('<3I', data, 4)
    parts, = struct.unpack_from('<I', data, 0xf8)
    offsets = struct.unpack_from('<6I', data, 0x10)
    sizes = tuple((triangles if i == 2 else vertices) * stride
                  for i, stride in enumerate((12, 12, 56, 32, 12, 12)))
    if (pages != 1 or not 1 <= parts <= 64 or not triangles or not vertices or
            any(end > len(data) - 0x1f04 for end in (o + s for o, s in zip(offsets, sizes))) or
            any(o + s > following for o, s, following in zip(offsets, sizes, offsets[1:]))):
        raise ValueError('invalid FCE3 table bounds')
    for i in range(parts):
        a, n, t, m = (struct.unpack_from('<I', data, offset + i * 4)[0]
                      for offset in (0x3fc, 0x4fc, 0x5fc, 0x6fc))
        if a + n > vertices or t + m > triangles:
            raise ValueError(f'FCE3 part {i} exceeds its tables')
        for j in range(t, t + m):
            page, *vertex = struct.unpack_from('<4I', data, 0x1f04 + offsets[2] + j * 56)
            if page or max(vertex) >= n:
                raise ValueError(f'FCE3 part {i} has an invalid triangle')


def canonical_texture(data):
    if len(data) < 18:
        raise ValueError('incomplete TGA header')
    width, height, depth, attributes = struct.unpack_from('<HHBB', data, 12)
    start = 18 + data[0]
    stride = width * 4
    end = start + height * stride
    if (data[1:3] != b'\0\2' or width != height or width not in (256, 512) or
            depth != 32 or attributes & 0xc0 or len(data) < end):
        raise ValueError('unsupported car TGA format')
    if data[:12] == b'\0\0\2' + b'\0' * 9 and not attributes & 0x30:
        return data
    brows = range(height - 1, -1, -1) if attributes & 0x20 else range(height)
    rows = [data[start + i * stride:start + (i + 1) * stride] for i in brows]
    if attributes & 0x10:
        rows = [b''.join(row[i:i + 4] for i in range(stride - 4, -1, -4)) for row in rows]
    return b'\0\0\2' + b'\0' * 9 + struct.pack('<HHBB', width, height, depth, attributes & 15) + b''.join(rows)


def remap_fedata(data, car_id):
    if len(data) < 207 or struct.unpack_from('<H', data, 4)[0] != 9:
        raise ValueError('invalid FEDATA version or length')
    klass, game, _, police = struct.unpack_from('<4H', data, 10)
    count, = struct.unpack_from('<H', data, 45)
    if game != 3 or klass > 2 or police > 1 or count != 40:
        raise ValueError('invalid NFS III class, role or FEDATA string count')
    remapped = bytearray(data)
    for i, offset in enumerate(struct.unpack_from('<40I', data, 47)):
        if offset == 0 and i >= 3:
            # Some editors leave optional history entries at zero. Normalize
            # them to one empty string outside the fixed header.
            struct.pack_into('<I', remapped, 47 + i * 4, len(data))
        elif not 206 <= offset < len(data) or data.find(b'\0', offset) < 0:
            raise ValueError('invalid FEDATA string offset')
    remapped.append(0)
    remapped[:4] = car_id.encode('ascii')
    # EA's bonus flag makes the selector grey out locked cars, and the shared
    # flag uses the matching local VIV in IPX instead of distributing CARP.
    struct.pack_into('<H', remapped, 6, 1)
    struct.pack_into('<H', remapped, 20, 1)
    remapped[24:40] = GUID_PREFIX + car_id.encode('ascii')
    return bytes(remapped), klass, police


def loading_slide(sidecar):
    # The loading screen reads one 640 × 480 RGB565 bitmap named back.
    # Bound decompression before entering the same RefPack reader as track QFS.
    if sidecar.stat().st_size > 2 * SLIDE_BYTES:
        raise ValueError('loading.qfs: compressed slide exceeds its size limit')
    payload = sidecar.read_bytes()
    if payload[:2] != b'\x10\xfb' or int.from_bytes(payload[2:5], 'big') != SLIDE_BYTES:
        raise ValueError('loading.qfs: expected a RefPack 640 × 480 slide')
    decoded = refpack(payload)
    header = struct.pack('<4sII4s4sIIHH8x', b'SHPI', SLIDE_BYTES, 1, b'GIMX',
                         b'back', 24, 0x78, 640, 480)
    if not decoded.startswith(header):
        raise ValueError('loading.qfs: expected one SHPI RGB565 back bitmap')
    return payload


def read_new_car(package, spec):
    from car_addons import read_viv
    car_id, serial = (spec.get(key) for key in ('id', 'serial'))
    if not isinstance(car_id, str) or not CAR_ID.fullmatch(car_id):
        raise ValueError('new-car id must be four lowercase ASCII letters or digits')
    if type(serial) is not int or not 50 <= serial <= 255:
        raise ValueError('new-car serial must be a stable number from 50 through 255')
    archive = package / 'CAR.VIV'
    if archive.is_symlink() or not archive.is_file():
        raise ValueError('expected a local CAR.VIV file')
    source = read_viv(archive)
    if not {'car.fce', 'car00.tga', 'carp.txt', 'fedata.eng'} <= source.keys():
        raise ValueError('CAR.VIV lacks a model, texture, CARP or English FEDATA')
    fedata, klass, police = remap_fedata(source['fedata.eng'][1], car_id)
    name_offset, = struct.unpack_from('<I', fedata, 55)
    car_name = fedata[name_offset:fedata.index(0, name_offset)].decode('cp1252', errors='replace').strip()
    return source, {'package': package.name, 'declaredId': car_id, 'serial': serial,
                    'name': car_name or car_id, 'class': klass, 'police': bool(police)}


def stage_new_car(package, source, entry, car_id):
    from car_addons import write_viv, CAR_ROOT, SOUND_BANKS
    serial, klass, police = (entry[key] for key in ('serial', 'class', 'police'))
    accepted, ignored = {}, []
    for name, (_, content) in source.items():
        if name not in RUNTIME:
            ignored.append(name)
            continue
        if name in LANGUAGES:
            content, other_class, other_role = remap_fedata(content, car_id)
            if (other_class, other_role) != (klass, police):
                raise ValueError(f'{name}: class or role disagrees with English FEDATA')
        elif name in ('car.fce', 'carm.fce', 'cop.fce'):
            validate_geometry(content)
        elif name in ('car00.tga', 'cargar.tga'):
            content = canonical_texture(content)
        elif name in ('carp.txt', 'carpsim.txt'):
            warn_performance_class(f"{car_id} ({entry['name']}) {name}", content, klass)
            content, n = re.subn(
                rb'(?im)^(Serial Number\(0\)[^\S\r\n]*\r?\n)[^\r\n]+',
                lambda m: m[1] + str(serial).encode('ascii'), content, count=1)
            if not n:
                raise ValueError(f'{name}: missing serial number')
        elif not content:
            raise ValueError(f'{name}: empty resource')
        accepted[name] = name, content

    # Keep EA's audio fallbacks. The optional slide is a separate visual asset.
    files = {CAR_ROOT / car_id / 'car.viv': write_viv(accepted)}
    entry = {**entry, 'id': car_id, 'effectiveId': car_id,
             'members': sorted(accepted), 'excluded': sorted(ignored)}
    for sidecar in sorted(package.iterdir()):
        if sidecar.name in ('addon.json', 'CAR.VIV') or sidecar.name.startswith('.'):
            continue
        name = sidecar.name.lower()
        if sidecar.is_symlink() or not sidecar.is_file():
            raise ValueError(f'{sidecar.name}: expected a local sidecar file')
        if sidecar.name == 'loading.qfs':
            target = SLIDE_ROOT / f'addon-{car_id}.qfs'
            files[target] = loading_slide(sidecar)
            entry['loadingSlide'] = target.as_posix()
        elif name in SOUND_BANKS:
            files[CAR_ROOT / car_id / name] = sidecar.read_bytes()
        else:
            raise ValueError(f'{sidecar.name}: not a supported new-car sidecar')
    return files, entry


def prepare_new_car(package, spec):
    """Preflight one package before assigning IDs to the collection."""
    source, entry = read_new_car(package, spec)
    return stage_new_car(package, source, entry, entry['declaredId'])
