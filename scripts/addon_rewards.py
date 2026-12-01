"""Compile the frozen reward policy into bounded, typed conditions for NFS III."""

import hashlib
import json
from pathlib import Path

POLICY_PATH = Path(__file__).with_name('policies') / 'addon-rewards-v1.json'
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


def compile_manifest(entries):
    policy = load_policy()
    lines = ['NFS3-REWARDS-1\t' + policy['version']]
    for car_id, entry in sorted(entries.items()):
        tier, rows = assign(policy, car_id, entry['class'], entry['police'])
        lines.append(f'\t{car_id}\t{len(rows)}\t{tier}')
        lines.extend('\t'.join(map(str, row)) for row in rows)
    return ('\n'.join(lines) + '\n').encode('ascii')
