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
data_root="${1:-$project_root/local/web-data-paths}"
if [[ ! -f "$data_root/install.win" ]]; then
    echo 'Run scripts/prepare-web-data.py with the extracted original CD directory first.' >&2
    exit 1
fi
if [[ ! -f "$data_root/nfs3.exe" ]]; then
    echo 'Prepared data is missing the original CD marker nfs3.exe. Prepare a new staging directory and pass it as the first argument.' >&2
    exit 1
fi
data_root="$(cd "$data_root" && pwd)"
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
emcmake cmake -S . -B "$build_directory" -G Ninja \
    -DCMAKE_BUILD_TYPE="$build_type" \
    -DNFS_WEB_FLAVOR="$build_mode" -DNFS_WEB_PERFORMANCE=ON \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DNFS_WEB_DIAGNOSTIC_TESTS="$diagnostic_tests" \
    -DWITH_PEDANTIC_FPU=OFF \
    -DNFS3_WEB_DATA_DIR="$data_root"
cmake --build "$build_directory" --target "${build_targets[@]}" -j "${NFS_BUILD_JOBS:-4}"
python3 scripts/write-web-build-info.py "$build_directory"
