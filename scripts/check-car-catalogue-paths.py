"""Check translated audio gates and native GUID serialization with explicit doubles."""
import argparse
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
GATES = {
    0x40a0eb: (0x40a31b, False, 'edi'),
    0x413c49: (0x413cde, True, 'edx'),
    0x413d7c: (0x413e14, True, 'edx'),
    0x413ec7: (0x414063, True, 'edx'),
    0x41405c: (0x414063, True, 'edx'),
    0x478200: (0x478234, True, 'edi'),
    0x4c9651: (0x4c9661, True, 'ecx'),
    0x4c973c: (0x4c974c, True, 'ecx'),
}


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--source', type=Path, required=True)
    cli.add_argument('--output', type=Path, required=True)
    cli.add_argument('--compiler', default='em++')
    cli.add_argument('--node', default='node')
    args = cli.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    all_source = '\n'.join(p.read_text() for p in sorted(args.source.glob('nfs3hp.*.cpp')))
    result = '#include <cpu.h>\n#include <lib/car_catalogue.h>\nusing win32::WinApplication;\n'
    for pc, (destination, valid, register) in GATES.items():
        marker = f'    // {pc:08x}  '
        start = all_source.index('\n', all_source.index(marker)) + 1
        end = all_source.index('    // ', all_source.index('    // ', start) + 7)
        body = all_source[start:end]
        result += f'bool gate_{pc:x}(WinApplication* app, x86::CPU& cpu) {{\n' + body
        result += f'    return {str(not valid).lower()};\nL_0x{destination:08x}:\n    return {str(valid).lower()};\n}}\n'
    match = re.search(r'void Application::sub_4781b0\((.+?\n})', all_source, re.S)
    if not match:
        raise ValueError('Missing native GUID serializer')
    wide = 'ipx17d::liveRaceRecordAddress' in match[1]
    if wide:
        helper = (ROOT / 'experiments/netipx1/server-1b/ipx17d_traffic_probe.h').read_text()
        helper = re.search(r'inline constexpr uint32_t liveRaceRecordAddress\(.+?\n}', helper, re.S)[0]
        result = '#define NFS_NETIPX17D_TRAFFIC_STORAGE 1\n' + result
        result += '\nnamespace ipx17d {\n' + helper + '\n}\n'
    result += 'struct Application { static void sub_4781b0(WinApplication*, x86::CPU&); static void sub_439520(WinApplication*, x86::CPU&); static void sub_4e0640(WinApplication*, x86::CPU&); };\n'
    result += 'void Application::sub_4781b0(' + match[1] + '\n'
    (args.output / 'catalogue-paths.inc').write_text(result)
    output = args.output / 'catalogue-paths.js'
    subprocess.run([args.compiler, '-std=c++17', '-msimd128', '-msse2', '-sINITIAL_MEMORY=33554432',
                    '-I' + str(ROOT / 'tests/fixtures/car_catalogue_bounds'), '-I' + str(ROOT / 'include'),
                    '-I' + str(ROOT / 'experiments/netipx1'),
                    '-I' + str(args.output.resolve()), ROOT / 'tests/car_catalogue_paths.cpp', '-o', output], check=True)
    subprocess.run([args.node, output], check=True)


if __name__ == '__main__':
    main()
