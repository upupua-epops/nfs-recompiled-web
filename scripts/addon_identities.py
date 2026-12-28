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


def validate_classifications(classifications, assignments):
    if not isinstance(classifications, dict) or not classifications.keys() <= assignments.keys():
        raise ValueError('invalid car classification registry')
    for serial, entry in classifications.items():
        if not isinstance(entry, dict) or type(entry.get('class')) is not int or entry['class'] not in (0, 1, 2):
            raise ValueError(f'serial {serial}: invalid consolidated class')
        history = entry.get('history', [])
        if (not isinstance(history, list) or any(type(grade) is not int or grade not in (0, 1, 2) for grade in history)
                or len(set(history)) != len(history)):
            raise ValueError(f'serial {serial}: invalid car classification history')
        if 'publishedClass' in entry and (type(entry['publishedClass']) is not int or entry['publishedClass'] not in (0, 1, 2)):
            raise ValueError(f'serial {serial}: invalid published class')
        if 'police' in entry and type(entry['police']) is not bool:
            raise ValueError(f'serial {serial}: invalid consolidated role')
        revision, retired = entry.get('revision', 0), entry.get('retiredRevisions', {})
        if (type(revision) is not int or not 0 <= revision <= 65535 or not isinstance(retired, dict)
                or any(grade not in {str(value) for value in history} or type(value) is not int
                       or not 1 <= value <= revision for grade, value in retired.items())):
            raise ValueError(f'serial {serial}: invalid archived class challenge revisions')
        fingerprint = entry.get('physics')
        if fingerprint is not None and (not isinstance(fingerprint, str) or not re.fullmatch('[a-f0-9]{64}', fingerprint)):
            raise ValueError(f'serial {serial}: invalid classified physics fingerprint')


def registry_contents(document):
    if not isinstance(document, dict) or document.get('schema') != 1:
        raise ValueError('unsupported addon identity registry schema')
    assignments = document.get('assignments')
    classifications = document.get('classifications', {})
    validate_assignments(assignments)
    validate_classifications(classifications, assignments)
    return assignments, classifications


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
        else:
            document = {'schema': 1, 'assignments': {}}
        current, recorded = registry_contents(document)
        assignments = current.copy()
        classifications = recorded.copy()
        yield assignments, classifications
        validate_assignments(assignments)
        validate_classifications(classifications, assignments)
        if assignments != current or classifications != recorded:
            payload = {'schema': 1, 'assignments': assignments}
            if classifications:
                payload['classifications'] = classifications
            with NamedTemporaryFile(mode='w', encoding='utf-8', dir=path.parent,
                                    prefix='.addon-identities-', delete=False) as temporary:
                name = Path(temporary.name)
                try:
                    json.dump(payload, temporary, sort_keys=True, indent=2)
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


def seed_registry(path, manifest, retain_classes=False, built_from_registry=None):
    """Reserve IDs from a known-good build before adding conflicting packages."""
    if (not isinstance(manifest, dict) or manifest.get('schema') != 1
            or not isinstance(manifest.get('newCars', {}), dict)):
        raise ValueError('unsupported vehicle-addons manifest')
    rows = manifest.get('newCars', {})
    if not rows:
        return
    if built_from_registry is not None:
        initial_assignments, initial_classes = registry_contents(built_from_registry)
        retain_classes = True
    imported = {}
    classes = {}
    published = json.loads(REFERENCE_PATH.read_text(encoding='utf-8')) if retain_classes else {}
    for car_id, entry in rows.items():
        if not isinstance(entry, dict) or entry.get('id') != car_id or type(entry.get('serial')) is not int:
            raise ValueError(f'invalid newCars manifest entry: {car_id}')
        serial = str(entry['serial'])
        if serial in imported:
            raise ValueError(f'duplicate manifest serial {serial}')
        imported[serial] = car_id
        if retain_classes:
            grade = entry.get('class')
            if type(grade) is not int or grade not in (0, 1, 2):
                raise ValueError(f'{car_id}: expected the published effective class')
            record = {'class': grade, 'reason': 'previously published catalogue', 'history': []}
            if type(entry.get('police')) is bool:
                record['police'] = entry['police']
            if car_id in published and not (car_id == 'a049' and grade == 0):
                record['publishedClass'] = grade
            classification = entry.get('classification')
            if classification is not None:
                if not isinstance(classification, dict) or classification.get('class') != grade:
                    raise ValueError(f'{car_id}: classification must match the effective class')
                record.update(classification)
            elif built_from_registry is not None:
                raise ValueError(f'{car_id}: Docker manifest is missing a classification')
            classes[serial] = record
    validate_assignments(imported)
    with edit_registry(path) as (assignments, classifications):
        for serial, car_id in imported.items():
            if serial in assignments and assignments[serial] != car_id:
                raise ValueError(f'serial {serial} already has effective ID {assignments[serial]}')
            if built_from_registry is not None and initial_assignments.get(serial, car_id) != car_id:
                raise ValueError(f'serial {serial} changed effective ID in the Docker build')
        assignments.update(imported)
        for serial, record in classes.items():
            current = classifications.get(serial)
            if built_from_registry is not None:
                if current != record and current != initial_classes.get(serial):
                    raise ValueError(f'serial {serial} classification changed during the Docker build')
                classifications[serial] = record
            elif current and record['class'] != current['class']:
                raise ValueError(f'serial {serial} already has a different consolidated class')
            else:
                classifications.setdefault(serial, record)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--seed-manifest', type=Path, required=True)
    parser.add_argument('--registry', type=Path, default=Path('inputs') / REGISTRY)
    parser.add_argument('--retain-classes', action='store_true', help='Consolidate classes from a published manifest')
    parser.add_argument('--built-from-registry', type=Path, help='Registry snapshot used for a Docker build')
    args = parser.parse_args()
    try:
        snapshot = json.loads(args.built_from_registry.read_text(encoding='utf-8')) if args.built_from_registry else None
        if args.built_from_registry and snapshot is None:
            raise ValueError('unsupported Docker registry snapshot')
        seed_registry(args.registry, json.loads(args.seed_manifest.read_text(encoding='utf-8')), args.retain_classes, snapshot)
    except (OSError, ValueError) as error:
        parser.exit(1, f'Could not seed addon identity registry: {error}\n')
