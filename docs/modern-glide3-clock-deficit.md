# High-quality clock deficit and redundant bridge work

New isolated preview: **nfs3-glide3-game-preview-20261031T221253Z**.

Follow-up: the user's221253Z log confirms a0.9998775424 average world/real ratio
at the same recorded High/640×480/View Distance Medium settings. Native stages
and actual GL-work reductions are reviewed in
[High-quality manual validation](modern-glide3-high-quality-validation.md).
One transient delay/recovery remains; uniform visual FPS is not certified.
The manual test described below is now completed, not another test request.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T221253Z/nfs3hp.html>

Temporary MEMFS only. The functional main route remains
**nfs3-modern-texture-clamp-20261029T025113Z**. No IndexedDB mount, real save
restoration/write, reference-resource modification, commit or push.

## What the supplied race establishes

The user reports substantially smoother presentation in **212323Z**. The
supplied log is 411,044 bytes, SHA-256
`360fd065437d46a8bd733c49c21c020eb7434c9f5b687e0014e90f81686d20e0`.
The read-only race-log analyzer and independent arithmetic confirm:

| Current-configuration valid intervals | Value |
| --- | ---: |
| Monotonic elapsed time | 104.3978196 s |
| World clock and current-lap advance | 86.484375 s |
| Simulation / real | 0.8284116981 |
| Recorded endpoint tolerance | ±0.0009564385354 |
| Deficit | 17.9134446 s / 17.15883% |
| World updates / presentation requests | 5,535 / 5,535 |
| Mean world updates / valid real second | 53.01835 |

The separately sampled displayed HUD clock gives 86.46875 / 104.3598196 =
0.828563621, consistent with that deficit. Its endpoints differ slightly.
The effective configuration is 640×480, Car Detail / Rear View Detail / Horizon /
Effects High, **View Distance Medium**, Original backend fog. No pause, hidden
tab, suspension or counter discontinuity was recorded in the current
configuration's valid intervals; countdown boundaries are excluded. Lifetime
HUD discontinuity/visibility counters also include pre-race activity and must
not be reinterpreted as pauses inside those valid intervals. Two initial
world-observer car/lap association changes do not mean two completed laps.

The deficit is genuine for these observed intervals and is far outside the
endpoint bound. This is not a validation of real-time simulation, complete
physics, movement, animation or graphical fidelity. Earlier near-one ratios
remain evidence only for their own configurations and intervals.

## Observer and native flow review

The verified Modern executable is SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The existing observer's units and placement are retained:

- Native formatter `0x489750` divides ticks by 64. The world increment at
  `0x4c4a9c` writes `0x7d3684` inside `0x4c48d0`. The hook follows that increment
  in its common path; all ordinary translated calls to this update use it.
  Other writes initialize/reset/restore the clock rather than advance it.
- The actual HUD consumer `0x483113..0x483128` subtracts car+`0x238` from that
  world clock and writes the displayed value at `0x72522c`; car+`0x234` is the
  lap index. Its separate sample is not a guessed animation/frame clock.
- All 5,535 valid world-tick increments equal 5,535 update hooks. Sampling on
  update, presentation and HUD produces adjacent elapsed intervals, not three
  copies of the same duration. Tests cover normal/double/half speed, independent
  update/presentation counts, phase exclusions, lap/restart/configuration changes,
  visibility and suspension. The next build additionally cross-checks native
  tick deltas against hook deltas at runtime.
- The independent reference remains worker `emscripten_get_now`, not the guest
  clock. `timeGetTime` / `GetTickCount` use `SDL_GetTicks` milliseconds. The
  dedicated timer pthread uses `steady_clock` deadlines and calls the original
  guest callback through the VM lock. No clock scaling has been changed.

The ordinary loop is **not statically limited to one update per presentation**:
`0x4c4e98..0x4c4e9d` forms the target from `0x560104`; the inclusive
`0x4c52c0..0x4c5462` loop can execute multiple world updates, increment its
cursor and then render. Equality of this session's counters alone does not
establish causal frame coupling. Replay has separate update callsites and is
not certified by an ordinary race observation.

Two real native recovery boundaries remain relevant:

1. `0x4c4ee5..0x4c4ef4` resynchronizes the consumed **input sequence** when its
   backlog exceeds 16. This is not automatically a sixteen-world-tick cap.
2. Native timer `0x48ed30` accumulates a 16.16-millisecond period and reschedules
   one-shot events. If its deadline is over approximately one second behind,
   `0x48ed8e..0x48eda2` resets it to now+1 and increments `0x55e2d0`.
   The timer wakes event consumers through `SetEvent`; this is not a guest
   callback invoked once for every elapsed world tick.

The old log does not record those stage counters. It therefore cannot determine
whether native deadline resets, input resynchronization, event coalescence or
producer/consumer delay accounts for each missing second. None of those
mechanisms has been modified to force a ratio of one.

## Demonstrated bridge costs and changes

A complete eligible five-second backend window near the end of the supplied
race records 1,275,673 requested triangles, 9,324 lines, 66,630 texture-source
changes, 59,006 state applications and 68,330 actual GL draw submissions. There
are 1,973,404 instrumented C GL entries: 1,479,086 state, 356,004 binding,
68,658 transfer, 68,330 draw, 984 query and 328 other. These categories sum to
the total; they are not proxy count, GPU instructions or visible frames.
There are no uniform-location queries, texture uploads, readbacks or finishes
in that window. Existing batching is active.

Dispatch elapsed time is 3,123.505 ms, Draw 858.344 ms, context leases
146.875 ms, native world update 41.299 ms and presentation 65.701 ms. Runtime
timer callbacks record 4,339.14 ms of VM-entry lateness, versus 157.693 ms of
timer-deadline lateness. The VM is occupied for substantial portions of the
window. These nested/cross-thread elapsed timers **must not be added**, or
called CPU utilization or isolated GPU execution time. UI reset windows and
worker observer publications also have different endpoints; 328 requests in
that backend window do not contradict a slower lifetime world-clock ratio.

Two redundant operations are corrected independently of scheduling:

1. **Apply changed GL state only within an uninterrupted owned lease.** A
   texture change previously replayed the whole program/uniform/depth/blend/fog/
   clipping state even when all those values were identical. `StateDelta`
   compares the actual consumed values. A newly bound texture object always
   gets its sampler initialized. Full establishment remains mandatory after
   clear, upload, surface operation, presentation/owner handoff and context
   lifetime invalidation. Pending vertices flush before a state/resource change.
   The same geometry, formats, shaders, precision, blending order and batch
   boundaries are retained.
2. **Reuse the existing ownership proof inside the same VM/render epoch.**
   Previously each nested import/native entry repeated a mapped-range lookup
   (global memory-map mutex) and full VM-lock ownership validation. An extant
   same-thread epoch already proves those properties: it is retired before
   every VM unlock/unmark/interop/handoff. The fast check still requires its
   exact FS and actual graphics owner. New/foreign epochs and retirement retain
   full validation; no lock or required synchronization is removed. This is
   not a general guest-pointer cache or an extension of epoch lifetime.

Aggregate `fullStateApplications`, `deltaStateApplications`,
`ownershipFullChecks` and `ownershipReuses` expose the policies. Ownership
counters cover the bridge guard, not every unrelated runtime memory/lock check.
Temporary unsaved technical A/B flags `?stateUpdates=full` and
`?ownershipChecks=full` retain the old policies without changing game quality.
Default batching remains enabled. Detailed GL error mode and checked boundaries,
`grFinish`, LFB, publication and pre-handoff queue retirement remain intact.

## Passive stage diagnosis in the new log

Each existing five-second/final clock summary now includes bounded scheduler
window/current-configuration totals, sampled under the existing VM lock:

| Native value | Question answered |
| --- | --- |
| `0x55e2d0` | Did the native >~1 s timer-debt reset actually occur? |
| `0x79c4ac`, `0x7d3688` | Is the input producer ahead; did the >16 resync execute? |
| `0x5efdf4`, `0x5efdf8` | Are the native signal/divider stages progressing? |
| `0x560104` | Are accepted input-frame tokens advancing? |
| `0x7d36ac`, `0x7d36b0` | Is the native inclusive target ahead of the cursor? |
| `0x79c178`, `0x79c170` | What are the native deadline debt and 16.16-ms step? |
| `0x7d3684` versus update-hook delta | Are any world increments absent from the hook count? |

An automatic histogram records updates between swap requests, including zero,
multiple and overflow. The actual >16 input-resync branch gets one counter hook,
not a per-frame log. Only world ticks/64 are interpreted as game seconds; other
stage values remain raw counters. Pause invalidates sample baselines; a config
change resets their configuration totals. The update sample precedes the
native cursor commit, which is stated in the output. No diagnostic schedules
the guest, adds a sleep/proxy/lock per update or logs every callback.

## Technical verification

Final GPU probe: **nfs-glide3-clock-deficit-regression-20261031T222218Z**,
Safari 26.2. Actual translated THRASH calls exercise allocation, upload, binding,
quad/line drawing and pageflip. This is a controlled pattern, not a race.

| Same 16 synthetic frames, batching on in both | Full state | Changed state |
| --- | ---: | ---: |
| Requested triangles / lines | 4,256 / 16 | 4,256 / 16 |
| GL draws / vertex transfers | 2,128 / 2,128 | 2,128 / 2,128 |
| Instrumented GL entries | 71,152 | 18,960 |
| State applications | 2,128 full | 48 full + 2,080 delta |
| Vertex bytes | 513,280 | 513,280 |
| Two alternating-round loop elapsed times | 18.04 / 14.04 ms | 12.20 / 11.36 ms |

The call reduction is 73.35% for this workload, not a race performance forecast.
All 1,228,800 final front RGBA bytes agree exactly in both contract frames and
the four timed rounds. Contracts include sampler/texture replacement, formats,
depth modes/comparison/write, alpha/blend, fog table/color, clipping, target
switches, line, LFB and real finish. Timed loops exclude GPU readback/finish;
the subsequent whole-target comparison is outside timing. Each A/B frame
explicitly reestablishes the same input states, including sampler states
modified by the previous contract frame.

Node/WASM runs the real SDL/VM child-thread test with explicit semaphore
interleavings, FS/TLS, recursive unlock/unmark, host graphics gate and queue
retirement. Controlled 32,768-check ownership rounds perform 32,768 full mapped
VM validations versus zero inside the valid epoch. Measured full/reuse ranges
are 4.259–8.635 / 0.027–0.082 ms across eight rounds. This has no GL/game and
is not a race speed measurement. Foreign FS/thread, lost context, disabled
reuse and retired ownership are separately rejected or fully validated.

All 96 Python/native tests pass; strict temporary-launcher checks and eight
Node ABI/module/TLS/lifecycle scenarios pass. All ten Safari GPU scenarios pass,
including the intentional deferred-error scenario that must stop explicitly.
Retained RGB565, 29 ARGB1555, 42 ARGB4444, 19 line, fog, native quad, opaque
sky, LFB/depth, state/texture reuse, batching and lifecycle tests pass.

The integrated preview was started and the intro skipped using normal input;
no menu navigation/options/race was automated. Three automatic-menu windows
show the delta/ownership paths in use, no recorded fatal/snapshot failure,
640×480 and alpha:false. The fresh observer correctly reports outside-race,
zero valid race time and zero active scheduler samples. Document visibility was
visible but focus was false, so this is startup/instrumentation evidence, not
a focused menu comparison or High-race performance/visual validation.

Release compilation/link remain O3/g2, pthread/SIMD, ASSERTIONS=1; Debug remains
separate and unchanged. The final probe contains the new shared-core build ID.
Source/dependency/artifact fingerprints and separate manifests are checked;
main-route artifacts remain unchanged. No generated C++ was edited manually.

## Files changed in this increment

- Backend: `state_delta.h`, `draw_pipeline.h`, `epoch_ownership.h`,
  `runtime_api.h`, `native_draw_scopes.h`, `serialized_bridge.h`,
  `diagnostics.h`, `game_preview.cpp/html` in `experiments/modern-glide3/`.
- Passive observer: `race_scheduler_audit.h`, `race_clock_observer.h`,
  `race_clock_bridge.h` and `scripts/prepare-glide3-game-preview.py`.
- Technical probes: `batch_submission_probe.h`, `loader_harness.cpp`,
  `preview.html` and `scripts/check-modern-glide3-preview.py`.
- Tests: `glide3_state_delta.cpp`, `glide3_race_clock.cpp`,
  `web_glide3_threads.cpp`, `glide3_temporary_launcher.cjs`,
  `test_modern_glide3.py` in `tests/`.
- Documentation: this report, `modern-glide3-high-quality-performance.md`,
  `modern-active-development.md` and `manual-validation.md` in `docs/`.

All accumulated unrelated/pending work is preserved; the source changes above
remain uncommitted. Generated build/resource layers stay in ignored directories.

## One equivalent manual test

Open the new isolated URL. Use the **same 640×480, Car Detail / Rear View Detail /
Horizon / Effects High and View Distance Medium**, same car/track/camera and
other settings as 212323Z. After GO, drive for roughly 45–60 real seconds without
pausing or changing tabs, then **Download log while still racing**. No manual
marker, console, stopwatch or completed race is needed.

The log will determine the new world/HUD ratio and whether native timer reset,
input loss/backlog or target catch-up accompanies any remaining deficit. The
backend changes are technically verified; real-time High racing is **pending**
that evidence. No timing-policy fix or universal graphical fidelity is claimed.
