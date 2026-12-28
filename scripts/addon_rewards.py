"""Compile the frozen reward policy into bounded, typed conditions for NFS III."""

import hashlib
import json
from pathlib import Path
import re
import unicodedata

POLICY_PATH = Path(__file__).with_name('policies') / 'addon-rewards-v1.json'
REFERENCE_PATH = POLICY_PATH.with_name('addon-rewards-d1f8075.json')
MANIFEST = Path('addon-rewards.tsv')


def load_policy():
    return json.loads(POLICY_PATH.read_text(encoding='utf-8'))


def assign(policy, car_id, klass, police):
    """Each draw depends only on the permanent identity and a frozen namespace."""
    group = 'ABC'[klass] + ('-police' if police else '-civil')
    seed = f'{policy["version"]}\0{car_id}\0{group}\0'.encode('ascii')

    def pick(label, size):
        digest = hashlib.sha256(seed + label.encode('ascii')).digest()
        return int.from_bytes(digest, 'big') % size

    weights = policy['weights']
    draw = pick('tier', sum(weights))
    tier = next(i for i in range(len(weights)) if draw < sum(weights[:i + 1]))
    templates = policy['groups'][group][tier]
    template = templates[pick('template', len(templates))]
    clauses = policy['bases'].get(group, []) + template
    defaults = policy['defaults']
    rows = []
    for index, clause in enumerate(clauses):
        event = clause['event']
        if event == 'T':
            rows.append(('T', 0, clause['trophy'], 0, 0, 0, 1))
            continue
        modes = sum(1 << mode for mode in clause.get('modes', defaults['modes']))
        tracks = (1 << len(policy['tracks'])) - 1
        if 'track' in clause:
            pool = policy['pools'][clause['track']]
            tracks = 1 << pool[pick(f'clause-{index}-track', len(pool))]
        skill = sum(1 << level for level in defaults['skills']) if 'skill' not in clause else 1 << clause['skill']
        variants = sum(1 << variant for variant in defaults['variants'])
        if 'variant' in clause:
            pool = policy['variantPools'][clause['variant']]
            variants = 1 << pool[pick(f'clause-{index}-variant', len(pool))]
        rank = clause.get('rank', defaults['rank']) if event == 'F' else 0
        rows.append((event, modes, tracks, skill, variants, rank, clause.get('count', defaults['count'])))
    if not rows:
        raise ValueError('reward policy produced an empty requirement')
    return tier, rows


def model_name(name):
    return ' '.join(unicodedata.normalize('NFKC', name).casefold().split())


def new_conditions(car_id, klass, police):
    # 128 * 127 * 15 * 15 combinations exceed 36**4. Partition the
    # two masks by the Hometown bit so even unordered clauses are unique.
    # The multiplier is coprime to the product and spreads sequential IDs.
    value = (int(car_id, 36) * 65537 + 13579) % (128 * 127 * 15 * 15)
    value, first_tracks = divmod(value, 128)
    value, second_tracks = divmod(value, 127)
    second_variants, first_variants = divmod(value, 15)
    event, modes = ('Q', 8) if police else ('F', 1)
    rank = 0 if police else (1, 3, 4)[klass]
    count = (2, 1, 1)[klass]
    first_tracks = 2 * first_tracks + 1
    second_tracks = 2 * (second_tracks + 1)
    if count == 2:
        # A singleton could never reach two distinct circuits. Keep that
        # circuit mandatory by adding exactly one, in the same track pool.
        if first_tracks == 1:
            first_tracks |= 2
        if second_tracks.bit_count() == 1:
            second_tracks |= 2 if second_tracks == 128 else second_tracks << 1
    return 2 - klass, [
        (event, modes, first_tracks, 2 if klass == 0 else 3, first_variants + 1, rank, count),
        (event, modes, second_tracks, 3 if klass == 2 else 2, second_variants + 1, rank, count),
    ]


def compile_manifest(entries):
    reference = json.loads(REFERENCE_PATH.read_text(encoding='utf-8'))
    published = {(model_name(row['name']), row['police']): car_id for car_id, row in reference.items()}
    lines = ['NFS3-REWARDS-1\tnfs3-addon-rewards-v1']
    for car_id, entry in sorted(entries.items()):
        if not re.fullmatch('[a-z0-9]{4}', car_id):
            raise ValueError(f'invalid reward ID {car_id}')
        identity = model_name(entry['name']), entry['police']
        baseline = reference.get(car_id)
        classification = entry.get('classification', {})
        history = classification.get('history', [])
        original_class = classification.get('publishedClass')
        if baseline:
            if identity != (model_name(baseline['name']), baseline['police']):
                raise ValueError(f'{car_id} is reserved for {baseline["name"]}')
            if car_id == 'a049' and entry.get('class') == 0:
                tier, rows = new_conditions(car_id, 0, True)
            elif history and entry['class'] != original_class:
                tier, rows = new_conditions(car_id, entry['class'], entry['police'])
            else:
                tier, rows = baseline['tier'], baseline['clauses']
        else:
            if identity in published:
                raise ValueError(f'{entry["name"]} must keep its published ID {published[identity]}')
            tier, rows = new_conditions(car_id, entry['class'], entry['police'])
        lines.append(f'\t{car_id}\t{len(rows)}\t{tier}')
        lines.extend('\t'.join(map(str, row)) for row in rows)
        for old_class in history:
            if old_class == entry['class']:
                continue
            if baseline and old_class == original_class:
                label, old_tier, old_clauses = 'P', baseline['tier'], baseline['clauses']
            else:
                label = 'ABC'[old_class]
                old_tier, old_clauses = new_conditions(car_id, old_class, entry['police'])
            revision = classification.get('retiredRevisions', {}).get(str(old_class), 1)
            lines.append(f'~\t{car_id}\t{label}\t{revision}\t{len(old_clauses)}\t{old_tier}')
            lines.extend('\t'.join(map(str, row)) for row in old_clauses)
    return ('\n'.join(lines) + '\n').encode('ascii')
