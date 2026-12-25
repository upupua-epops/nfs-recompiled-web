"""Reserve effective new-car IDs across builds of a private collection."""

import argparse
from contextlib import contextmanager
import fcntl
import json
import os
from pathlib import Path
import re
from tempfile import NamedTemporaryFile

from addon_rewards import REFERENCE_PATH, model_name

REGISTRY = 'addon-identities.json'
CAR_ID = re.compile(r'[a-z0-9]{4}')


def validate_assignments(assignments):
    if not isinstance(assignments, dict) or any(
            not re.fullmatch(r'[1-9][0-9]{1,2}', serial) or not 50 <= int(serial) <= 255
            or not isinstance(car_id, str) or not CAR_ID.fullmatch(car_id)
            for serial, car_id in assignments.items()):
        raise ValueError('invalid serial or effective ID in addon identity registry')
    if len(set(assignments.values())) != len(assignments):
        raise ValueError('duplicate effective ID in addon identity registry')


@contextmanager
def edit_registry(path):
    # Lock a separate inode. Replacing the JSON must not release the lock
    # or let a second build read a stale snapshot.
    lock = os.open(path.with_suffix('.lock'), os.O_RDWR | os.O_CREAT | os.O_NOFOLLOW, 0o600)
    with os.fdopen(lock, 'rb') as stream:
        fcntl.flock(stream, fcntl.LOCK_EX)
        if path.is_symlink() or (path.exists() and not path.is_file()):
            raise ValueError(f'{path}: expected a private regular registry file')
        if path.exists():
            document = json.loads(path.read_text(encoding='utf-8'))
            if not isinstance(document, dict) or document.get('schema') != 1:
                raise ValueError(f'{path}: unsupported addon identity registry schema')
            current = document.get('assignments')
        else:
            current = {}
        validate_assignments(current)
        assignments = current.copy()
        yield assignments
        validate_assignments(assignments)
        if assignments != current:
            with NamedTemporaryFile(mode='w', encoding='utf-8', dir=path.parent,
                                    prefix='.addon-identities-', delete=False) as temporary:
                name = Path(temporary.name)
                try:
                    json.dump({'schema': 1, 'assignments': assignments}, temporary,
                              sort_keys=True, indent=2)
                    temporary.write('\n')
                    temporary.flush()
                    os.fsync(temporary.fileno())
                    os.replace(name, path)
                finally:
                    name.unlink(missing_ok=True)


def resolve(entries, stock_ids, assignments):
    reference = json.loads(REFERENCE_PATH.read_text(encoding='utf-8'))
    published = {(model_name(row['name']), row['police']): car_id
                 for car_id, row in reference.items()}
    assigned = set(assignments.values())
    if collision := stock_ids & assigned:
        raise ValueError(f'addon identity registry overlaps an original ID: {min(collision)}')
    occupied = stock_ids | reference.keys() | assigned
    ordered = sorted(entries, key=lambda entry: entry['serial'])
    for entry in ordered:
        serial = str(entry['serial'])
        current = assignments.get(serial)
        required = published.get((model_name(entry['name']), entry['police']))
        if current and ((required and current != required) or (current in reference and current != required)):
            raise ValueError(f'{entry["package"]}: serial {serial} conflicts with a published reward ID')
        if not current and required:
            if required in stock_ids or required in assigned:
                raise ValueError(f'{entry["package"]}: published reward ID {required} already belongs to another car')
            assignments[serial] = required
            assigned.add(required)

    # Give all available declared IDs priority over automatically chosen IDs.
    for entry in ordered:
        serial, declared = str(entry['serial']), entry['declaredId']
        if serial not in assignments and declared not in occupied:
            assignments[serial] = declared
            occupied.add(declared)
    fallback = (f'z{number:03d}' for number in range(1000))
    for entry in ordered:
        serial = str(entry['serial'])
        if serial not in assignments:
            car_id = next(candidate for candidate in fallback if candidate not in occupied)
            assignments[serial] = car_id
            occupied.add(car_id)


def seed_registry(path, manifest):
    """Reserve IDs from a known-good build before adding conflicting packages."""
    if (not isinstance(manifest, dict) or manifest.get('schema') != 1
            or not isinstance(manifest.get('newCars', {}), dict)):
        raise ValueError('unsupported vehicle-addons manifest')
    rows = manifest.get('newCars', {})
    if not rows:
        return
    imported = {}
    for car_id, entry in rows.items():
        if not isinstance(entry, dict) or entry.get('id') != car_id or type(entry.get('serial')) is not int:
            raise ValueError(f'invalid newCars manifest entry: {car_id}')
        serial = str(entry['serial'])
        if serial in imported:
            raise ValueError(f'duplicate manifest serial {serial}')
        imported[serial] = car_id
    validate_assignments(imported)
    with edit_registry(path) as assignments:
        for serial, car_id in imported.items():
            if serial in assignments and assignments[serial] != car_id:
                raise ValueError(f'serial {serial} already has effective ID {assignments[serial]}')
        assignments.update(imported)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--seed-manifest', type=Path, required=True)
    parser.add_argument('--registry', type=Path, default=Path('inputs') / REGISTRY)
    args = parser.parse_args()
    try:
        seed_registry(args.registry, json.loads(args.seed_manifest.read_text(encoding='utf-8')))
    except (OSError, ValueError) as error:
        parser.exit(1, f'Could not seed addon identity registry: {error}\n')
