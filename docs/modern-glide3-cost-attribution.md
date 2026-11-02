# Full/High720p: bounded cost attribution

## Decision and remaining measurement

Follow-up: the requested race log has been received and analysed in
[143451Z range-validation review](modern-glide3-range-validation-review.md).
It demonstrates continued slowdown, exposes a direct-list attribution omission,
and supports a separately measured, image-equivalent grouped-validation change.
The original preparation/measurement record below is retained for provenance;
the new preview's Full race acceptance remains pending.

The supplied 044100Z race establishes scene-dependent under-speed simulation;
see [scene-load review](modern-glide3-scene-load-review.md). It does not identify
the exclusive cost of vehicles, range validation or the GPU. No memory cache,
validation bypass, state reordering, larger buffer or timing-policy change is
justified yet. This increment prepares the targeted race measurement requested
by the user, rather than treating a call count as a measured bottleneck.

The specific missing data is the cost and primitive ownership of the heavy
opening scene: native track/vehicle preparation, their later sorted emission,
range/decode/dispatch/submit stages, and the corresponding VM/proxy waits in
matching **measurement** intervals. An isolated benchmark does not reproduce
the user's changing race scene or certify race speed.

Preview: **nfs3-glide3-game-preview-20261101T143451Z**

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261101T143451Z/nfs3hp.html>

It uses the unchanged exact driver generation-v7, separately adapted game
generation-v16, the existing derived resource layer and temporary MEMFS only.
No IndexedDB restoration/write, resource replacement or main-route promotion.
1280x720 and existing modes, alpha=false, batching, sampler/ownership reuse,
precision, fog, depth, alpha, order, LFB and finish/presentation guarantees stay.

## Native provenance: a measured subset, not guessed object labels

The preview adapter checks exact instruction anchors and inserts passive calls.
Tests remove all inserted lines/blocks to recover the input translation exactly;
the pinned executable's bytes are also checked. Generated C++ is not hand-edited.

| Boundary | Established meaning and observation |
| --- | --- |
|0x41b9b0, activated at0x41ba94| Track-block preparation/submission after the preceding vehicle-update loop. Includes the verified0x41cdc0 FRD block selector and its returned lists. Earlier work remains unclassified. |
|0x4bbba0, ending before0x4bbcd8| Vehicle selection/preparation/emission loop over0x5efac8 and its model paths. The following0x4c9f70 effects-pool traversal is excluded and remains unknown. This is pipeline ownership, not a per-rival ID or pure AI timer. |
|0x4c74a0 /0x4c77bc| Observe each node immediately before native sorting/rewiring consumes its original link. Tag with the active verified producer; no guest writes. |
|0x4c7610| Observe the direct queue entry as well. Missing/unverified paths remain unknown. |
|0x434979| Resolve a tag around the actual indirect renderer call. Its type is extracted at0x43496a from the node and dispatched through0x5f0780. Thus later sorted drawing does not inherit the last producer incorrectly. |
|Native view pointers0x5dd0e0 /0x5dd134| Retain the established main/mirror distinction from the existing visibility audit. Other pointers are explicit other-view categories. |

The fixed provenance table has16,384 entries with at most eight probes. It
stores numeric diagnostic IDs only, grants no memory validity and never retains
guest vertex data. Tags are consumed once, reset logically after presentation,
and overwritten by subsequent queue observations. Conflicting pending owners
become **unknown**, not a guessed last owner. Missing tags, conflicts and capacity
loss have separate counters; the renderer continues unchanged. The instrumentation
does not assume every native material/primitive can be classified.

Producer/current-category stacks and sampling stacks are host-thread local.
Aggregate writes and publication use the already-required guest VM serialization;
the isolated loader harness is single-threaded. No additional VM lock is taken.
The browser reads a bounded `RaceSnapshot<32768>` copy, never the mutable bank.
This is not a design for future parallel unsynchronized guest execution.

Each category records requested triangles/lines, input vertices, actual GL draws,
triangle batches, and coarse producer calls/inclusive elapsed. Unidentified
passes remain `unknown`. An ordered batch spanning categories is `mixed-batch`.
The category is retained with pending owned vertices, so a flush triggered by
the next object is attributed to the queued batch. No additional flush or
draw-order change is introduced merely to improve attribution. Requested/cull
input counts must not be interpreted as visible triangles or distinct vehicles.

## Stage timing, nesting and sampling bias

`[draw-cost]` has explicit `startMonotonicMs` and `endMonotonicMs`, race/configuration
tags and an entire-window-active flag. The clock summary now includes its actual
`sampleMonotonicMs` and previous publication endpoint. The shared runtime snapshot
prints15 significant digits instead of rounding an epoch-scale timestamp to six.
Publication timestamps are never used as substitutes for those endpoints.
Only fully active matching configurations are eligible for a race comparison;
adjacent independent buckets are not assumed identical.

Stage operations are:

- `translated-native-draw`: real native THRASH export and its ownership/ABI
  wrapper, inclusive of its nested contracts. It is not all game translation.
- `glide-contract`: typed import dispatch and contract work.
- `guest-ranges`: the existing guest range check, including its real MemMap
  mutex acquisition and lookup. All validation remains in place.
- `guest-decode`: existing guest vertex read/conversion/validation.
- `draw-prepare`: existing per-primitive snapshot, mapping, culling/state and
  batching preparation, inclusive of nested submission.
- `batch-submit`: actual vertex upload/draw submission, with the batch's category.

A reproducible xorshift selector samples approximately1/1024 **root calls**.
Nested operations inherit that decision; an unsampled root suppresses every
nested clock read. This avoids deterministic every-Nth/frame aliasing. Exact
call/work counters use plain VM-owned storage; there are no extra per-primitive
atomics, locks, logs or browser messages. There are no new per-range timers on
the unsampled path. Changing category does not change the sampling decision.

Sample rows include call/sample counts, raw inclusive and exclusive elapsed,
cross-window samples, and nested/self VM-acquisition, other-mutex-acquisition
and legacy-proxy elapsed. Child spans and their observed waits are subtracted
from the parent's self fields once. Wait capture uses existing runtime
measurements via a host-thread-local optional sink, with no extra clock at each
mutex. Uncontended acquisition time is included; it is not all blocking time.
Legacy proxy observation does not cover every possible browser queue.

**These are elapsed measurements, not GPU timers or exclusive CPU usage.**
Unknown OS scheduling/driver waits can remain in self elapsed. Coarse native
producer time is a separate inclusive measurement, not additive with stage time
or the existing VM/native-pipeline/dispatch metrics. Spans crossing a publication
boundary are flagged and must not be treated as wholly inside its new window.

Selected calls are perturbed more than unselected calls. Many sub-stages are
shorter than Safari's clock granularity. Startup therefore measures an8192-root
empty nested hierarchy and exports per-operation inclusive/exclusive empty-scope
means, separately from real samples. It adds roughly18-20ms in the observed
isolated runs, before timed loops/game initialization; no sleeps or pacing changes.
Do not blindly multiply raw samples by1024 or subtract a single constant to
claim precise CPU attribution. Sample counts, empty baseline and variation must
support that conclusion; otherwise use coarse native spans and exact work counts.

## Controlled cost and graphics checks

The `cost-audit` Safari probe crosses real DLL initialization, normal video-mode
setup, THRASH allocation/update/selection, quads/line and pageflip. Both variants
run identical64-frame workloads and compare the entire1,228,800-byte front RGBA
image after each round, outside timing. Synthetic producer/node IDs exercise
the diagnostic table and mixed batches; they are deliberately not claimed as
real race vehicle/terrain provenance.

The comparison preserves262,784 triangles,64 lines,832 GL draws and11,712
instrumented GL C entries per round. It checks identical vertex bytes, batches,
uploads, swaps, presents, queries and context acquisition counts. Enabled rounds
exercise131,072 queue tags with no table loss and64 mixed batches, without
splitting them or adding GL calls.

The final comparison measured319.34 ->323.46ms and315.70 ->320.18ms,
approximately+1.29%/+1.42% observer overhead. These elapsed submission-loop pairs
include any driver backpressure and normal run variation. They are not exclusive
CPU/GPU times, a universal upper bound, or a race speedup. The actual Full/High
race log is still required. All rendering is identical in the tested fixture;
this does not resolve pending visual defects or certify Windows parity.

CPU checks cover bounded/conflicting provenance, consume/reuse/frame invalidation,
thread-local categories, mixed batches, sampled inclusive/self/wait accounting,
cross-window records, zero nested clocks on an unsampled root, and native-byte/
adapter reversibility. Launcher checks cover pending cost publication followed
by valid publication without permanently disabling the source. Download remains
JS-only cached evidence with the existing bounded120-window history; no guest
call, new mutex wait, automatic clearing or alternate download mechanism.

## Files and manual follow-up

Final isolated probe: `nfs-glide3-cost-audit-regression-20261101T143600Z`.
All58 Python/native CPU checks pass. All15 Safari GPU scenarios pass their
expectations, including one deliberate missing-contract/error-state test. The
other scenarios cover normal initialization,565/1555/4444, alpha/depth/fog,
lines, LFB, texture replacement, state/batching/ownership and640->720->640.
Eight isolated Node module/ABI/lifecycle checks pass, including expected fatal
boundaries. Real SDL guest-thread/TLS/VM retirement and memory-protection/config
regressions pass. The storage fixture initially failed without its required
directories in a bare Node launcher; with explicit isolated MEMFS directories,
its guest worker files and contents pass. No real IndexedDB data was accessed
and no persistence/browser storage validation is claimed.

Final integrated Safari startup used Start and one permitted intro Escape,
followed by observation only: no menu navigation or race initiation. Three
stable menu windows complete without recorded fatal/snapshot/publication errors.
Seven bounded cost publications are collected; their last windows span about
5.00-5.01 seconds, correctly marked outside racing. Fresh clock publication has
reason1 and zero valid race seconds. The menu remains at its staged640x480
configuration. Neither its approximately64 presentation requests/s nor the
isolated720p GPU pattern establishes Full/High720p race performance.
All303 source fingerprints and five preview artifacts match the staged manifest;
main-route artifacts remain unchanged. HTTP HTML/JS/WASM hashes and isolation
headers match on both routes. `git diff --check` passes.

New `cost_audit.h`, `cost_audit_runtime.h`, `tests/glide3_cost_audit.cpp` and this
document. Experimental hooks: `runtime_api.h`, `native_draw_scopes.h`,
`draw_api_impl.h`, `draw_pipeline.h`, `race_clock_observer.h`, `game_preview.cpp`
and `game_preview.html`. Generator: `scripts/prepare-glide3-game-preview.py`.
Probe/test support: experimental CMake, loader, preview, batch probe,
`scripts/check-modern-glide3-preview.py`, `tests/test_modern_glide3.py` and
`tests/glide3_temporary_launcher.cjs`. Shared changes are limited to the optional
wait-capture API in `include/lib/webperformance.h` / `src/lib/webperformance.cpp`
and snapshot number precision. No memory mapping policy or renderer contract is
changed. Existing pending work is preserved; no commit or push.

The single required user test remains: select1280x720, High Car/Rear View/Horizon/
Effects, Full View Distance and Fog Original; start a race manually, drive about
45-60 real seconds after GO without pausing or hiding the tab, and Download log
while still racing. No markers, console, stopwatch or extra Medium comparison.
The returned file must contain `[draw-cost]` alongside race-clock, scheduler,
native visibility and backend/runtime snapshots. The next correction will be
chosen from that attribution, not from another generic reproduction request.
