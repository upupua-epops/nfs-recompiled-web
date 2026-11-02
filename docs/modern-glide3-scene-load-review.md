# Full/High720p scene-load review: 044100Z

## Scope and input

Analysis only. No runtime, generator, graphics state, timing, quality, build,
server or save changes are made. No game/browser execution, commit or push.

User-supplied manual race log:
`nfs3-glide3-game-preview-20261101T044100Z-browser-log.txt`, 473,967 bytes,
625 lines, SHA-256
`9cbb5e1b6d99e9745fd284a05324e260215f9bebc1c46ed867e45d5b32c65d4e`.
All 29 records in each of the four periodic JSON series and the final clock
record parse. The graphics-config event has a text prefix and nested JSON;
it is not itself a plain JSON record. No recorded preview abort, browser error,
missing contract or diagnostic snapshot/publication error was found.

One race/configuration is observed: real 1280x720, High Car Detail, Rear View
Detail, Horizon and Effects, View Distance Full, Fog Original. Mirror remains
enabled with High detail. No configuration change occurs during valid intervals.
The user's observation that performance improved after passing opponents is
retained as manual evidence, without inventing an overtaking timestamp/count.

## Simulation and alignment

The last coherent periodic snapshot contains 91.59624048 valid real seconds,
71.296875 simulation/current-lap seconds, ratio 0.7783821107, with endpoint bound
+/-0.0007726301774. The independent displayed HUD ratio is 0.7785531285.
There are 4,563 world updates and 4,564 presentation requests. Countdown accounts
for 9.703899902 excluded seconds. No active-configuration discontinuity,
visibility/suspension break, input resync or clock-hook mismatch is recorded.
The two initial lap/car associations are not evidence of two completed laps.

The final three complete windows are approximately 1x. This is recovery of the
**current rate**, not recovery of the roughly 20.30 seconds already lost. The
session average is still below real time. Presentation calls do not establish
unique images composited by Safari, and clock agreement does not certify physics.

Backend/runtime metrics are adjacent five-second atomic-counter snapshots.
The clock is a cached worker publication read later by the launcher. Equal log
line timestamps do **not** imply equal measurement intervals. For this unchanged
configuration, the configuration event's `atMs=1793508738046.280`, plus cumulative
valid and excluded milliseconds, reconstructs worker sample endpoints: every
finite interval is accumulated into one of those totals by `RaceClock::sample`.
The clock cache is about 2.81-2.91 seconds old at the periodic launcher reads.
Runtime `nowMs` is printed with insufficient precision for fine alignment; use
the adjoining periodic snapshot and backend `nowMs/windowMs` instead.

The table retains separate backend endpoints and reconstructed clock spans.
Do not subtract these series as if their individual five-second windows matched.
Broad early/late trends are robust; exact per-car temporal attribution is absent.
UTC times are for this supplied log, not new measurements.

| Backend 5s bucket end | Worker clock span, approximately | Simulation/real | Backend presents | Requested triangles/present | GL draw entries | GL C entries |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
|04:52:37|04:52:29.235-34.245|0.6270|201|9,633|144,410|649,736|
|04:52:42|04:52:34.245-39.245|0.6437|191|10,319|156,540|699,077|
|04:52:47|04:52:39.245-44.258|0.5673|190|10,345|153,930|688,211|
|04:52:52|04:52:44.258-49.267|0.6020|204|9,570|148,546|671,911|
|04:52:57|04:52:49.267-54.274|0.6553|200|9,649|159,661|722,356|
|04:53:02|04:52:54.274-59.284|0.6207|214|9,054|147,704|680,745|
|04:53:07|04:52:59.284-04:53:04.293|0.6987|220|9,007|138,229|644,341|
|04:53:12|04:53:04.293-09.305|0.6952|239|8,083|149,606|694,153|
|04:53:17|04:53:09.305-14.310|0.7804|261|7,346|148,082|695,094|
|04:53:22|04:53:14.310-19.318|0.8237|266|7,290|142,534|658,948|
|04:53:27|04:53:19.318-24.319|0.8498|269|7,114|149,915|687,390|
|04:53:32|04:53:24.319-29.320|0.8218|258|7,347|161,314|731,608|
|04:53:37|04:53:29.320-34.329|0.7986|265|7,185|156,302|707,757|
|04:53:42|04:53:34.329-39.332|0.9025|303|6,138|169,620|771,890|
|04:53:47|04:53:39.332-44.335|0.9588|319|5,601|187,302|871,080|
|04:53:52|04:53:44.335-49.341|1.0050|322|4,929|188,935|879,644|
|04:53:57|04:53:49.341-54.342|0.9999|319|3,929|143,069|682,971|
|04:54:02|04:53:54.342-59.346|0.9991|320|3,531|110,266|548,544|

Requested triangles are input to the backend, not a count of visible pixels or
distinct objects. `glRequests` counts the C calls wrapped by `gl_diagnostics.h`,
not completed GPU work or synchronous proxies. GL draw entries are batched GL
calls, not native THRASH primitive calls. Normalizing by presentations matters:
the early triangle throughput stays near 380-395k/s while work per presentation
falls and more presentations fit. Later, at approximately 64 requests/s, triangle
throughput also drops. GL calls/s do not decline monotonically: the 04:53:52
bucket has more GL calls than the slow opening buckets despite the better rate.
A single GL-call-throughput ceiling is therefore not established.
Counter fields are exchanged separately while drawing continues: GL category
sums differ from the overall counter by up to four calls in some buckets, with
opposite differences in the following bucket and zero difference over all 18.
Likewise, context counts can cross an endpoint by one event. These are not
transactional per-frame records or evidence of lost drawing commands.

## Where the time is observed

These are elapsed scopes in independent backend/runtime buckets, **not additive
exclusive CPU/GPU budgets**. Early combines the first four backend buckets
(20 seconds, 786 presentations); last is the final 5-second bucket (320).

| Observed metric | Early, mean per 5s | Last 5s |
| --- | ---: | ---: |
| Presentation requests/s |39.3|64.0|
| Requested triangles/presentation |9,955|3,531|
| GL draws/presentation |768|345|
| GL C entries/presentation |3,446|1,714|
| Native block-pipeline elapsed |2,194 ms|1,266 ms|
| Bridge dispatch elapsed |4,066 ms|2,185 ms|
| World-update scoped elapsed |31.6 ms|36.8 ms|
| VM-held elapsed |4,838 ms|3,394 ms|
| Timer lateness at VM entry |4,596 ms|1,257 ms|
| Other mutex acquisition elapsed |1,725 ms|510 ms|

Native block-pipeline elapsed includes transitive calls and is not an exclusive
terrain-transform budget. Bridge dispatch includes nested draw/GL/mutex work.
World-update scope costs about 0.15-0.17ms/update early versus 0.115ms/update in
the final bucket; that small observed scope does not account for all AI/game
work. VM wait sums callers/threads and can exceed five seconds. `OtherWait`
times `SDL_LockMutex` for all non-VM mutexes, including uncontended acquisitions:
millions of short calls are not proof of long blocking contention. Proxy wait
observes the SDK's legacy proxy mechanism, not all possible browser queues.
No GPU execution timer or complete exclusive CPU profile is present.

The native timer's 128Hz deadline advances in 7.8125ms steps; the world clock
is 64Hz. There are 21 native deadline resets, maximum sampled debt 1007ms, no
sampled positive target-minus-cursor backlog, no >16-input resync and no hook
mismatch. The native approximately-one-second reset path is consistent with
discarded time under overload. The large VM-entry delay links that overload to
long serialized translated/render work. It does not isolate the cost of rivals
or prove that changing the timer would be a valid fix. The timer policy is not
changed. Equal update/presentation counts alone do not prove a hard cap.

Across all 18 eligible backend buckets (90.00014 seconds), there are zero texture
uploads, explicit finishes, GPU readbacks or uniform-location queries. Resident
texture association is not upload. Context acquisitions remain approximately
three per presentation, not per primitive; the graphics gate waits at most
0.431ms total in any eligible bucket. The sampler cache records 9,062,434 avoided
setters and 1,481,612 actual setters. Those are reached savings versus its
per-bind policy, not a controlled comparison with another race/build.

Launcher receipt/DOM costs are tiny in the observed buckets: at most 0.06ms
append and 0.16ms DOM time, typically one DOM refresh per five seconds. That
does not measure all worker diagnostics overhead. Primitive paths still perform
millions of clock/atomic operations and guest range checks; their exclusive
cost is not measured by the current record.

## Terrain, vehicles and unresolved attribution

Both native view slots retain Full ranges 500/500/500 and configuration epoch0.
No buffer rejection is observed. Resolved block LOD is almost entirely2, with
100 main-view LOD0 decisions in one window; this is not a global quality change.
The reference block advances from0 to73. Main-view accepted blocks per pass
fall from roughly10-13 early to5.87 late, while the secondary view also changes
(12.93 early,9.66 in the penultimate window,5.71 last). Accepted block count is
not triangle count or a record of GPU emission. Terrain scene variation is a
real confound, not something to discard when attributing the trend to cars.

The native code does contain car-detail consumers: `sub_4b9df0` uses
`0x6fbc1c` to index distance/LOD thresholds at `0x55fdf4..0x55fe00` and writes
the selected level at local offset `+0x7a`; `sub_4bbba0` iterates records from
`0x5efac8`, consumes `+0x8b4` selection and consults Car/Rear View Detail.
These are concrete candidates for a **verified attribution boundary**, not
evidence that their cost dominates this run. Preparation may emit geometry
into queues drawn later; an entry counter alone would not attribute subsequent
Glide calls correctly. `nativeTri`/`nativeQuad` are API kinds, not car IDs;
`hudCar` is the player HUD association, not visible-rival count.

The log contains no per-rival visibility, selected model/LOD, pass attribution
or triangle ownership. Passing rivals can move them into the enabled High-detail
mirror rather than remove them from drawing entirely. The reported overtaking
observation plus falling primitive counts supports a vehicle-load hypothesis,
but does not distinguish it from changing terrain, camera coverage or a mix.

## Proposed next increment, not implemented

Follow-up: the targeted, separate-preview measurement is now prepared in
[bounded cost attribution](modern-glide3-cost-attribution.md). It adds provenance
and sampled timing, not a speculative memory/renderer optimization. The Full
race measurement and exclusive-bottleneck conclusion remain pending.

1. Verify the native per-vehicle selection/emission boundaries and record bounded
   per-window main/mirror vehicle counts, selected LOD, emitted triangles and
   inclusive geometry cost. Propagate ownership through a deferred queue only
   if its lifetime/order can be proven. Include terrain/unattributed categories
   and explicit worker interval endpoints. No per-object logging or manual marks.
   This tests whether the declining work really belongs to rivals.
2. Attribute the existing hot path before optimizing it: `grDrawTriangle`
   validates three guest ranges; each `MemMap::containsRange` scans mappings under
   the MemMap mutex. At 1.965M triangles this implies about 5.90M such checks,
   alongside 6.08M recorded other-mutex acquisitions in that bucket. This is a
   demonstrated high-frequency path, **not a measured exclusive bottleneck**.
   Use sampled/batched attribution and a controlled real-THRASH workload to
   distinguish mapping/dispatch/measurement cost from GL submission. Do not
   remove validation or reuse a mapping across an unproven lifetime boundary.
3. Inspect batch breaks by actual state/source transition before enlarging or
   reordering anything: capacity-break count is zero throughout. State breaks
   dominate flushes. The evidence does not justify a larger vertex batch or
   reordering transparent primitives. Any safe redundant-work correction must
   preserve order and pass real-DLL full-image GPU equivalence tests separately.

The most defensible current diagnosis is scene-dependent pressure in serialized
native/bridge drawing, with timer VM delay and native debt reset, improving as
per-presentation geometry falls. Rivals as the dominant source and a GPU-bound
explanation both remain unproven. No fresh generic manual reproduction is needed
before the proposed targeted attribution. No Medium/Full comparison or quality,
vehicle count, physics, clock or pacing reduction is proposed.

## Integrity checks

All 301 source fingerprints in the 044100Z staged manifest still match, as do
all five staged artifact hashes and sizes. No build is regenerated or promoted.
The functional main route and temporary-MEMFS experimental preview are unchanged.
This document is the only new repository file for this analysis; evidence and
derived tables remain under ignored `local/glide3-feasibility/full-044100-analysis/`.
No new CPU/GPU/browser regression run is claimed for an analysis-only change.
