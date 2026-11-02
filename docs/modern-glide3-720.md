# Modern Glide3: explicit 1280×720 preview

User follow-up: the015835Z720p race log shows a transient native deadline-debt
reset and incomplete recovery, not sustained slow simulation or full speed
validation. High detail coexists with View Distance Medium. See the
[incident and native-LOD review](modern-glide3-720-incident-review.md) for the
measured episode and the isolated, observation-only follow-up preview.


Build **nfs3-glide3-game-preview-20261101T015835Z**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261101T015835Z/nfs3hp.html>

Based on221253Z's batching, changed-state application, owned-context proof reuse,
opaque canvas and passive clock/scheduler observer. No physics, native frequency,
clock scale, pacing, synchronization, texture format, mip policy or effect is
changed. The user's near-one221253Z clock result applies only to its documented
640×480/High/View Distance Medium sample, including its transient delay/recovery.
The initial increment had no720p race-performance validation; the later user
log review above records a transient deficit and incomplete recovery. Windows Modern Patch remains
the fidelity target; the Glide2 comparison is deferred.

Temporary MEMFS only: no IndexedDB mount, restoration, migration or save write.
All previous artifacts, reference resources and pending source work are retained.
Main remains `nfs3-modern-texture-clamp-20261029T025113Z` on port8001. No commit/push.

## Native mode contract and menu

Pinned Modern1.3.0 THRASH DLL SHA-256:
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
The DLL is unchanged; only its separate generated manifest and backend contract
inventory are refreshed. At native RVAs1adc..1b1e it distinguishes standard
codes≤0x17 from a packed width/height word, retaining the original word for
opening. Code and callsite checks establish this driver protocol rather than
assuming a standard enum or the functional Glide2 extension:

| Menu mode | Glide3 value passed through actual THRASH |
| --- | --- |
|640×480 |7 |
|800×600 |8 |
|856×480 |10 |
|1280×720 |`0x02d00500` (low16: width, high16: height) |

The Glide2 private `0x10000` is rejected by this backend. No original table is
patched or extended manually. `grQueryResolutions` exposes the four verified
modes, refresh0, two color buffers and aux0/1. THRASH performs its own native
insertion/sorting and enum-side-table construction. Its **about must be built
before init populates the dynamic table**, as in real NFS discovery. The final
native count5 includes unused index0; indices1..4 hold the four modes. Native
menu enumeration produces four rows and preserves their actual IDs/order.

The existing Modern game Done adaptation is reused unchanged. It keeps an
explicit last-row selection instead of a maximum-area sentinel, preserves
native nearest-mode resolution, configuration fields, cancellation backup,
HUD rebuild and reopening.1280/720 fit the native16-bit preference fields.
The real driver's own table supplies dimensions and mapping; the old driver's
private extension/base-read adaptations are not used for Glide3.
No new label, resource-menu row or binary/reference file transformation is
needed. Session settings are lost on reload by design in this isolated preview.

## Targets, ownership and failure behavior

`SurfaceLayout` validates only advertised dimensions before computing sizes;
zero, negative, overflowing and non-advertised requests remain invalid. Existing
host maximum texture/renderbuffer/viewport limits apply. Scratch discovery and
actual SDL attachment allocate-check every announced size with/without depth.
The virtual framebuffer budget remains16 MiB and virtual TMU budget16 MiB;
neither is a measurement of host VRAM. Guest texture edge256 remains provisional
and unchanged. Framebuffer color attachments are not game texture capabilities.

At1280×720:

| Storage / size | Bytes / contract |
| --- | --- |
|RGB565 LFB row / full surface |2,560 /1,843,200 |
|One RGBA8 surface |3,686,400 |
|Two owned RGBA8 targets plus nominal4-byte depth storage |11,059,200; within the unchanged owned-framebuffer budget |
|Two simultaneous front/back RGB565 guest mappings |3,686,400 maximum, plus host conversion/staging allocations |

Depth is DEPTH_COMPONENT24, with its prior normalized guest-depth semantics.
Browser/default/SDL buffers and driver padding are additional host storage,
not included in the owned-FBO estimate. Allocation and conversion work increase
with pixel count:720p has three times640×480's pixels. This is a cost estimate,
not a performance result or a reason to reduce quality.

Opening now stages FBO/color/depth allocation **before resizing** SDL/canvas.
Only successful framebuffer completeness, drawing-buffer size and viewport
checks commit a token. Candidate failure deletes partial objects and restores
the old backing/viewport when needed. A live-mode open is rejected unchanged.
The real THRASH switch closes its former mode before opening the new one; if
that new allocation fails, its return is failure and the mode stays explicitly
closed. There is no invented success or silent640 fallback. A subsequent valid
request can reopen. Failure of a canvas rollback is itself logged.

LFB READ/WRITE remain distinct, upper-left RGB565, same-buffer shared staging,
with checked pitch/ranges and data ownership until final unlock. Read-only edits
are not published; writes affect color without clearing Z. Output is committed
only after successful guest allocation and GPU read. Closing a live context
with an active LFB lock is now rejected, preserving its token, state and pointer
until unlock; it previously could free that mapping. Wrong/stale tokens retain
their existing failure semantics. Normal close/shutdown releases owned storage.
No GPU completion wait, LFB barrier or VM/graphics handoff was removed.

## Projection, passes and presentation

The Modern executable still computes FOV, aspect-aware HUD and mirror geometry;
no replacement projection or HUD correction is introduced. Existing native720
projection analysis in [the functional720 report](internal-resolution-720.md)
continues to describe that inspected executable path; it does not establish
all-camera/circuit rendering correctness with the experimental driver.

The backend allocates the actual requested dimensions and retains its full-target
viewport. `grClipWindow` applies native subrectangle scissors for mirror/HUD
passes without changing target dimensions. Bounded records log each distinct
accepted clip once per opened context (maximum16), separately from full-target
states. They are **Glide state/contract records**, not a GPU framebuffer read
or a certified camera ID; a subrectangle is not indiscriminately called a mirror.
The GPU pattern separately verifies its subrectangle's coverage and unchanged
full-target viewport. The user's race log will contain the actual native clips.

On opening, `[webgl-open]` records requested code, target, drawing buffer and
queried viewport; `[glide3-canvas-extent]` records actual browser backing,
drawing buffer, CSS size and DPR. Safari's synthetic native720 run verifies
1280×720 backing/drawing buffer/viewport at DPR2 with800×450 CSS, not2560×1440.
Presentation copies the full selected front image at the actual dimensions.

The experimental launcher now embeds the **existing** standard fullscreen
controller, with a real-click fullscreen button and Focus game control. Its
container keeps launcher controls accessible. Fitting uses the active source
aspect, not a fixed4:3 ratio or DPR multiplication; it never writes backing size
or calls a new SDL/GL fullscreen mode. The existing Escape/held-key-release/error
behavior is retained. Five-second/download reports include fullscreen/backing/
CSS state. Actual Safari fullscreen/input acceptance remains manual.

## Tests and observed execution

Final isolated GPU probe:
**nfs-glide3-video-720-regression-20261101T020331Z**, Safari26.2.

- Real DLL DllMain → THRASH_about → init → about creates the dynamic mode table.
  Pinned isolated game-menu fragments use that table and the production
  `videoMenuEvent` adapter: all four rows pass Done/reopen/native ID retrieval
  twice; cancellation restores the confirmed640 selection without opening a
  context. UI/string/HUD services are explicit doubles; this is not real keyboard
  input or interactive menu acceptance. The unused legacy-about helper has a
  fatal link-only guard, never an active Glide2 implementation in the probe.
- Actual THRASH_setvideomode, texture allocation/update/binding, quad/clipping,
  lockwindow/unlockwindow and pageflip traverse the DLL for640→720→640. GPU
  checks cover texture colors at all four corners, Z occlusion, subrectangle
  coverage/full viewport, front/default presentation, RGB565 pitch/last-row
  offsets, last-pixel writes, read-only non-publication, Z preservation and
  mapping lifetime. A token changes on reopening; final resources are released.
- Actual guest-pool exhaustion during720 LFB lock returns failure without
  touching its output pointer or live token; releasing test allocations permits
  a subsequent successful real driver lock. This is a controlled negative test,
  not an observed game OOM.
- A controlled failure after the first real candidate FBO is reached through
  THRASH_setvideomode. Partial objects are verified deleted,720 opening returns0,
  old640 backing is retained and a subsequent native640 open succeeds. No fake
  unsupported-function success or permanent failure injection exists in game.
- All eleven isolated Safari scenarios pass: video modes, full/delta state A/B,
  batching A/B, normal texture pattern, resource/lifecycle, uniform queries,
  intentional deferred-error boundary, TMU reuse, serialized state, native scope
  and menu sequence. Retained RGB565/ARGB1555/ARGB4444, fog, line, LFB, depth and
  opaque-sky checks pass. The intentional-error scenario correctly stops.
- The97-case Python/native suite has96 passes and one Node-dependent skip in
  its last shell environment; that case is then rerun successfully with the
  existing SDK Node (four-case capture module PASS). No dependency is installed.
  Node strict temporary launcher, existing fullscreen DOM controller and eight
  ABI/module/TLS/lifecycle checks pass. Real SDL guest-thread/VM/semaphore
  retirement and ownership tests pass. The new native packed-mode/counter pins,
  layout bounds and observer640/720 configuration-window tests pass.
- Game generation, C++ compilation and WASM link pass separately. Release remains
  O3/g2, ASSERTIONS1, pthread/SIMD; Debug remains separate. Existing pthread/
  memory-growth and large-data-package warnings remain visible. Driver generation
  still retains its21 unsupported CRT sites and game60 sites, with fatal paths.
- Actual integrated startup was checked in Safari: Start, one native intro
  Escape, then automatic menu observation only. No navigation/options/race or
  fullscreen action is automated. The page is visible/focused,640×480, opaque,
  temporary and records no fatal/snapshot error. Fresh observer reason1 and0
  valid race seconds correctly exclude it. This does not validate an interactive
 720 selection, borrowed-SDL720 race, performance, HUD appearance or audible quality.

## Reproducibility and changed files

Separate generation folders: `build/modern-glide3-game-driver-generation-v7`
and `build/modern-glide3-game-generation-v12`. They retain the verified input
binary hashes, interfaces and collision checks; source files were not edited
by hand after generation. Existing derived preview resources are reused read-only.
The isolated menu fixture is immutable and keyed by generator/input hashes.

Implementation: `open_contract.h`, `webgl_device.h`, `lfb_surface.h`,
`runtime_api.h`, `draw_api_impl.h`, `contracts.json`, `game_preview.html` under
`experiments/modern-glide3/`. Probe integration: its CMake, loader, preview HTML
and new `video_mode_probe.h`; `scripts/generate-video-selection-probe.py`,
the GPU checker and both staging scripts. Tests: `glide3_resources.cpp`,
`glide3_race_clock.cpp`, `test_modern_glide3.py`, `glide3_temporary_launcher.cjs`.
The production menu adapter and shared fullscreen module are reused unchanged.
Documentation links in active-development/manual-validation records are updated.

The staged preview owns its manifest/HTML/JS/WASM/data/symbols. Source/dependency
and artifact checks prevent stale combinations; fullscreen source and menu
fixture provenance are included. No original game or patch resources, DLL,
generated output or log is intended for version control.

## Original manual720 run requested with015835Z (historical)

1. Open the new URL and verify the build ID. In Options → Graphics choose
   **1280×720 → Done → reopen Graphics**: selection must remain1280×720.
   To check cancellation there, select640×480 and Cancel/Escape, then reopen:
   the confirmed720 choice must remain.
2. Use the same car/track/camera/weather and all settings as the validated221253Z
   run: High Car/Rear View/Horizon/Effects and **View Distance Medium**, Fog
   Original. No stored setting is silently rewritten or restored by the preview.
3. Start the race manually. After GO, drive roughly45–60 real seconds without
   pausing/changing tabs; **Download log while still racing**. No marker, console,
   manual stopwatch or completed race is required. The log reports requested/
   applied dimensions, configuration-separated world/HUD/scheduler timing and
   backend costs;720p performance acceptance awaits that evidence.
4. Afterwards check fullscreen entry/exit, image/HUD/mirror proportions, focus
   and controls. Return to menus and confirm640×480 with Done/reopen. Download
   a second log after that transition so it is included; no second race is needed.
   Report any visual/input issue. No extra screenshot is required by this task.

Transparencies, cables, shadows/halos, CRT, Credits→More and other deferred
defects stay separate. Enabling720p does not close them or prove Windows parity.
