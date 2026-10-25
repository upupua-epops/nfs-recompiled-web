#!/usr/bin/env bash
set -euo pipefail

project_root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$project_root"
if ! command -v emcmake >/dev/null 2>&1; then
    sdk_root="${NFS_EMSDK:-/Volumes/WD Black SN770 2TB/Development/emsdk}"
    if [[ ! -f "$sdk_root/emsdk_env.sh" ]]; then
        echo 'Activate emsdk_env.sh first, or set NFS_EMSDK to your existing SDK.' >&2
        exit 1
    fi
    source "$sdk_root/emsdk_env.sh"
fi

# Keep all generated SDK libraries and downloaded dependency sources local.
export EM_CACHE="$project_root/local/emscripten-cache"
export EM_PORTS="$project_root/local/emscripten-ports"
variant="${NFS_WEB_VARIANT:-original}"
if [[ "$variant" != original && "$variant" != modern ]]; then
    echo 'NFS_WEB_VARIANT must be original or modern' >&2; exit 1
fi
default_data="$project_root/local/web-data-paths"
if [[ "$variant" == modern ]]; then default_data="$project_root/local/web-data-modern"; fi
data_root="${1:-$default_data}"
if [[ ! -f "$data_root/install.win" ]]; then
    echo 'Run scripts/prepare-web-data.py with the extracted original CD directory first.' >&2
    exit 1
fi
if [[ ! -f "$data_root/nfs3.exe" ]]; then
    echo 'Prepared data is missing the original CD marker nfs3.exe. Prepare a new staging directory and pass it as the first argument.' >&2
    exit 1
fi
data_root="$(cd "$data_root" && pwd)"
python3 - "$variant" "$data_root" <<'PY'
import json, sys
from pathlib import Path
variant, root = sys.argv[1], Path(sys.argv[2])
layer = root / 'modern-layer.json'
if variant == 'modern':
    if not layer.is_file() or json.loads(layer.read_text()).get('variant') != 'modern':
        raise SystemExit('Modern build requires a separate prepared Modern Patch resource layer')
elif layer.exists():
    raise SystemExit('Original build cannot use a Modern Patch resource layer')
PY
build_mode="${NFS_WEB_MODE:-perf}"
if [[ "${NFS_WEB_DEBUG:-}" == 1 ]]; then build_mode=debug; fi
build_type=Release
build_directory=build/web-perf
diagnostic_tests=OFF
build_targets=(nfs3hp)
if [[ "$build_mode" == debug || "$build_mode" == profile-debug ]]; then
    build_type=Debug
    build_directory="build/web-$build_mode"
fi
if [[ "$build_mode" == debug ]]; then
    diagnostic_tests=ON
    build_targets+=(web_diagnostics_test web_timers_test nfs3hp_startup_probe)
fi
if [[ "$build_mode" != debug && "$build_mode" != profile-debug && "$build_mode" != perf ]]; then
    echo 'NFS_WEB_MODE must be debug, profile-debug or perf' >&2; exit 1
fi
build_flavor="$build_mode"
modern_sources="${NFS_MODERN_DISASSEMBLY_DIR:-$project_root/build/disassembly_modern}"
if [[ "$variant" == modern ]]; then
    build_directory="build/web-modern-$build_mode"
    build_flavor="modern-$build_mode"
    diagnostic_tests=OFF
    build_targets=(nfs3hp)
    python3 - "$data_root" "$modern_sources" <<'PY'
import json, sys
from pathlib import Path
sys.path.insert(0, 'scripts')
from modern_inputs import LAYOUT, fingerprint, verify_generation
root, generated = map(Path, sys.argv[1:])
layer = json.loads((root / 'modern-layer.json').read_text())
if layer['translationInputs'] != LAYOUT['binaries'] or fingerprint(root / 'nfs3.exe') != LAYOUT['binaries']['nfs3.exe']:
    raise SystemExit('Modern resources and translated executable inputs do not match')
info = verify_generation(generated)
if info['status'] == 'incomplete':
    print('Modern translation is incomplete: attempting compilation for diagnostics only; publication is blocked.', file=sys.stderr)
PY
fi
emcmake cmake -S . -B "$build_directory" -G Ninja \
    -DCMAKE_BUILD_TYPE="$build_type" \
    -DNFS_WEB_FLAVOR="$build_flavor" -DNFS_WEB_PERFORMANCE=ON \
    -DNFS3_VARIANT="$variant" \
    -DNFS3_MODERN_DISASSEMBLY_DIR="$modern_sources" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DNFS_WEB_DIAGNOSTIC_TESTS="$diagnostic_tests" \
    -DWITH_PEDANTIC_FPU=OFF \
    -DNFS3_WEB_DATA_DIR="$data_root"
cmake --build "$build_directory" --target "${build_targets[@]}" -j "${NFS_BUILD_JOBS:-4}"
python3 scripts/write-web-build-info.py "$build_directory"
