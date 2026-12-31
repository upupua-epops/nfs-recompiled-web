#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
profile=${1:?Missing Docker profile}
diagnostics=${2:?Missing Docker diagnostics setting}
lod=${3:-auto}
image=${NFS_DOCKER_IMAGE:-nfs-recompiled:local}
jobs=${NFS_BUILD_JOBS:-4}
[[ "$jobs" =~ ^[1-9][0-9]*$ ]] || { echo 'NFS_BUILD_JOBS must be a positive integer.' >&2; exit 2; }
command -v docker >/dev/null || { echo 'Docker CLI and Buildx are required for --docker.' >&2; exit 1; }
docker buildx version >/dev/null
registry_python="${NFS_BUILD_PYTHON:-python3}"
"$registry_python" -B -c 'import sys; assert sys.version_info >= (3, 11)' >/dev/null 2>&1 || { echo 'Python 3.11 or later is required to persist addon IDs.' >&2; exit 1; }

# Supply authentic Git history through a separate local context. The main
# context excludes .git and the builder overlays the current source on it.
scratch=$(mktemp -d "${TMPDIR:-/tmp}/nfs-docker-source.XXXXXX")
staging="nfs-recompiled:build-$(date -u +%Y%m%d%H%M%S)-$$"
loaded=0
cleanup() {
    if [[ "$loaded" == 1 ]]; then
        docker image rm "$staging" >/dev/null
    fi
    rm -rf -- "$scratch"
}
trap cleanup EXIT
git clone --depth 1 --no-local --no-checkout "$root" "$scratch/repository"
[[ $(git rev-parse HEAD) == $(git -C "$scratch/repository" rev-parse HEAD) ]]
git -C "$scratch/repository" remote remove origin
cp "${NFS_PORTS_FILE:-$root/production-ports.json}" "$scratch/ports.json"
registry="$root/inputs/addon-identities.json"
if [[ -L "$registry" || ( -e "$registry" && ! -f "$registry" ) ]]; then
    printf 'Expected a private regular registry file at %s\n' "$registry" >&2
    exit 1
fi
if [[ -f "$registry" ]]; then
    install -m 0600 "$registry" "$scratch/addon-identities.json"
else
    (umask 077; printf '{"schema":1,"assignments":{}}\n' > "$scratch/addon-identities.json")
fi

# Import only reusable, content-keyed LOD entries. The builder revalidates
# every candidate against its source VIV and current policy before using it.
"$registry_python" -B - "$root/inputs/lod-private/cache" "$scratch/lod-cache" <<'PYLOD'
from pathlib import Path
import re
import shutil
import sys

source, destination = (Path(arg) for arg in sys.argv[1:])
destination.mkdir(mode=0o700)
if source.is_dir():
    for entry in source.iterdir():
        if entry.is_file() and not entry.is_symlink() and (
            entry.name == "legacy-blender.sha256" or re.fullmatch(r"[a-f0-9]{64}\.(?:viv|json)", entry.name)
        ):
            shutil.copyfile(entry, destination / entry.name)
PYLOD

docker buildx build --platform linux/amd64 --load --tag "$staging" \
    --build-context "nfsrevision=$scratch" \
    --build-arg "NFS_DOCKER_PROFILE=$profile" \
    --build-arg "NFS_DOCKER_DIAGNOSTICS=$diagnostics" \
    --build-arg "NFS_DOCKER_LOD=$lod" \
    --build-arg "NFS_DOCKER_JOBS=$jobs" "$root"
loaded=1
# Bring back classifications and IDs before exposing the local image tag.
# Refuse a conflicting update if another build changed the registry.
docker run --rm --network none --read-only --entrypoint /usr/bin/python3 "$staging" -c '
from pathlib import Path
manifest = Path("/opt/nfs3/assets/game/vehicle-addons.json")
print(manifest.read_text() if manifest.is_file() else "{\"schema\":1}")
' > "$scratch/vehicle-addons.json"
"$registry_python" -B scripts/addon_identities.py --seed-manifest "$scratch/vehicle-addons.json" \
    --built-from-registry "$scratch/addon-identities.json"
docker image tag "$staging" "$image"
printf 'Private image loaded locally: %s (linux/amd64)\n' "$image"
