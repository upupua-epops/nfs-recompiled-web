#!/usr/bin/env python3
"""Run the native baseline once per control and archive the first PC witnesses."""
import argparse
import json
from pathlib import Path
import sys
from tempfile import mkdtemp
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'net4g6d3'))
from run_existing import ASSETS, NODE, ROOT, digest, run


def witnesses(archive, variant, count, exit_code):
    if not archive.is_file():
        return {'status': 'INFRASTRUCTURE_ERROR', 'machines': []}
    with ZipFile(archive) as traces:
        result = json.loads(traces.read('result.json'))
        machines = []
        for index in range(count):
            path = f'N4D5B{index}.log'
            lines = traces.read(path).decode().splitlines() if path in traces.namelist() else []
            pc = [json.loads(line.removeprefix('NET4G6D4 ')) for line in lines
                  if line.startswith('NET4G6D4 ')]
            samples = [json.loads(line.removeprefix('NET4D1B-E2A ')) for line in lines
                       if line.startswith('NET4D1B-E2A ')]
            machines.append(dict(index=index, pc=pc, samples=samples))
    if variant == 'loading':
        stops = all(len(m['pc']) >= 3 and
                    [p['pc'] for p in m['pc'][-3:]] == [0x49ACDB, 0x49BAC9, 0x431A20] and
                    m['pc'][-1]['videoTarget'] == 0 for m in machines)
        matches = exit_code == 1 and stops
    else:
        worker = variant == 'worker'
        guards = all(
            (0x41D7E4 in [p['pc'] for p in m['pc']]) == worker and
            any(p['pc'] == 0x4C5602 and p['edx'] == 64 and p['eax'] == 0 for p in m['pc']) and
            0x4C56C7 not in [p['pc'] for p in m['pc']] and
            bool(m['samples']) and m['samples'][-1]['consumer'] == 0 and
            m['samples'][-1]['producer'] == 4 for m in machines)
        coverage = result.get('preparationComponentPassed') and not result.get('nativeRuntime8Reached')
        matches = exit_code == 2 and guards and coverage
    if not result.get('fullStartComplete'):
        status = 'BOOTSTRAP_ERROR'
    else:
        status = 'REACHABILITY_BLOCKED' if matches else 'UNCLASSIFIED'
    return dict(status=status, startComplete=result.get('fullStartComplete'),
                originalStartLinks=result.get('completedLinks'), machines=machines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path)
    parser.add_argument('fixture', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    folder = args.output.resolve()
    folder.mkdir(parents=True, exist_ok=False)
    scratch = Path(mkdtemp(prefix='net4g6d4-native-', dir=ROOT / 'local'))
    js = args.build.resolve() / 'net4e2a_loading.js'
    core = json.loads((js.parent / 'net4d1-inputs.json').read_text())['coreSHA256']
    cases = (('none', 2), ('worker', 2), ('worker', 4), ('loading', 2), ('loading', 4))
    results = []
    for variant, count in cases:
        label = f'{variant}-n{count}'
        native_output = scratch / label
        argv = [str(NODE), 'scripts/run-net4e2a-bootstrap.cjs', str(js), str(args.fixture.resolve()),
                ASSETS, str(native_output), str(count), 'C', '1', 'runtime', 'request-first']
        row = run((label, argv, {'NET4E2A_BOOTSTRAP': variant},
                   native_output, js.with_suffix('.wasm')), folder)
        row['jsSHA256'] = digest(js)
        row['coreSHA256'] = core
        row.update(witnesses(folder / (label + '.zip'), variant, count, row['exit']))
        results.append(row)
        (folder / 'results.json').write_text(json.dumps(results, indent=2) + '\n')
        print(label, row['exit'], row['status'], flush=True)
    # A represented negative is evidence of a blocked baseline. Keep a nonzero exit.
    return 2 if all(row['status'] == 'REACHABILITY_BLOCKED' for row in results) else 1


if __name__ == '__main__':
    raise SystemExit(main())
