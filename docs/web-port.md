# NFS III browser port

Historical investigation record. Modern is now the only active target, served
at the main URL. Use [the active Modern guide](modern-active-development.md)
for current commands and limitations; original-serving and preview instructions
below describe the earlier stages.

## Functional checkpoint

The user **manually completed a full race without problems in Safari 26.2** on
2026-10-24 with **nfs3-perf-20261024T205132Z**, and confirmed the first functional
milestone. This validates that run only, not other cars, tracks, modes or devices.
Automation did not complete the race. See [manual-validation.md](manual-validation.md)
for the exact evidence boundary and the unexplained one-time return from RACE to
selection that disappeared after reloading.

The milestone requires selecting a car/course, driving a complete race and
reaching results with sufficiently stable controls, graphics, audio and simulation.
A successful compilation, menu or circuit load alone does not satisfy it.

## Build and run

The existing Emscripten SDK is used; no new system tools are required. This
workspace used Emscripten 6.0.13, SDL3 3.4.2, CMake 4.4.4 and Ninja 1.13.2 on
macOS Apple Silicon. There was no applicable AGENTS.md in the checkout or its
ancestors. No Neo Geo/ngdevkit hardware or toolchain requirements apply.

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
# Once only, into a NEW directory; never overwrite a previous preparation:
python3 scripts/prepare-web-data.py local/resource-audit-egqtxajs/original-cd-files --output local/web-data-paths
NFS_WEB_MODE=perf bash scripts/build-web.sh local/web-data-paths
node scripts/check-web-build.cjs build/web-perf
node scripts/check-web-launcher.cjs build/web-perf
python3 scripts/serve-web.py
```

The prepared directory already exists in this workspace. Omit preparation for
subsequent builds; the script refuses overwrites. Another extraction/staging copy
must use a new English directory name under `local/` and be passed to the build
script. Preparation lowercases paths and records original asset hashes. It
includes the CD's `NFS3.EXE` only as non-executable data for the original CD check;
the engine runs the existing translated C++, not that Windows PE.

The bundle contains 965 original assets (478,334,241 bytes), plus an asset manifest
and reconstructed 27-entry `install.win`. The two text roots must both remain:
omitting the second shifted later slots and made the engine open text in SAVE.
No original binaries were regenerated, no installer was run and no Modern Patch
files were mixed into the data. The large package (~456 MiB) still needs loading
and memory evaluation before any partitioning/lazy loading work.

`NFS_EMSDK` selects another already installed SDK; `NFS_BUILD_JOBS` controls
parallelism (default 4). SDK sources/libraries are cached only under ignored
`local/emscripten-ports` and `local/emscripten-cache`. The SDL source version fixed
by the SDK was downloaded and SHA-512 checked in the initial port work; this did
not install system tools or modify the shared SDK.

| Profile | Command | Output | Purpose |
| --- | --- | --- | --- |
| Performance (default) | `NFS_WEB_MODE=perf bash scripts/build-web.sh` | `build/web-perf` | C++ and link `-O3`, runtime assertions, aggregated telemetry |
| Debug | `NFS_WEB_MODE=debug bash scripts/build-web.sh` | `build/web-debug` | `-O1 -g3`, no inlining, DWARF, GL/stack checks and diagnostic probes |
| Profiled reference | `NFS_WEB_MODE=profile-debug bash scripts/build-web.sh` | `build/web-profile-debug` | Instrumented Debug comparison without the extra test targets |

`NFS_WEB_DEBUG=1` still selects Debug. MMX remains enabled and the normal FPU is
retained. The x87/NASM pedantic FPU variant is rejected on WebAssembly. No fast-math,
physics scaling or simulation-clock workaround was introduced. A rebuild receives
a new identity and is not automatically the manually validated build.

## Server and build coherence

The only supported game URL is **http://127.0.0.1:8001/nfs3hp.html**. The server
binds loopback only, defaults to `build/web-perf`, validates artifact sizes and
SHA-256 hashes and sets COOP/COEP plus no-store headers. HTML/server/WASM identity
mismatches block Start. JS, worker, WASM and data URLs carry the build ID.
Restart the verified project server after rebuilding. If 8001 is occupied, inspect
`lsof -nP -iTCP:8001 -sTCP:LISTEN`, its command and working directory. Do not switch
ports automatically or terminate unrelated processes. Port 4444 is only the local
Safari WebDriver control connection, not another game server.

Keep `local/`, builds, originals, archives, logs, screenshots, dependency caches
and generated artifacts out of Git and public hosting. `.data` contains original
game resources. Source templates under `web/` and C++ are maintained; generated
JS/WASM must not be edited manually.

## Implementation and checks

- Emscripten uses SDL3, pthread main and an eight-worker pool, WASM SIMD/SSE2 and
  WebGL2. Desktop dependency discovery is separate; NFS II is not a web target.
- Web presentation uses GLSL ES 3.00 and a fullscreen triangle. Glide uses explicit
  projection and byte texture uploads. DirectDraw and Glide share one SDL web
  context per window; the main thread owns the canvas and receives WebGL proxy
  calls. Context and commit failures retain their fatal checks.
- MessageBox diagnostics preserve full messages and stacks and use a main-thread
  UI callback, without worker `alert` calls or bypassing fatal game termination.
- One dedicated timer pthread dispatches original callbacks despite the blocked
  game worker's JS event loop, with cancellation and shutdown before app teardown.
- Fixed counters/histograms measure frame submission, rendering/presentation,
  proxy waits, VM contention, timers, file reads and audio feeding. The bounded
  log preview retains complete downloadable reports and explicitly counts only
  the known repeated mprotect warning. Unexpected errors remain complete.

```sh
# After building the separate Debug targets:
node scripts/check-web-diagnostics.cjs build/web-debug
node scripts/run-web-probe.cjs build/web-debug/web_timers_test.js
```

Node checks verify runtime/build identity, all original asset hashes, path slots
and MEMFS writes; they do not call game main. Debug probes check full worker
messages, main-thread UI/fatal termination, positive/negative translated CD guards
and timer callbacks/cancellation/shutdown/restart. Launcher checks use a simulated
DOM and validate identity rejection plus full-log preservation. These are not
manual full-race tests. The existing Safari helper performs bounded startup or
short inspection only; do not use it to complete races automatically.

Historical investigations: [startup](startup-diagnostics.md),
[renderer](renderer-diagnostics.md), [timers and paths](timer-diagnostics.md),
[performance](performance-diagnostics.md). Earlier statements that a milestone was
unvalidated describe those earlier stages, not the user's later completion.

## Repeating or extending manual validation

1. Open 8001 in a visible Safari tab, confirm the ID, press Start game and Enable
   audio. Give the canvas focus and verify the actual game control mappings.
2. Record car, course, mode, laps, assists and input keys. The earlier automated
   Corvette/Hometown/two-lap samples are not proof of the user's completed setup.
3. Mark intro/menu/race explicitly for useful telemetry. Keep loading/paused time
   separate from a comparison of 60 wall-clock seconds with the running race clock.
4. Drive to the finish/results and inspect graphics, sound and sustained steering,
   throttle/brake behavior. Download the log before reload or after any failure.
   Report the first error and last reached screen. Only the user validates a full
   race; other configurations need their own evidence.

Current saves and settings are in **MEMFS only**, without IndexedDB synchronization;
reload loses them. Broader configuration coverage, repeated-session stability,
precision beyond the observed run and diagnosis of the transient RACE return
remain open. Do not fabricate missing files or infer benign resource failures
from a successful race alone.
