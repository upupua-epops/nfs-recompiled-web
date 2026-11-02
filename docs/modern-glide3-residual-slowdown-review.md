# Residual opening slowdown: 210744Z versus 195351Z

Follow-up: the proposed Draw timer A/B is now measured in an isolated harness;
see [Draw timing A/B](modern-glide3-draw-timing-ab.md). It recommends a subsequent
production integration, but no new playable build or game timing change is made.
The investigation below retains its original read-only scope.

## Scope and inputs

Analysis only. No code, generator, resource, configuration, timing, shader or
batching change, no build, browser/game execution, commit or push. The current
304 recorded source fingerprints match the 210744Z staged manifest.

Primary user log: nfs3-glide3-game-preview-20261101T210744Z-browser-log.txt,
472,304 bytes/625 lines, SHA-256
`3f44cc63ea61aad39ee0e256b54197701c68bdce3f3fd33021c0785d702640e1`.

Contrast: nfs3-glide3-game-preview-20261101T195351Z-browser-log.txt,
845,584 bytes/738 lines, SHA-256
`1bbaec3c3fe1bc84f62efca6d641a1f138e90fc2039adb4abcd0f45c74f3939f`.
That file is no longer at its previous Downloads path. The exact complete copy
retained under ignored local/glide3-feasibility/batching-195351-analysis/ was used;
its hash matches the preceding batching report. No content was reconstructed.

All structured records parse. The existing independent analyzer finds no recorded
fatal/assertion/missing-contract message in either log. Both report 1280x720,
High Car/Rear View/Horizon/Effects, View Distance Full, Original backend fog and
the same Modern THRASH driver. Neither has an active configuration change.

## Clock result and interval matching

210744Z records 58.5557998 valid real seconds and 57.546875 simulated/current-lap
seconds: **0.982769857x**, outside the +/-0.001565855845 endpoint tolerance.
Independent displayed HUD sampling gives 0.9830257036x over slightly different
endpoints. This is a genuine cumulative deficit, not sustained 0.85x simulation.
The final summary is the coherent periodic cache, explicitly not an on-demand
sample at the download click. No download-summary error is recorded.

There are 3,683 world updates and 3,684 presentation requests at that boundary;
the one-request edge is not a hook failure. Scheduler world deltas agree with
update hooks: zero hook mismatches, counter resets, input resyncs or input backlog.
The current configuration has no pause/visibility/discontinuity exclusion; its
7.88708 excluded seconds are countdown. Lifetime HUD flags also include pre-race
activity and must not be treated as an active-race pause.

Eleven complete active draw-cost windows join race-clock by
endMonotonicMs == sampleMonotonicMs, within 0.02 ms. Backend/runtime snapshots
have different measurement intervals; no ratio is assigned from publication time.
The last worker sample is published about 0.97 seconds later in this session.
The older session has a different publication lag and measurement alignment.

Selected 210744Z windows (time is accumulated valid real race time):

| Valid real interval, s | Simulation/real | World updates | Maximum native deadline debt | Deadline resets |
| --- | ---: | ---: | ---: | ---: |
| 3.513..8.513 | 0.9375 | 300 | 356 ms | 0 |
| 8.513..13.517 | 0.8462 | 271 | 1,002 ms | 1 |
| 13.517..18.521 | 0.9772 | 313 | 295 ms | 0 |
| 18.521..23.524 | 0.9308 | 298 | 617 ms | 0 |
| 23.524..28.530 | 1.0580 | 339 | 588 ms | 0 |
| 28.530..33.533 | 1.0587 | 339 | 284 ms | 0 |
| 33.533..58.556, five windows | 0.999719 combined | 1,601 | 0..1 ms | 0 |

The above-one recovery windows follow accumulated delay, not an increased clock
scale. Native 0x48ed8e..0x48eda2 resets a deadline more than approximately one
second late. Its one observed reset/1,002 ms maximum is consistent with the
final 1.0089248-second deficit after other debt is recovered. These snapshots do
not timestamp the exact discarded duration, so that is not a per-tick accounting
identity. The unchanged native timer period is 128 Hz/512000 in 16.16 ms; world
units are independently established 64 ticks/second. No recovery policy change
is proposed. The original loop supports multiple updates; one update/request
here does not prove a newly imposed frame-rate cap.

195351Z has a much longer total, 163.16236 seconds/0.9878005894x, which must not be
used as a matched-duration improvement/regression. At its comparable 58.11974
valid-second endpoint it is **0.9828846531x**, almost the same as 210744Z. The
first four complete windows average 0.930235x versus 0.922940x now. Different
trajectory, visibility, host scheduling and interval edges remain uncontrolled;
these sessions are not an A/B attribution of active-texture optimization.

## Which scene work changes

For a precise slow/stable comparison inside 210744Z, slow means the three
complete windows below 0.95x; stable means the five final windows in
0.995..1.005x. Slow covers 15.00610 seconds/869 updates, combined 0.904840x;
stable covers 25.02266 seconds/1,601 updates, combined 0.999719x. Counts below
are divided by their own matched world-update counts, not averaged unweighted.

| Per world update | Slow windows | Stable windows |
| --- | ---: | ---: |
| Vehicle-pipeline main primitives | 2,851.41 | 2,146.73 |
| Vehicle-pipeline mirror primitives | 94.06 | 821.94 |
| Vehicles combined | 2,945.47 | 2,968.68 |
| Track main primitives | 2,639.05 | 1,502.13 |
| Track mirror primitives | 2,633.64 | 1,184.06 |
| Unknown primitives | 1,755.54 | 1,333.60 |
| Actual GL draws, all categories | 780.82 | 585.09 |
| Track main/mirror draws combined | 580.89 | 448.07 |
| Vehicle main/mirror draws combined | 15.93 | 15.96 |
| Track main/mirror producer inclusive elapsed | 7.185 ms | 3.185 ms |
| Vehicle main/mirror producer inclusive elapsed | 3.608 ms | 3.721 ms |

Combined vehicle primitive work is slightly **higher** in the stable set, with
almost identical vehicle draws and slightly higher vehicle producer elapsed.
Main-view vehicle work moves partly into the mirror. Vehicles/rivals disappearing
are therefore not a sufficient explanation of the slowdown. Vehicle categories
include the player's car and other vehicle-pipeline geometry, not identified
individual rivals. Per-vehicle models, screen coverage, material costs and exact
visible-rival counts remain unknown; this does not absolve all vehicle work.

Combined track primitives drop about 49%, while its measured producer elapsed
falls by about 4 ms/update. Track input dominates the changing attributed work,
including the mirror; unknown work also falls. Producer scopes are coarse native
selection/preparation/emission intervals, not exclusive CPU or GPU timers, and
not additive with subsequent translated draw/dispatch measurements.

Native visibility counters corroborate changed scene work at constant settings:
accepted block reservations/update fall from about 11.54/12.42 main/mirror in
the slow set to 8.30/8.23 in the stable set. Cutoffs remain 500/500/500, most
reservations use native LOD index 2, and bufferReject remains zero. Reservations
are not GPU-emitted blocks, and native forced-list/LOD variations still occur.
This is workload evidence, not a new investigation of the resolved lateral
geometry symptom or justification to reduce distance/LOD.

Unknown provenance is 17.60% versus 19.08% of requested primitives. No inference
assigns it to terrain, cars, HUD or effects. Counts are requested input before
CPU rejection, not visible polygons or unique objects.

The first four 195351Z windows have similar opening work: 5,134.57 combined
track primitives/update, 2,913.35 vehicles and 761.46 total draws/update; the new
run has 5,202.03, 2,877.25 and 762.33. In contrast, the older first stable segment
has only 541.37 vehicle primitives/update, versus 2,968.68 in the new stable
segment. It is unsafe to treat their later scenes as identical benchmarks.

## Memory lookup: more validations, not demonstrated longer searches

Actual grouped validation remains one containsRanges call for the three equal
vertex intervals of a triangle. It takes the real MemMap mutex, scans live maps
then image sections and reuses a matching interval within that same lock. No
cross-call validity cache exists. Raw guest getMemory reads are direct offsets,
not additional findBlock scans per coordinate.

| Same-run sampled operation | Slow | Stable |
| --- | ---: | ---: |
| Range calls/update | 9,998.31 | 7,009.83 |
| Range samples | 8,602 | 11,061 |
| Raw range inclusive us/sample | 0.7465 | 0.7176 |
| Nested range mutex acquisition us/sample | 0.2349 | 0.2819 |
| Main-track range us/sample | 0.7365 | 0.8609 |
| Main-vehicle range us/sample | 0.6275 | 0.6672 |
| Vertex decode calls/update | 29,896.49 | 20,944.00 |
| Raw vertex decode us/sample | 0.2775 | 0.2672 |

The grouped range arity is unchanged. Range work increases in count, but its
per-call means do not consistently increase in slow windows: main-track and
main-vehicle ranges are actually slower in the stable set. The log has no live
mapping count, examined-entry count, matching index or lookup-only duration
separated from the mutex/measurement envelope. Thus it does not establish
increasing allocation-search cost as the cause. Nor does it establish zero
resolver cost.

These raw 1/1024 nested samples include conditional observer bias and Safari
clock quantization. The startup empty range/decode means are approximately
0.090/0.104 us. Do not subtract those mechanically or multiply sample totals
by 1024 to claim an exact exclusive CPU budget. All relevant sample spans report
zero cross-window samples. Mutex elapsed includes uncontended acquisition work;
its duration is a subset of range elapsed, not an additional cost to sum.

Read-only disassembly of the pinned DLL, SHA-256
f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b,
establishes stack-local converted pointers at drawquad RVAs 0x35cc/0x35df,
drawtri 0x3892 and drawtrifan 0x3e92/0x3f05. These three exports account for
18,614,705 of 18,638,933 native drawing scopes in active backend windows.
They are not validating the allocation of each source texture/model at that
point. runThread creates threadStorage and threadStack before guest entry;
s_memMaps appends new mappings and stops searching at the first matching map.
New allocations appended after a still-live stack do not lengthen its preceding
scan. A different drawing thread/stack can have a different position, which is
not measured here; do not assume one index for every call.

The earlier probe deliberately placed its new guest stack after 0/128/1,024
padding mappings. That demonstrated resolver sensitivity for those controlled
positions, not the actual positions in these races. mprotectCalls is also not
the live mapping count: both allocation and destruction call protect(), and
timer callback runThread lifetimes create and destroy transient FS/stack maps.
There are roughly eight protect calls/presentation in both phases, not evidence
of accumulating resident allocations.

The missing measurement to evaluate a lookup optimization is specific: sampled
entries examined before the match, match kind/index, live-map count and caller
thread/stack, correlated with the existing category and monotonic window. It
needs integer aggregates inside the already-held lock, without a clock per
comparison or retained memory-validity cache. It is not added in this task.

## Submission and serialized execution

For backend/runtime comparisons, use only complete independent buckets entirely
inside the matched opening and stable spans: three opening buckets/15 seconds
and four stable buckets/20 seconds. This avoids pretending the periodic browser
bank has the worker snapshot's endpoints. Exact endpoints are retained in the
ignored analysis JSON. These sets are contained in the opening four/final five
cost windows; they are not the discontiguous slow subset used above.

| Own-bank measurement | 210744 opening | 210744 stable | 195351 opening |
| --- | ---: | ---: | ---: |
| Presentation requests/s | 58.60 | 64.00 | 58.47 |
| Requested triangles/request | 9,800.29 | 6,892.78 | 9,902.21 |
| Actual GL draws/request | 776.52 | 572.83 | 786.67 |
| GL C entries/request | 2,745.20 | 2,074.23 | 3,543.36 |
| State breaks/request | 750.63 | 549.30 | 760.61 |
| State setter contracts/request | 115.49 | 120.24 | 115.67 |
| Native block pipeline inclusive ms/request | 7.171 | 3.103 | 7.280 |
| Draw inclusive ms/request | 5.523 | 3.544 | 5.319 |
| Vertex upload/draw submission ms/request | 1.823 | 0.908 | 1.787 |
| Presentation ms/request | 0.242 | 0.218 | 0.243 |
| Context acquire/release ms/request | 0.411 | 0.433 | 0.437 |
| VM hold ms/request | 16.120 | 12.516 | 16.121 |
| VM hold / measured real interval | 94.46% | 80.10% | 94.26% |
| Other-mutex acquisition us/requested triangle | 0.2865 | 0.2912 | 0.2623 |
| Observed legacy proxy elapsed ms/request | 0.702 | 0.755 | 0.724 |

These are overlapping inclusive elapsed measurements, not an additive CPU/GPU
budget. VM hold includes browser/proxy waits and OS descheduling while owned;
cross-thread VM acquisition totals can exceed the five-second interval and
must not be interpreted as five seconds of extra renderer blocking. GL C entries
are not GPU instruction or proxy-message counts. Requests are not confirmed
unique compositor frames. GPU execution time is not available.

Nevertheless the serialized budget is visibly under pressure: opening average
VM hold/request exceeds the 15.625 ms native world period; in the worst nearby
backend bucket it reaches 17.233 ms/request. Its approximately 95% interval
occupancy and increased timer VM-entry lateness support delayed guest timer
service under heavy work. This is stronger evidence than a draw-count correlation,
but does not isolate exclusive native transformation, resolver, bridge or GPU time.

Actual state breaks and draws rise in the opening, but setter count is slightly
lower, not a new setter storm. No active backend bucket has upload, readback,
explicit finish, uniform-location query or host interop. Context acquisition
remains approximately three/request, graphics-gate elapsed is below 0.001
ms/request, and no capacity break is recorded. Existing batching is effective
for its compatible runs; no size/TMU1/batching change is justified here.
World-update-only elapsed is about 0.161 versus 0.143 ms/request, but that scope
does not encompass all AI, geometry or other native work. It is not a whole
physics/AI profile.

The active-unit optimization is present (textureUnitReuse=true). Fewer GL entries
are observed at similar opening geometry/draw counts, yet VM hold/request and
throughput stay almost unchanged. This is consistent with its previously measured
small submission-only benefit, not a regression or a solution of the remaining
overload. Sampled batch-submit elapsed also rises from about 2.13 to 3.51 us/call
in the slow subset, but includes backpressure/scheduling and cannot establish
GPU saturation. Proxy elapsed/request and context cost do not rise consistently.

## One minimal candidate, not implemented or declared the root cause

Do not change the memory resolver based on an unmeasured map-count hypothesis.
The one proposed next A/B is **sample only diagnostics::Scope(Draw) duration**,
keeping its exact completion count, every real drawing operation/validation/error
and detailed full-timing mode. Do not change Dispatch sampling or the lower-volume
batch-submit/presentation timers.

This candidate has direct source/work evidence: unlike sampled Dispatch, Draw
still performs two monotonic clock queries and full duration accumulation for
every requested triangle/line, before culling/batching. The contained opening
windows execute 575,692 such scopes/second versus 442,505 in the stable span;
the whole active bank records 27,926,852 Draw scopes. Small actual GL batches do
not remove that diagnostic work. A previous isolated full-Scope component measured
0.16455 us/iteration and the Dispatch A/B demonstrated a real timer cost.
Those were different timer/path measurements, so they do **not** quantify current
Draw overhead or prove that it accounts for the remaining race deficit. The
candidate is justified for a controlled measurement, not unconditional integration.

Proposed gate:

1. Same pinned real THRASH workload, 1280x720, fixed terrain/mirror/material runs
   and 500/3,000 extra primitives, interleaved/reversed A/B after warm-up. A times
   every Draw; B samples its duration at 1/1024 using an independent policy.
   Dispatch policy, all graphics, ownership and synchronization remain identical.
2. Preserve every Draw completion count, validation and error. Export raw sampled
   duration separately from full duration with explicit per-timer semantics/schema;
   never reuse legacy Draw total/max as complete values. Detailed mode still times
   every call. Test unsampled zero clock queries, mode changes, nesting and threads.
3. Require exact full RGBA equality outside timing, unchanged depth/occlusion and
   transparent-state oracles, identical GL/draw/vertex/resource/lease/LFB/finish/
   presentation work and unchanged errors. No state, quality or timer pacing change.
4. Require repeatable complete-loop elapsed benefit beyond paired variation;
   retain all negative pairs and report sample counts/dispersion. If absent, do not
   integrate. Only after that gate should a user race test assess simulation impact.
   No new generic manual reproduction is needed to finish this analysis.

All causal claims remain bounded: additional track/mirror work and serialized
deadline pressure are established; increasing lookup length, exclusive GPU
saturation and a specific rival-dependent bottleneck are not. The precise
exclusive stage and the proposed diagnostic saving remain to be measured.

Only this English report and ignored analysis artifacts are added. Principal
and preview executables, temporary storage policy, real saves, all optimizations,
quality, physics and synchronization remain intact. Wine-Assembly architecture
was not needed for these binary- and consumer-specific conclusions; no solution
from another Glide architecture is asserted to apply to this Modern path.
