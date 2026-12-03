#!/bin/bash
# Prepare and package NFS III from the user-owned PC disc and Modern Patch.
set -euo pipefail
cd "$(dirname "$0")"
root="$PWD"

die() { printf 'Build error: %s\nSee README.md for the setup commands.\n' "$*" >&2; exit 1; }

preview=()
profile=production
diagnostics=()
docker_build=0
export NFS_DIAGNOSTICS=OFF
for arg in "$@"; do
    case "$arg" in
        --preview) preview=(--preview); profile=preview ;;
        --diagnostics) diagnostics=(--diagnostics); export NFS_DIAGNOSTICS=ON ;;
        --docker) docker_build=1 ;;
        -h|--help) printf 'Usage: ./build.sh [--docker] [--preview] [--diagnostics]\nPorts: production-ports.json\nInputs: inputs/NFS3.iso and inputs/nfs3_modern_patch_v1.6.1.7z\nOptional cars and vehicle or track replacements: inputs/addons/ (see README.md)\n'; exit 0 ;;
        *) die "Unknown option: $arg" ;;
    esac
done
for input in NFS3.iso nfs3_modern_patch_v1.6.1.7z; do
    [[ -f "inputs/$input" ]] || die "Missing inputs/$input. Place the original file there."
done
if [[ "$docker_build" == 1 ]]; then
    exec bash scripts/build-docker.sh "$profile" "$NFS_DIAGNOSTICS"
fi
for tool in git curl cmake ninja; do
    command -v "$tool" >/dev/null || die "Missing $tool. Install the build dependencies for your system."
done
git rev-parse --is-inside-work-tree >/dev/null 2>&1 || die 'Git cannot read this checkout. Select a working Git in PATH; complete the Git/Xcode prerequisites in README.md.'
extractor=$(command -v 7zz || command -v 7z) || die 'Missing 7-Zip (7zz or 7z).'
case "$(uname -s)-$(uname -m)" in
    Darwin-arm64) target=macos-arm64 ;;
    Linux-x86_64) target=linux-x64 ;;
    *) die "Unsupported host $(uname -sm). Use macOS ARM64 or Linux x86-64 with glibc." ;;
esac

export NFS_EMSDK="${NFS_EMSDK:-$root/.build-tools/emsdk}"
[[ -f "$NFS_EMSDK/emsdk_env.sh" ]] || die "Missing Emscripten 6.0.13 at $NFS_EMSDK. Install and activate it first."
NFS_EMSDK=$(cd "$NFS_EMSDK" && pwd -P)
export NET_IPX_BUILD_PYTHON="${NFS_BUILD_PYTHON:-$root/.build-tools/python/bin/python}"
[[ -x "$NET_IPX_BUILD_PYTHON" ]] || die "Missing Python environment: $NET_IPX_BUILD_PYTHON. Create the documented venv."
NET_IPX_BUILD_PYTHON=$("$NET_IPX_BUILD_PYTHON" -c 'import os,sys; print(os.path.abspath(sys.executable))')
if ! "$NET_IPX_BUILD_PYTHON" -c 'import sys, capstone; assert sys.version_info >= (3, 11) and capstone.__version__ == "5.0.7"'; then
    die 'Install Capstone 5.0.7 in the documented Python 3.11+ environment.'
fi
if ! (set +u; . "$NFS_EMSDK/emsdk_env.sh" >/dev/null && emcc --version | head -n 1 | grep -q ' 6\.0\.13 '); then
    die 'Activate Emscripten 6.0.13 in the selected SDK.'
fi
[[ "${NFS_BUILD_JOBS:-4}" =~ ^[1-9][0-9]*$ ]] || die 'NFS_BUILD_JOBS must be a positive integer.'

# Both operational and preview rooms keep the documented temporary IPX session.
export NET_IPX_RELEASE_PERSISTENT=OFF
export NFS_VOICE_BUILD_TAG="disc-$(date -u +%Y%m%d%H%M%S)-$$"
export NFS_VOICE_PREPARED="$root/local/$NFS_VOICE_BUILD_TAG"
work="$NFS_VOICE_PREPARED"
mkdir -p local build
mkdir "$work"
trap 'printf "Build stopped. Work and logs are in %s\n" "$work" >&2' ERR
export NFS_PACKAGE_SETTINGS="$work/package-settings.json"
"$NET_IPX_BUILD_PYTHON" -B scripts/production_settings.py \
    --file "${NFS_PORTS_FILE:-$root/production-ports.json}" --profile "$profile" \
    ${diagnostics[@]+"${diagnostics[@]}"} > "$NFS_PACKAGE_SETTINGS"
export NET_IPX_DEDICATED_PORT
NET_IPX_DEDICATED_PORT=$("$NET_IPX_BUILD_PYTHON" -c 'import json,sys; print(json.load(sys.stdin)["roomsPort"])' < "$NFS_PACKAGE_SETTINGS")
"$NET_IPX_BUILD_PYTHON" -B scripts/prepare-disc-release.py --inputs "$root/inputs" --work "$work" --extractor "$extractor"
"$NET_IPX_BUILD_PYTHON" -B scripts/fetch-release-runtime.py "$target" \
    --downloads "$root/.build-tools/downloads" --runtime "$work/runtime"
export NET_IPX_VOICE_SDK="$work/runtime/livekit-client.umd.js"
bash scripts/build-dedicated-voice.sh

package="$root/build/$NFS_VOICE_BUILD_TAG/nfs3-$target"
mkdir "$(dirname "$package")"
"$NET_IPX_BUILD_PYTHON" -B scripts/package-dedicated-voice.py "$target" "$package" \
    --build-tag "$NFS_VOICE_BUILD_TAG" --settings "$NFS_PACKAGE_SETTINGS" --resources "$work/assets" --runtime "$work/runtime" ${preview[@]+"${preview[@]}"}
"$package/service" verify
printf '\nServer package: %s\nRun ./service start and ./service stop inside that directory.\n' "$package"
