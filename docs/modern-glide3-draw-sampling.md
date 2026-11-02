# Production Draw duration sampling

## Scope and preview

Integrate only the Draw duration policy accepted after the
[isolated A/B](modern-glide3-draw-timing-ab.md). Every completed Draw scope still
increments its exact counter. Default duration selection is independently
1/1024 per host thread; unselected scopes do not query a clock or update duration
banks. Detailed timing remains available. Dispatch retains its existing sampler,
seed stream, counter/duration accounting and serialization unchanged.

Playable preview **nfs3-glide3-game-preview-20261102T010101Z**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261102T010101Z/nfs3hp.html>

This is a new directory, not a replacement for 210744Z or any older preview.
Storage remains temporary MEMFS: no IndexedDB restore, mount, sync or migration.
The principal clamp build and its user saves are untouched. The new build keeps
all existing video modes, opaque presentation (`alpha=false`), batching, range
validation, context ownership, synchronization, and resource lifetime policies.
There are no THRASH, shader, drawing-state, physics, AI or scheduler changes.

## Instrumentation contract versus 210744Z

210744Z uses schema 2: complete Draw `total`/`max` and sampled Dispatch durations.
The new operational **timingSchema: 4** changes only Draw duration collection;
schema 3 remains reserved for the historical, quiescent-only A/B exporter.

The new `cpuWallMs.draw` contains:

- `n`: exact completed scopes, including unselected scopes.
- `sampledCalls`, `sampleWeight: 1024`, `sampledDurationMs`: selected population
  and its raw inclusive duration sum, never multiplied into a population total.
- `fullyTimedCalls`, `fullyTimedDurationMs`: separately banked full-mode calls
  and durations, allowing a mode change without conflating the two populations.
- `observedMaxMs`: largest observed selected/full duration, or null when no
  observation exists; it is not the maximum of all Draw calls.

There is intentionally no Draw `total` or `max`. Policy, configured mode and
duration semantics are emitted explicitly. The race-log analyzer preserves these
fields and does not manufacture a legacy Draw total. Sample sums cannot be
compared directly with 210744Z's complete sums, added to Dispatch, or interpreted
as exclusive CPU or GPU time. Nanosecond accumulator units prevent per-call
microsecond truncation; they do not imply nanosecond clock accuracy.

Use `?drawTiming=full` on this preview URL to time every Draw without enabling
per-primitive logs or GL checks. `?diagnostics=verbose` also overrides Draw
sampling, as it already does for Dispatch. The full-only option does not change
Dispatch. Scope construction latches its mode; an in-flight scope finishes in
the bank in which it started.

Publication uses independent atomic counters and duration banks, collected by
the existing single snapshot reader. It does not inspect guest memory, acquire
a guest/context mutex, or wait for all writers to become idle. Concurrent events
can straddle adjacent collection windows: a row's `n` need not equal its selected
plus fully timed observations, and a maximum or duration may appear in a
neighboring row. No count is inferred by subtraction across these banks. Totals
over drained windows are exact; cross-window duration attribution is explicitly
approximate. The old probe-only quiescent exporter is not used in the game.

## Production-policy GPU verification

Independent probe **nfs-glide3-draw-sampling-20261102T005315Z** is compiled with
`GLIDE3_DRAW_TIMING_AB=OFF`. Its new scenarios assert that the actual production
Scope is used; the prototype wrapper cannot accidentally satisfy acceptance.

The 1280x720 fixture holds 4,096 terrain/main-and-mirror primitives, textures and
all states constant, adding 500 or 3,000 real THRASH_drawtri calls. Eight pairs
per load alternate Full/Sampled order, with 96 frames per round. Timing encloses
the complete submission loop using two outer timestamps; setup, formatting,
readback and full-image comparisons are outside it. Existing Dispatch sampling
and all optimizations stay enabled. Results in this execution:

| Extra triangles | Full ms/frame | Sampled ms/frame | Saved ms/frame | Mean paired reduction | Positive pairs |
| --- | ---: | ---: | ---: | ---: | ---: |
| 500 | 4.115781 | 3.340964 | 0.774817 | 18.825% | 8/8 |
| 3,000 | 5.891198 | 4.747579 | 1.143619 | 19.411% | 8/8 |

Paired reductions range 18.391..19.086% and 18.654..20.158%. Full/Sampled
per-frame standard deviations across rounds are 0.010139/0.004212 ms and
0.028906/0.008843 ms. These are complete synthetic submission-loop elapsed
times, including any waits, not isolated GPU time or measured race improvements.
The control is the same production Scope forced to full measurement, not a
rerun of the old 210744Z playable binary.

All 32 measured final images match their load's oracle byte for byte:
3,686,400 RGBA bytes each. Exact work counters and every timer completion count
match in each pair, including unchanged Dispatch counts. GL entries/draws per
frame remain 1,596/513 and 1,606/518. Sampling changes no graphical work.

The separate 640x480 contract scenario compares two richer correctness frames
and four timed rounds, each reading/comparing all 1,228,800 RGBA bytes. It covers
real THRASH texture replacement, RGB565/ARGB4444 transitions, alpha test/blending,
depth writes/comparisons and occluding geometry, fog, main/mirror clipping,
front/back selection, lines, LFB, grFinish and ownership retirement. All exact
work counters agree. Depth is verified through pixel/occlusion oracles, not a
raw depth-byte dump. These fixtures do not validate the unresolved visual defects
in actual race scenes or establish Windows visual parity.

## Regressions and reproducibility

- Python Modern Glide 3 suite: 45 tests, 44 pass and one existing Node-discovery
  skip. Both the skipped download test and the temporary launcher suite pass
  when invoked explicitly with the installed SDK Node executable.
- New deterministic production CPU tests cover exact counts, no unselected clock
  reads, full/detail overrides, latched mode changes, nested durations, short TLS
  lifetimes and an independent Draw PRNG that does not advance Dispatch's PRNG.
- Four concurrent host writers plus one live collector drain 131,072 completed
  scopes with exact full/selected counts and duration sums; no guest lock is
  added to publication. The race-log analyzer's five tests pass, including schema
  4 preservation without invented complete durations.
- Safari GPU scenarios `contracts`, `pattern`, `video-modes`, `serialized-state`,
  `sampler-state`, `range-validation` pass. Pattern includes the retained RGB565,
  29 ARGB1555, 42 ARGB4444, 15 fog and 19 line pixel checks, LFB, depth,
  normal initialization/reopening, real THRASH quads and opaque-sky presentation.
- The intentional `query-fault` fixture still stops explicitly on its injected
  failure. It is a tested error path, not a successful game draw.
- Node/WASM SDL/guest-thread regression passes: FS+4/TLS isolation, explicit
  semaphore/VM ordering, graphics retirement/reuse and no host-gate inversion.
  This test does not create GL or run a race.
- Source comparison verifies unchanged Dispatch sampler, constructor/destructor
  branches and snapshot serialization, and unchanged `draw_pipeline.h`.
- Before/after hashes for 18 protected principal/195351Z/210744Z artifacts and
  manifests match. The new staged manifest fingerprints its compiled sources,
  generated inputs and artifacts; all prior staged directories remain intact.
- Final playable-build startup in Safari runs for 20 seconds with only Start
  clicked: introduction/LFB progress, no recorded fatal error, no persistent
  storage object, `alpha=false`, three schema-4 summaries and both samplers
  configured. No triangles are submitted in this observed introduction interval;
  it is a startup check, not a menu/race Draw performance measurement. HTTP
  manifest identity, artifact lengths and HTML/JS hashes agree; every staged
  source fingerprint matches the workspace at completion. The full-only query
  was also checked through the real launcher/WASM binding in the preceding
  candidate: Draw full, Dispatch sampled, verbose off, without starting the game.

Ignored evidence is under `local/glide3-feasibility/draw-sampling-integration/`
and `local/glide3-feasibility/context/nfs-glide3-draw-sampling-20261102T005315Z-*`.
The production A/B rows contain raw times, all counters and full-RGBA checks.

Run the CPU suite with the existing approved Python. For GPU probes:

```sh
local/modern-tools-py313/bin/python -B scripts/check-modern-glide3-preview.py \
  --id nfs-glide3-draw-sampling-20261102T005315Z \
  --scenarios draw-sampling-contract draw-sampling --checks frame
```

## Manual acceptance still required

Use this preview with the same comparison configuration: 1280x720, High,
View Distance Full and Fog Original. Drive for 45–60 seconds without pausing or
switching tabs, then use Download log while still racing. No manual markers or
console interaction are needed. The existing configuration-tagged clock and
scheduler observers remain unmodified. Compare simulation/real ratios and
equivalent scene/work windows, not sampled Draw sums against older full sums.
No race-speed claim is made before the user's result. Transparency, cables,
shadows/halos and any still-reproducing menu overlaps remain separate issues.

The final harness control also explicitly forces full timing in the historical
wrapper's direct-Full empty-loop case; it must not silently inherit the new
sampled default. This probe-only compatibility adjustment is not a second
renderer optimization. A final acceptance rerun in probe
`nfs-glide3-draw-sampling-20261102T010022Z` also passes exact image/work checks.
Its timings are excluded from the table because compilation overlapped it.
The first probe's controlled measurement remains the performance evidence.

Changed operational sources are `experiments/modern-glide3/diagnostics.h`,
`game_preview.cpp` and `game_preview.html`; the analyzer preserves the new schema.
Other changes extend only isolated probe routing/control, acceptance checks and
CPU/launcher tests, including `tests/glide3_draw_sampling.cpp`. Neither generated
C++ nor THRASH original binaries are edited. All preceding uncommitted work is
retained.

No commits or pushes are made in this increment.
