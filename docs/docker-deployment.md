# Docker deployment

**English** · [Español](docker-deployment.es.md)

## Build and export on the source machine

Use Docker Engine with the Buildx and Compose plugins. Apple Silicon needs a Linux builder with amd64 emulation enabled. Ubuntu on Intel or AMD builds and runs natively. The container builder installs Emscripten and the other build tools. [Docker multi-platform builds](https://docs.docker.com/build/building/multi-platform/)

Install Python 3.11 or later on the build host to retain effective car IDs. Keep a private backup of `inputs/addon-identities.json` alongside your collection. A Docker build brings its active assignments back to this file before tagging the resulting image. Seed the file from your previous vehicle manifest before introducing colliding packages to an existing collection. [Addon format and migration](https://github.com/upupua-epops/nfs-recompiled-web/blob/port-web/docs/new-car-addons.md)

Place your PC disc data track at `inputs/NFS3.iso` and the official Modern Patch archive at `inputs/nfs3_modern_patch_v1.6.1.7z`. The container build reads prepared folders from `inputs/addons/`. It also imports optional collections extracted to `inputs/Update_models/`, `inputs/NFS_CARS_TO_ADD/` and `inputs/NFS_TRACKS_UPDATE/`. Supply each add-on through one source.

Use the same private `inputs/lod-private/` directory on macOS and Linux to reproduce previously validated vehicle geometry. The builder verifies the cached VIVs before reuse. Use `--lod=on` to require valid LODs. Blender stays in the build stage.

```sh
./build.sh --docker --lod=on
./scripts/export-docker.sh nfs-recompiled:local build/nfs3-portable
```

To build and export a separate diagnostic image, use:

```sh
NFS_DOCKER_IMAGE=nfs-recompiled:diagnostics ./build.sh --docker --diagnostics
./scripts/export-docker.sh nfs-recompiled:diagnostics build/nfs3-portable-diagnostics
```

`--preview` selects the preview ports with either profile. A regular `./build.sh` produces the traditional server package. Use a trusted local Docker builder. Keep the built image and exported archive in private storage because they contain game data and add-ons.

Docker sets the permissions of the packaged runtime and startup helpers independently of the build user's umask. The identity registry snapshot is readable only by its owner and stays in the builder stage. Keep the original inputs in your private build directory.

## Copy, import and start on Ubuntu

Copy the entire `build/nfs3-portable` directory to your own machine, for example with `scp -r`. Install Docker Engine with Compose, Python 3 and OpenSSL. Run the following from the copied directory and substitute the IPv4 address assigned to the Ubuntu host interface.

```sh
sha256sum -c SHA256SUMS
gzip -dc nfs-recompiled-linux-amd64.tar.gz | docker image load
./docker/configure.sh 192.168.1.42
docker compose up -d
docker compose ps
```

Put your MP3 files in `music/menu/` and `music/race/` next to `compose.yaml`. Docker mounts this folder read-only. Reopen the game after editing the files. [Custom music](custom-music.md)

`configure.sh` uses Python 3 and OpenSSL to create a local certificate authority and server certificate. Trust `deployment/ca.pem` on your client devices before opening the game. The temporary signing key is discarded. The server key stays in `deployment/` with restricted permissions. For an existing certificate chain, set `certificate` and `key` in `deployment/lan.json` to their container paths under `/etc/nfs3` and set `hostname` to the name on the certificate. The helper accepts that hostname as a second argument when generating a local certificate. The repository includes `docker/lan.example.json` with sample values and certificate paths.

With the default HTTPS port, open `https://192.168.1.42:8083/nfs3hp.html` and choose a mode in **Game Setup**. IPX and LiveKit signaling use WSS on that same origin. Your existing One Player profile remains available in the same browser and HTTPS origin if you previously accessed it through `/play/`.

## Upgrade an existing installation

Copy the new archive and `SHA256SUMS` to `~/nfs3-update`. Adjust the example paths. While the previous version is running and its rooms are empty, tag it for rollback and load the image. This keeps `compose.yaml`, `.env`, `deployment/`, existing Let’s Encrypt certificates, ports, and `music/`. Use `configure.sh` for new installations.

```sh
(
  set -eu
  bundle="$HOME/nfs3-update"
  cd /opt/nfshp_webport
  (cd "$bundle" && sha256sum -c SHA256SUMS)
  target=$(docker compose config --images nfs3)
  current=$(docker compose ps -q nfs3)
  rollback="nfs-recompiled:rollback-$(date -u +%Y%m%d%H%M%S)"
  docker image tag "$(docker inspect --format '{{.Image}}' "$current")" "$rollback"
  docker image load -i "$bundle/nfs-recompiled-linux-amd64.tar.gz"
  docker image tag nfs-recompiled:unified "$target"
  docker compose up -d --no-deps --force-recreate --pull never --wait nfs3
  docker compose ps nfs3
  printf '%s\n' "$rollback"
)
```

Open `/nfs3hp.html` on your existing HTTPS domain and port. `/play/` redirects there. The same browser and origin recover existing saves. Preferences saved exclusively on another port or web origin stay on that origin. To roll back, use the printed rollback tag and run the following from the installation directory.

```sh
rollback=nfs-recompiled:rollback-YYYYMMDDHHMMSS
target=$(docker compose config --images nfs3)
docker image tag "$rollback" "$target" &&
  docker compose up -d --no-deps --force-recreate --pull never --wait nfs3
```

## Ports, operation and voice

The Compose deployment uses one container on the Linux host network. Open the configured HTTPS port on TCP, the LiveKit media port on UDP and TCP, the TURN port on UDP and the TURN allocation range on UDP for your clients. The defaults are **8083/TCP**, **7922/UDP and TCP**, **7948/UDP** and **7952–7967/UDP**. Internal One Player HTTP, relay HTTP and LiveKit management bind to loopback. The Linux host must own the IPv4 address announced to clients and clients must be able to route to that address. This configuration covers LAN or directly routed IPv4. Browsers must resolve any configured DNS name to a reachable address. [Docker host networking](https://docs.docker.com/engine/network/drivers/host/)

Edit `deployment/production-ports.json` and run `docker compose restart` to apply new ports with the same image. The effective ports are validated on startup. A change to the HTTPS origin changes the browser storage origin. Reserve unused ports on the host before running two installations.

The Compose policy restarts the container after relay failure. The foreground supervisor retries LiveKit independently. The healthcheck probes the HTTPS game routes and LiveKit readiness. Use `docker compose logs` for supervisor messages and `docker compose exec nfs3 ./service status` for the current session. `docker compose stop` gives the supervisor time to shut down the relay, dedicated HOST and voice.

## Log policy

The production image disables diagnostic capture in the browser and dedicated HOST. A healthy session produces no diagnostic log files. Docker still records operational messages and uses the `local` driver with up to three files of 8 MiB.

The supervisor retains up to 64 KiB per session. In production the relay and LiveKit use a 64 KiB writer per process, and LiveKit logs at error level. A LiveKit retry opens a new writer on the same file and can append another 64 KiB. The session files share the 512 MiB `tmpfs` mounted at `/opt/nfs3/run`. Diagnostic builds enable browser capture and use up to 16 MiB per relay, LiveKit or dedicated HOST writer.
