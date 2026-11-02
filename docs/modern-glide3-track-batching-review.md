# Track and mirror batching in 195351Z

Follow-up: the command-only active-texture proposal was tested and integrated
in a separate preview; see [active texture A/B](modern-glide3-active-texture-reuse.md).
No draw merging or additional batching change was made. The analysis below is
the preceding read-only investigation of 195351Z.

## Scope and evidence

Analysis only: no runtime, generator, test, shader, resource or launcher change,
no rebuild, browser execution, automated race, commit or push.

Input: `nfs3-glide3-game-preview-20261101T195351Z-browser-log.txt`,
845,584 bytes, SHA-256
`1bbaec3c3fe1bc84f62efca6d641a1f138e90fc2039adb4abcd0f45c74f3939f`.
All structured records parsed successfully. The 304 recorded source fingerprints
match the current files, including the batching, state-delta and ownership code.
All nine previously protected main/152303Z artifacts retain their recorded hashes.
The functional route and saves were not touched. Read-only HTTP checks return
200 with the expected identities for both the principal and 195351Z preview
pages; the existing server PID 80253 remains on port 8001. No page script was
executed and no server was restarted.

The user-driven race uses 1280x720, High car/rear-view/horizon/effects,
View Distance Full, Fog Original and the Modern Glide3 driver. No active-race
configuration change is recorded. Dispatch timing uses schema 2 sampling: raw
sampled durations are not comparable with old complete Dispatch totals.

Category analysis joins draw-cost endpoints to race-clock sampleMonotonicMs,
not publication timestamps. There are 32 matching active-tagged cost windows.
One includes a lap transition: its five-second work bank must not be divided
by the clock's 1.12988 valid seconds/73 updates. Excluding it leaves 31 clean
windows, 155.11404 valid real seconds and 9,827 world updates/presentation requests.
The independent backend counters cover 33 active-tagged windows/165.00336 seconds.
These are different interval sets and must not be equated frame for frame.

## Observed batch sizes

| Provenance, 31 clean windows | Requested primitives | Actual GL draws | Requested primitives/draw | Draws/world update |
| --- | ---: | ---: | ---: | ---: |
| Track, main | 19,652,521 | 2,594,846 | 7.574 | 264.05 |
| Track, mirror | 13,606,118 | 1,791,245 | 7.596 | 182.28 |
| Vehicle pipeline, main | 13,584,290 | 72,847 | 186.477 | 7.41 |
| Vehicle pipeline, mirror | 3,163,138 | 15,536 | 203.601 | 1.58 |
| Unknown | 13,855,370 | 1,395,896 | 9.926 | 142.05 |

There are also 18 mixed-category batches. Track main+mirror account for 74.72%
of draws in these windows. Unknown provenance accounts for 21.70% of requested
primitives: 217,825 unknown-node observations and 1,762,185 ambiguous-node
observations are retained as unknown; no tag-table overflow is recorded.
These observations are not distinct object counts.

The opening six clean windows give 8.40/9.26 track main/mirror and
185.94/222.00 vehicle main/mirror primitives/draw. Thus the reported approximate
9 versus 196 is consistent with a portion of the scene, not a universal ratio.
The mirror track has the same small-batch pattern as the main track.

The numerator is requested input, before CPU area/cull rejection. The denominator
is actual submission. It is not an exact visible-triangles/batch metric. Globally,
requested minus batched triangles is only 0.174% in the backend interval set,
but no per-category rejection count supports applying that percentage to each
row. Category tags establish verified producer/view ownership, not material IDs,
individual rivals or exact mesh identity; see the existing cost-attribution report.

## What actually flushes

Source: draw_pipeline.h submit/flushBatch/checkDrawErrors, draw_contract.h
sameGPUState, state_delta.h, vertex_batch.h and serialized_bridge.h.

| Recorded cause, 33 backend windows | Count | Interpretation |
| --- | ---: | --- |
| BatchStateBreaks | 6,003,781 | Nonempty batch flushed before a different effective state/texture is installed; reasons can overlap. |
| BatchCapacityBreaks | 113 | Capacity is 1,536 owned vertices/512 triangles, a submission chunk rather than a geometry limit. |
| BatchBoundaries | 10,433 | Nonempty batch flushed at an explicit error/publication/ownership boundary. |
| Remaining batch flushes | 10,432 | Consistent with the pending triangle batch flushed before the direct line path. |
| Total triangle batch flushes | 6,024,759 | 99.652% are classified as state breaks. |

There are 241,284 requested lines and approximately the same number of direct
draws beyond triangle batches: 6,266,042 GL draws minus 6,024,759 batch flushes
equals 241,283. Independent atomic snapshot edges explain unit-sized differences.
These lines are unclassified in the cost bank, not demonstrated track/mirror
work. This review does not propose changing line rasterization or ordering.

Repeated setters do not flush. bind() validates and changes the selected source
in CPU state without a GL bind/flush. Comparison happens on the next accepted
primitive, after CPU culling; unused intermediate selections can collapse.
GPU-state equality excludes revision, already-decoded guest layout and CPU cull
mode. Cull changes alone therefore already avoid a batch split. A batch can span
native THRASH export calls and diagnostic categories without an artificial split.

Equality includes target, clip, RGB/alpha combiners, filter/addressing, depth
mode/function/write mask, blend factors, dither, alpha test/reference and fog
mode/table/color, plus selected GL texture-object identity. These changes can
share one state break; their individual frequencies are not recorded.
Alpha/depth/blending counters are not histograms of transparent materials and
cannot establish which of those fields caused a break.

Ownership is retained: 10,434 render epochs, 10,433 yields, 31,299 acquisitions
and releases, hostInterop=0. There is no per-triangle context reacquisition or
per-export mandatory flush explaining the track ratio. Uploads, LFB front
writes, readbacks and grFinish counts are zero in these windows. Their required
boundaries still exist and must remain in any later change.

## Texture changes dominate the state-application path

The GL instrumentation counts C GL entry calls, including binds and setters;
it does not directly count unique GPU commands, browser frames or proxy messages.

For this observed path, each texture change/full initialization contributes two
GLBind entries: glActiveTexture and glBindTexture. Each full application adds
four more: target FBO, program, VAO and VBO. A clear contributes one FBO bind,
presentation two, and context release one. There are no front-target draws,
uploads, diagnostic readbacks or other observed interop paths invalidating this
accounting. Thus, approximately:

```
T = (glBind - 4*fullStateApplications - clears - 2*presents - contextReleases)/2
  = (12,070,224 - 4*10,434 - 10,433 - 2*10,433 - 31,299)/2
  = 5,982,945 texture-change/full-initialization applications
A = 6,024,647 total state applications
A - T = 41,702 nontexture-only applications, about 4.00/presentation
T/A = 99.31%
```

This is source-constrained aggregate inference with independent-counter edge
uncertainty, not a new per-event texture trace. As a cross-check,
glBind - 2*A - 2*presents differs by just 64 across over twelve million binds.
It strongly supports short texture/material runs as the dominant explanation,
rather than buffer capacity or redundant repeated setters. It does not provide
a separate texture percentage for the main track and mirror.

It does **not** prove that 99.31% of breaks are necessary. A changed texture can
be irrelevant when both combiners ignore it; identical pixel contents in distinct
objects are also not ruled out. The log lacks those old/new combinations and
content identities. The real DLL's THRASH_settexture at 0x1002780 calls grTexSource
at 0x10027aa and selects textured combiners, but other THRASH state paths can
change combiners, so that callsite alone does not prove every subsequent draw
uses the texture.

Genuinely different sampled textures cannot share the present single-sampler
draw without changing the resource/shader representation. Depth, alpha, blend,
clip or active fog changes can also require separation. No data proves that
sorting the track by texture would preserve transparent/equal-depth draw order.
Do not reorder it or enlarge the batch buffer on this evidence.

There are static possible over-distinctions: fog table/color while both draws
have fog disabled, alpha reference with ALWAYS/NEVER tests, or texture selection
while both combiners ignore texture. Their occurrence and pixel-safe draw savings
are not measured. For changes that keep texture identity, the approximately
41,702 nontexture-only applications are a conservative aggregate ceiling on
candidate breaks, not a redundant-break count: less than 0.7% of state breaks,
roughly four draws/presentation even if all were removable. Inactive-texture
changes are outside that ceiling. Capacity or later boundaries can absorb a
removed break, further reducing actual savings.

## Cost, limits and a supported minimal proposal

The backend windows contain 10,433 presentation requests, about 63.23/s, and
600.60 GL draws/request. This does not establish unique compositor frames.
Complete nested elapsed timers average:

| Timer | ms/presentation request | Limitation |
| --- | ---: | --- |
| Draw preparation | 3.782 | Includes nested submission and observed/unobserved waits. |
| Vertex upload + draw submission | 1.128 | CPU-side elapsed, including waits; not GPU execution. |
| Presentation | 0.210 | Does not certify compositor cadence. |
| Context acquisition/release | 0.396 | Nested with other work. |
| Graphics-gate acquisition | 0.000917 | Not every possible VM/browser wait. |
| Native block pipeline | 4.452 | Separate inclusive producer measurement. |

Do not add these timers. Sampled track batch-submit elapsed means are 2.61 us
main (2,467 samples) and 2.24 us mirror (1,757 samples), versus 7.69 us vehicle
main with only 65 samples. Sample selection, clock granularity and observer bias
prevent interpreting these as precise marginal draw costs or exclusive CPU.
Bigger vehicle draws are not a free substitution for smaller material runs.
No GPU execution timer or eliminated-draw A/B exists in this log.

The final race observer reports 161.171875 simulated seconds/163.1623596 valid
real seconds, ratio 0.9878005894, outside its endpoint tolerance. Two native
deadline resets occur. This does not identify batching as the cause or quantify
simulation improvement from removing a draw. No pacing/physics change is proposed.

One **demonstrated redundant command**, distinct from a redundant batch break,
is glActiveTexture(GL_TEXTURE0) at every texture change. The supported path uses
TMU0 only; all experimental active-texture writes select that same unit, and
the serialized lease excludes another context user. A minimal future change can
select TMU0 on full state establishment, retaining it only while that proven
lease remains valid. A new lease/full establishment must select it again;
standalone upload/cleanup and interop paths retain their existing guarantees.

For this log, the projected saving is T - fullStateApplications = 5,972,511 C GL
entries, about 572.46/presentation or 20.80% of 28,712,377 instrumented GL entries.
**Draws saved: zero.** Texture-object binds, sampler updates, vertices, order and
all synchronization remain necessary. The installed SDK routes glActiveTexture
through ASYNC_GL_FUNCTION_1; generated JS directly calls GLctx.activeTexture.
The worker/browser path can therefore avoid dispatch work, but this arithmetic
is not a measured proxy-queue, CPU-time, GPU-time or simulation speedup.

This command-only optimization is a better-supported minimum than speculative
batch merging. It has not been implemented in this analysis task.

## Proposed A/B and specific remaining batching measurement

1. For the command-only candidate, use the same binary/probe and real THRASH
   ordered track-like textured quad/fan sequences with short material runs,
   plus large vehicle-like runs and main/mirror clips. A keeps current commands;
   B only suppresses repeated active-unit selection inside the valid lease.
   Interleave repetitions after warm-up with identical 1280x720 resources/states.
2. Compare every RGBA byte after complete frames, outside timing and without
   enabling primitive capture (which disables normal batching). Cover overlapping
   alpha/blend/equal-depth draws, fog On/Off, lines, LFB, finish, texture replacement,
   lease release/reacquisition and a host interop that changes the active unit.
   Require identical accepted vertices/order, draws, batches, uploads, texture
   associations, synchronization and errors. Only redundant active-unit commands
   and their instrumentation/dispatch work may disappear. Use subsequent
   occlusion draws to test depth equivalence as well as the color image.
3. Measure complete-loop elapsed and GL/lease/synchronization counts separately;
   reverse A/B order and report dispersion. Existing partial CPU timers overlap;
   do not add them or call their reduction GPU time. Only a later comparable
   user race can establish simulation impact. No new manual race is needed for
   this analysis-only conclusion.
4. Before proposing actual draw merging, count reasons at existing real batch
   flushes: old queued category, old/new texture and whether each combiner uses
   it, effective changed-state bitmask, capacity/boundary/line reason and batch
   size. Record overlapping reason flags without summing them as disjoint causes.
   Count only at flush, with bounded summaries and no extra GL queries, timers
   per vertex, reordering or diagnostic-induced flushes. This is the precise
   missing data for separate main-track/mirror redundant-break counts; it is
   not implemented here. If it identifies a real inactive-state-only sequence,
   replay that exact sequence through THRASH in a separate one-change GPU A/B
   before altering the batch key.

Only this English report is added to versioned paths. Existing pending work,
the 195351Z preview, the principal build and real saves are preserved.
