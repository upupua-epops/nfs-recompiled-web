#!/bin/sh
set -eu
cd /opt/nfs3
settings=run/effective-settings.json
python3 -B /usr/local/lib/nfs3/runtime-settings.py \
    "$NFS_DOCKER_PORTS_FILE" "$NFS_DOCKER_PROFILE" settings.json > "$settings"
exec ./service --foreground "$settings" "$NFS_DOCKER_LAN_CONFIG"
