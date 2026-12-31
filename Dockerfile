# syntax=docker/dockerfile:1
FROM ubuntu:24.04 AS build-tools
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates curl git cmake ninja-build 7zip python3 python3-venv xz-utils \
    && rm -rf /var/lib/apt/lists/*
RUN git clone --depth 1 https://github.com/emscripten-core/emsdk.git /opt/emsdk \
    && /opt/emsdk/emsdk install 6.0.13 \
    && /opt/emsdk/emsdk activate 6.0.13 \
    && python3 -m venv /opt/nfs-python \
    && /opt/nfs-python/bin/python -m pip install --no-cache-dir capstone==5.0.7

ARG NFS_DOCKER_LOD=auto
RUN case "$NFS_DOCKER_LOD" in \
      off) ;; \
      auto|on) \
        if ! (apt-get update && apt-get install -y --no-install-recommends blender python3-numpy); then \
          echo "Warning: Blender could not be installed. Vehicle LOD preparation will check the cache and selected policy." >&2; \
        fi; \
        rm -rf /var/lib/apt/lists/* ;; \
      *) echo "Invalid vehicle LOD mode: $NFS_DOCKER_LOD" >&2; exit 2 ;; \
    esac

FROM build-tools AS builder
WORKDIR /src
COPY --from=nfsrevision /repository/.git /src/.git
COPY --from=nfsrevision /ports.json /opt/nfs-ports.json
COPY . .
COPY --from=nfsrevision --chmod=0600 /addon-identities.json /src/inputs/addon-identities.json
ARG TARGETARCH
ARG NFS_DOCKER_PROFILE=production
ARG NFS_DOCKER_DIAGNOSTICS=OFF
ARG NFS_DOCKER_JOBS=4
ENV NFS_EMSDK=/opt/emsdk NFS_BUILD_PYTHON=/opt/nfs-python/bin/python \
    NFS_PORTS_FILE=/opt/nfs-ports.json NFS_BUILD_JOBS=${NFS_DOCKER_JOBS}
SHELL ["/bin/bash", "-euo", "pipefail", "-c"]
RUN --mount=type=cache,id=nfs3-vehicle-lods-amd64,target=/src/inputs/lod-private/cache,sharing=locked \
    --mount=type=bind,from=nfsrevision,source=/lod-cache,target=/run/nfs-lod-seed \
    --mount=type=cache,id=nfs3-emscripten-6.0.13-amd64,target=/src/local/dedicated-ipx/emscripten-cache,sharing=locked \
    --mount=type=cache,id=nfs3-emscripten-ports-6.0.13-amd64,target=/src/local/dedicated-ipx/emscripten-ports,sharing=locked \
    --mount=type=cache,id=nfs3-runtime-downloads-amd64,target=/src/.build-tools/downloads,sharing=locked \
    test "$TARGETARCH" = amd64 \
    && cp -a /run/nfs-lod-seed/. /src/inputs/lod-private/cache/ \
    && git reset --mixed --quiet HEAD \
    && /opt/nfs-python/bin/python -B scripts/prepare-docker-addons.py inputs \
    && args=(--lod="$NFS_DOCKER_LOD") \
    && { case "$NFS_DOCKER_PROFILE" in production) ;; preview) args+=(--preview);; *) exit 2;; esac; } \
    && { case "$NFS_DOCKER_DIAGNOSTICS" in OFF) ;; ON) args+=(--diagnostics);; *) exit 2;; esac; } \
    && ./build.sh "${args[@]}" \
    && mv build/disc-*/nfs3-linux-x64 /opt/nfs3 \
    && /opt/nfs-python/bin/python -B docker/prepare-runtime.py /opt/nfs3

FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates python3 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=builder /opt/nfs3 /opt/nfs3
COPY --from=builder --chmod=0644 /opt/nfs-ports.json /usr/local/share/nfs3/production-ports.json
COPY --chmod=0644 scripts/production_settings.py docker/runtime-settings.py docker/healthcheck.cjs /usr/local/lib/nfs3/
COPY --chmod=0755 docker/entrypoint.sh /usr/local/bin/nfs3
RUN chmod 0755 /usr/local/lib/nfs3 /usr/local/share/nfs3 \
    && install -d -m 0700 -o 10001 -g 10001 /opt/nfs3/run
ARG NFS_DOCKER_PROFILE=production
ENV NFS_DOCKER_PORTS_FILE=/usr/local/share/nfs3/production-ports.json \
    NFS_DOCKER_LAN_CONFIG=/etc/nfs3/lan.json NFS_DOCKER_PROFILE=${NFS_DOCKER_PROFILE}
WORKDIR /opt/nfs3
USER 10001:10001
HEALTHCHECK --interval=20s --timeout=8s --start-period=60s --retries=3 \
    CMD ["/opt/nfs3/bin/node", "/usr/local/lib/nfs3/healthcheck.cjs"]
ENTRYPOINT ["/usr/local/bin/nfs3"]
