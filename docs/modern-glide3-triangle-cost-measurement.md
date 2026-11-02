# Real THRASH triangle cost: 500 versus 3000 primitives

## Result and scope

Follow-up: [Dispatch duration sampling](modern-glide3-dispatch-sampling.md) is
now implemented and separately tested. The measurements below retain the
pre-change investigation and its original scope.

The isolated Safari measurement demonstrates a material **per-primitive
diagnostic timer cost**, without a change in graphics. An additional control
demonstrates the live-region resolver's linear-search cost. Neither result
establishes that it alone explains the entire race slowdown.

No optimization has been applied to the operational backend. Only the isolated
harness, its launcher/checker and this report change. Game code, graphics states,
quality, physics, simulation clocks, batching, lifetime checks, synchronization,
the main route and real saves remain unchanged. No game or race is executed.

Probe: **nfs-glide3-tri-cost-20261101T191750Z**

<http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-tri-cost-20261101T191750Z/index.html?mode=triangle-cost&checks=frame>

It has its own artifact/source/core/DLL provenance manifest. The exact pinned
driver generation-v7 and the current game preview's existing core archive are
reused. The probe compiles/links with -O2, symbols, assertions, pthreads and SIMD.
No generated C++ is hand-edited. DLL discovery follows the verified
DllMain -> THRASH_about -> THRASH_init order, then selects the enumerated real
1280x720 mode through THRASH_setvideomode.

## Workload and controls

Each synthetic frame contains 2048 main-track and 2048 mirror-track triangles,
submitted as real THRASH quads, with 512 fixed material batches. Another 500 or
3000 textured triangles cross the real `_THRASH_drawtri@12` export. Their input
positions, colors and varying Q/UV values are fixed per workload. Both sizes
use the same terrain, two background textures, vehicle texture and state.

The explicit fixture uses RGB565 textures, straight vertex colors, linear
filtering/clamp, Z/LEQUAL with depth writes, source-alpha blending, alpha test,
and Original Glide fog with a known synthetic table/color. It is not a replay
of actual car models, every race material or Windows pixels. State restoration,
order, precision, pending-vertex ownership, batch capacity and pageflip all use
the existing backend. No quality option or production texture is altered.

Four routes draw the same ordered commands:

1. Real THRASH export token, ownership/ABI wrapper, translated conversion,
   imported Glide ABI, validated guest decode and pipeline.
2. Imported Glide ABI with exact converted guest bytes replayed.
3. The same typed contract, with exact converted guest bytes replayed.
4. The pipeline with the corresponding predecoded host vertices.

Converted bytes are captured by a temporary ABI-correct recording handler
**outside timing**. The real handler is restored and checked before measuring
any route. Replays use the exact original guest stack addresses, so they do not
silently substitute an earlier/faster mapping. Routes 2/3 include a 96-byte
fixture copy, measured separately. These are measurement controls, not proposed
shortcuts for the game. All range, layout, finite-value and resource checks of
each represented layer remain active.

The unobserved comparison has four rotated-order repetitions of 48 frames for
each route/load. Five separate per-frame intervals measure clear, fixed terrain,
variable triangles, final batch flush and pageflip. A triangle interval may
include a necessary capacity flush. Nested stage samples are collected in a
separate run and are never summed with the coarse intervals.

## Normalized results

Final probe medians, elapsed time for the variable-triangle interval:

| Route | 500: ms/frame | 500: us/triangle | 3000: ms/frame | 3000: us/triangle |
| --- | ---: | ---: | ---: | ---: |
| Real THRASH export | 0.433 | 0.866 | 2.620 | 0.873 |
| Imported Glide replay | 0.333 | 0.666 | 2.018 | 0.673 |
| Typed contract replay | 0.245 | 0.490 | 1.482 | 0.494 |
| Decoded pipeline replay | 0.118 | 0.236 | 0.726 | 0.242 |

The real export is almost linear across the two loads. Two earlier independent
probe executions measured approximately 0.84-0.86 us/triangle, supporting the
trend while showing ordinary run variation. No abrupt 3000-primitive threshold
is demonstrated. The complete final frames take approximately 5.10 and 7.29 ms;
the fixed terrain interval stays near 4.49 ms. Additional variable work costs
about 2.19 ms/frame in this fixture.

At 3000, differences between the nested routes are approximately:

- 0.201 us/triangle for the translated export/conversion/ownership envelope
  above the imported replay. This is not a pure ABI instruction timer.
- 0.179 us/triangle for imported dispatch/ABI and its diagnostics above the
  directly called typed contract.
- 0.252 us/triangle for validated decode/contract guards and the replay copy
  above predecoded submission.
- 0.242 us/triangle remains in pipeline preparation/culling/state comparison/
  batching, its diagnostic scope and occasional submission.

These are differences between controlled paths, not four independently timed
exclusive functions. The last interval still includes its nested work. Caller
framing, compiler placement, cache effects and driver backpressure can differ;
do not mechanically add/subtract unrelated component benchmarks to claim an
exact CPU budget.

## Independently isolated components

Four repetitions of 200,000 iterations use production helpers, no inner timer
or log, non-inlined loop helpers and observable checksums. Values are per
three-vertex triangle unless stated otherwise:

| Component | Median us |
| --- | ---: |
| Grouped production live-range validation | 0.1845 |
| Production decode of three guest vertices, including their reads | 0.0421 |
| Read the 96 guest bytes without conversion | 0.0081 |
| 96-byte replay copy | 0.0065 |
| Empty production diagnostics::Scope | 0.1645 |
| win32::Mutex lock/unlock with existing accounting/ownership | 0.1803 |
| Isolated bare SDL mutex lock/unlock | 0.0153 |

Access is a subset of decode and must not be added to it. The mutex difference
includes accounting **and** ownership work; it is not a pure profiling-only
measurement. There is no competing guest thread here. These are uncontended
acquisition costs, not proof of long blocking contention in the race.

The range/decode/copy loops reproduce most of the typed-to-predecoded difference
independently. Raw 1/1024 nested samples have conditional observer bias: the
empty native/contract scopes alone are comparable to some real sampled spans.
They identify reached stages, not precise exclusive CPU percentages.

## Causal dispatch-timer comparison

An additional probe-only handler preserves the exact typed ABI and real
grDrawTriangle implementation, including the existing cost hook. Its only
omission is diagnostics::Scope(Dispatch). It is installed/restored explicitly
around controlled runs, never registered by the game. No validation, graphics
operation, error check, ownership rule or required synchronization is removed.
The harness runs on its own context owner; this control is not a substitute for
the game-thread wrapper and must not be copied wholesale into that runtime.

Paired real-THRASH results, reversed ordering in the second repetition:

| Load | Repetition | Timer on: ms/frame | Probe control: ms/frame |
| --- | ---: | ---: | ---: |
| 500 | 0 | 4.990 | 4.158 |
| 500 | 1 | 4.979 | 4.150 |
| 3000 | 0 | 7.069 | 5.884 |
| 3000 | 1 | 7.094 | 5.910 |

Removing just this diagnostic timer reduces elapsed frame submission about
16.7%; enabling it adds about 20% relative to the control. The variable interval
alone drops from roughly 2.53 to 2.09 ms at 3000. The same timer is also reached
by each background triangle, explaining why the total difference is larger.
All GL commands, vertex bytes, batches, present counts and full GPU images are
identical. This is a demonstrated instrumentation cost, not an inferred cost
from call counts or from a different scene.

The separate optional 1/1024 cost observer adds approximately 2.7-3.3% in this
final fixture, with identical images/work. It is distinct from the always-on
diagnostic timers. Neither figure is a universal race overhead percentage.

## Linear live-mapping search

Another control relocates only the isolated guest stack to a real fresh mapping
after 0, 128 or 1024 unrelated live allocations. Each case retains all mappings
during measurement, uses the original THRASH path, and restores the original
stack before destroying the temporary one. Allocation/logging is outside timing.
No memory-validity cache or production memory-model change is introduced.

| Extra mappings before target | Range check us/triangle | 3000 variable ms/frame | Complete ms/frame |
| --- | ---: | ---: | ---: |
| 0 | 0.187 | 2.545 | 7.145 |
| 128 | 0.271 | 2.796 | 8.026 |
| 1024 | 0.815 | 4.477 | 12.160 |

All cases have identical GPU images and GL work. This isolates the linear scan
in MemMap::containsRanges under the existing single lock: the source searches
s_memMaps in insertion order. It is a real scalability cost. **The supplied
race logs do not record the live-map count or target rank**, so these padding
values must not be presented as the game's actual registry or its measured
share of slowdown. An early mapping need not scan unrelated later allocations.

## GPU equality, waits and limits of race attribution

There are 60 explicitly logged complete-image comparisons in the final cost
scenario, plus warm-up and sampled-run checks. Each compares all 3,686,400 front
RGBA bytes, not three pixels or only a hash. The two loads produce different
images, ensuring that added real triangles affect pixels. Per-load routes,
timer/observer controls and mapping cases must match their whole-image oracle.

Actual GL work per complete frame is 513 draws/2108 instrumented GL entries at
500, and 518 draws/2118 entries at 3000. Vertex bytes are 551,520 and 851,520.
The additional 2500 triangles require only five more GPU draws: batching is
working, not exploding into one GL draw per vehicle triangle. Final batch flush
is around 0.003 ms and pageflip around 0.14 ms here. No timed-loop upload,
readback, explicit finish or uniform lookup is added. Readbacks/error inspection
occur outside timed loops and do not replace required presentation behavior.

These are elapsed CPU-side submission measurements, possibly including driver
backpressure. They are not GPU execution timers. This single-threaded probe owns
the context directly (zero context handoffs), whereas the integrated race has
real guest threads, VM/timer competition, borrowed ownership checks and three
context acquisitions/presentation. There is no faithful replay of all native
model transformation, effects or AI. The synthetic complete frame stays below
the native 15.625 ms world interval, so it does not reproduce the entire race
slowdown by itself.

Together with the stationary log, the result explains why more vehicle
primitives add milliseconds even with efficient GL batching. It identifies
substantial avoidable diagnostic work and a mapping-dependent validator cost.
It does not prove a vehicle-only cause, GPU saturation, a physics defect, or
that removing one cost will guarantee real-time Full/High racing. The user's
Glide 2 observation remains evidence against treating this as an unavoidable
native-game limitation; no new Glide 2 comparison is requested or performed.

## Recommended next change, not implemented

First make only the high-frequency **Dispatch diagnostic elapsed timer** bounded
or sampled, preserving exact operation counts, the race-clock/scheduler observer,
all guards/errors and the real game-thread ownership path. Retain an explicit
detailed mode. Report sampled counts/estimates honestly rather than silently
calling partial totals complete. Re-run this exact image/work A/B, then validate
the user race separately. This recommendation has a direct causal control and
is smaller than changing rendering, threading or simulation timing.

The Draw diagnostic timer is a second measured opportunity, not another change
to combine unverified with the first. The linear region lookup is another
candidate: establish the actual active stack's registry rank before assigning
race benefit, then consider ordered lookup within the same canonical registry
and lock, with allocation/free/reuse/boundary tests. Do not drop validation,
retain stale mapping pointers or introduce an unbounded cache.

## Files and checks

- New experiments/modern-glide3/triangle_cost_probe.h: isolated workloads,
  staged replays, component loops and causal controls only.
- experiments/modern-glide3/loader_harness.cpp: isolated entry and initialization.
- experiments/modern-glide3/preview.html: isolated scenario selection.
- scripts/check-modern-glide3-preview.py: counts, exact per-load GL work and
  completion/error checks for the new scenario.
- This report. No operational renderer/core/generator change.

The final Safari cost scenario and existing pattern regressions pass, including
RGB565/ARGB1555/ARGB4444, alpha/depth, fog, lines, LFB and presentation. Contract,
video-mode and scalar/grouped validation GPU scenarios also pass. The Python
translation suite passes 41 tests with one existing skip. Nine protected main/
152303Z artifact hashes remain unchanged. The main URL, previous game preview,
resources and real saves are untouched. No optimization, commit or push.
