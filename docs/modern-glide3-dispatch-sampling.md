# Sample only the Dispatch diagnostic duration

## Scope and implementation

This increment changes only diagnostics::Scope(Dispatch) duration collection.
It does not change a Glide contract, translated instruction, memory resolver,
vertex conversion, graphics state, batching, context ownership, synchronization,
quality, physics, native frequency, scheduler or simulation clock.

Aggregate mode uses a per-thread xorshift selector with probability 1/1024.
Its state is separate from the existing cost-audit root sampler and is not reset
at frame/publication boundaries. First-use seeds differ between host-thread
lifetimes using one relaxed atomic seed allocation per thread, followed by
mixing. This avoids restarting an identical unselected prefix in short-lived
intro callbacks; a dedicated short-lifetime regression covers it. Unselected scopes make no clock query and
perform no duration accounting. Every completed Dispatch still increments its
original atomic call counter exactly once. There is no added mutex or proxy.
All other diagnostic timers retain complete duration collection.

The sampling decision and recording mode are latched at scope entry. Changing
detail mode during a live scope therefore cannot change that scope's weight or
mix a full duration into the sample bank. The existing explicit
`?diagnostics=verbose` option times every Dispatch and retains its existing
detailed diagnostics. A separate internal full-timing switch is used only for
the controlled probe without enabling verbose logs or extra primitive queries.

The operational handler remains glideDispatch, including all game-thread
ownership assertions and typed ABI/contract calls. No probe-only handler is
installed in the game. Memory validation, errors/fatal boundaries and required
LFB/finish/presentation behavior are unchanged.

## Timing schema 2

Snapshots now declare `timingSchema: 2`, the selection policy and collection
limitations. `cpuWallMs.dispatch` deliberately has no legacy `total` or `max`:

| Field | Meaning |
| --- | --- |
| n | Exact number of completed Dispatch scopes collected |
| sampledCalls | Number of selected aggregate-mode scopes |
| fullyTimedCalls | Number timed in full/detail mode |
| sampleWeight | 1024, the inverse selection probability |
| sampledDurationMs | Raw inclusive elapsed sum of the selected scopes only |
| fullyTimedDurationMs | Raw inclusive sum of the fully timed scopes only |
| observedMaxMs | Maximum observed among measured scopes; null if none |

There is **no population extrapolation**. Neither raw sampled duration nor its
maximum is comparable with a previous log's complete Dispatch total/maximum.
The new nanosecond integer accumulator avoids additional whole-microsecond
truncation; it does not claim nanosecond clock accuracy. Clock resolution,
measurement overhead, sample count and selection uncertainty still apply.
These are elapsed times, possibly including waits, not exclusive CPU/GPU time.

Counters are atomically collected independently, as before. An in-flight scope
can put its completion/duration in neighboring collection windows; summing
atomic collections does not lose increments. The snapshot explicitly documents
this boundary limitation. No blocking snapshot/VM synchronization is added.

The read-only race-log analyzer preserves the schema and policy for both old
and new logs. It does not rename the sampled subset to a complete duration or
manufacture a legacy total. Other timer objects retain their existing format.

## Controlled Safari comparison

Probe **nfs-glide3-dispatch-sampling-20261101T194954Z**:

<http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-dispatch-sampling-20261101T194954Z/index.html?mode=dispatch-sampling&checks=frame>

The existing pinned real THRASH workload is reused: 4096 constant terrain/mirror
triangles plus 500 or 3000 real `_THRASH_drawtri` calls per frame, RGB565 textures,
fixed state and a real 1280x720 target. Four paired repetitions of 96 frames
reverse full/sampled ordering. Both modes use the same executable, core, actual
handlers, validations, resources and synchronization. Only Dispatch timing
policy changes. The separate cost observer is disabled equally in both modes.

| Variable primitives | Full timing: median ms/frame | Sampled: median ms/frame | Median variable interval us/primitive, full -> sampled |
| --- | ---: | ---: | ---: |
| 500 | 5.118 | 4.081 | 0.849 -> 0.690 |
| 3000 | 7.232 | 5.842 | 0.854 -> 0.700 |

Paired complete-frame reductions are 19.8-20.3% at 500 and 19.1-21.1% at 3000.
These compare the current schema-2 full-timing control with sampling in the
same binary, not a literal old-binary/race replay. They are elapsed submission
measurements, not GPU execution times or demonstrated race speed gains.

All 16 measured images match every byte of their per-load full-image oracle:
3,686,400 RGBA bytes each. Both loads produce different images, confirming that
the extra real triangles affect pixels. GL calls, draws, vertex bytes, batches,
uploads, swaps, presentations and error/uniform queries are identical within
each load across all policy variants. No readback is inside the timed loops.

Exact Dispatch counts per 96-frame round are 491,136 at 500 and 731,136 at 3000,
identical in both modes. Representative aggregate samples are 489 and 711,
respectively; full controls have fullyTimedCalls == n and no sampled calls.
This verifies that sampling reduces timing work rather than removing contracts.

The synthetic probe directly owns its WebGL context. It does not reproduce all
native car transformation, VM/timer contention, real threaded ownership checks
or scene-dependent GPU work. Full/High race performance must be measured by the
user. The previous slowdown is not declared fixed from this probe.

## Checks and isolation

The native test compiles the actual diagnostics header with a deterministic
clock declaration. It checks exact counts, zero unsampled clock reads,
selected/full/detail/mixed recording, nested inclusive timing, empty/reset
snapshots, separate thread-local sampling with real host threads and many short TLS
lifetimes, and unchanged
Draw timer behavior. The Python translation suite runs 42 tests with one
existing skip. Four analyzer tests pass, including schema preservation and
absence of an invented complete duration in schema 2.

Safari GPU scenarios pass: dispatch-sampling, contracts, pattern, video-modes,
range-validation and the deliberately injected query-fault scenario. Pattern
regressions include RGB565/ARGB1555/ARGB4444, alpha/depth, fog, lines, LFB and
presentation. The intentional GL error still reaches its explicit diagnostic
and fatal boundary. No game race is started automatically.

New isolated game build: **nfs3-glide3-game-preview-20261101T195351Z**

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261101T195351Z/nfs3hp.html>

It remains Release (-O3, symbols, pthreads/SIMD), with unchanged game/driver
generation-v18/v7 and the same derived resource layer. Storage is temporary
MEMFS only; no IndexedDB restore/write or real save migration. alpha=false,
1280x720 and prior modes, batching and all existing optimizations remain.
The principal route and previous 152303Z artifacts are not replaced.

The final integrated Safari startup was observed for 35 seconds after Start,
without game/menu input or a race. It reports coherent page/server/WASM identity,
temporary storage, schema 2, exact Dispatch populations and selected durations
from real guest-thread callbacks. Recent 450-call intro windows contain zero or
one selected call, as expected for sparse sampling; zero samples are explicitly
not zero execution cost. No fatal/assertion/browser/missing-contract or telemetry
publication failure is recorded. This is technical startup evidence at the
staged 640x480 mode, not a 720p race or visual/audio acceptance.

All 304 source fingerprints and the five new game artifacts match their staged
manifest. The game/driver generation manifests and data bundle are identical to
152303Z. The only changed source fingerprint shared with that recorded build is
diagnostics.h. All nine protected main/152303Z artifact hashes remain unchanged.

## Files

- experiments/modern-glide3/diagnostics.h: Dispatch-only sampling and schema 2.
- tests/glide3_dispatch_timing.cpp and tests/test_modern_glide3.py: actual-header
  clock/count/thread/mode tests.
- experiments/modern-glide3/triangle_cost_probe.h, loader_harness.cpp and
  preview.html: controlled full/sampled scenario through real THRASH.
- scripts/check-modern-glide3-preview.py: exact-count/work/image/policy checks.
- scripts/analyze-glide3-race-log.py and tests/test_glide3_race_log.py: retain
  old/new timing semantics without misleading conversion.
- This report. No memory-resolver, batching, shader or generator change.

## Single manual race test

On the new isolated URL, use the same car/track/camera and 1280x720, High,
View Distance Full and Fog Original. Start a race normally, drive about 45-60
real seconds after GO without pausing/hiding the tab, and Download log while
still racing. No markers, console or hand stopwatch are required. The existing
observer separates valid simulation/HUD time, native debt/reset counters,
configuration and presentation requests. The new schema reports exact Dispatch
counts separately from sampled duration. User race results remain pending.

No commit or push. Existing pending work is preserved. CRT instructions,
Credits -> More and the separately documented visual defects remain deferred.
