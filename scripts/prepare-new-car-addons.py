#!/usr/bin/env python3
"""Copy the reviewed collection to the optional local add-on directory."""

import argparse
import itertools
import json
from pathlib import Path
import shutil
import sys

from modern_inputs import PROJECT
from car_addons import SOUND_BANKS
from new_car_addons import prepare_new_car


# Appending cars to this mapping never renumbers an existing ID. Archive
# variants, names and optional resources are resolved per pack, without
# running the included installers, switches or registry files.
PACKS = {
    'a001': ('Datsun 240Z', 'realistic performance/car.viv'),
    'a002': ('Honda S2000', 'car.viv'),
    'a003': ('Toyota Supra RZ', 'SUPR/CAR.VIV'),
    'a004': ('Porsche 911 Carrera S', 'car.viv'),
    'a005': ('Lamborghini Murcielago', 'car.viv'),
    'a006': ('Aston Martin DBS', 'CAR.VIV'),
    'a007': ('Ferrari 456M GT HD', 'car.viv'),
    'a008': ('Italdesign Nazca C2 HD', 'GAMEDATA/CARMODEL/NAZC/CAR.VIV'),
    'a009': ('Ferrari F50', 'FF50/CAR.VIV'),
    'a010': ('McLaren F1', 'MCF1/CAR.VIV'),
    'a011': ('Lotus Elise GT1', 'GameData/CarModel/lgt1/car.viv'),
    'a012': ('Ford GT40', 'car.viv'),
    'a013': ('Ferrari F40', 'ff40.viv'),
    'a014': ('Jaguar XJ220', 'JAGR/CAR.VIV'),
    'a015': ('Bugatti EB110 SS', 'CAR.VIV'),
    'a016': ('Koenigsegg CCX', 'car.viv'),
    'a017': ('360 Modena', 'car.viv'),
    'a018': ('Aston Martin V12 Vanquish', 'car.viv'),
    'a019': ('De Tomaso Mangusta', 'CAR.VIV'),
    'a020': ('De Tomaso Pantera', 'car.viv'),
    'a021': ('Delorean DMC-12', 'CAR.VIV'),
    'a022': ('Dodge Charger (The Fast And The Furious)', 'car.viv'),
    'a023': ('Dodge Viper SRT10', 'car.viv'),
    'a024': ('Ferrari Enzo', 'car.viv'),
    'a025': ('Ferrari Testarossa', 'Ftes.viv'),
    'a026': ('Ford Falcon EL', 'FFAL/CAR.VIV'),
    'a027': ("Ford Thunderbird '00", 'CAR.VIV'),
    'a028': ('Ford Thunderbird Tombstone', 'tmbs/car.viv'),
    'a029': ('Gemballa F355', 'car.viv'),
    'a030': ('HSV VT GTS', 'CAR.VIV'),
    'a031': ('Hennessey Venom 650R', 'CAR.VIV'),
    'a032': ('Hummer H2', 'car.viv'),
    'a033': ('Jaguar X100 HD', 'JXKR/CAR.VIV'),
    'a034': ('Lamborghini 400 GT Flying Star II Concept', 'car.viv'),
    'a035': ('Lamborghini Espada 400 GTE', 'car.viv'),
    'a036': ('Lamborghini Miura P400 SV', 'car.viv'),
    'a037': ('Lister Storm HD', 'CAR.VIV'),
    'a038': ('Lotus Esprit V8', 'CAR.VIV'),
    'a039': ('Maserati Merak', 'car.viv'),
    'a040': ('Maserati Shamal', 'CAR.VIV'),
    'a041': ('Mercury Cougar Eliminator', 'car.viv'),
    'a042': ('Mosler MT900', 'car.viv'),
    'a043': ('Spectre R42 HD', 'CAR.VIV'),
    'a044': ('AM DB7 pursuit HD', 'GAMEDATA/CARMODEL/ACOP/CAR.VIV'),
    'a045': ('Dodge Charger pursuit', 'car.viv'),
    'a046': ('Dodge Viper GTS pursuit', 'car.viv'),
    'a047': ('HSV VT GTS (Pursuit)', 'GAMEDATA/CARMODEL/HCOP/CAR.VIV'),
    'a048': ('Lamborghini Countach pursuit', 'GAMEDATA/CARMODEL/CCOP/CAR.VIV'),
    'a049': ('Porsche pursuit', 'car.viv'),
}
CAREER = {'a009': 'ea:1', 'a010': 'ea:2', 'a013': 'ea:4', 'a044': 'ea:8', 'a046': 'ea:16'}


def assignments():
    # Each tier covers all eight originally playable tracks, cycling through
    # the native combinations of difficulty, direction and mirroring.
    # The explicit ID order makes the assignment independent of installed cars.
    events = (f'win:{track}:{skill}:{reverse}:{mirror}'
              for mirror, reverse, skill in itertools.product(range(2), repeat=3)
              for track in range(8))
    return {car_id: CAREER[car_id] if car_id in CAREER else next(events) for car_id in PACKS}


def prepare(source, destination):
    folders = {p.name.strip(): p for p in source.iterdir() if p.is_dir()}
    unknown = folders.keys() - {name for name, _ in PACKS.values()}
    for name in sorted(unknown):
        print(f'Skipped unreviewed package: {name}', file=sys.stderr)
    rewards = assignments()
    # Validate using a disposable tree before adding anything to inputs/addons.
    from tempfile import TemporaryDirectory
    with TemporaryDirectory(prefix='new-car-addons-', dir=destination.parent) as temp:
        staging = Path(temp)
        installed = []
        for car_id, (name, item) in PACKS.items():
            if name not in folders:
                print(f'Skipped missing package: {name}', file=sys.stderr)
                continue
            archive = folders[name] / item
            package = staging / car_id
            package.mkdir()
            shutil.copyfile(archive, package / 'CAR.VIV')
            for bank in archive.parent.iterdir():
                if bank.name.lower() in SOUND_BANKS and bank.is_file() and not bank.is_symlink():
                    shutil.copyfile(bank, package / bank.name.lower())
            spec = {'schema': 1, 'type': 'new-car', 'id': car_id, 'serial': 63 + int(car_id[1:]),
                    'reward': rewards[car_id]}
            (package / 'addon.json').write_text(json.dumps(spec, indent=2) + '\n', encoding='utf-8')
            try:
                _, entry = prepare_new_car(package, spec)
            except ValueError as error:
                raise ValueError(f'{name}/{item}: {error}') from error
            target = destination / car_id
            if target.exists() or target.is_symlink():
                raise ValueError(f'{target} already exists')
            installed.append((package, target, entry, name, item))
        destination.mkdir(parents=True, exist_ok=True)
        for package, target, entry, name, item in installed:
            package.rename(target)
            print(f'{entry["id"]} {entry["reward"]} {name}/{item}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('--destination', type=Path, default=PROJECT / 'inputs/addons')
    args = parser.parse_args()
    try:
        prepare(args.source.resolve(), args.destination.resolve())
    except (OSError, ValueError) as error:
        parser.exit(1, f'{error}\n')
