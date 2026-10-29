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
if [[ "${NFS_WEB_VARIANT:-modern}" != modern ]]; then
    echo 'Modern is the only active target; recover the base version from Git history.' >&2; exit 1
fi
data_root="${1:-$project_root/local/web-data-fog-advanced}"
if [[ ! -f "$data_root/modern-layer.json" || ! -f "$data_root/install.win" ]]; then
    echo 'Prepare Modern resources with scripts/prepare-web-data.py first.' >&2; exit 1
fi
data_root="$(cd "$data_root" && pwd)"
build_mode="${NFS_WEB_MODE:-perf}"
if [[ "${NFS_WEB_DEBUG:-}" == 1 ]]; then build_mode=debug; fi
if [[ "$build_mode" != debug && "$build_mode" != profile-debug && "$build_mode" != perf ]]; then
    echo 'NFS_WEB_MODE must be debug, profile-debug or perf' >&2; exit 1
fi
build_type=Release
diagnostic_tests=OFF
build_targets=(nfs3hp web_modern_api_test web_playsound_test web_memory_protection_test web_storage_test web_config_test web_video_test web_fog_test web_textures_test)
if [[ "$build_mode" == debug || "$build_mode" == profile-debug ]]; then build_type=Debug; fi
if [[ "$build_mode" == debug ]]; then
    diagnostic_tests=ON
    build_targets+=(web_diagnostics_test web_timers_test web_audio_lifecycle_test web_geometry_test)
fi
build_directory="build/web-modern-$build_mode"
modern_sources="${NFS_MODERN_DISASSEMBLY_DIR:-$project_root/build/modern-active/disassembly_modern}"
if [[ ! -f "$modern_sources/generation-info.json" ]]; then
    translator_python="${NFS_TRANSLATOR_PYTHON:-$project_root/local/modern-tools-py313/bin/python}"
    if [[ ! -x "$translator_python" ]]; then
        echo 'The approved local Capstone environment is missing. No tools will be installed automatically.' >&2; exit 1
    fi
    result=0
    PYTHONDONTWRITEBYTECODE=1 "$translator_python" disassemble_nfs3hp_modern.py \
        --patch-directory "$data_root" --output "$modern_sources" || result=$?
    if [[ "$result" != 0 && "$result" != 2 ]]; then exit "$result"; fi
fi
PYTHONDONTWRITEBYTECODE=1 python3 - "$data_root" "$modern_sources" <<'CHECK'
import json, sys
from pathlib import Path
sys.path.insert(0, 'scripts')
from modern_inputs import LAYOUT, fingerprint, verify_generation
root, generated = map(Path, sys.argv[1:])
layer = json.loads((root / 'modern-layer.json').read_text())
if layer['variant'] != 'modern' or layer['translationInputs'] != LAYOUT['binaries'] or fingerprint(root / 'nfs3.exe') != LAYOUT['binaries']['nfs3.exe']:
    raise SystemExit('Modern resources and translated inputs do not match')
info = verify_generation(generated)
print('Modern translation status:', info['status'], '; unresolved paths remain fatal')
CHECK
emcmake cmake -S . -B "$build_directory" -G Ninja \
    -DCMAKE_BUILD_TYPE="$build_type" \
    -DNFS_WEB_FLAVOR="modern-$build_mode" -DNFS_WEB_PERFORMANCE=ON \
    -DNFS3_VARIANT=modern -DNFS3_MODERN_DISASSEMBLY_DIR="$modern_sources" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNFS_WEB_STACK_TRACE=OFF \
    -DNFS_WEB_API_TESTS=ON -DNFS_WEB_DIAGNOSTIC_TESTS="$diagnostic_tests" \
    -DWITH_PEDANTIC_FPU=OFF -DNFS3_WEB_DATA_DIR="$data_root"
cmake --build "$build_directory" --target "${build_targets[@]}" -j "${NFS_BUILD_JOBS:-4}"
python3 scripts/write-web-build-info.py "$build_directory"
