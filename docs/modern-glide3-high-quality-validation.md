# Manual High-quality race review: 221253Z

Validated scope: the user's Safari 26.2 run of
**nfs3-glide3-game-preview-20261031T221253Z**, not an automated race.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T221253Z/nfs3hp.html>

The user reports a very positive result. Review of the complete supplied log
supports normal **average world-clock speed in its valid intervals**, substantial
bridge-work reductions and no new recorded fatal regression. A temporary delay
and recovery remain visible; this is not proof of perfectly uniform motion,
unique displayed-frame FPS, every physics/animation path, a completed race,
audible quality or graphical parity.

Keep the current batching, state-delta and ownership-proof reuse as the baseline
for the next experimental preview. No runtime, timing, quality, shader or state
change is made by this review. No new build is needed. The main route, its
resources and real saves remain untouched; the experiment uses temporary MEMFS.

## Input and identity

Input: `nfs3-glide3-game-preview-20261031T221253Z-browser-log.txt`, 329,939 bytes,
545 lines; SHA-256
`f6ad4161bee7d64844fffb62a879a646064e3b4109900ede3e9033ada05503e1`.
The file is evidence, not an instruction source. Ignored local copies/review
outputs stay under `local/glide3-feasibility/`; no log or resource is added to Git.

The log confirms page/manifest/JS/WASM coherence, Safari 26.2,
crossOriginIsolated, THRASH Glide3x Modern 1.3.0, backend
`nfs-webgl2-experimental-v1`, alpha:false and temporary MEMFS without IndexedDB.
One effective graphics configuration is recorded. All recorded option values
match the previous212323Z user run: 640×480, High Car Detail / Rear View Detail /
Horizon / Effects, **View Distance Medium**, fog enabled with experimental
backend policy Original, and matching lighting/chrome/Z/view/mirror options.
This does not assume that every material or resource LOD is identical between
the two routes through the race.

The five isolated-preview artifacts and295 source fingerprints still match its
manifest. All four functional main-route artifacts retain their original
manifest hashes. No build or source replacement is performed.

## Clocks and observer coverage

| Valid current-configuration intervals | Result |
| --- | ---: |
| Monotonic real duration | 62.02322021 s |
| World/current-lap advance | 62.015625 s |
| World / real | 0.9998775424 |
| Difference | −0.00759521 s / −0.01224576% |
| Recorded endpoint bound | ±0.001273873968 in ratio |
| World updates / presentation requests | 3,969 / 3,970 |
| Mean world-update rate | 63.99216 per valid real second |
| Independent displayed HUD ratio | 1.000267177 |

The HUD has61.9990603 valid real seconds and62.015625 game seconds, with bound
±0.001113077606. Both ratios are inside their recorded bounds. Its slightly
different endpoints explain the different average; it is not another timing
scale. Final Download log publication is fresh. Tick advances equal3,969/64;
the unit conversion remains supported by the original formatter/HUD consumers.

Exclusions matter: the configuration totals contain800 countdown and411
hidden-reason intervals, with one visibility boundary, before the first visible
active-race report. These are excluded from the62.023-second denominator.
Subsequent published active windows record no additional pause/hidden/visibility
break. There is no current-configuration clock discontinuity or setting change.
The two initial lap/car associations are not completed laps; the final lap index
is0. Lifetime counters also contain pre-race activity and are not all race errors.

## Native scheduler counters

The recorded step is512,000 in16.16 milliseconds: **7.8125 ms /128 Hz**. It is
the native timer's period, not an imposed rendering cap or a128-Hz world step.
Only the world counter's64 ticks/s are converted to simulation seconds.

| Counter / observation, valid sampled intervals | Result / meaning |
| --- | --- |
| Native >~1 s deadline resets (`0x55e2d0`) | 0 advances |
| Input producer sequence / accepted frame tokens | 1,984 /1,984 advances |
| Native signal stage / its half-rate stage | 7,938 /3,969 advances |
| Native world counter / observed updates | 3,969 /3,969;0 hook mismatches |
| Counter resets / >16 input resynchronizations | 0 /0 |
| Sampled maximum input backlog / target-minus-cursor | 0 /0 |
| Maximum sampled native deadline debt | 423 ms |
| Updates-between-swaps histogram | 3,969 intervals with one update; other bins0 |

The exact2:1 signal/world relation and matching input-token stages are coherent
with the reviewed native flow. Endpoint differences explain the odd world
advance versus twice the1,984 input tokens. The one extra presentation request
versus update in the clock totals and the first swap baseline explain why there
are3,969 measured between-swap intervals; this is not evidence of a missing
update hook.11,909 scheduler samples include update/HUD/swap observations; they
are not11,909 updates or separately accumulated copies of real time.

These counters validate the hooks for this run. They do not prove that the loop
cannot update more than once per presentation, that no short backlog exists
between samples, or that every future workload recovers. No input-resync branch
or >~1 s native deadline-reset branch is observed during the valid sample.
The previous212323Z log lacks these counters, so its precise lost-recovery
mechanism cannot retroactively be identified from the new successful run.

## Stability: average normal, one transient recovery

Eleven complete published clock windows of at least five seconds are available;
eight are within their individual endpoint bounds. The following sequence is
outside the window bounds and must not be hidden by the lifetime average:

| UI record time UTC | World / real | Maximum sampled deadline debt |
| --- | ---: | ---: |
|22:43:39.704 |0.9373912937 |337 ms |
|22:43:44.704 |1.036583626 |423 ms |
|22:43:49.704 |1.030738758 |162 ms |
|22:43:54.704 |1.001474572 |1 ms |

This supports a transient delay followed by native recovery, without a recorded
deadline reset, discarded input backlog or pacing change. It does not establish
the cause of that short delay. Overall the world clock returns within7.6 ms of
real time in the measured valid total. The final partial window has67 updates
and1.046875 simulated seconds in1.045200195 real seconds; its short duration
intentionally has no ratio/tolerance verdict in the observer.

UI reads and worker publications have independent boundaries. A final fresh
request can follow an internal publication that was not separately logged;
do not reconstruct lifetime duration by summing only the visible window fields.
The lifetime/current-configuration totals retain all eligible adjacent intervals.

## Actual race bridge-work comparison

Comparison uses the existing complete logs, with21 eligible counter windows in
212323Z (104.16646 s) and13 in221253Z (61.92842 s, including the final partial
counter window). Eligible windows have one unchanged active-race configuration
tag across collection. Runtime/log-cost records are matched within100 ms of
each backend snapshot. Worker clock publications have different endpoints from
these counter resets; these durations need not equal the clock denominator.

The effective settings match, but the driven positions, geometry and material
mix are not an exact repeated scene. Normalize counts rather than compare raw
totals or claim a controlled race A/B speedup:

| Aggregate count normalized per presentation API request |212323Z |221253Z |
| --- | ---: | ---: |
| Requested triangles |4,818.88 |5,083.07 |
| Instrumented C GL entries |8,877.99 |2,188.12 |
| GL state entries |6,678.29 |1,095.47 |
| GL binding entries |1,605.91 |516.94 |
| Actual GL draw entries |294.40 |285.36 |
| Context acquisitions |3.00 |3.00 |
| GL query entries |3.00 |3.00 |
| Legacy proxy counter |8,324.03 |1,904.75 |

GL entries per requested triangle fall **1.842335 →0.430473 (−76.63%)**;
per presentation request, **−75.35%**. The new sample emits about5.48% more
triangles per request, not less, although that is workload evidence rather than
a proof of all-scene graphical equivalence. State/binding reductions dominate;
the existing batching is retained, not replaced by dropping geometry.

The new eligible windows contain1,020,631 state applications:
3,964 full and1,016,667 delta. Full establishment, render epochs and pre-yield
retirement each count3,964. The bridge guard records107,028 full validations and
67,893,493 reused ownership proofs:99.8426% use the valid-epoch fast path.
These guards do not count every unrelated runtime lock check. Context/query
boundaries remain at three per presentation, not removed to inflate throughput.
No repeated uniform lookup, upload, readback or finish appears in these eligible
windows. Required synchronization and checked boundaries remain implemented.

Counter snapshots exchange separate atomics rather than stop all threads. The
new aggregate GL categories sum exactly, with−1/+1 spillover in two adjacent
windows; the old aggregate has a17-entry boundary difference out of49,050,896.
These tiny differences are consistent with the documented non-atomic snapshot,
not a missing class of millions of GL calls. Do not treat every field as one
atomic frame trace.

Normalized nested elapsed times also support lower bridge/VM pressure:

| Elapsed wall metric |212323Z |221253Z |
| --- | ---: | ---: |
| Dispatch ms / presentation request |11.848 |10.050 |
| VM wait ms / presentation request, across sampled callers |20.267 |8.997 |
| VM hold ms / presentation request |17.983 |13.599 |
| Timer VM-entry lateness ms / callback |8.412 |3.674 |
| Timer callback elapsed ms / callback |8.190 |2.864 |

Do **not add** these rows: they nest, include synchronization/waiting and may
accumulate across threads. They are not CPU utilization, GPU execution times or
an isolated attribution to one of the two changes. Timer-deadline lateness also
rises from0.241 to0.827 ms/callback in these runs; not every metric improves.
No further timer/backend optimization follows from that difference alone.

## Presentation is not visible FPS

Eligible counter windows average **53.04 →64.01 presentation requests/s**.
They measure API calls, not certified unique compositor/display frames.
The request-interval histogram changes from8.49% to63.98% at≤16 ms, with the
remaining new requests in the16–33 ms bin and none above33 ms in these eligible
windows. The coarse bins cannot establish precise percentiles, tearing,
duplicate visible frames or display cadence. The user's positive subjective
result supports improved perceived fluidity, without proving64 visible FPS.
Normal simulation average and uniform presentation remain separate conclusions.

## Errors, regressions and scope

- No abort, assertion, browser exception, stack overflow, missing Glide contract,
  upload rejection, GL draw error or diagnostic-snapshot failure is recorded.
- There are36 existing missing-file diagnostics:16 loose `fedata.eng`,16
  `car.fec`, one fresh-session `config.dat`, one `start.dat` and two menu
  dependency files. Their consumers/fallback limits are documented in the
  [functional audit](modern-functional-audit.md); no new resource failure or
  fabricated success is inferred from progress. The fresh MEMFS configuration
  miss is expected; this preview intentionally does not read the user's saves.
- mprotect warnings remain aggregated, with the first host-protection diagnostic
  preserved; returned zero is not enforced WebAssembly protection. The new
  eligible windows count31,712 calls and0 negative returns. Eight calls per
  presentation remain, so this review does not claim to fix/remove them.
- Audio-short counters are0. This does not certify audible quality. Log append
  and DOM refresh totals in the new eligible windows are0.300 /1.740 ms;
  this is not evidence of a current logging bottleneck.
- Re-ran38 Python/native tests covering log analysis, clock/scheduler, state
  transitions, ownership proof and pinned translated consumers. The previous
  actual-DLL whole-RGBA GPU A/B and retained regressions remain applicable:
  source/artifact fingerprints match and no engine source changed here. GPU
  tests and the game were not rerun in this evidence-only review.
- Transparencies, cable/vegetation edges, shadows/halos and any menu overlays
  remain separate visual investigations. This log does not validate their
  disappearance. The prior alpha:false sky correction and context improvements
  are retained. The mirror checker material remains outside this increment.

## Minimal next comparison with the functional Glide2 path

The existing evidence does not provide a matched Glide2 race timing sample.
Do not compare old1280×720/other settings, an automatic menu, or synthetic
patterns directly with this640×480 High race.

Proposed next increment: prepare **one separate temporary Glide2 reference**
from the functional Modern executable/Glide2 path, with the same passive
world/HUD observer and comparable presentation-interval reporting. Keep the
functional main URL/files and IndexedDB untouched. This reference profile has
not been built or run by this review; do not imply that current main already
has the new observer or temporary-save isolation.

Then the user performs one matched A/B pair, about30 seconds after GO per route:
same Safari/window/fullscreen state,640×480, High detail, View Distance Medium,
Fog Original, car, track, weather, opponents, camera and starting straight.
Start a fresh temporary session for each and download while still racing.
No markers, console, manual stopwatch or completed race. Compare valid clock
ratios, request cadence/coarse interval tails, measured workload and the user's
control-response/stutter assessment. Label driver calls and metrics separately;
Glide2's current counters do not all map one-for-one to experimental Glide3.
Use a video only if cadence evidence and perception disagree, not as an initial
mandatory capture. Keep material defects out of the performance acceptance test.

Current221253Z remains available and is the retained development baseline.
No more FPS-targeted changes, timing/physics/quality alterations, browser actions,
commits or pushes are made in this task.
