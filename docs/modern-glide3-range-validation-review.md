# 143451Z race review: grouped range validation and direct-list attribution

## Supplied run and clock result

Input: `nfs3-glide3-game-preview-20261101T143451Z-browser-log.txt`,
560,688 bytes /663 lines, SHA-256
`1cc0a044052eb027ab9a20fd406c248a2a60eb3ffcb2d38f1ec52d8a35ec31e0`.
All structured records parse. The file contains29 periodic sets including
`draw-cost`, and a coherent cached final clock. No recorded fatal exception,
assertion, missing Glide contract or diagnostic-publication error is found.
Download retained29 diagnostic windows; no summary error was reported.

The effective configuration is1280x720, High Car/Rear View/Horizon/Effects,
View Distance Full, backend Fog Original, mirror enabled. One race/configuration
is observed. Valid totals are91.11281982 real seconds /62.796875 simulation and
current-lap seconds: **0.6892210681x**, outside +/-0.001157353128 endpoint bound.
Independent displayed HUD ratio is0.6892777402. Countdown excludes10.08095996s;
there is no active-configuration pause/visibility/discontinuity break. The28
native deadline resets, maximum debt1006ms, zero hook mismatches/input resyncs
and matching4019 world updates/native ticks confirm overload rather than a clock
unit conversion. The existing native reset policy is unchanged.

Unlike the earlier044100Z run, **none** of this run's18 complete active windows
reaches1x; they range0.5461-0.8268. Do not call the final interval real-time or
compare session averages as a controlled regression: scene/trajectory and the
new observer differ. Presentations are API requests, not verified unique images.

The new worker timestamps allow an exact join between `draw-cost.endMonotonicMs`
and `race-clock.sampleMonotonicMs` (difference below0.01ms). The18 joined windows
cover90.11673999 valid real seconds /62.171875 simulated seconds. They are not
joined to independent backend buckets using their later JS publication times.

| Joined active window, in order | Simulation/real | World updates | Requested primitives | Primitives/update | Unknown primitive share |
| --- | ---: | ---: | ---: | ---: | ---: |
|1|0.6121|196|1,881,819|9,601|46.1%|
|4|0.5461|175|1,837,209|10,498|45.0%|
|8|0.6769|217|1,861,925|8,580|66.7%|
|12|0.7921|254|1,865,196|7,343|63.8%|
|15|0.8268|265|1,812,360|6,839|64.4%|
|18|0.7465|239|1,811,242|7,578|58.7%|

Triangle/primitive throughput stays near1.8-1.9 million per five seconds while
work per update changes. This supports pressure proportional to scene work, not
a claim that the visible rivals alone are responsible. Independent backend
buckets retain large dispatch/native-block/VM elapsed scopes. Context-gate wait
is tiny, and this run does not establish GPU execution cost. Those inclusive,
multi-thread and nested scopes must not be added into an exclusive CPU budget.

## What the first attribution did and did not establish

Of33,204,054 requested primitives in the joined windows,18,916,038 (57.0%) remain
unknown. Track labels cover14,287,897; only119 receive a vehicle label. There is
no tag-table capacity loss, but876,449 ambiguous node records. Node counts are
not polygon or object counts. These results **do not mean cars were absent**.

Coarse vehicle-producer elapsed is20.236s main /5.306s mirror, while track is
14.770s main /15.741s mirror. These are inclusive producer scopes containing
downstream work and possible waits, not independent CPU budgets. They establish
execution of both pipelines, not that one dominates the complete race.

Inspection against native instructions identifies a concrete observer omission:
vehicle functions0x4b9bc0,0x4bb4c0 and0x4b9df0 build local lists via0x49c410/0x49c470 and
execute them synchronously via0x49c420 ->0x4349d0 ->0x434950. Their local pairs
are passed at0x4b9d48 /0x4bb5c2 /0x4ba301. They bypass the global queue-tag writers, and the
old `Emission` replaced the known producer category with an unknown lookup.

The reproducible adapter now brackets **only those pinned calls** with a
thread-local `DirectScope`. The emission can retain that proven direct-list
owner; conflicting queued provenance remains unknown. Other/unverified paths
receive no generic fallback. New counters expose direct-list attribution and
conflicts. CPU tests cover scope restoration, missing/contradictory tags and
byte-for-byte recovery of original translated instructions. This fixes telemetry,
not rendering or a demonstrated vehicle-specific performance defect.

## Reached validation cost and isolated reproduction

The active windows include99,521,505 range checks. Their97,785 samples average
0.656us inclusive, with0.269us of existing mutex-acquisition measurement. The
empty-scope reference averages0.274us. Guest decode's0.256us sample mean is
essentially its0.257us empty reference, so this data cannot resolve its exclusive
cost. Dispatch baselines are hierarchy-sensitive too. No fixed percentage of
the90 seconds is inferred by blindly extrapolating/subtracting these means.

The reached triangle contract nevertheless contains a specific removable
redundancy: three `containsRange` calls acquire the same MemMap mutex separately,
often looking up three intervals in the same allocation. A controlled test of
the real memory model establishes the cost of removing that repetition.

New `MemMap::containsRanges(addresses,count,size)` returns an independent bit
for each complete interval, under one transient lock. Finding one mapping can
check the remaining intervals against that mapping during the same lock. It
never merges allocations, stores a mapping cache, bypasses a bound or promises
native protection. Null/zero/overflow/count limits are checked. Existing scalar
callers are unchanged.

The experimental triangle contract uses the three-bit result, then performs
the **original ordered pointer/decode/error checks**. An invalid later pointer
does not hide an earlier invalid vertex value. Guest reads/conversions, primitive
order, graphics state and submission are unchanged. The same serialized guest
contract holds the VM throughout validation/decode; no guest call, yield or
resource cache is introduced between them. Nothing is reused across calls,
free/reallocation, threads, frames or texture replacement. Lines retain their
existing scalar path in this increment.

`rangeGrouping=true` identifies the optimized policy. For triangles, the
`guest-ranges` timing row now counts one three-vertex group, rather than three
single-vertex calls; decode still runs per vertex. Compare cost per primitive
and the observed acquisition counts, not unadjusted range-stage time per call.

Node/WASM tests compare scalar/grouped masks for all combinations of14 boundary
addresses and six sizes, sections/gaps/unaligned/overflow cases, adjacent separate
mappings, 32-bit mask/count boundaries, and release/reuse. Identical 200,000-query
loads over128 live mappings take approximately105-106ms scalar versus36-37ms
grouped for nearby vertices, and105-106ms versus44-45ms with separate mappings.
These are synthetic non-GL measurements, not race predictions.

## Real-THRASH GPU A/B and regression evidence

Final probe: `nfs-glide3-range-regression-20261101T151209Z`.
The real DLL performs normal initialization, texture allocation/update/selection,
quad/line drawing and pageflip. Both policies render the same64-frame workload,
including alpha/depth/fog/clip/resource/LFB/finish contract frames. Full front
RGBA readback matches exactly; readback is outside the timed loops. The new cost
observer is disabled in **both** validation-policy timing variants.

| Round pair | Scalar elapsed | Grouped elapsed | Reduction |
| --- | ---: | ---: | ---: |
|1|315.34ms|215.04ms|31.81%|
|2|309.72ms|209.60ms|32.33%|

Each round preserves262,784 triangles,64 lines,832 GL draws,11,712 GL C entries,
31,544,320 vertex bytes,768 batches, uploads, swaps, errors checks and context
counts. Other-mutex acquisitions fall788,992 ->263,424: exactly525,568,
**two per triangle**. This establishes a real bridge cost and its bounded
correction. Elapsed submission includes any driver backpressure; it is not a
GPU timer or a demonstrated32% race-speed improvement.

The observer's separate enabled/disabled A/B with grouping active preserves
the same image/GL work and measures215.74 ->217.90ms /212.70 ->215.88ms,
approximately+1.00%/+1.50%. Synthetic provenance and mixed batches are exercised.
As before, this is not a universal race-overhead bound.

All58 Python/native CPU checks pass. Sixteen Safari GPU scenarios pass their
expectations (one deliberate error-boundary case), retaining565/1555/4444,
alpha/depth/fog/lines/LFB, state/batching/resource/ownership and640->720->640.
The real SDL guest-thread test additionally validates ranges from a child context
and rejects them after the owning parent allocation is released; thread/TLS/VM
retirement, memory-protection and configuration checks pass. No cache invalidation
mechanism is required because there is no retained memory-validity cache.
Eight isolated Node module/ABI/lifecycle checks also pass, including their
intentional unsupported-contract boundaries. No game race is run by automation.

## Preview, files and remaining manual acceptance

Build: **nfs3-glide3-game-preview-20261101T152303Z**

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261101T152303Z/nfs3hp.html>

Generation-v18 adapts the same Modern executable; the exact driver generation-v7
and derived resources remain unchanged. The preview retains temporary MEMFS,
alpha=false,1280x720/mode selection, batching/sampler/context guarantees and
Fog Original. No physics, clock, native frequency, deadline-reset policy, quality,
distance, vehicle count or renderer state is changed. Main and real saves remain
untouched. No commit/push or tool installation.

Final Safari startup completes three stable menu windows after Start and one
permitted intro Escape, with no menu navigation, race initiation or recorded
fatal/diagnostic error. Its fresh clock is outside racing; menu presentation
rate is not evidence of race performance. All303 source hashes and the staged
artifact hashes match; main artifacts remain unchanged. HTTP HTML/JS/WASM hashes
and COOP/COEP headers pass for both routes. `git diff --check` passes.

Implementation: `include/lib/memmap.h`, `src/lib/memmap.cpp`, experimental
`draw_api_impl.h` / `diagnostics.h`; direct-list telemetry in `cost_audit.h`,
`cost_audit_runtime.h` and `scripts/prepare-glide3-game-preview.py`. Tests/probes:
new `tests/web_range_validation.cpp` and its CMake target, guest-thread and cost
tests, native anchor tests, loader/batch probe/preview and Safari checker. Related
English documentation is updated. No generated C++ is edited manually.

The remaining acceptance is **one user-driven Full/High720p race**: same car,
track/weather/camera, Fog Original, drive roughly45-60 real seconds after GO
without pause/tab change and Download log while racing. No manual markers,
console, stopwatch, lower-quality comparison or full race is needed. Check
`rangeGrouping=true`, aligned simulation/HUD/debt windows, mapping/acquisition
cost and improved direct-list coverage. Until that file returns, Full real-time
simulation is not validated and no remaining visual defect is declared fixed.
