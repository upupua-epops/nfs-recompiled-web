#!/bin/bash
set -eo pipefail
checkout="$(cd "$(dirname "$0")/../.." && pwd)"
project="$(cd "${NET_IPX_PROJECT_INPUTS:?set the restored local project input directory}" && pwd)"
sdk="$(cd "${NFS_EMSDK:?set the Emscripten SDK directory}" && pwd)"
diagnostics="${NFS_DIAGNOSTICS:-ON}"
target="${1:?host or client}"
version="${2:?new build suffix}"
[[ "$version" =~ ^[a-z0-9-]+$ ]] || exit 2
cd "$checkout"
. "$sdk/emsdk_env.sh"
cache="$checkout/local/dedicated-ipx"
export EM_CACHE="$cache/emscripten-cache" EM_PORTS="$cache/emscripten-ports"
mkdir -p "$EM_CACHE" "$EM_PORTS"
set -u
driver="${NET_IPX_DRIVER_GENERATION:-$project/build/modern-glide3-driver-generation-1080-v1}"
game="${NET_IPX_GAME_DATA:-$project/local/web-data-glide3-five-fog-v1}"
generation="${NET_IPX_GAME_GENERATION:-$project/build/glide3-graphics-defaults-profile-v1}"
python="${NET_IPX_BUILD_PYTHON:-$sdk/python/3.13.3_64bit/bin/python3}"
output="$checkout/build/ipx17b-$target-$version"
test ! -e "$output"
traffic_storage=OFF
host_traffic_args=()
case "${NET_IPX_PURSUIT_RUSH:-0}" in
  0) ;;
  1) traffic_storage=ON; host_traffic_args=(--ipx-traffic-storage)
     export NET_IPX_DEDICATED_PORT="${NET_IPX_DEDICATED_PORT:-8074}" ;;
  *) exit 2 ;;
esac
case "$target" in
  host)
    export PYTHONPATH="$checkout/disasm:$project/python"
    core="${NET_IPX_HOST_CORE:-$project/build/server-1b/libnfs_core.a}"
    fragments="$cache/driver-$version.cpp"
    (set -C; cat "$driver"/src/modern_glide3_probe/disassembly/modern_glide3_thrash.[0-9].cpp > "$fragments")
    object_args=()
    trace_args=()
    if [[ "$diagnostics" = ON ]]; then trace_args=(--ipx17c-clock-trace); fi
    touch_args=()
    if [[ "${NET_IPX_TOUCH_ROOM_AI:-0}" = 1 ]]; then touch_args=(--touch-room-ai); fi
    conversion_args=()
    if [[ "${NFS_CONVERSION_ROOM:-0}" = 1 ]]; then conversion_args=(--conversion-grid); fi
    if [[ -n "${NET_IPX_HEADLESS_GENERATION:-}" ]]; then
        object_args=(--headless-generation "$NET_IPX_HEADLESS_GENERATION"
                     --headless-objects "${NET_IPX_HOST_OBJECTS:?Missing freshly compiled HOST objects}")
    fi
    "$python" -B experiments/netipx1/server-1b/build_simhts_probe.py "$project" "$game/nfs3.exe" "$output" \
      --frd --exact-x87-copy --cpu-textures --sfx-material --live-ipx ${trace_args[@]+"${trace_args[@]}"} \
      --ipx17a-core "$core" --ipx17a-lobby-capacity --ipx17b \
      --separate-scene-emission "$fragments" --separate-hud-emission --separate-overlay-emission \
      --native-race-input --native-pause-input --separate-pause-emission --separate-frontend-emission \
      --ipx18a-grid --ipx18b-room-options ${host_traffic_args[@]+"${host_traffic_args[@]}"} \
      ${touch_args[@]+"${touch_args[@]}"} \
      ${conversion_args[@]+"${conversion_args[@]}"} \
      ${object_args[@]+"${object_args[@]}"}
    ;;
  client)
    voice=OFF
    if [[ -n "${NET_IPX_VOICE_SDK:-}" ]]; then
      voice=ON
      sdk_digest="$("$python" -c 'import hashlib, sys; print(hashlib.sha256(sys.stdin.buffer.read()).hexdigest())' < "$NET_IPX_VOICE_SDK")"
      test "$sdk_digest" = "$(cat experiments/netipx1/voice/browser-sdk.sha256)"
    fi
    storage=OFF
    touch=OFF
    if [[ "${NET_IPX_RELEASE_BUILD:-0}" = 1 ]]; then
        touch=ON
        storage="${NET_IPX_RELEASE_PERSISTENT:-ON}"
    fi
    range_timing=ON
    if [[ "$storage" = ON || "$diagnostics" = OFF ]]; then range_timing=OFF; fi
    emcmake cmake -S . -B "$output" -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DNFS3_VARIANT=modern -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
      -DNFS3_MODERN_DISASSEMBLY_DIR="$generation" \
      -DNFS3_WEB_DATA_DIR="$game" -DNFS_GLIDE3_GENERATED_DIR="$driver" \
      -DNFS_GLIDE3_GAME_PREVIEW=ON -DNFS_GLIDE3_IPX=ON -DNFS_GLIDE3_HOST_RANGE_TIMING="$range_timing" \
      -DNFS_GLIDE3_PERSISTENT_STORAGE="$storage" -DNFS_GLIDE3_TOUCH_UI="$touch" -DNFS_NETIPX16B=ON -DNFS_NETIPX17A=ON \
      -DNFS_NETIPX17A_WIDE_START=ON -DNFS_NETIPX17B=ON -DNFS_NETIPX_MC1_WIRE="$diagnostics" \
      -DNFS_NETIPX18A_GRID=ON -DNFS_NETIPX18B_NATIVE_LOBBY=ON -DNFS_NETIPX17D_TRAFFIC_STORAGE="$traffic_storage" \
      -DNFS_GLIDE3_DEDICATED_VOICE="$voice" \
      -DNFS_DIAGNOSTICS="$diagnostics" -DNFS_WEB_PERFORMANCE="$diagnostics" -DNFS_WEB_FLAVOR="glide3-fullhd-ipx-17b-$version" \
      -DPython3_EXECUTABLE="${NET_IPX_BUILD_PYTHON:-$python}" -DWITH_MMX=ON -DWITH_PEDANTIC_FPU=OFF
    cmake --build "$output" --target nfs3hp --parallel "${NET_IPX_BUILD_JOBS:-6}"
    if [[ "$voice" = ON ]]; then
      cp "$NET_IPX_VOICE_SDK" "$output/livekit-client.umd.js"
      cp experiments/netipx1/voice/voice.js "$output/voice.js"
    fi
    "$python" -B tests/netipx17a_client_manifest.py "ipx17b-client-$version"
    ;;
  *) exit 2 ;;
esac
