# Modern Glide3: bounded Full HD increment

## User acceptance after the technical preview

The user confirms manual Safari acceptance of
**nfs3-glide3-1080-preview-20261102T204955Z**:

- A real race at1920x1080, High, Full View Distance and Fog Original, with the
  rear-view mirror enabled. The user found the car, circuit, HUD, mirror and
  minimap visually satisfactory.
- The supplied acceptance summary records **93.24 valid real seconds**,
  simulation/real **0.999982x**, and **zero discontinuities** in that sample.
- 1920x1080 settings persistence and restoration after reloading Safari are
  explicitly accepted by the user.
- Manual1280x720 regression is explicitly accepted by the user.

This evidence is user-supplied acceptance, distinct from the automated tests
below. No new race or browser interaction is performed for the checkpoint,
and no new log is independently parsed for these acceptance figures. This does
not validate every track, car, camera, weather condition, material, frame-pacing
scenario or Windows pixel equivalence. Native save-game/ghost/replay restoration
is outside this acceptance.

## Audit before implementation

The existing Modern THRASH 1.3.0 DLL decodes resolutions above `0x17` as
`width | (height << 16)` at native RVAs `0x1adc..0x1b1e`, and retains that code
for opening. The pinned-instruction regression already verifies this path.
1920x1080 is `0x04380780`, distinct from Glide2's private 720p enum. No DLL,
generated instructions, native resolution/menu resources or projection rewrite
is required.

| Layer | Actual dependency / boundary | Full HD decision |
| --- | --- | --- |
| Glide3 enumeration/open | `open_contract.h::Modes`, `resolutions`, `SurfaceLayout`; real THRASH builds/sorts its table from query records | Append one explicit packed mode; retain all four existing codes. |
| Game menu | Shared `web_video_modes.cpp::videoMenuEvent` retains explicit dimensions for the last row instead of a maximum-area sentinel | Its capacity assertion currently uses Glide2's <=720p layout. Use the Glide3 layout only in the Glide3 game/probe compile profiles. Preserve Glide2's check. |
| GPU targets | `webgl_device.h::allocate/open` stages two RGBA8 targets plus optional DEPTH_COMPONENT24, checks host limits/completeness and commits only after backing/viewport checks | The fixed 16-MiB owned-FBO budget demonstrably rejects 1080p: three nominal four-byte attachments need 24,883,200 bytes. Derive the budget from the maximum advertised surface, without changing the separate 16-MiB TMU. |
| Capability query | `BackendCatalog::measured` / `Environment::query(0x0c)` return virtual framebuffer bytes, not host VRAM | Return the same explicit owned-FBO budget used by allocation. Discovery and SDL attachment still allocation-check every advertised mode. |
| LFB | `LfbSurface` derives dimensions, RGB565 pitch and validated guest mapping from `SurfaceLayout` | At 1080p pitch=3,840, packed bytes=4,147,200, RGBA bytes=8,294,400. Existing ownership/read-write/unlock/close barriers remain. |
| Projection/HUD/mirror | Modern native `sub_4be5e0`, `sub_4dbc48`, `sub_4dbcc0`, `sub_4bf260`, `sub_485680`; existing mode change invokes rebuild | Reuse unchanged. 1080p has the same 16:9 aspect as 720p. Mathematical Full/Centered/Automatic model: virtual `(0,-180,1920,1440)`, physical clip `(0,0,1920,1080)`, center `(960,540)`, focal magnitudes720, HUD rectangle `(240,0,1440,1080)`. This is not all-camera visual acceptance. |
| Menus / SDL / input | Menus retain their native 640x480 requests; SDL window and backing resize through existing open path; pointer translation uses logical size | No separate DirectDraw/Glide2 1080p mode is needed by the established Glide3 flow. Full HD startup/race remains subject to actual execution. |
| CSS/fullscreen/DPR | Shared aspect-aware fullscreen controller reads canvas backing dimensions; SDL canvas resize callback is disabled | Keep CSS-only fitting, no automatic DPR multiplier and no input remapping change. |
| Persistence | Native config width/height uint16 at `0xd8/0xda`, active dimensions at `0x16a4/0x16a8`; shared byte/hash validator has no 720p dimension ceiling | 1920/1080 fit without migration. Reuse native Done writer and acknowledged IDBFS transaction; no save format or namespace change. Automated fixtures must not access real databases. |

The extra pixel count is 2.25 times 720p. Nominal two-color-plus-depth storage
is 23.73 MiB; the default/browser buffer, padding and LFB/conversion allocations
are additional costs. These are allocation estimates, not GPU timing or a
prediction of race simulation speed. A mode allocation failure must remain an
explicit failure, with partial resources cleaned and no silent lower-mode success.

This is an isolated Glide3 increment. Preserve FIFO admission, Draw/Dispatch
sampling, batching, alpha=false, all five Fog levels and native physics/timing.
Do not enlarge texture capabilities, change materials or rebuild the stable
Glide2 route merely to add a Glide3 mode.

## Validation record

### Isolated preview

Build **nfs3-glide3-1080-preview-20261102T204955Z**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-1080-preview-20261102T204955Z/nfs3hp.html?graphicsAudit=1>

Release, C++/link `-O3`, assertions and symbols retained, existing pthread/SIMD
and performance configuration. The separate debug profile is untouched.
Persistent settings use the established **`/nfs3-glide3-user`** profile, schema2;
no migration, reset or import is performed. Automated startup used only
`/nfs3-storage-test-full-hd-startup-20261102`, never that real database.
The temporary profile, principal URL and existing previews remain available.

The main URL still serves `nfs3-modern-texture-clamp-20261029T025113Z`.
Manifest hashes for all principal artifacts and the existing `010101Z` and
`194504Z` Glide3 previews were checked unchanged. New HTML, JS, WASM, data and
symbols were streamed through HTTP and matched the new manifest hashes, with
no-store/COOP/COEP headers. No server restart or port change was necessary.

### Tests actually performed

- New ignored driver generation and game-integration outputs use the pinned
  reference inputs without modifying them. The driver still reports the same
  **21 unsupported CRT instruction sites**; their fatal behavior is retained.
  No generated C++ was edited manually.
- Game, loader and selected Node/WASM probes compiled and linked. Existing SDK
  warnings remain: pthreads with memory growth and the roughly458-MB asset
  package. Tool caches/ports stay inside `local/`; no tools were installed.
- Python Glide3 regressions: **50 tests, five explicitly skipped**; native
  video-selection generator tests:3; projection tests:5; Fog-menu tests:4.
- Node/WASM: unchanged Glide2 legacy/856/720 layout, extended-table ABI,
  growth/rollback/exhaustion and canary tests; configuration writer ABI; guest
  threads/TLS; FIFO admission; SDL navigation-to-Win32 delivery; native
  DirectInput initialization; five-level Fog/menu contracts all PASS.
- Node controlled storage fixtures now roundtrip 1920x1080 byte-for-byte in
  addition to all four existing modes, including failure/retry and preference
  retention. This is **not actual Safari IndexedDB durability or a real native
  menu save**. Fullscreen DOM fixtures include1080p, transitions and DPR3 while
  preserving1920x1080 backing. No production storage/fullscreen logic changed.
- Safari26.2 isolated GPU probe
  `nfs-glide3-1080-probe-20261102-v1`: real THRASH table and translated native
  menu fragments confirm/reopen all **five** modes twice. The fragments double
  UI/string/HUD services, not the driver table or resolution application.
  Cancel of pending720/1080 restores confirmed640 without opening a context.
- Real THRASH `setvideomode`: **640 -> 720 -> 1080 -> 720 -> 640**. At Full HD,
  the recorded request is `0x04380780`; target, backing, drawing buffer and
  queried viewport are all **1920x1080**. DEPTH_COMPONENT24 attachment dimensions
  are also queried/asserted. RGB565 textured corner pixels, depth occlusion,
  mirror-like subrectangle clipping, full-target presentation and both LFB
  extreme corners/pitch/lifetime pass by GPU readback. Read-only locks do not
  publish edits; LFB writes preserve Z. Actual guest-pool exhaustion at720/1080
  and injected partial GPU allocation failure preserve the documented failure
  state/cleanup; subsequent640 reopening works. Expected failure diagnostics in
  this probe are intentional, not successful allocations disguised as failures.
- Additional Safari GPU scenarios PASS: existing29-sample draw fixture, normal
  initialization/pattern, RGB565, ARGB1555(29 samples), ARGB4444(42), lines(19),
  original/custom five-level Fog(67, including52 level samples), LFB, raster/
  opaque-sky and serialized state/resource invalidation contracts. Draw timing
  A/B contract retains **exact RGBA equality** in all four runs and equal work
  counters. These are synthetic scene contracts, not Windows or game-scene
  visual equivalence.
- Safari game startup: Start only,35-second observation, no game/menu input.
  The title MAD decoder and LFB presentation progress at their native640x480
  menu/intro size without recorded fatal markers. This run does **not** select
  1080p, validate the menu or start a race. No real user save namespace is opened.
- Whitespace/diff checks passed during implementation. The subsequent
  user-authorized checkpoint includes this source and documentation; generated
  previews, reference inputs, logs and local evidence remain excluded.

Ignored evidence: `local/full-hd-v1/`; GPU logs under
`local/glide3-feasibility/context/nfs-glide3-1080-probe-20261102-v1-*`;
startup evidence under `local/glide3-feasibility/game/`.

### Checkpoint verification

For the user-authorized checkpoint, both the game and isolated driver build
targets are up to date (`ninja: no work to do`). The selected Node/WASM targets
are also built. All **62 host regressions pass without skips**:50 Glide3,
three native video-selection, five projection and four Fog-menu checks. The
storage/fullscreen/graphics-launcher JavaScript fixtures pass, as do eight
Node/WASM probes covering legacy video, configuration ABI, threads/TLS, FIFO,
pause input, Fog, nested Fog menus and DirectInput initialization. The isolated
loader's module/ABI/TLS/lifecycle/identity/catalog and explicit-failure checks
also pass. No browser or race is executed for this checkpoint. These checks do
not replace the earlier GPU evidence or the user's separate manual acceptance.
Checkpoint-only test output remains ignored under `local/full-hd-checkpoint-v1/`.

### Files changed in this increment

| Files | Purpose |
| --- | --- |
| `experiments/modern-glide3/open_contract.h` | Append1920x1080 packed mode; derive owned-FBO budget with retained16-MiB floor. |
| `experiments/modern-glide3/webgl_device.h`, `backend_profile.h` | Use the same budget for allocation and virtual framebuffer query; no texture-budget/material change. |
| `src/nfs3hp/web_video_modes.cpp` | Use Glide3 dimensions for the explicit-last-row assertion only in Glide3 profiles; preserve Glide2 capacity check. |
| `experiments/modern-glide3/CMakeLists.txt` | Identify the isolated Glide3 video-menu probe compile path. Previous graphics-audit changes in this file are retained. |
| `experiments/modern-glide3/contracts.json` | Update advertised mode-contract inventory; regenerate separately to keep manifests coherent. |
| `experiments/modern-glide3/video_mode_probe.h` | Five-mode native roundtrips/cancel; actual GPU1080p/depth/LFB/transitions and failure cleanup. |
| `scripts/check-modern-glide3-preview.py` | Expect five menu rows and five tested transitions, explicitly require1080p. |
| `tests/glide3_resources.cpp`, `tests/test_modern_widescreen.py` | Packed code, sizes, prior budget rejection, invalids, modes and native projection-model regression. |
| `scripts/check-video-settings-storage.cjs`, `scripts/check-web-fullscreen.cjs` |1080p controlled persistence and CSS/DPR regression cases only. |
| `docs/modern-glide3-1080.md` | Audit, evidence, limits and manual acceptance. |

Other pending graphics-audit source/documentation changes predate this increment
and are preserved. The renderer shaders, blending/filtering/mip policy, THRASH
instructions, FIFO, timers, physics and production persistence controller are
unchanged by this work.

## Reproducible manual acceptance procedure

The user has accepted the scoped results above; these steps retain the original
reproduction procedure, not a request to repeat the accepted test. Do not infer
acceptance of every individual optional step from the overall report.

1. Open the preview URL above. In **Options -> Graphics**, select1920x1080,
   Done, then reopen Graphics and confirm it remains selected. Change to720p
   and cancel once: the confirmed1080p choice must remain.
2. Wait for **Saved locally** after confirming settings, reload this preview
   and verify1920x1080 restoration. Do not reload while saving. This is the
   existing Glide3 settings database, not Glide2's database.
3. Start a race yourself, retaining High, Full and Fog Original for comparable
   conditions. Use only the normal configured cameras. Check scene proportions,
   HUD/speedometer/text, mirror and mouse/menu alignment; capture one ordinary
   race image. Test fullscreen entry/exit without changing the internal mode.
4. Drive45–60 seconds without pause/tab changes, then **Download log while in
   the race**. Existing resolution, pass/configuration, clock/scheduler and
   backend summaries require no manual marker or console. Return the full log,
   image and any observed defect. GPU probes alone do not establish race
   simulation speed, frame pacing, absence of texture failures or visual
   acceptance at1080p; the subsequent user acceptance has its own stated scope.
5. Return through the game's menus, select1280x720 and confirm/reopen. The
   previously validated mode must still work; compare framing in the same normal
   view if needed. Keep that smaller mode confirmed before using an older
   preview that does not advertise1080p.

No race was started automatically. Full HD has2.25 times720p's pixels, so any
performance comparison must use equivalent scene/settings. No native frequency,
time scale, debt handling, sleep or frame limiter was changed. The user's1080p
save/reload,720p regression and race-clock sample are accepted above; broad
all-camera/weather/circuit acceptance remains unestablished. No Windows pixel
reference is available and no parity is claimed.
