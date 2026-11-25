#!/bin/bash
set -euo pipefail
source_dir="$(cd "$(dirname "$0")" && pwd)"
checkout="$(cd "$source_dir/../.." && pwd)"
lab="${NET_IPX_LAB:-$checkout/local/dedicated-ipx}"
mkdir -p "$lab/swift-cache"
for tool in ocr native-menu-lines; do
  /usr/bin/swiftc -module-cache-path "$lab/swift-cache" "$source_dir/$tool.swift" -o "$lab/$tool"
done
