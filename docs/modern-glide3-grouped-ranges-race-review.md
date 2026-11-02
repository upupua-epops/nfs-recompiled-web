# 152303Z: race improvement and remaining opening-scene cost

## Scope and timing result

Analysis only: no code, resources, build, browser/game execution, quality,
physics, timing or optimization changes. No commit or push.

Input `nfs3-glide3-game-preview-20261101T152303Z-browser-log.txt`:
652,467 bytes /690 lines, SHA-256
`5db72f7dc298db87bbcc87517c2f2188c809e0ba571893d3b8017b80e456287f`.
All structured records parse. There are 32 clock/cost publications and 35 backend/
runtime sets, with a coherent cached final summary and no recorded fatal,
assertion, unsupported contract or diagnostic error. Download retained 35 windows.

The recorded configuration matches 143451Z:1280x720, High Car/Rear View/Horizon/
Effects, View Distance Full, Fog Original, mirror enabled. Native indices and
logged graphics options match; there is no active configuration change.

| Final valid total |143451Z|152303Z|
| --- | ---: | ---: |
| Real seconds |91.11281982|110.1653401|
| Simulation/current-lap seconds |62.796875|101.828125|
| Simulation/real |0.6892210681|0.9243208882|
| Independent displayed HUD/real |0.6892777402|0.9244217294|
| Native deadline resets |28|9|
| Maximum sampled deadline debt |1006ms|1005ms|

The new total remains outside its +/-0.0006035450537 endpoint bound. All 6517
world updates agree with native ticks/64. No hook mismatch, input resync,
active pause/visibility break or discontinuity is recorded. The 8.57373999
excluded seconds belong to countdown. The native deficit drops from 28.316 s to
8.337 s; the deadline-reset policy and timer/world frequencies are unchanged.

The first approximately 35 real seconds average0.7854 x across complete active
windows (previous run0.5944 x across its first approximately 35 complete seconds).
The new per-window minimum is 0.7088 x during the 10-15 real-second interval. From approximately
60.140 to 110.165 valid real seconds,50.03125 simulated seconds elapse in 50.02530
real seconds: **1.000119 x on average**. This does not mean every window is1 x:
the 75-80 s window is0.95277, followed by0.98425 and 1.06855 during recovery, without
another deadline reset. Debt rises to 476 ms and subsequently returns to 0-3 ms.
That short catch-up is not evidence of a sustained accelerated clock.

The longer new run also dilutes its opening deficit with more normal-rate
seconds. At its approximately 90-second endpoint, its ratio is0.90748, still
well above the old0.68922 over91.1 s. Neither comparison is an exact replay or
proof of physical-motion/animation fidelity. Presentation requests are not
unique images composited by Safari.

## Attribution and window alignment

Twenty-two unique fully active `draw-cost` windows join their clock publication
by `endMonotonicMs == sampleMonotonicMs` within0.01 ms. Native producer/work
comparisons below use those joined measurement intervals. The old/new opening
sets cover35.042 /35.032 seconds; their starting endpoints differ by about 0.9 s,
so even these are not identical scene-time replays.

Backend/runtime buckets are adjacent periodic snapshots, not those cached
worker intervals. Their counts are normalized within their own buckets. No
clock-window ratio is assigned to a backend bucket from its log-line timestamp.

The corrected direct-list attribution works: unknown primitive share falls
from 57.0% in the earlier run to 17.64% now. There are 51,946 direct-list nodes,
zero direct-list conflicts and zero table-capacity loss. Ambiguous queued
nodes remain unknown; those counts are not counts of missing game objects.
This is vehicle-pipeline attribution, not identification of individual rivals.

| New run, per world update | First approx.35 s | Last approx.30 s |
| --- | ---: | ---: |
| Main vehicle primitives |3,091|846|
| Mirror vehicle primitives |60|1,791|
| Main track primitives |2,394|1,582|
| Mirror track primitives |2,256|1,145|
| Unknown primitives |1,704|1,214|
| Main vehicle producer inclusive elapsed |4.50ms|1.25ms|
| Mirror vehicle producer inclusive elapsed |0.094ms|2.67ms|
| Main track producer inclusive elapsed |3.61ms|2.27ms|
| Mirror track producer inclusive elapsed |4.20ms|2.06ms|

These coarse producer times include downstream work and possible waits. Do not
add them to dispatch/VM/submission timings or call them exclusive CPU/GPU time.
The last30-second average includes recovery and covers different track sections.

Main vehicle work clearly decreases and moves partly into the mirror. Combined
vehicle primitives/update decrease only about 16%, whereas combined track work
decreases about 41%. Vehicles account for 33.15% of opening primitives and 40.09%
of the final set. Thus neither vehicle disappearance nor a falling overall
vehicle share explains the complete trend. The mirror is High too, but has
different projection, coverage, visibility and native LOD decisions.

Vehicles are already efficiently batched: the opening main view averages about
196 vehicle triangles per GL draw, versus roughly9 main-track triangles/draw.
Only about 16 opening GL draws/update belong to vehicles, versus520 to the two
track views and 173 unknown. A vehicle draw-count explosion is not demonstrated.
High primitive counts can still cost native transformation, translated calls,
validation/decode/preparation, or GPU work; this file has no GPU execution timer.

The category includes the player's car, rivals and associated vehicle geometry.
There is no individual vehicle ID, unique visible-rival count, overtake timestamp
or per-vehicle selected-LOD histogram. Therefore rivals leaving the main view
are a supported hypothesis, not an isolated causal result. Track changes remain
an observed confound. This is not a reopening of the resolved Full visibility
symptom.

## How much supports the grouped-validation explanation

| Normalized active backend measurements |143451Z|152303Z|
| --- | ---: | ---: |
| Other-mutex acquisitions / requested triangle |3.100|1.097|
| Other-mutex acquisition elapsed / million triangles |811.7ms|291.0ms|
| Inclusive bridge dispatch elapsed / million triangles |2115.0ms|1379.1ms|
| First six backend buckets: triangles/presentation |9,792|9,596|
| First six buckets: presentation requests/s |37.63|49.80|

The approximately two removed acquisitions per triangle are reached in the real
race, and normalized dispatch elapsed falls34.8%. In the preceding controlled
real-THRASH A/B, exactly two acquisitions/triangle were removed with equal GL
calls, vertex bytes and full GPU images, reducing elapsed submission31.8-32.3%.
Together with unchanged timer/physics sources, this is strong evidence that the
optimization contributes materially to the observed race improvement.

It is specifically a **grouped-validation** improvement: one lock, reuse of a
mapping lookup within that lock, and less associated measurement overhead.
These runs do not isolate the bare mutex primitive from lookup/instrumentation
cost, nor establish long blocking contention as the problem. They also do not
assign all of the average-ratio gain to that change: duration, route, visibility
and scene workload differ. Corrected diagnostic classification is not a rendering
or quality reduction. The staged driver/base-game manifests are identical;
timer.cpp, winmm.cpp, cpu.cpp and native race-loop translation part30 are
unchanged. Native part28 differs only by passive attribution scopes.

No eligible backend bucket records an upload, readback, explicit finish or
uniform-location query. Context acquisitions remain exactly three/presentation
over the new active backend buckets. Graphics-gate wait is tiny; logger DOM
updates peak at 0.54 ms per collection. The observed world-update scope is about
0.17ms/presentation at the opening, much smaller than drawing scopes, without
certifying that it covers all AI/game work. File loading, log display and a
new per-primitive context handoff are not supported explanations of this episode.

Do not compare raw sampled per-call range means: the old scope measures one
vertex and the new one a three-vertex group. Empty-scope calibration and timer
granularity also differ between runs. Nested samples cannot be summed into a
precise exclusive CPU budget or extrapolated into GPU time.

## Concrete next tests, not implemented

1. **One manual fixed-position test in the existing152303Z preview:** same car,
   track, weather, camera,1280x720, Full/High and Fog Original. After GO, leave
   the car stationary while rivals drive away; remain in the same camera for
   about 45-60 real seconds, then Download log while racing. No markers, console,
   quality/vehicle-count reduction or completed race. Existing block/LOD data
   should verify that the terrain reference remains stable. If main vehicle
   primitives/inclusive time drop and simulation recovers while track work stays
   similar, it isolates vehicle visibility much better than another moving run.
   Combined vehicle/mirror work and unknown work must still be checked.
2. **Next isolated technical benchmark before another optimization:** replay
   repeated real THRASH triangle exports with fixed vertices/state/mapping,
   measuring residual native-export/typed-dispatch and preparation overhead
   separately from actual GL batch submission. Preserve image/order and all
   ownership/IAT/lifetime checks; do not remove them based on call count. Vehicle
   batches are already large, so increasing their GL batch size is not the
   demonstrated next fix. If necessary later, add only per-player/rival/LOD
   attribution at the already-verified vehicle callsites, rather than a new
   global trace. No such code or probe is added in this analysis.

The current evidence supports an opening-scene drawing budget problem with a
substantial main-vehicle contribution and an equally important track/mirror
contribution. It does not prove a rival-only bottleneck or GPU saturation.
All current quality, physics, timing, batching and grouped validation remain
intact. The principal route and saves are untouched; no new build is required
for the fixed-position test.
