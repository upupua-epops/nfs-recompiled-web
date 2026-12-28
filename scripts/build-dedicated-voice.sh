#!/bin/bash
# Shared release compilation for freshly prepared or archived inputs.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
revision="$(git rev-parse HEAD)"
sdk="$(cd "${NFS_EMSDK:?Set the pinned Emscripten SDK}" && pwd -P)"
export NFS_DIAGNOSTICS="${NFS_DIAGNOSTICS:-ON}"
conversion=OFF
if [[ "${NFS_CONVERSION_ROOM:-0}" == 1 ]]; then conversion=ON; fi
export NET_IPX_RELEASE_BUILD=1 NET_IPX_TOUCH_ROOM_AI=1
export NET_IPX_PURSUIT_RUSH=1 NET_IPX_DEDICATED_PORT="${NET_IPX_DEDICATED_PORT:-8074}" NET_IPX_BUILD_JOBS="${NFS_BUILD_JOBS:-4}"
export NET_IPX_VOICE_SDK="${NET_IPX_VOICE_SDK:?Set the pinned LiveKit browser SDK path}"
set +u
. "$sdk/emsdk_env.sh"
set -u
export EM_CACHE="$root/local/dedicated-ipx/emscripten-cache"
export EM_PORTS="$root/local/dedicated-ipx/emscripten-ports"
export NET_IPX_BUILD_PYTHON="${NET_IPX_BUILD_PYTHON:-$root/.build-tools/python/bin/python}"
python="$NET_IPX_BUILD_PYTHON"
sdk_digest="$("$python" -c 'from hashlib import file_digest; import sys; print(file_digest(sys.stdin.buffer, "sha256").hexdigest())' < "$NET_IPX_VOICE_SDK")"
test "$sdk_digest" = "$(cat experiments/netipx1/voice/browser-sdk.sha256)"
stage_args=()
if [[ -n "${NFS_VOICE_PREPARED:-}" ]]; then
  inputs="$NFS_VOICE_PREPARED"
  version="${NFS_VOICE_BUILD_TAG:?Missing disc build tag}"
  export NET_IPX_PROJECT_INPUTS="$inputs"
  export NET_IPX_DRIVER_GENERATION="$inputs/driver"
  export NET_IPX_GAME_DATA="$inputs/assets/game"
  export NET_IPX_HEADLESS_GENERATION="$inputs/headless-translation"
  generation="$inputs/game-translation"
  export NET_IPX_GAME_GENERATION="$generation"
  emcmake cmake -S experiments/netipx1/server-1b/release-objects -B "$inputs/host-objects" -G Ninja \
    -DHEADLESS_GENERATION="$NET_IPX_HEADLESS_GENERATION"
  cmake --build "$inputs/host-objects" --parallel "$NET_IPX_BUILD_JOBS"
  export NET_IPX_HOST_OBJECTS="$inputs/host-objects/CMakeFiles/nfs3_headless_objects.dir"
else
  test -z "$(git status --porcelain)"
  version="voice-${revision:0:12}"
  stable="$(cd "${NFS_VOICE_BASE:?Set the consolidated reference directory}" && pwd -P)"
  export NET_IPX_PROJECT_INPUTS="$stable/inputs"
  export NET_IPX_GAME_DATA="$stable/assets/game"
  export PYTHONPATH="$stable/inputs/python"
  inputs="$root/build/release-inputs-$version"
  mkdir -p "$inputs"
  for source in glide3-graphics-defaults-profile-v1 modern-glide3-driver-generation-1080-v1; do
    cp -Rp "$stable/inputs/build/$source" "$inputs/"
  done
# The driver records the original absolute audit path. Bind only the private
# copy of its metadata to the archived control with the same manifest digest.
  "$python" -B - "$inputs/modern-glide3-driver-generation-1080-v1/generation-info.json" \
  "$stable/inputs/build/modern-fog-menu-v2/disassembly_modern" <<'PY'
from hashlib import sha256
import json
from pathlib import Path
import sys

manifest, control = (Path(value).resolve() for value in sys.argv[1:])
info = json.loads(manifest.read_text())
audit = info['collisionAudit']
content = (control / 'generation-info.json').read_bytes()
actual = {'size': len(content), 'sha256': sha256(content).hexdigest()}
if actual != audit['controlManifest']:
    raise SystemExit('The archived collision control manifest differs from the driver audit')
audit['controlGeneration'] = str(control)
manifest.write_text(json.dumps(info, indent=2) + '\n')
PY
  mkdir "$inputs/reference"
  for name in nfs3hp.html nfs3hp.js nfs3hp.wasm nfs3hp.data nfs3hp.html.symbols build-info.json; do
    cp -p "$stable/main/$name" "$inputs/reference/"
  done
  export NET_IPX_DRIVER_GENERATION="$inputs/modern-glide3-driver-generation-1080-v1"
  generation="$inputs/glide3-graphics-defaults-profile-v1"
  stage_args=(--served-directory "$inputs/reference")
fi
output="$root/build/main-$version"
test ! -e "$output"
emcmake cmake -S . -B "$output" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNFS3_VARIANT=modern \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DPython3_EXECUTABLE="$python" -DNFS3_MODERN_DISASSEMBLY_DIR="$generation" \
  -DNFS3_WEB_DATA_DIR="$NET_IPX_GAME_DATA" \
  -DNFS_GLIDE3_GENERATED_DIR="$NET_IPX_DRIVER_GENERATION" \
  -DNFS_GLIDE3_GAME_PREVIEW=ON -DNFS_GLIDE3_IPX=ON -DNFS_GLIDE3_PERSISTENT_STORAGE=ON \
  -DNFS_GLIDE3_TOUCH_UI=ON -DNFS_GLIDE3_DEDICATED_VOICE=ON -DNFS_WEB_FLAVOR=glide3-fullhd-ipx-main \
  -DNFS_CONVERSION_MODE="$conversion" -DNFS_CONVERSION_ROOM="$conversion" \
  -DNFS_CONVERSION_ASSET_TRIAL="${NFS_CONVERSION_ASSET_TRIAL:-OFF}" \
  -DNFS_NETIPX16B=ON -DNFS_NETIPX17A=ON -DNFS_NETIPX17A_WIDE_START=ON -DNFS_NETIPX17B=ON \
  -DNFS_NETIPX18A_GRID=ON -DNFS_NETIPX18B_NATIVE_LOBBY=ON -DNFS_NETIPX17D_TRAFFIC_STORAGE=ON \
  -DNFS_DIAGNOSTICS="$NFS_DIAGNOSTICS" -DNFS_WEB_PERFORMANCE="$NFS_DIAGNOSTICS" -DNFS_WEB_API_TESTS="$NFS_DIAGNOSTICS" -DWITH_MMX=ON -DWITH_PEDANTIC_FPU=OFF
cmake --build "$output" --target nfs3hp --parallel "$NET_IPX_BUILD_JOBS"
cp "$NET_IPX_VOICE_SDK" "$output/livekit-client.umd.js"
cp experiments/netipx1/voice/voice.js "$output/voice.js"
"$python" -B scripts/stage-glide3-game-preview.py --main-manifest \
  --build "$output" ${stage_args[@]+"${stage_args[@]}"}
export NET_IPX_HOST_CORE="$output/libnfs_core.a"
bash tests/dedicated-ipx/build.sh host "$version"
printf '%s\n' "$revision" > "$root/build/$version.revision"
