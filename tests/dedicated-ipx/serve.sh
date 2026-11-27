#!/bin/bash
set -euo pipefail
checkout="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$checkout"
version="${1:?built suffix}"
name="${2:?new evidence name}"
profile="${3:-wide}"
port="${4:-8067}"
[[ "$version" =~ ^[a-z0-9-]+$ && "$name" =~ ^[a-zA-Z0-9-]+$ ]] || exit 2
[[ "$port" == 8067 || "$port" == 8068 || "$port" == 8074 || "$port" == 8075 || "$port" == 8076 || "$port" == 8077 || "$port" == 8078 ]] || exit 2
case "$profile" in
  legacy) legacy=1 ;;
  wide) legacy=0 ;;
  *) exit 2 ;;
esac
project="$(cd "${NET_IPX_PROJECT_INPUTS:?set the restored local project input directory}" && pwd)"
lab="${NET_IPX_LAB:-$checkout/local/dedicated-ipx}"
evidence="$lab/evidence/$name"
client="$checkout/build/ipx17b-client-$version"
test -r "$checkout/build/ipx17b-host-$version/simhts_probe.wasm"
id=$(<"$client/web-build-id.txt")
if lsof -nP -iTCP:"$port" -sTCP:LISTEN; then exit 75; fi
mkdir -p "$lab/evidence"
mkdir -m 700 "$evidence"
exec env NET_IPX_PROJECT_INPUTS="$project" NFS_IPX_TEST_PORT="$port" \
  NFS_IPX_TEST_CAPACITY=17 NFS_IPX_TEST_ALLOW_NODE=1 NFS_IPX_TEST_ARTIFACTS="$client" \
  NFS_IPX_TEST_ID="$id" NET_IPX_NAMED_ROOMS=1 NET_IPX_18B_ROOM_OPTIONS=1 \
  NET_IPX_17D_LEGACY_ROOM_ROSTER="$legacy" NET_IPX_ROOM_HOST="ipx17b-host-$version" \
  NET_IPX_ROOM_EVIDENCE="$evidence" "${NET_IPX_NODE:-node}" tests/netipx8d_preview.cjs control
