#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
umask 077
image=${1:?Usage: export-docker.sh IMAGE OUTPUT-DIRECTORY}
output=${2:?Supply a fresh output directory}
[[ "$image" =~ ^[[:alnum:]][[:alnum:]./:_@-]*$ ]] || { echo 'Invalid image name.' >&2; exit 2; }
[[ ! -e "$output" && ! -L "$output" ]]
[[ $(docker image inspect --format '{{.Os}}/{{.Architecture}}' "$image") == linux/amd64 ]]
mkdir -p "$(dirname "$output")"
stage=$(mktemp -d "$(dirname "$output")/.nfs3-docker-export.XXXXXX")
trap 'rm -rf -- "$stage"' EXIT
mkdir -p "$stage/docker"
install -d -m 0755 "$stage/music" "$stage/music/menu" "$stage/music/race"
docker image save "$image" | gzip -1 > "$stage/nfs-recompiled-linux-amd64.tar.gz"
cp compose.yaml "$stage/"
cp "${NFS_PORTS_FILE:-production-ports.json}" "$stage/production-ports.json"
cp docker/configure.sh "$stage/docker/"
cp docs/docker-deployment.md docs/docker-deployment.es.md docs/custom-music.md "$stage/"
profile=$(docker image inspect --format '{{range .Config.Env}}{{println .}}{{end}}' "$image" |
    sed -n 's/^NFS_DOCKER_PROFILE=//p')
[[ "$profile" == production || "$profile" == preview ]]
printf 'NFS_DOCKER_IMAGE=%s\nNFS_DOCKER_PROFILE=%s\n' "$image" "$profile" > "$stage/.env"
(
    cd "$stage"
    if command -v sha256sum >/dev/null; then
        sha256sum nfs-recompiled-linux-amd64.tar.gz > SHA256SUMS
    else
        shasum -a 256 nfs-recompiled-linux-amd64.tar.gz > SHA256SUMS
    fi
)
mv "$stage" "$output"
printf 'Private deployment bundle: %s\n' "$output"
