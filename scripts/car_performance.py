"""Deterministic physics estimates anchored to the verified EA disc vehicles."""

from hashlib import sha256
import json
import math
from pathlib import Path
import re
from statistics import median
import struct
import warnings


VERSION = 'nfs3-performance-v1'
REFERENCES = (
    ('diab', 'elni', 'fm50', 'jxjr', 'merc', 'scig'),
    ('corv', 'cout', 'f355'),
    ('amd7', 'jxk8', 'sl60'),
)
DIMENSIONS = ('launch', 'rolling', 'sustained', 'braking', 'cornering')
WEIGHTS = (.24, .19, .20, .17, .20)
FIELDS = re.compile(rb'(?m)^[^\r\n]+\((\d+)\)[^\S\r\n]*\r?\n([^\r\n]*)')
PHYSICS = ('carp.txt', 'carpsim.txt')
IDENTITY_OR_CAMERA = {0, 1, 56}


def fields(content):
    values = {}
    for match in FIELDS.finditer(content):
        number, data = match.groups()
        number = int(number)
        if number in IDENTITY_OR_CAMERA:
            continue
        if number in values:
            raise ValueError(f'duplicate CARP parameter {number}')
        try:
            row = tuple(float(token) for token in data.split(b',') if token.strip())
        except ValueError as exc:
            raise ValueError(f'non-numeric CARP parameter {number}') from exc
        if not row or any(not math.isfinite(value) for value in row):
            raise ValueError(f'missing or non-finite CARP parameter {number}')
        values[number] = tuple(0.0 if value == 0 else value for value in row)
    return values


def physics_inputs(members):
    return {name: fields(members[name][1]) for name in PHYSICS if name in members}


def digest(data):
    stable = json.dumps(data, sort_keys=True, separators=(',', ':'), allow_nan=False)
    return sha256(stable.encode('ascii')).hexdigest()


def physical_fingerprint(members, data):
    # FCE3 half dimensions establish the collision envelope. Mesh triangles,
    # textures, normals, dummy lights and livery do not enter this fingerprint.
    bounds = {}
    for name in ('car.fce', 'carm.fce', 'cop.fce'):
        if name in members:
            content = members[name][1]
            if len(content) < 0x34:
                raise ValueError(f'{name}: incomplete physical dimensions')
            dimensions = tuple(0.0 if value == 0 else value for value in struct.unpack_from('<3f', content, 0x28))
            if name == 'car.fce' or dimensions != bounds.get('car.fce'):
                bounds[name] = dimensions
    if any(not math.isfinite(value) for dimensions in bounds.values() for value in dimensions):
        raise ValueError('non-finite FCE collision dimensions')
    # Keep explicit holes in a CARP array distinct from omitted commas.
    gaps = {}
    for name in data:
        missing = {}
        for key, value in FIELDS.findall(members[name][1]):
            index = int(key)
            if index in IDENTITY_OR_CAMERA:
                continue
            slots = [i for i, token in enumerate(value.split(b',')) if not token.strip()]
            if slots:
                missing[index] = slots
        if missing:
            gaps[name] = missing
    return digest({'performance': data, 'arrayGaps': gaps, 'collisionBounds': bounds})


def parse_override(override):
    if override is None:
        return None
    if not isinstance(override, dict) or override.keys() - {'class', 'reason', 'physicsSha256'}:
        raise ValueError('classificationOverride must contain class, reason and optional physicsSha256')
    grade, reason, binding = (override.get(key) for key in ('class', 'reason', 'physicsSha256'))
    if grade not in ('A', 'B', 'C') or not isinstance(reason, str) or not 8 <= len(reason.strip()) <= 300:
        raise ValueError('classificationOverride needs class A/B/C and a reason of 8–300 characters')
    if binding is not None and (not isinstance(binding, str) or not re.fullmatch('[a-f0-9]{64}', binding)):
        raise ValueError('classificationOverride.physicsSha256 must be a lowercase SHA-256')
    return 'ABC'.index(grade), reason.strip(), binding


def assign(scale, members, entry, prior, override):
    data = physics_inputs(members)
    fingerprint = physical_fingerprint(members, data)
    car_id = entry['id']
    if prior and prior.get('police', entry['police']) != entry['police']:
        raise ValueError(f'{car_id}: role changed for a consolidated ID; use a new ID and serial for the new role')
    choice = parse_override(override)
    if choice:
        grade, reason, binding = choice
        reviews_new_assignment = prior and (grade != prior['class'] or prior.get('physics') != fingerprint)
        if binding not in (fingerprint, None) or (reviews_new_assignment and binding is None):
            warnings.warn(f'{car_id}: override does not review current physics {fingerprint}', stacklevel=2)
            choice = None
    try:
        prediction = scale.classify(data)
    except ValueError as error:
        if not choice and prior is None:
            raise ValueError(f'physics cannot be assessed: {error}. Review {fingerprint} and provide classificationOverride') from error
        warnings.warn(f'{car_id}: physics cannot be assessed: {error}', stacklevel=2)
        prediction = {'class': None, 'error': str(error)}
    assessment = {**prediction, 'physics': fingerprint, 'policy': VERSION}
    if prior is None:
        grade, reason = choice[:2] if choice else (assessment['class'], 'automatically assessed against factory cars')
        record = {'class': grade, 'physics': fingerprint, 'policy': VERSION, 'reason': reason, 'history': []}
    else:
        record = prior.copy()
        if choice:
            grade, reason = choice[:2]
            history = record.get('history', [])
            if grade != record['class']:
                retired = record['class']
                if retired not in history:
                    history = [*history, retired]
                revision = record.get('revision', 0) + 1
                record['revision'] = revision
                record['retiredRevisions'] = {**record.get('retiredRevisions', {}), str(retired): revision}
            record.update({'class': grade, 'physics': fingerprint, 'policy': VERSION, 'reason': reason, 'history': history})
        elif not record.get('physics') or assessment['class'] == record['class']:
            record.update({'physics': fingerprint, 'policy': VERSION})
    record['police'] = entry['police']
    if prior and prior.get('physics') != fingerprint and prior.get('physics'):
        proposed = 'ABC'[assessment['class']] if assessment['class'] is not None else 'unavailable'
        warnings.warn(f"{car_id}: physical parameters changed ({fingerprint}), assessment "
                      f"{proposed}, consolidated class {'ABC'[record['class']]}", stacklevel=2)
    return record, {**assessment, 'pending': record['physics'] != fingerprint}


def first(data, key, minimum, maximum):
    value = data.get(key, (0,))[0]
    if not minimum <= value <= maximum:
        raise ValueError(f'CARP parameter {key} outside {minimum}–{maximum}')
    return value


def drivetrain(data, automatic):
    rpm_key, ratio_key, efficiency_key, final_key = (76, 77, 78, 79) if automatic else (7, 8, 9, 11)
    if rpm_key not in data or ratio_key not in data:
        return ()
    final = first(data, final_key, 0.5, 15)
    gears = []
    count_key = 75 if automatic else 3
    count = min(8, int(data.get(count_key, (8,))[0]))
    for index, (rpm, ratio) in enumerate(zip(data[rpm_key][:count], data[ratio_key][:count])):
        if index < 2 or rpm <= 0 or ratio <= 0:
            continue
        efficiencies = data.get(efficiency_key, ())
        efficiency = efficiencies[index] if index < len(efficiencies) else .9
        if not .3 <= efficiency <= 1.2 or rpm > 1000 or ratio > 16:
            continue
        gears.append((rpm, ratio * efficiency * final))
    return gears


def wheel_radius(data):
    radii = []
    for key in (35, 36):
        size = data.get(key, (65535.,))
        if size == (65535.,):  # NFS III's unspecified size.
            radii.append(.32)
            continue
        if len(size) != 3:
            raise ValueError(f'CARP tyre size {key} cannot be interpreted')
        width, profile, rim = size
        radius = width * profile / 100000 + rim * .0127
        if not .17 <= radius <= .75:
            raise ValueError(f'CARP tyre size {key} cannot be interpreted')
        radii.append(radius)
    return sum(radii) / len(radii)


def measure(data):
    mass = first(data, 2, 250, 6000)
    redline = first(data, 13, 900, 16000)
    rpm_floor = first(data, 12, 400, redline)
    cap = min(first(data, 14, 15, 200), first(data, 15, 15, 200))
    brake = first(data, 18, 3, 35)
    lateral = first(data, 30, .5, 10)
    aero = first(data, 31, 0, .03)
    balance = first(data, 25, 0, 1)
    torque = data.get(10, ())
    if len(torque) < 4 or not 15 <= max(torque) <= 4000:
        raise ValueError('CARP torque curve cannot be interpreted')
    radius = wheel_radius(data)
    grip = lateral * (1 - .35 * abs(2 * balance - 1)) * (1 + 72 * aero)
    traction = min(13., max(4., 2.5 * grip))

    def acceleration(speed, gears):
        tire_force = 0.
        for rpm_per_speed, drive_ratio in gears:
            rpm = max(rpm_floor, rpm_per_speed * speed)
            if rpm > redline:
                continue
            low, fraction = divmod(min(rpm / 256, len(torque) - 1), 1)
            index = int(low)
            engine_torque = torque[index] * (1 - fraction) + torque[min(index + 1, len(torque) - 1)] * fraction
            tire_force = max(tire_force, drive_ratio * engine_torque / radius)
        return min(traction, tire_force / mass) - .15 - .43 * speed * speed / mass

    def run(gears):
        launch, rolling, sustained = [], [], 0.
        for step in range(1, int(cap * 2) + 1):
            speed = step / 2
            pull = max(0., acceleration(speed, gears))
            if pull > 0:
                sustained = speed
            if speed <= 80 / 3.6:
                launch.append(pull)
            if 80 / 3.6 < speed <= 145 / 3.6:
                rolling.append(pull)
        # Gaps above the reachable speed count as zero in the rolling interval.
        return sum(launch) / 44, sum(rolling) / 36, sustained

    manual, automatic = drivetrain(data, False), drivetrain(data, True)
    builds = [run(gears) for gears in (manual, automatic) if gears]
    if not builds:
        raise ValueError('CARP lacks a usable forward gearset')
    propulsion = tuple(sum(values) / len(values) for values in zip(*builds))
    return (*propulsion, brake, grip)


def metrics(data):
    estimates = [measure(fields) for fields in data.values()]
    if not estimates:
        raise ValueError('CARP is required to classify the vehicle')
    # Give both native physics variants a vote when CARPSIM is supplied.
    return tuple(round(sum(values) / len(values), 6) for values in zip(*estimates))


def percentile(values, proportion):
    ordered = sorted(values)
    position = (len(ordered) - 1) * proportion
    lower = int(position)
    fraction = position - lower
    return ordered[lower] * (1 - fraction) + ordered[min(lower + 1, len(ordered) - 1)] * fraction


class ReferenceScale:
    def __init__(self, groups):
        all_cars = [car for cars in groups for car in cars.values()]
        self.bounds = []
        for values in zip(*all_cars):
            low, high = percentile(values, .20), percentile(values, .80)
            self.bounds.append((low, max(high - low, abs(low) * .10, .01)))
        centers = tuple(median(self.score(car) for car in cars.values()) for cars in groups)
        if not centers[0] > centers[1] > centers[2]:
            raise ValueError(f'{VERSION}: factory reference scores are not ordered A > B > C: {centers}')
        self.cutoffs = ((centers[0] + centers[1]) / 2, (centers[1] + centers[2]) / 2)
        self.references = {car: (grade, values) for grade, cars in enumerate(groups) for car, values in cars.items()}

    def score(self, values):
        normalized = (min(2., max(-1., (value - low) / span))
                      for value, (low, span) in zip(values, self.bounds))
        return round(sum(weight * value for weight, value in zip(WEIGHTS, normalized)), 6)

    def grade(self, score):
        return sum(score < cutoff for cutoff in self.cutoffs)

    def classify(self, data):
        values = metrics(data)
        score = self.score(values)
        return {'class': self.grade(score), 'score': score,
                'dimensions': dict(zip(DIMENSIONS, values)),
                'margin': round(min(abs(score - cutoff) for cutoff in self.cutoffs), 6)}


def factory_scale(disc):
    from car_addons import read_viv
    model_root = Path(disc) / 'GAMEDATA/CARMODEL'
    return ReferenceScale(tuple({car: metrics(physics_inputs(read_viv(model_root / car.upper() / 'CAR.VIV')))
                                for car in cars} for cars in REFERENCES))
