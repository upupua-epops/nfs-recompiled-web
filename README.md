# NFS III: Hot Pursuit · NFS Recompiled Web

**English** · [Español](README.es.md)

Play the 1998 PC version of **Need for Speed III: Hot Pursuit** in a browser. This unofficial port recompiles the game's original x86 logic to WebAssembly and renders Glide3 through WebGL 2. Build it locally using your own PC disc and a separately downloaded copy of Modern Patch 1.6.1.

![Single Race at Hometown, rendered at Full HD](docs/screenshots/fullhd-race.jpg)

## What you can play

- **Conversion.** Choose it in **Game Setup → Custom Event** or in the IPX lobby. The first valid fine turns a runner into a police interceptor. The race ends when all remaining runners escape or are converted. Before loading, the game draws compatible interceptors in each runner’s class. The IPX HOST shares the assignments with all clients, and **Restart** reuses them. [Conversion rules and setup](docs/conversion.md)

- **Native rendering up to 4K UHD.** Full HD (1920 × 1080) is the default. **Options → Graphics → Screen Size** offers 640 × 480, 800 × 600, 856 × 480, 1280 × 720, 1920 × 1080, 2560 × 1440 (QHD) and 3840 × 2160 (4K UHD), subject to the browser’s WebGL 2 limits and successful framebuffer allocation. The viewport scales independently to fit the display.
- **Keyboard, touch and Xbox.** Use the native keyboard bindings, **Race Instruments** touch controls or a configurable **Xbox controller** with analog steering and triggers. The minimap and rival standings move to the top while Race Instruments is visible and return to their usual positions when it closes. Find bindings, sensitivity and dead zones in **Options → Controls**. [Web controls](docs/web-controls.md) · [Touch controls](docs/race-instruments.md) · [Xbox controller](docs/xbox-controller.md)
- **Player launcher.** Adjust game and voice volume below the game, and control the microphone and incoming voice independently. Fullscreen follows the display. Race Instruments appears automatically on touch screens and after the first touch on hybrid devices. On touch screens, swipe down from the top edge to exit the expanded view. [Launcher and diagnostics](docs/production-build.md#controles-del-lanzador)
- **Custom soundtrack.** Place MP3s in `music/menu/` and `music/race/`. Open **Options → Audio** to choose EA music, a custom track, or a shuffled collection. Reopen the game after editing the library. The browser streams the selected track and leaves the game’s download cache intact. [Custom music](docs/custom-music.md)
- **Build your own car catalogue.** Import 0–80 additional cars and optional HD replacements. In One Player, add-ons start locked. The build generates challenges by class and civilian or police role, using native results and race history. A car’s published challenge stays with its ID when you add, remove, reorder or reinstall packages. Original cars can earn every reward. New Class A challenges offer enough distinct stock circuits to complete both objectives. **Game Setup → Garage** lists requirements, distinct track counts, eligible variants and progress, with locked and unlocked cars sorted alphabetically. New unlocks are announced in **Results**. IPX follows room eligibility without requiring One Player unlocks. [Rewards](docs/addon-rewards.md) · [51-car reward catalogue (Spanish)](docs/addon-rewards-catalogue.md) · [Garage](docs/addon-garage.md)
- **Custom circuits and events.** Keep EA's nine original circuits and add up to 55 compatible private track packages. **Game Setup → Custom Event** offers Single Race, Hot Pursuit, Tournament, Knockout and Conversion. Local events can use up to 16 racers; Tournament offers 2–15 rounds, and Knockout calculates 2–16 racers from its 1–15 rounds. Original One Player events and rewards retain their EA schedules. IPX checks that participants have the same circuit revision before starting. [Track import and event setup](docs/custom-tracks.md) · [Validation and limits](docs/track-catalogue-64-audit.md)
- **IPX race standings.** Up to eight entries remain visible during a race. With nine or more participants, the leader stays visible and the other seven rows follow the local player’s position. EA keeps the complete standings for all 16 player slots. [IPX stability and validation](docs/ipx-stability-8306.md)
- **Five traffic pools.** Custom Event and the IPX lobby offer Off, Original, Medium, High and Rush Hour: 0, 8, 16, 24 and 40 traffic vehicles. Custom Event runs traffic Off on a circuit without valid traffic routes and restores the chosen level on a later compatible round. Original One Player production keeps EA's own traffic setting. [Custom Event details](docs/custom-event-advanced.md) · [Traffic and game modes](docs/r9-integrated-release.md)
- **Dedicated IPX rooms with LiveKit voice.** When the room creator leaves the lobby and the game recognizes the departure, the first remaining player inherits the lobby controls. The dedicated server continues running. The handover applies in the lobby. In rooms with **Voice Chat** enabled, players connect automatically with their microphone muted. Microphone and playback controls are independent. [Lobby migration](docs/net-host-migration-release.md) · [Voice chat](docs/dedicated-ipx-livekit.md)
- **Lobby ping and Global Chat.** The IPX lobby shows each player's round-trip time to the game relay. **Global Chat** connects players in both modes and shows how many are online. You can send messages as `Player1` as soon as the game starts. Changing your name in the game updates chat in the same session. Recent messages live in server memory.
- **Voice Chat Participants.** The panel appears below the game when you are connected to lobby voice and at least one remote participant is present. Each player row shows their NFS name, speaking status, volume and mute. These settings affect only what you hear and work with the global voice controls. The panel stays available during the race while voice is connected and hides when you leave. In fullscreen it uses the existing strip below the game. The panel was tested with emulated touch and the Gamepad API. Physical Xbox and mobile Safari checks are pending.
- **Local saves.** One Player keeps supported native saves, settings, race history and rewards in browser storage. Use the same browser profile, hostname and port to reopen them. The same browser session keeps your preferences when you enter IPX. The dedicated HOST keeps each room’s temporary state. [Save coverage](docs/modern-glide3-save-coverage.md) · [Reward persistence](docs/addon-rewards.md)

A visual audit checked all seven sizes in One Player and two-player IPX using 96 captures across the two builds. A short One Player test on Chromium with Apple M2 Pro measured about 64 presentations per second at Full HD, QHD and UHD. The 95th-percentile frame intervals were 17.30, 17.48 and 18.22 ms, respectively. Performance depends on the device and scene.

| Race Instruments | Hot Pursuit |
| --- | --- |
| ![Race Instruments touch controls in cockpit view](docs/screenshots/race-instruments.jpg) | ![Police interceptor and spike strip in Hot Pursuit](docs/screenshots/hot-pursuit.jpg) |
| **Multiplayer lobby** | **Garage** |
| ![Dedicated IPX lobby with two players and Original traffic](docs/screenshots/ipx-lobby.jpg) | ![Garage showing a locked add-on car and its challenge progress](docs/screenshots/garage.jpg) |

[Screenshot notes](docs/screenshots/README.md)

### Multiplayer capacity

The dedicated profile implements **16 human player slots**, plus the dedicated HOST. Hot Pursuit supports **up to 20 police vehicles in the same race** across human interceptors and AI police, with **up to eight assigned to a target**. The role mix determines how many AI vehicles enter. With 16 human racers and no human interceptors, the game can add 20 AI police and 40 traffic cars, for **76 vehicles total**.

The 76-vehicle Hometown test reached GO and exercised controls and traffic with **two Safari clients and 14 lightweight test clients** on loopback. The production and diagnostic packages were smoke-tested with two Chromium clients. The 16-slot result covers the mixed test setup. A race with 16 full browsers and public Internet play are outside the verified coverage. [Capacity and test results](docs/net-ipx-pursuit-rush-hour.md)

## Download and browser cache

New car add-ons are classified A, B or C at build time by comparing five performance measures with twelve original EA cars. Keep the private `inputs/addon-identities.json` to retain approved classes, stable identities and reward revisions. A physical change that suggests a different class can be approved explicitly. [Classification and review](docs/car-performance-classification.md)

The production build precompresses startup assets with Brotli and Gzip. Content-addressed blocks let the browser reuse unchanged data through its standard HTTP cache. The first visit after moving from an older build downloads the new blocks. The browser manages their retention. Player progress and preferences continue to use the existing storage for the same web origin.

In the Chromium test at 100 Mbit/s, cold transfer fell from 474.52 to 467.80 MB. A later update that shifted asset offsets needed 4.11 MB instead of 218.95 MB. Results depend on the assets, browser and network. [Measurements and limitations](docs/startup-transfer.md)

## Custom music

The private Docker bundle includes empty `music/menu/` and `music/race/` folders beside `compose.yaml`. On a traditional package, create them beside `service` if needed. Copy your MP3s into those folders, replace a song under the same filename to keep its selection, or remove the file to retire it. Reopen the game to refresh the collection. The running server and Docker container pick up these changes without a rebuild or restart. In **Options → Audio**, use **Menu Tune** and **Racing Tune** independently. Only serve tracks you have permission to share. The tune lists and expanded car selectors use separate reserved text IDs, including with the full 80-addon catalogue. [Custom music guide](docs/custom-music.md)

## Build and run

### 1. Check requirements

- **Build and server:** macOS 26 or later on Apple Silicon, or Linux x86-64 with glibc. The pinned macOS LiveKit binary requires macOS 26. The earlier Linux package was built and started on Debian 13 in an emulated VM. The production and diagnostic profiles were verified on macOS ARM64.
- **Browser:** WebGL 2, WebAssembly SIMD and shared memory. Desktop Safari, Chromium and Firefox have been tested. Touch mode targets mobile and tablet browsers with these capabilities. Device and browser coverage varies.
- **Tools:** Git, curl, CMake 3.20+, Ninja, 7-Zip (`7zz` or `7z`), Python 3.11+, Emscripten **6.0.13** and Capstone **5.0.7**. Allow Internet access for initial dependency downloads and at least 12 GiB free, or about 20 GiB with the full optional collections. The build fetches SDL3 **3.4.2**, Node **24.19.0**, LiveKit Server **1.13.11** and LiveKit Client **2.25.0**. [Build validation](docs/build-from-disc-validation.md)

On macOS, install the Xcode command-line tools if needed with `xcode-select --install` and make sure Git works. Install the system dependencies on your platform.

```sh
# macOS with Homebrew
brew install git curl cmake ninja sevenzip python@3.13

# Debian 13
sudo apt-get update
sudo apt-get install git curl ca-certificates cmake ninja-build 7zip python3 python3-venv
```

```sh
git clone --branch port-web --single-branch https://github.com/upupua-epops/nfs-recompiled-web.git
cd nfs-recompiled-web
mkdir -p inputs .build-tools
git clone https://github.com/emscripten-core/emsdk.git .build-tools/emsdk
```

On macOS:

```sh
EMSDK_OS=macos EMSDK_PYTHON="$(brew --prefix python@3.13)/bin/python3.13" \
  .build-tools/emsdk/emsdk install 6.0.13
.build-tools/emsdk/emsdk activate 6.0.13
.build-tools/emsdk/python/3.13.3_64bit/bin/python3 -m venv .build-tools/python
```

On Linux:

```sh
.build-tools/emsdk/emsdk install 6.0.13
.build-tools/emsdk/emsdk activate 6.0.13
python3 -m venv .build-tools/python
```

On either platform:

```sh
.build-tools/python/bin/python -m pip install --no-cache-dir capstone==5.0.7
```

### 2. Supply the game files

| Place this file in the clone | What it must contain |
| --- | --- |
| `inputs/NFS3.iso` | The ISO 9660 data track of your original Windows PC CD, with 2,048-byte sectors. The English/Spanish/Swedish European reissue was verified. The script checks extracted EA files and DLLs. Console discs, BIN/CUE images and preinstalled copies are outside this build recipe. |
| `inputs/nfs3_modern_patch_v1.6.1.7z` | The official VEG archive dated October 28, 2016. Rename the download if needed. The build extracts it directly and checks its SHA-256. [Modern Patch 1.6.1](https://veg.by/en/projects/nfs3/) |

### 3. Add optional content

You can leave `inputs/addons/` empty. To install compatible individual packages, put each in its own subdirectory with `addon.json` and its game files. Car packages use `CAR.VIV`. A new car needs a stable, unique serial. The build resolves collisions between requested IDs and saves the effective IDs in `inputs/addon-identities.json`. Back up that private file with the collection to preserve rewards and progress. Put an optional `loading.qfs` alongside `CAR.VIV`. An HD replacement names the existing target ID.

You can also leave `inputs/tracks/` empty. For an additional circuit, place `track.json` and its compatible world resources in a separate subdirectory of `inputs/tracks/`. The build imports up to 55 active packages, preserving the nine EA circuits. Keep the generated `inputs/track-identities.json` with your private collection so IDs remain stable across rebuilds. Visual replacements of EA circuits use `inputs/addons/track-trkNNN/` and keep the original circuit, records and unlocks. [Additional track packages and variants](docs/custom-tracks.md) · [HD track replacement format](docs/track-addons.md)

Open **Custom Event...** from **Game Setup** for local Single Race, Hot Pursuit, Tournament, Knockout or Conversion. Set 0–15 AI opponents where the mode permits; Knockout computes the initial grid as one more racer than rounds and locks its Number control. Choose traffic in **Opponent Car...**. Local Hot Pursuit has loaded 16 racers, 20 AI police and 40 traffic vehicles (76 total) on a compatible circuit; long-run performance at that maximum remains unverified. Render cadence adapts to load in local and IPX races. The client retains the last complete frame, selects vehicle detail by projected size in both views, and uses parallel geometry preparation when the device supports it. [Custom Event implementation and validation](docs/custom-event-advanced.md) Original **One Player...** remains separate. In the IPX lobby, **Custom Event...** uses **Apply Event** to publish its own plan; the dedicated HOST currently supports up to seven drivers in a custom series, while single IPX races support up to 16. Custom results are kept separate from the original EA career and records. This private release includes 18 circuits: nine EA originals, six with HD textures, and nine additional circuits.

The collection importers below are optional. Replace the example paths with your own directories of extracted downloads. Run the HD importer first if you use it, since it requires an empty destination. The complete reviewed collections contain 51 additional cars and 38 HD replacements. The track importer adds optional sky and texture replacements.

```sh
python3 -B scripts/prepare-vehicle-addons.py "/path/to/Update_models"
python3 -B scripts/prepare-new-car-addons.py "/path/to/NFS_CARS_TO_ADD"
python3 -B scripts/prepare-track-addons.py "/path/to/NFS_TRACKS_UPDATE"
```

[New-car format](docs/new-car-addons.md) · [HD replacement format](docs/vehicle-addons.md) · [Track replacements](docs/track-addons.md) · [Authors and permissions](docs/addon-credits.md)

### 4. Set ports and compile

Edit [production-ports.json](production-ports.json) before building if you need different ports. The build validates the file and records the selected settings in the package. The game page and IPX WebSocket relay share the main port.

| Profile | Game and IPX TCP | LiveKit control TCP | LiveKit media UDP |
| --- | ---: | ---: | ---: |
| Default | 8001 | 7920 | 7922 |
| Preview | 8016 | 7934 | 7936 |

```sh
./build.sh                # Production, diagnostics disabled
./build.sh --diagnostics  # Development, with diagnostic logs and capture tools
```

Use `--preview` with either command for the separate preview ports. Production retains bounded critical error logs. For HTTPS and TURN ports or an alternate configuration file, see the [production build guide](docs/production-build.md).

### 5. Start the services and play

Change to the package directory printed by the build, under `build/disc-*/nfs3-<platform>/`, and run:

```sh
./service verify
./service start
./service status
```

Open [NFS Recompiled](http://127.0.0.1:8001/nfs3hp.html). In **Game Setup**, choose **One Player** or **Connect Players → Network (IPX)**. You can return to **Game Setup** and switch modes in the same page. If you changed the ports, use the URL reported by `./service status`. Run `./service stop` from the same package when finished. The package includes Node and LiveKit. [Unified runtime and save migration](docs/unified-browser.md)

An A/B test on macOS ARM64 reduced time to a visible IPX lobby from **4.41 to 2.27 s** on the first creation and from **4.20 to 2.23 s** at the warm median. Peak RAM per dedicated HOST fell from **4.0 to 1.05 GiB**. HOST processes start on demand. [Method and results](docs/ipx-create-production.md)

The current HOST reads immutable assets on demand by byte range and lets the operating system reuse file pages. In controlled tests, race RSS was **451–456 MiB on macOS ARM64** and **587 MiB on Linux AMD64 in an Ubuntu VM**. These are observed values for one HOST process with the tested content. [Measurements, validation and limitations](docs/host-memory-optimization.md)

The default service listens on loopback. Use the documented HTTPS setup for LAN voice. Some in-race simulation timing deficits remain under investigation. The expanded view closes with a downward swipe from the top edge on touch screens. Physical mobile Safari validation of that gesture is pending. [LAN and voice](docs/dedicated-ipx-livekit.md) · [Timing findings](docs/r9-integrated-release.md)

### Automatic vehicle LODs

Blender is optional. `--lod=auto` (the default) generates missing or out-of-budget LODs when Blender is available. Without Blender, the build warns if it needs an uncached result and continues. `--lod=on` fails if it needs a valid result and cannot obtain one. `--lod=off` skips Blender completely. All modes retain valid original LODs and reuse verified entries from the private cache.

```sh
./build.sh
./build.sh --lod=off
./build.sh --docker --lod=on
./build.sh --docker --lod=off
```

The AMD64 Docker builder attempts to install Blender for `auto` and `on`. The runtime image contains no Blender. To require functional LODs for a distribution build, run `./build.sh --docker --lod=on` with your resources and private identity registry. See [LOD generation and caching](docs/reviewed-vehicle-lods.md).

## Build a private Docker image for Ubuntu

With Docker Engine and Buildx available, put your original files and optional collections in `inputs/` as described above. The build packages One Player, IPX, the dedicated HOST, the relay and LiveKit into one Linux amd64 image. Apple Silicon requires an amd64-capable Linux builder. Production disables diagnostic capture by default.

```sh
./build.sh --docker
./scripts/export-docker.sh nfs-recompiled:local build/nfs3-portable
scp -r build/nfs3-portable user@ubuntu-host:~/
```

To build a diagnostic image under a separate local tag, run:

```sh
NFS_DOCKER_IMAGE=nfs-recompiled:diagnostics ./build.sh --docker --diagnostics
```

The old `/play/` link opens the unified page. [Upgrade an existing installation](docs/docker-deployment.md#upgrade-an-existing-installation)

On the Ubuntu x86-64 host, install Docker Engine with Compose, Python 3 and OpenSSL. Replace the example IP with the host's IPv4 address.

```sh
cd ~/nfs3-portable
sha256sum -c SHA256SUMS
gzip -dc nfs-recompiled-linux-amd64.tar.gz | docker image load
./docker/configure.sh 192.168.1.42
docker compose up -d
```

Trust `deployment/ca.pem` on your client devices. With the default HTTPS port, open `https://192.168.1.42:8083/nfs3hp.html` and choose a mode in **Game Setup**. Keep the image and archive private. The deployment guide covers custom ports, certificates, WebRTC, TURN and service operation. [Docker deployment guide](docs/docker-deployment.md)

## Origins, credits and permissions

- **Original game:** *Need for Speed III: Hot Pursuit* is an Electronic Arts game. This is an unofficial port. Supply your own legally obtained game files and keep generated packages containing game data local unless you have redistribution rights.
- **Upstream:** the original `motor-dev/nfs-recompiled` repository, with commits credited to **TryCatch2022**, provides static x86-to-C++ translation, the virtual x86 runtime and the Win32 compatibility layer. **upupua-epops and the `port-web` contributors** developed this Modern Patch browser target, the Glide3/WebGL 2 renderer, web controls, dedicated IPX and voice integration, add-ons, rewards, and local persistence. [Upstream project](https://github.com/motor-dev/nfs-recompiled) · [Web fork](https://github.com/upupua-epops/nfs-recompiled-web/tree/port-web)
- **Modern Patch:** credited to **VEG** and the contributors listed by the patch project. Obtain the original archive there. [Modern Patch](https://veg.by/en/projects/nfs3/)
- **Add-ons:** thanks to **NFSAddons** for hosting the HD models and additional cars. The HD collection includes **rata_536**'s work. The Datsun 240Z is by **Justin Martin (IH8COPS)**, converted with **Skoti**, with engine sound credited to **PedroBLR**. The Ferrari F40 is by **Thomas Egelkraut**. Each download may set its own terms. Keep its original notices and check permission before redistributing or modifying it. [NFSAddons](https://www.nfsaddons.com/) · [NFS3 HD](https://www.nfsaddons.com/projects/nfshp/245/rata-536-nfs3-hd-stage-2.html) · [Add-on credits and terms](docs/addon-credits.md)
- **Licenses:** the upstream and web fork currently have no repository-wide license file. The SDL notice is kept in the source tree. The package includes Node.js (MIT and third-party notices) and LiveKit Server and Client (Apache 2.0) notices in `licenses/`. These terms apply to their respective components. [SDL notice](sdl3/include/SDL3/SDL_copying.h)
