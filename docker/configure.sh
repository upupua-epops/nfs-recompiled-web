#!/bin/sh
# Run from the directory containing compose.yaml and production-ports.json.
set -eu
umask 077
address=${1:?Usage: configure.sh HOST-IPv4 [DNS-NAME]}
hostname=${2:-$address}
test -f production-ports.json && test -f compose.yaml
if [ -e deployment ] || [ -L deployment ]; then
    echo 'deployment already exists. Use its ports and certificates, or choose a fresh installation directory.' >&2
    exit 1
fi
stage=$(mktemp -d .nfs3-config.XXXXXX)
trap 'rm -rf "$stage"' EXIT
mkdir "$stage/deployment"
python3 -B - "$address" "$hostname" "$stage" <<'PY'
import ipaddress
import json
from pathlib import Path
import re
import sys

address, hostname, location = sys.argv[1:]
ip = ipaddress.IPv4Address(address)
if ip.is_loopback or ip.is_unspecified or ip.is_multicast:
    raise SystemExit('Use the IPv4 address of the Linux host interface.')
domain = r'(?:[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?\.)+[a-z](?:[a-z0-9-]{0,61}[a-z0-9])?'
if hostname != address and (len(hostname) > 253 or not re.fullmatch(domain, hostname, re.I)):
    raise SystemExit('Use a DNS name without scheme, path or port.')
stage = Path(location)
subject_alt_name = 'IP:' + address + (',DNS:' + hostname if hostname != address else '')
(stage / 'extensions').write_text('basicConstraints=critical,CA:FALSE\n'
    'keyUsage=critical,digitalSignature,keyEncipherment\nextendedKeyUsage=serverAuth\n'
    f'subjectAltName={subject_alt_name}\n')
(stage / 'deployment/lan.json').write_text(json.dumps({
    'address': address, 'hostname': hostname,
    'certificate': '/etc/nfs3/server.pem', 'key': '/etc/nfs3/server.key',
}, indent=2) + '\n')
PY
openssl req -x509 -newkey rsa:2048 -nodes -days 365 -sha256 \
    -subj '/CN=NFS Recompiled local deployment' -addext 'basicConstraints=critical,CA:TRUE,pathlen:0' \
    -addext 'keyUsage=critical,keyCertSign,cRLSign' \
    -keyout "$stage/ca.key" -out "$stage/deployment/ca.pem"
openssl req -new -newkey rsa:2048 -nodes -sha256 -subj "/CN=$hostname" \
    -keyout "$stage/deployment/server.key" -out "$stage/server.csr"
openssl x509 -req -in "$stage/server.csr" -CA "$stage/deployment/ca.pem" -CAkey "$stage/ca.key" \
    -CAcreateserial -out "$stage/deployment/server.pem" -days 365 -sha256 -extfile "$stage/extensions"
cp production-ports.json "$stage/deployment/production-ports.json"
uid=$(id -u)
gid=$(id -g)
if [ "$uid" -eq 0 ]; then
    uid=10001
    gid=10001
    chown -R "$uid:$gid" "$stage/deployment"
fi
for directory in music music/menu music/race; do
    if [ ! -d "$directory" ]; then
        mkdir "$directory"
        if [ "$(id -u)" -eq 0 ]; then chown "$uid:$gid" "$directory"; fi
    fi
done
touch .env
if ! grep -q '^NFS_DOCKER_UID=' .env; then printf '\nNFS_DOCKER_UID=%s\n' "$uid" >> .env; fi
if ! grep -q '^NFS_DOCKER_GID=' .env; then printf 'NFS_DOCKER_GID=%s\n' "$gid" >> .env; fi
mv "$stage/deployment" deployment
echo 'Trust deployment/ca.pem on your client devices, then run docker compose up -d.'
