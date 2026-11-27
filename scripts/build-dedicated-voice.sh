#!/bin/bash
# Build from a clean, committed checkout using the restored 6984d07 inputs.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
test -z "$(git status --porcelain)"
revision="$(git rev-parse HEAD)"
version="voice-${revision:0:12}"
stable="$(cd "${NFS_VOICE_BASE:?Set the consolidated reference directory}" && pwd -P)"
sdk="$(cd "${NFS_EMSDK:?Set the pinned Emscripten SDK}" && pwd -P)"
export NET_IPX_PROJECT_INPUTS="$stable/inputs"
export NET_IPX_CLIENT_REFERENCE="$stable/inputs/client-template.json"
export NET_IPX_PURSUIT_RUSH=1 NET_IPX_DEDICATED_PORT=8074 NET_IPX_BUILD_JOBS=4
export NET_IPX_VOICE_SDK="${NET_IPX_VOICE_SDK:?Set the pinned LiveKit browser SDK path}"
export PYTHONPATH="$stable/inputs/python"
set +u
. "$sdk/emsdk_env.sh"
set -u
export EM_CACHE="$root/local/dedicated-ipx/emscripten-cache"
export EM_PORTS="$root/local/dedicated-ipx/emscripten-ports"
python="$sdk/python/3.13.3_64bit/bin/python3"
output="$root/build/main-$version"
inputs="$root/build/release-inputs-$version"
test ! -e "$output"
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
emcmake cmake -S . -B "$output" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNFS3_VARIANT=modern \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DNFS3_MODERN_DISASSEMBLY_DIR="$inputs/glide3-graphics-defaults-profile-v1" \
  -DNFS3_WEB_DATA_DIR="$stable/assets/game" \
  -DNFS_GLIDE3_GENERATED_DIR="$inputs/modern-glide3-driver-generation-1080-v1" \
  -DNFS_GLIDE3_GAME_PREVIEW=ON -DNFS_GLIDE3_IPX=ON -DNFS_GLIDE3_PERSISTENT_STORAGE=ON \
  -DNFS_GLIDE3_DEDICATED_ENTRY=ON -DNFS_WEB_FLAVOR=glide3-fullhd-ipx-main \
  -DNFS_WEB_PERFORMANCE=ON -DNFS_WEB_API_TESTS=ON -DWITH_MMX=ON -DWITH_PEDANTIC_FPU=OFF
cmake --build "$output" --target nfs3hp --parallel 4
"$python" -B scripts/stage-glide3-game-preview.py --main-manifest \
  --build "$output" --served-directory "$inputs/reference"
export NET_IPX_HOST_CORE="$output/libnfs_core.a"
bash tests/dedicated-ipx/build.sh host "$version"
bash tests/dedicated-ipx/build.sh client "$version"
printf '%s\n' "$revision" > "$root/build/$version.revision"
