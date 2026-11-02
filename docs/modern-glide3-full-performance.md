# Full/High720p race: sustained debt and texture-object parameter reuse

## Supplied manual race, not another comparison request

Input is the user's actual downloaded
`nfs3-glide3-game-preview-20261101T033833Z-browser-log.txt`:
549,490 bytes /659 lines, SHA-256
`07b1b78d8991498bb51572ceb5c061a204af60a8a7f2addb1272092ed806677d`.
All structured records parse. Safari restart restored export with unchanged
sources; no speculative alternate log transport or download rollback is applied.
The current increment uses the same launcher/export and temporary storage.

The requested sample is confirmed as **1280×720, High Car Detail, Rear View
Detail, Horizon and Effects, View Distance Full, backend Fog Original**. Both
native view slots report the consumed500/500/500 cutoff/near/far ranges, with
resolved terrain LOD2 at the observed points. That confirms Full consumption;
it is not a new all-terrain/culling certification. Side changes no longer
reproduced by the user with Full stay deferred. No Medium/Full repetition.

## Timing conclusion

| Last coherent periodic configuration total | Result |
| --- | ---: |
| Valid monotonic real time |112.6276399 s |
| Native world/current-lap time |81.265625 s |
| World / real |0.7215424658 |
| Endpoint bound |±0.0007693484692 |
| World updates / presentation requests |5201 /5201 |
| Native world / observed hook mismatches |0 |
| Independent displayed HUD |112.59722 real /81.25 game s; ratio0.7215986329 |
| Native deadline resets / max sampled debt |31 /1007 ms |

The exported final summary is explicitly periodic, first observed2882.5ms before
the click, not an on-demand guest read. Its configuration totals exclude9.789s
of countdown and1210 countdown-reason intervals; no pause/hidden/configuration
break is recorded in those totals. HUD lifetime fields additionally include
pre-race exclusions and must not be read as new race interruptions.

All22 complete world-clock windows have ratios approximately0.553–0.899, usually
one or two native deadline resets per window. This is **sustained under-speed
simulation in this tested run**, not only fewer presented images or the prior
Medium run's single transient debt event. World ticks/64 and the independent
native HUD consumer agree, with no hook mismatch, >16 input resync, counter reset
or sampled positive target-minus-cursor backlog. Equal update/presentation counts
do not establish a hard one-update-per-frame cap.

Native `sub_48ed30` advances its original7.8125ms/128Hz timer deadline and resets
it to now+1 when approximately one second behind, incrementing0x55e2d0. The31
observed resets are consistent with the31.362s final deficit. This identifies
the loss mechanism under overload, **not the exact cause of all frame cost**.
That native policy,64Hz world frequency, clocks, physics and pacing are unchanged.

## Work and waits: independently aligned buckets

There are23 eligible backend buckets totalling115.00052 UI seconds, aligned
within100ms to their runtime snapshots. These are independent bucket endpoints,
not the112.628 valid world-clock denominator. Mean per approximately5s bucket:

| Metric | Mean |
| --- | ---: |
| Presentation API requests |232.26 (~46.45/s over backend buckets) |
| Requested triangles |1,899,391 |
| Source changes |155,196 |
| Actual GL draw entries |145,601 |
| GL C entries |1,150,517 |
| GL-state / binding entries |577,106 /281,048 |
| Full / delta state applications |232 /140,060 |
| Context acquire/release pairs |696.78 (three per presentation) |
| Native block-pipeline elapsed |1592.07 ms |
| Bridge dispatch elapsed |3878.34 ms |
| Vertex submission elapsed |378.78 ms |
| World-update elapsed |36.86 ms |
| Presentation elapsed |52.66 ms |
| VM hold / wait elapsed |4792.54 /5552.86 ms |
| Timer VM-lateness / host-deadline lateness totals |4500.87 /114.71 ms |
| Graphics gate wait |0.23 ms |
| Proxy wait / other-mutex wait totals |224.56 /1493.93 ms |
| File reads |0.56 ms |

GL entries count instrumented C calls, not all synchronous proxies or completed
GPU operations. Presentation histogram has84 intervals≤16ms,5257 in(16,33]ms,
one in(33,66]ms; it does not count unique composited images. No eligible bucket
contains an upload, GPU readback, explicit grFinish or uniform-location lookup.
Resident texture **selection** is not texture loading. No new loading/logging/
GPU-fill explanation is inferred from this record.

Native-pipeline, bridge/draw/submission, VM, timer and proxy elapsed scopes are
nested and/or cover different threads: **do not add them**. Native block work can
include downstream calls; it is not a measured exclusive CPU transform budget.
VM wait can exceed wall duration across threads. GPU execution time is absent.
The timer is repeatedly delayed at VM entry while long translated/rendering
work holds the VM. The precise exclusive native/bridge/GPU split remains open.
Repeated guest-pointer mapping checks also take the global memory mutex; the
combined OtherWait metric cannot attribute all its cost to that consumer. No
mapping/lifetime protection is removed in this increment.

## Demonstrated bridge redundancy and isolated correction

`DrawPipeline::submit` used last-draw `StateDelta`: changing texture objects
always reissued MIN_FILTER, MAG_FILTER, WRAP_S and WRAP_T. Returning to a texture
already initialized with the same values in the same owned graphics lease did
not reuse that object's state. Repeated source changes in the log make this a
concrete reached redundancy. They do not prove the number of unique objects
or parameter savings in that race; new counters measure that next.

OpenGL ES3 texture parameters are object state, retained over binding changes:
[glTexParameter](https://registry.khronos.org/OpenGL-Refpages/es3.0/html/glTexParameter.xhtml),
[WebGL2 specification and ES3 relationship](https://registry.khronos.org/webgl/specs/latest/2.0/).
No WebGLSampler object or new Glide feature is introduced. Existing per-texture
filtering/addressing values and interpretation remain unchanged.

`TextureSampling` caches just these three consumed settings (one filter value
controls the existing min/mag pair), attached to the owned texture object.
Reuse is restricted to a proven native draw scope or serialized graphics lease.
A new ownership epoch forces all parameters again for each used object. Foreign
host/thread handoff and context retirement already terminate that lease; object
replacement/reuse creates fresh unknown sampling state. No cache is reused
across these boundaries. Invalid/unsupported modes still follow existing failure
paths. Unchanged state within the safe epoch skips only redundant setters.

All state/resource changes, primitive order, vertex bytes, precision, source
binding, batching, depth/blending/fog, GL error checkpoints, LFB, grFinish and
publication boundaries remain. `glActiveTexture`/bind overhead is not changed in
this increment. Per-parameter counters report `textureSamplerWrites` and
`textureSamplerReuses`; diagnostics reports `samplerReuse`. The full-state
reference path remains available in probes; the runtime default uses the cache.
No per-primitive query, GPU readback, lock or log is added.

## CPU and real-DLL GPU evidence

Pure tests cover independently alternating objects, each setting, invalidation,
replacement/GL-name reuse, unknown epoch and owner/lease changes. All101
Python/native tests pass. Existing thread, ownership and resource tests remain.

Isolated Safari26.2 probe:
**nfs-glide3-sampler-regression-20261101T044255Z**, scenario `sampler-state`.
Real DllMain/init/normal video-mode setup, actual THRASH texture allocation/
update/selection, native quads/line and pageflip are used. Each A/B image is
read back in full (1,228,800 RGBA bytes at640×480). Contract frames include
sampler/filter/edge changes, texture-object return, replacement, alpha/depth/
fog/clip/target changes, LFB and grFinish. A controlled foreign sampler mutation
**after ownership retirement** must be corrected at the next epoch. That
contract manipulation is outside every timed loop and is never part of the game.

Four timed16-frame synthetic rounds compare the old per-bind policy with the
owned-object policy:

| Policy | GL entries | Sampler setters | Skipped redundant setters | Draws | Vertex bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
|Per-bind, each reference round |18,960 |8,320 |0 |2,128 |513,280 |
|Per-object, each optimized round |10,896 |256 |8,064 |2,128 |513,280 |

All four full-target images match exactly. Calls fall42.53%, sampler setters
96.92%, with unchanged triangles, lines, draws, bytes, uploads, swaps, checks and
context acquisitions. CPU wall times are15.82/11.90ms for the first pair and
11.70/11.48ms for the second. Their variation does **not** justify a race-speed
percentage or GPU-time claim. This proves a removed bridge cost and preserves
the tested outputs; it does not prove Full now keeps real time.

## Build, regressions and isolation

Prepared game preview **nfs3-glide3-game-preview-20261101T044100Z**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261101T044100Z/nfs3hp.html>

Same generation-v14 game and generation-v7 exact DLL; only the experimental
pipeline/diagnostics and probe/test support change. No generated C++ is edited.
The functional main route,033833Z baseline and all reference resources remain intact. No IndexedDB access or
real save write: temporary MEMFS only. `alpha=false`, real720p backing,
proportional fullscreen, batching, owned context and resource guarantees remain.
The existing download/snapshot/clock implementations are byte-identical to the
manual baseline's sources. Release O3/g2/assertions/pthreads/SIMD; Debug separate.
No new texture formats/mips/capacities, gameplay changes, commits or push.

Final checks completed:

- All101 Python/native tests pass; the new sampler-state test runs outside the
  browser. Existing temporary launcher/download tests pass unchanged.
- Real SDL guest-thread/VM/TLS/retirement checks and all eight isolated module/
  ABI/lifecycle/capability checks pass.
- All twelve isolated Safari GPU scenarios pass: the new sampler A/B plus the
  retained eleven (one deliberately stops at its expected error boundary).
  Formats565/1555/4444, fog, lines, depth/alpha, LFB, resource reuse/lifecycle,
 640→720→640, state/batching and ownership boundaries remain covered.
- Integrated startup: Start, one authorized intro Escape and automatic-menu
  observation only. Three stable menu windows complete without recorded fatal
  or diagnostic-source error. A fresh technical snapshot correctly has reason1
  and zero valid race seconds. No options/race/fullscreen input or capture.
  This is not a Full race-performance measurement.
- All301 source fingerprints match the new build. Since033833Z, only the
  experimental pipeline/diagnostic/probe headers change among the prior staged
  sources, plus the new sampling header. Download HTML/JS, clock observer,
  snapshot, native game, physics and timer sources are unchanged.
- Protected main and033833Z artifact hashes remain intact. New preview HTTP
  hashes and isolation headers are checked separately. No commit/push.

Implementation: new `experiments/modern-glide3/texture_sampling.h`,
`draw_pipeline.h`, `diagnostics.h`. Test/probe changes:
`batch_submission_probe.h`, `loader_harness.cpp`, `preview.html`,
`scripts/check-modern-glide3-preview.py`, new `tests/glide3_texture_sampling.cpp`
and `tests/test_modern_glide3.py`. English status/report documentation updated.

## Single manual follow-up

Use the new URL, select **1280×720, High Car/Rear View/Horizon/Effects,
View Distance Full, Fog Original**. Use the same car/track/weather/camera and
route as033833Z. Start manually, drive roughly45–60 real seconds after GO,
without pause/tab change, and Download log while still racing. No markers,
console, stopwatch, Medium comparison or completed race is needed.

The returned log should confirm the same configuration, sampler reuse/writes,
GL reduction, native/bridge/VM costs, simulation/HUD ratios and debt/reset
history. Only that comparable Full race can establish its practical improvement.
No additional capture or visual-defect investigation is requested here; known
transparency/cable/shadow/halo defects stay open independently.
