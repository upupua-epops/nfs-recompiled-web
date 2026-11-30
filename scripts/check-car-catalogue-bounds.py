"""Run the actual translated catalogue lookup with an explicit memory double."""
import argparse
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
ROUTINES = ('438a80', '438aa0', '439a50')


def extract(sources):
    functions = {}
    for directory in sources:
        for path in sorted(directory.glob('nfs3hp.*.cpp')):
            for name, body in re.findall(r'void Application::sub_([0-9a-f]+)\((.+?\n})', path.read_text(), re.S):
                if name not in ROUTINES:
                    continue
                if name in functions and functions[name] != body:
                    raise ValueError(f'Conflicting translated routine {name}: {path}')
                functions[name] = body
    if set(functions) != set(ROUTINES):
        raise ValueError(f'Missing catalogue routines: {set(ROUTINES) - functions.keys()}')
    source = '#include <cpu.h>\n#include <lib/car_catalogue.h>\nusing win32::WinApplication;\nstruct Application {\n'
    source += ''.join(f' static void sub_{name}(WinApplication*,x86::CPU&);\n' for name in ROUTINES) + '};\n'
    source += ''.join(f'void Application::sub_{name}({functions[name]}\n' for name in ROUTINES)
    # The oracle retains EA's signed branch; it is called only with nonnegative indices.
    if source.count('if (cpu.flags.cf || cpu.flags.zf)') != 1:
        raise ValueError('The selected generation does not contain the reviewed negative-index correction')
    return source


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--source', type=Path, action='append', required=True)
    cli.add_argument('--output', type=Path, required=True)
    cli.add_argument('--compiler', default='em++')
    cli.add_argument('--node', default='node')
    args = cli.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    source = extract(args.source)
    (args.output / 'catalogue-lookup.inc').write_text(source)
    reference = re.sub(r'\bApplication\b', 'ReferenceApplication', source).replace(
        'if (cpu.flags.cf || cpu.flags.zf)', 'if (cpu.flags.zf || (cpu.flags.sf != cpu.flags.of))')
    (args.output / 'catalogue-reference.inc').write_text(reference)
    output = args.output / 'catalogue-bounds.js'
    subprocess.run([args.compiler, '-std=c++17', '-msimd128', '-msse2', '-sINITIAL_MEMORY=67108864',
                    '-I' + str(ROOT / 'tests/fixtures/car_catalogue_bounds'), '-I' + str(ROOT / 'include'),
                    '-I' + str(args.output.resolve()), ROOT / 'tests/car_catalogue_bounds.cpp', '-o', output], check=True)
    subprocess.run([args.node, output], check=True)


if __name__ == '__main__':
    main()
