#!/usr/bin/env python3
"""Run retained unmodified suites with fresh outputs and archive their evidence."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import subprocess
from tempfile import mkdtemp
import time
from zipfile import ZIP_DEFLATED, ZipFile


ROOT = Path(__file__).resolve().parents[2]
SDK = Path(os.environ.get('NFS_EMSDK', ROOT / '.build-tools/emsdk'))
NODE = SDK / 'node/24.19.0_64bit/bin/node'
ASSETS = 'local/web-data-glide3-five-fog-v1'


def digest(path):
    with Path(path).open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def jobs(suite, scratch):
    if suite == 'cpu':
        p = 'build/web-net4g6b-v1'
        builds = [f'{p}/web_{name}_test' for name in (
            'vm_admission', 'pause_input', 'glide3_threads', 'net1_guest', 'net3_role',
            'net2a_lobby', 'config', 'storage', 'fog', 'video',
        )]
        builds += [
            'build/net4g5c-components-v1/net4s2_guards',
            'build/net4g5c-components-v1/net4s2_baseline_guards',
        ]
        for build in builds:
            yield Path(build).name, [str(NODE), build + '.js'], {}, None, build + '.wasm'
        return
    if suite == 'native':
        for label, variant, n, suffix in (
            ('worker-n2', 'worker', 2, 'final-v1'),
            ('worker-n4', 'worker', 4, 'final-v1'),
            ('loading-ui-n2', 'loading', 2, 'native-ui-v1'),
        ):
            js = f'build/net4e2a-harness-{suffix}/net4e2a_loading.js'
            folder = scratch / label
            yield label, [str(NODE), 'scripts/run-net4e2a-bootstrap.cjs', js,
                          f'build/net4e2a-fixture-{suffix}', ASSETS,
                          str(folder), str(n), 'C', '1', 'runtime', 'request-first'], {
                              'NET4E2A_BOOTSTRAP': variant,
                          }, folder, js.removesuffix('.js') + '.wasm'
        return
    if suite == 'transport':
        yield 'g6a-transport-and-legacy', [str(NODE), '--test',
               'tests/net4g6a_relay.cjs', 'tests/net1_relay.cjs',
               'tests/net3_role_relay.cjs', 'tests/net4a_relay.cjs',
               'tests/net4d1_relay_profile.cjs'], {}, None, None
        return
    references = ROOT / 'local/net4g6b-review-v1'
    endpoints = json.loads((references / 'n4-n8/components-results.json').read_text())
    if suite == 'middle':
        rows = [(row, str(n), f'N{n}-' + row['name'].removeprefix('N4-'))
                for n in (5, 6, 7) for row in endpoints if row['command'][8] == '4']
    else:
        candidate = json.loads((references / 'candidate/components-results.json').read_text())
        rows = [(row, row['command'][8], row['name']) for row in candidate + endpoints]
    for row, n, name in rows:
        command = list(row['command'])
        folder = scratch / name
        command[0] = str(NODE)
        command[7:9] = [str(folder), n]
        yield name, command, {'NET4G3_REVERSE_REPLIES': '0'}, folder, command[4].removesuffix('.js') + '.wasm'


def run(job, output):
    label, command, extra_env, aux, binary = job
    log = output / (label + '.log')
    started = time.monotonic()
    with log.open('xb') as written:
        result = subprocess.run(command, cwd=ROOT, env=os.environ | extra_env,
                                stdout=written, stderr=subprocess.STDOUT)
    native = None
    if aux and aux.is_dir():
        result_file = aux / 'result.json'
        if result_file.is_file():
            native = json.loads(result_file.read_text()).get('pass')
        with ZipFile(output / (label + '.zip'), 'x', ZIP_DEFLATED, compresslevel=6) as archive:
            for path in sorted(aux.rglob('*')):
                if path.is_file():
                    archive.write(path, path.relative_to(aux))
    return dict(label=label, argv=command, env=extra_env, exit=result.returncode,
                nativePass=native, stdout=log.name, sha256=digest(binary) if binary else None,
                seconds=round(time.monotonic() - started, 3))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('suite', choices=('cpu', 'native', 'transport', 'components', 'middle'))
    parser.add_argument('output', type=Path)
    parser.add_argument('--jobs', type=int, default=1)
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(exist_ok=False, parents=True)
    scratch = Path(mkdtemp(prefix='net4g6d3-suite-', dir=ROOT / 'local'))
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        pending = [pool.submit(run, job, output) for job in jobs(args.suite, scratch)]
        results = []
        for future in pending:
            row = future.result()
            results.append(row)
            print(row['label'], row['exit'], row['nativePass'], flush=True)
            (output / 'results.json').write_text(json.dumps(results, indent=2) + '\n')
    return int(any(row['exit'] or (
        args.suite in ('components', 'middle') and row['nativePass'] is not True
    ) for row in results))


if __name__ == '__main__':
    raise SystemExit(main())
