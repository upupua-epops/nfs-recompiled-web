# Draw timing: isolated A/B, not a playable integration

Historical A/B record: the later authorized production integration is documented
separately in [Production Draw duration sampling](modern-glide3-draw-sampling.md).
Source-state statements below refer to this original isolated experiment.

## Decision and isolation

Recommend integrating Draw duration sampling in a subsequent increment: the
isolated real-THRASH A/B demonstrates a repeatable benefit with identical GPU
output and graphical work. This task does not enable it in the game, build a
new playable preview, or establish a race-speed improvement.

Probe **nfs-glide3-draw-timing-20261102T003100Z** (UTC identifier):

<http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-draw-timing-20261102T003100Z/index.html?mode=draw-timing&checks=frame>

The independent graphical-contract scenario is `mode=draw-timing-contract`.
Both execute only the pinned translated THRASH DLL and synthetic fixtures.
No game, menu, race, original configuration or saved game is loaded.

The new GLIDE3_DRAW_TIMING_AB CMake option defaults OFF and is defined only for
the isolated modern_glide3_loader target. It selects a probe-only Draw wrapper;
normal compilation still constructs the original diagnostics::Scope(Draw).
Removing the two guarded insertions reconstructs exactly the draw_pipeline.h
fingerprint recorded by 210744Z. diagnostics.h is byte-identical to the source
at the start of this task: the original Scope, Dispatch policy/PRNG/counters,
all existing optimizations and the operational timing schema remain intact.

No root/game CMake configuration or playable artifacts were rebuilt. All 24
protected main/195351Z/210744Z/current-build artifacts and manifests retain
their pre-task hashes. No IndexedDB mount, save access, resource mutation,
commit or push occurs.

## Controls and timing semantics

The probe-only wrapper has three latched modes:

- **Full (A):** constructs and destroys the actual original Scope(Draw), including
  its original counter, microsecond duration accumulator and maximum.
- **Sampled (B):** independently selects durations with probability 1/1024, with
  no clock queries on unselected calls. Every completion still increments the
  original counts[Draw] exactly once. A separate sampled-population counter and
  selected duration bank describe the prototype's measurements honestly.
- **Count-only (C):** preserves exact counters but takes no duration measurement;
  this is an overhead control, not the proposed production policy.

Mode Full always remains available; verbose diagnostic mode overrides sampling
and uses Full. Selection state is independent of Dispatch and the existing cost
observer. Thread-local first-use seeds differ across lifetimes. Unit tests cover
latched changes, nesting, snapshots, sparse samples, real host threads and short
TLS lifetimes. The exact original Draw counter is checked before publication.

The wrapper's snapshot requires a quiescent owner or joined test writers. It
replaces the legacy Draw object with schema 3 experimental fields: exact n,
fullyTimedCalls, sampledPopulation, countOnlyControlCalls, sampledCalls, raw full
and selected duration sums, and separate maxima. It does not publish a partial
Draw total/max under the old complete-duration names. Dispatch's schema-2
object and semantics remain unchanged. This is not a new concurrent game
publication protocol and should not be copied unchanged into that role.

Full uses the original per-call microsecond truncation; selected durations use
a nanosecond accumulator without claiming nanosecond clock accuracy. Sparse raw
duration sums are never scaled into a population total or compared directly with
full sums. An empty measured scope can record zero body duration while its clock
and accumulator operations still have a real outer-loop cost.

## Identical real THRASH workloads

The existing fixture opens a real 1280x720 color/depth target through normal
THRASH initialization. Each frame sends 4,096 fixed main/mirror terrain triangles
as real quads, plus 500 or 3,000 real THRASH_drawtri calls. Textures, transformed
coordinates/Q/UV/color, fog table, alpha/depth states, clip, material order and
all resource/ownership policies are identical between modes.

The current active-texture, sampler/state reuse, grouped validation and batching
optimizations stay enabled. Dispatch stays at its existing 1/1024 duration policy.
The separate nested cost observer is disabled equally. Per-frame phase clock
queries are disabled for these measurements: only the two outer timestamps
surround each complete 96-frame round. There is no readback or per-frame log
inside that interval.

Each independent Safari execution rotates/reverses eight groups of A/B/C for
each load. Two executions give 16 observations per mode/load, or 96 measured
rounds/9,216 synthetic frames. Each round reads its final full GPU RGBA image
outside timing and compares all 3,686,400 bytes with its load's oracle. This
checks 96 final-frame images, not every timed frame. The two loads produce
different images, so added triangles are not merely invisible work.

The first preparation attempt inherited a batching switch from an unrelated
benchmark. Exact GL/draw-counter checks rejected it; its measurements were not
used. The final scenario preserves batching in both modes and asserts it before
drawing. The failed preparation log is retained locally, not hidden or accepted.

## Complete-loop results

Mean elapsed submission time per synthetic frame, pooling both executions:

| Extra THRASH triangles | Full A | Sampled B | Count-only control C | Paired mean A-B saving | Mean paired reduction |
| --- | ---: | ---: | ---: | ---: | ---: |
| 500 | 4.126875 ms | 3.358541 ms | 3.364323 ms | 0.768334 ms | 18.613% |
| 3,000 | 5.930391 ms | 4.777891 ms | 4.800013 ms | 1.152500 ms | 19.432% |

All 32 Full/Sampled pairs improve. Per-pair reductions range 16.93..19.96% at
500 and 17.73..20.63% at 3,000. Per-execution mean savings are 0.812657/0.724011
ms at 500 and 1.199843/1.105157 ms at 3,000. There is ordinary cross-run drift;
no negative or inconvenient pairs are removed.

Descriptive paired-bootstrap intervals for mean saved ms (10,000 resamples,
fixed seed 643) are 0.7453..0.7908 and 1.1257..1.1772. They describe this sample
and fixture, not all devices or future races. Full/Sampled per-frame standard
deviations are 0.02344/0.03046 ms and 0.02243/0.04708 ms, respectively.

Across the 1,536 frames per load/mode, total measured Full/Sampled times are
6,338.880/5,158.719 ms at 500 and 9,109.080/7,338.840 ms at 3,000. Readbacks,
setup, correctness comparisons and report formatting are excluded.

Normalize using the correct denominator:

| Load | Draw scopes/frame | Actual GL draws/frame | Mean A-B saving/Draw scope | Complete-frame time/GL draw A -> B |
| --- | ---: | ---: | ---: | ---: |
| 500 | 4,596 | 513 | 0.16717 us | 8.0446 -> 6.5469 us |
| 3,000 | 7,096 | 518 | 0.16242 us | 11.4486 -> 9.2237 us |

The last column divides the whole frame by its draw count; it is **not** an
exclusive or marginal GL-call cost. The Draw scope occurs per requested primitive
before culling/batching, not once per actual GPU batch.

## Separate instrumentation measurement

Six rotated/reversed empty-scope repetitions per mode in each execution use
262,144 iterations and only two outer timestamps. No THRASH, GPU, decode, memory
range validation or drawing work occurs in these loops. A fourth control runs
the original Scope(Draw) directly, without the experimental wrapper.

| Empty-loop control, mean per scope | Time |
| --- | ---: |
| Original Scope(Draw), direct | 0.169983 us |
| Original Scope(Draw), wrapped Full A | 0.175985 us |
| Sampled wrapper B | 0.021699 us |
| Count-only wrapper C | 0.021267 us |

The wrapper/control scaffolding costs approximately 0.006 us/scope in this
component test. It is small relative to the roughly 0.154 us Full-to-Sampled
difference, but the frame comparison is explicitly the wrapped original control
in one binary, not a literal old-game/new-game binary comparison. The prototype's
extra population bookkeeping is included, not excluded to inflate its benefit.

Do not add component times to the complete-frame times or subtract them as exact
corrections. In complete frames B is slightly faster than C despite its extra
sampling work; these small differences do not establish a negative sampling
cost. The separate empty loops put them close together, with B slightly dearer.
Scheduling, cache/branch placement and driver backpressure remain in elapsed
measurements. No GPU execution timer is available.

## Graphical equivalence and regressions

Every valid measured round has exact full RGBA equality for its load. All exact
work counters match across A/B/C, not just presentation counts: primitives,
draws, batches/state breaks, uploads, vertex bytes, state applications, sampler
writes, texture associations, native calls, queries, context/ownership operations,
swaps, presentation and synchronization. Every timer completion count, including
the unchanged Dispatch n, agrees. Selected Dispatch sample counts need not match.

Per frame, the 500/3,000 loads retain 1,596/1,606 GL entries, 513 state applications
and 551,520/851,520 vertex bytes. Dispatch counts are 491,136/731,136 per 96 frames,
unchanged across all controls.

The separate contract scenario compares full versus sampled timing with the
same real THRASH states, alternating RGB565/ARGB4444 textures, replacements,
alpha test/blending, depth writes/comparisons and occluding geometry, fog,
main/mirror clip, front/back targets, lines, LFB and grFinish. The two richer
correctness frames and four repeated rounds compare all 1,228,800 RGBA bytes.
Depth behavior is checked through occlusion/pixel oracles; no raw depth-buffer
byte dump or Windows scene-parity claim is made.

Additional checks pass:

- 44 Python technical tests, one existing skip; original Dispatch tests retained.
- CPU fake-clock tests: exact original counters, zero unsampled clock reads,
  Full/detail recovery, latched modes, nesting, independent TLS selection and
  joined real-thread publication. Draw sampling does not advance Dispatch's PRNG.
- Node/WASM real SDL/guest-thread regression: FS+4/TLS, VM retirement/unmark,
  ordered host graphics gate and no lock inversion. No game or GL in that test.
- Safari contracts, pattern, video-modes, serialized-state and sampler-state.
  Pattern retains RGB565/ARGB1555/ARGB4444, depth/alpha, fog, lines, LFB and opaque
  presentation oracles. The intentional query-fault test still fails explicitly
  at the required diagnostic boundary.

The probe owns its context on browser-main. It does not reproduce game-thread
GL proxies, changing race scenes, timer competition or full VM contention.
The elapsed reduction therefore establishes diagnostic overhead in the tested
serialized submission path, not an 18-19% simulation or visible-FPS gain in NFS.
Previously documented visual defects and race performance remain separate.

## Recommendation and files

Keep the candidate and integrate only the Draw duration-sampling policy in a
subsequent authorized task, preserving exact counters and full diagnostics.
Production integration needs safe concurrent publication and explicit sampled
Draw metadata; the quiescent-only prototype exporter is not that implementation.
Then validate the real user's race. No new playable preview is produced now.

Files: draw_timing_experiment.h (new probe-only wrapper/exporter), guarded hook
in draw_pipeline.h, isolated CMake option, triangle_cost_probe.h,
batch_submission_probe.h, loader_harness.cpp, preview.html,
scripts/check-modern-glide3-preview.py, tests/glide3_draw_timing.cpp,
tests/test_modern_glide3.py and this report. diagnostics.h and the translated
THRASH sources/binary are unchanged. Normal-game pipeline normalization matches
the 210744Z source fingerprint. Existing pending work is preserved.

Raw controls, failures, two independent runs, summaries, build logs, tests and
artifact seals remain under ignored local/glide3-feasibility/draw-timing-ab/.
The immutable probe is staged below the existing port-8001 server; the main
page and every protected playable build remain byte-identical. No save access,
physics/AI/quality/resolution change, commit or push occurs.
