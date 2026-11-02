# Experimental Glide3 diagnostics and lines

Subsequent bounded work: [Program reflection cache and error checkpoints](modern-glide3-uniform-cache.md)
removes the repeated queries measured here. This report remains the earlier
baseline; its slow menu results are not the latest preview's measured rate.

Status: 2026-10-30. This is an incremental change to the separate experimental
preview, not promotion of the Modern Glide3 driver to the functional route.

## Builds and isolation

- Game preview: `nfs3-glide3-game-preview-20261030T235819Z` at
  <http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261030T235819Z/nfs3hp.html>.
- GPU probe: `nfs-glide3-lines-20261030T234514Z` at
  <http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-lines-20261030T234514Z/index.html?mode=pattern>.
- Generation: `build/modern-glide3-game-driver-generation-v6` and
  `build/modern-glide3-game-generation-v7`; generated sources were not edited.
- The game preview remains Release (`-O3`, `-g2`, assertions 1, guest stack trace
  OFF, aggregated performance ON), isolated MEMFS, cold temporary settings.
  It does not restore, migrate or write the user's IndexedDB saves.
- The main route remains `nfs3-modern-texture-clamp-20261029T025113Z`.
  Staging and HTTP verification checked its four original artifact hashes;
  the preview's five HTML/JS/WASM/data/symbol hashes also match its own manifest.
  The server stays on port 8001; no main artifact or reference resource was replaced.

## What caused diagnostic overhead

The user's retained log reportedly contained 10,025 lines in about 4.3 seconds,
including 8,470 triangle and 1,189 texture-source messages, followed by an explicit
unsupported `_grDrawLine@8`. The attachment itself was unavailable to this turn:
macOS denied access to Downloads even for read-only discovery. These counts are
user-supplied evidence, not a claim to have independently parsed that attachment.

The source confirmed an unconditional `fprintf` for each triangle and source,
several partial writes per state/import, and per-thread enter/leave logs. All
were on normal paths. In the integrated launcher, every append beyond 10,000
entries also spliced the entire history. This is independent of GPU rendering.

The new default retains errors and first useful states; ordinary operations
increment fixed atomic counters. A five-second snapshot includes counts, CPU
wall-time distributions/totals, presentation-interval bins, context lease times,
and the existing SDK proxy/VM-wait metrics. Querying pending swaps no longer
prints once per frame. Detailed normal-operation traces require the explicit
`?diagnostics=verbose` parameter. Expensive startup full-image hashes and GPU
comparison reads require the separate `&imageDiagnostics=1`; verbose logging
alone does not enable those probes. Bounded startup file/progress tracing remains.

The integrated launcher now appends to a fixed 10,000-entry ring, retains at most
512 bootstrap records and 256 milestones/errors/summaries, displays the last 45
records at most once per second, and skips unchanged DOM refreshes. Downloads
include the bounded bootstrap, milestones and recent ring. Each five-second
summary records received characters/messages and append/DOM-update time.
The standalone probe also defers DOM refresh instead of rewriting its full log
for every diagnostic. No arbitrary error strings are filtered or suppressed.

A Node 24.19 microbenchmark of 100,000 appends at capacity 10,000 measured:

| Algorithm | Three runs, milliseconds |
| --- | --- |
| Previous splice-on-every-append | 1792.67 / 2587.11 / 2634.59 |
| Fixed ring append | 3.28 / 1.44 / 3.33 |

This isolates the collection algorithm; it does not include browser message
transport, timestamps, layout or game rendering. It is not a Safari FPS result.

## Controlled GPU workload and remaining costs

The `benchmark` probe uses actual THRASH init/setvideomode, talloc/tupdate,
settexture, draw and pageflip. After shader warmup it alternates aggregate and
verbose policies over identical batches: eight frames, 128 triangles/frame,
1,024 source selections, identical color/depth/state, and a verified red GPU
pixel after each batch. All GL calls and error/completion checks are retained.
The timed interval measures CPU submission; the final readback lies outside it.
It uses a direct browser-main context, not the game's serialized pthread proxy.

An initial controlled run (`nfs-glide3-lines-20261030T234110Z`) measured:

| Round | Detailed logs | CPU wall time, ms |
| --- | --- | --- |
| 0 | Off | 28.10 |
| 1 | On | 33.18 |
| 2 | Off | 20.08 |
| 3 | On | 25.70 |

The final build repeated the same four rounds: Off 29.92, On 29.06,
Off 22.20, On 25.66 milliseconds. Its first pair did not show a speedup with
logging off; later warmed work did. The changing warmup/load baseline prevents treating these four samples as a
precise universal percentage. The warmed pairs expose additional diagnostic cost for the same submitted work,
but these small noisy samples do not quantify its fraction of game time. They do not establish that logging explains all
of the game's slowness, nor its FPS, simulation speed or audible behavior.

Each batch recorded 49,280 GL entry calls, 8,192 uniform-location queries and
1,040 error queries, with zero `finish` and zero surface readbacks inside it.
Thus the current immediate renderer still performs eight uniform-location
queries and one error query per submitted nondegenerate triangle, alongside repeated state/uniform
submission. The installed SDK `system/lib/gl/webgl1.c` declares both `glGetUniformLocation`
and `glGetError` with `RET_SYNC_GL_FUNCTION`, establishing that their proxied
versions are synchronous calls. No call caching, batching, thread architecture change or quality
reduction has been introduced here. Query counts must not be read as eight
GPU stalls: actual synchronization depends on the SDK/context/proxy path.

Per-triangle `glGetError` is still present and counted. `readPixels` and
`glFinish` are **not** in the normal primitive submission path. LFB lock reads
still complete GPU work before publishing a guest-readable pointer; explicit
`grFinish` still performs `glFinish`, not `flush`. Probe pixel reads remain in
the synthetic tests, or in explicitly enabled image diagnostics.

`draw` and `dispatch` timings include CPU work and any synchronous proxy waits;
lease timings cover dispatcher acquisition/release. SDK proxy wait measurements
also cover repeated context operations in `bindTarget`. These nested times
must not be summed. GL entry counts do not equal synchronous proxy counts, and
legacy-proxy counters do not cover every possible SDK queue. Presentation bins
measure successful front publication, including movie LFB writes, not compositor
FPS or the game's simulation-update distribution.

Three 125-second startup-only observations on the preceding diagnostic candidate
(`nfs3-glide3-game-preview-20261030T232748Z`) did not provide a valid menu FPS
comparison: logs remained in MAD/LFB activity, without textured menu triangles
or a new unsupported contract. Aggregate/verbose execution differed greatly in
progress; the verbose observer delivered fewer snapshots. A separate run with
periodic C++ snapshots disabled also did not reach recorded menu drawing in
that window. This neither proves an observer-induced permanent stall nor
certifies menu performance. A screenshot from that isolation run was entirely
black, including the page, and cannot establish the canvas's rendered content.
No input was used to skip the movie or advance a menu. A subsequent final-build
startup observation recorded `document.visibilityState=hidden` and no document
focus; its throttled/background timing is not a foreground Safari benchmark.
The checker now activates Safari and rejects a hidden document before Start,
and records final visibility/focus for interpreting results. Do not compare the final
menu-heavy user log with these different phases as if they were identical work.

### Foreground game comparison and final startup

The checker activated Safari and confirmed a visible document before Start.
Both comparison-candidate runs then completed the movie naturally and reached Game Setup
without game input. Final visibility was `visible`; document focus was false,
so these are rendering/submission observations, not keyboard validation. One
necessary foreground screenshot identified the menu and confirmed its overlays.
The hidden-document observations above are excluded from performance comparison.

Comparison candidate `nfs3-glide3-game-preview-20261030T234515Z`, temporary defaults and automatic Game Setup animation were used
with `diagnostics=aggregate` and `diagnostics=verbose`. Image probes stayed OFF
in both. There was no change to GL operations, synchronization, quality or timing.
Representative steady menu windows, each five seconds:

| Measurement | Aggregate | Verbose |
| --- | --- | --- |
| Published frames | 15 | 11–12 |
| Publication rate | 3.0/s | 2.2–2.4/s |
| Requested triangle calls | 13,411–13,810 | 10,133–10,557 |
| GL entry calls | 626,718–656,366 | 484,585–488,572 |
| CPU wall time inside draw | 3,873–3,875 ms | 3,966–4,014 ms |
| Context acquire/release time | 1,035–1,044 ms | 833–871 ms |
| SDK legacy proxy waits | 3,862–4,255 ms | about 3,613 ms |
| Received log messages | 122 | 11,457–11,464 |
| Launcher append time | 0.14–0.28 ms | 10.84–10.86 ms |
| Log DOM update time | 0.38–0.48 ms | 0.36–0.40 ms |
| LFB readbacks / finish in menu windows | 0 / 0 | 0 / 0 |

These short observations show improved menu publication throughput with detailed
logs disabled, but performance remains poor. The animation is not a deterministic
replay; geometry counts vary, with comparable roughly 900 requested triangles per
published frame. The direct synthetic benchmark is the identical-work control.
No race performance, full game loop rate, simulation speed or GPU execution time
was measured. Draw/lease/proxy times are nested and must not be added together.

The remaining dominant observed wall time is primitive submission and its proxy/
context path. At about 3 FPS the new log DOM work is already below 1 ms per five
seconds, while primitive submission consumes about 3.9 seconds. The worker's
formatting/message/console overhead also matters in verbose mode; measuring the
DOM alone would miss that cost. This identifies a next target without claiming
that all remaining latency is a GPU bottleneck or that reducing logs fixes it.
Eight uniform lookups per submitted nondegenerate triangle remain a concrete
candidate for a separate, quality-preserving change; no such optimization is
included here.

The aggregate windows show one back-buffer clear and swap per published frame,
all recorded menu draws to back, no front LFB writes, depth and blending enabled.
Thus a blanket absence of clear calls or continued LFB intro writes does not
explain these particular windows. Effective clip coverage, correct per-primitive
states and actual contents still need correlation; these counters alone do not
prove every clear covers the whole screen or locate the repeated logo geometry.
The screenshot still shows repeated ASTON MARTIN labels/overlays. This is an
unresolved rendering defect, independently of the performance improvement.
Audio-source-short counters were nonzero in these slow automatic menu windows;
there was no audible evaluation, audio change or claim of audio validation.

Evidence is retained locally in `local/glide3-feasibility/line-final-comparison.json`
and the two `game/*234515Z-foreground-{aggregate,verbose}.json` captures. Raw
records, binaries and screenshots remain ignored and are not added to Git.

The delivered `nfs3-glide3-game-preview-20261030T235819Z` has the same graphics
sources; its final launcher additionally prevents metric collection before
runtime readiness or after exit/abort, catches snapshot failures, and always
allows log download. A Node double verifies download after an original fatal
record and a deliberately failing snapshot, without invoking dead WASM exports.
A fresh 120-second foreground Start-only run of this exact build completed MAD
loading, reached menu-resource/textured-draw activity, retained matching page/
compiled IDs, used temporary MEMFS and recorded no fatal or missing contract.
Its last five-second menu window published 13 frames (2.6/s), spent 3,912 ms in
draw and 1,010 ms in leases, and refreshed the log DOM in 0.42 ms. This additional
run illustrates variance and still-poor performance; it is not another controlled
A/B comparison or a visual/menu-interaction validation. No second screenshot
was taken for the launcher-only change. The visible overlays in the comparison
candidate remain unresolved. HTTP rechecked all five final artifact hashes.

## grDrawLine contract

The local driver is THRASH Glide3x Modern 1.3.0, SHA-256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
Native `_THRASH_drawline@8` at`0x60003f20` translates to guest`0x1003f20`.
Its two 32-byte vertices undergo the same verified native conversion as triangles:
Z float exponent adjustment `+0x08000000` (normal values ×65536), unchanged Q,
packed ARGB at offset 16, and ST×Q×256. The native IAT call at`0x60003fc2`
reaches `_grDrawLine@8`; native return pops8 argument bytes. The existing
stdcall wrapper and harness call checks preserve nonvolatile registers/stack.

[The released Glide3 drawing source](https://sources.debian.org/src/glide/2002.04.10ds1-11/glide3x/h3/glide3/src/gdraw.c/)
describes the WINDOW, non-AA line as a four-vertex triangle strip. It orders
endpoints by Y, offsets by ±0.5 along Y for X-major lines and along X for Y-major
lines, copies endpoint attributes across the thickness, disables line culling,
and gives zero coverage to zero-length lines. This is implemented as that strip,
not delegated to potentially different `GL_LINES` coverage. The strip is emitted
immediately with the same validated per-draw state snapshot as triangles.

The active layout is decoded independently for both vertices: XY, Z, Q,
PARGB, ST0, with mapped-range, finite-value and Q validation. Screen-affine color,
perspective-correct texture coordinates, screen-linear Q fog, scissor/window
clipping, supported filtering/addressing, alpha test, blending, depth compare
and depth mask use the established shader/state contract. Triangle culling is
bypassed only for lines; later triangles retain their cull state. No new AA,
texture format, mipmapping, resolution or capacity is advertised.

Historical nGlide 1.05 static evidence shows a **different W-line depth mapping**
from its normalized W-triangle path: normal WINDOW/Q, zero-bias endpoints use
`(1-Q)*0.5555555820465088`, with the Q 65536 UI sentinel at`1-1/65536`.
Line draws do not mutate the triangle scale. The supported normal W-line domain
is `0<Q<=1`, plus the sentinel; other nonsentinel Q>1 stops explicitly because
additional pair-dependent wrapper handling has not been established. Z mode
continues to use Z/65536. This is a bounded contract, not an invented general
W-mode extrapolation. Fifteen instruction pins check the local driver/native
ABI and historical wrapper formula without executing proprietary Windows code.

GPU acceptance checks actual THRASH_drawline → Glide3 → strip → WebGL2 →
THRASH_pageflip and GPU/front/canvas reads. Nineteen samples cover:

- horizontal width/adjacent empty rows and excluded right/included left endpoint;
- reversed vertical line, cull-state independence, diagonal coverage;
- variable-Q affine color, known texture and vertex-color modulation;
- Z LESS and W-line occlusion, alpha discard preserving Z, alpha blending;
- scissor inside/outside, zero-length coverage, presentation and state transitions.

WebGL triangle edge/subpixel precision is not certified bit-identical to Voodoo
hardware or D3D9/nGlide. The endpoint/coverage and interpolant samples verify the
implemented contract, not every slope or a Windows screenshot match. Historical
nGlide 1.05 remains the local static reference; candidate 2.10/backend comparison
is still pending. Neither nGlide nor D3D9 is implemented or executed here.

## Menu trails are unresolved

No change here attempts to repair the reported menu overlays/trails. Static
inspection confirms native THRASH_clearwindow at`0x60002860` calls grBufferClear,
whereas pageflip at`0x60002890` calls the pending-swap query then grBufferSwap.
The backend color clear targets the requested front/back FBO under its scissor;
LFB publication preserves depth; pageflip exchanges the two color targets.
Depth mask, comparisons and blending remain per-draw state.

The aggregate stream distinguishes clearFront/clearBack, drawFront/drawBack,
front LFB writes, swaps, depth-enabled and blending-enabled draws. Synthetic
normal-mode, color/depth/LFB/front-back/presentation tests pass, but that does
not prove that the actual menu issues the expected sequence or redraws every
region. Earlier hidden/background sessions did not reach comparable menu drawing; the
foreground comparison above subsequently reached the menu and confirmed that
the artifacts persist despite regular back-buffer clear/swap calls.
Possible missing redraw, buffer selection, clip/state, depth or blend interaction
therefore remains unlocated. No speculative buffer clearing or state override
was added to hide the symptom. Lower log volume is not a visual correction.

## Files and checks

Changes for this task are in:

- `experiments/modern-glide3/{diagnostics,gl_diagnostics}.h` (new),
  `game_preview.{cpp,html}`, `runtime_api.h`, `draw_api_impl.h`,
  `draw_pipeline.h`, `webgl_device.h`, `lfb_surface.h`, `movie_blit_trace.h`:
  aggregate timing/counters, bounded output, explicit detail and log collection.
- `line_geometry.h`, `line_probe.h`, `diagnostic_overhead_probe.h` (new),
  `draw_api.h`, `precision_contract.h`, `contracts.json`,
  `loader_harness.cpp`, `draw_probe.h`, `preview.html`: line semantics,
  actual-DLL acceptance, controlled diagnostic comparison and deferred probe UI.
- `scripts/glide3_harness.py`: typed generated registration for`_grDrawLine@8`.
  `scripts/glide3_line_reference.py` and `tests/glide3_line.cpp` (new): static
  binary pins, strip geometry/attributes and bounded depth results.
- `tests/test_modern_glide3.py`, `tests/glide3_temporary_launcher.cjs`,
  `scripts/check-modern-glide3-{harness.cjs,preview.py}` and
  `scripts/check-glide3-game-preview.py`: regressions and explicit diagnostic
  comparisons; the observer only clicks the launcher, never game controls.

Existing pending work remains untouched except for these incremental edits.
No commits, staging to Git, push, resource-reference mutation, install, gameplay
physics/timing modification or functional-route replacement was performed.

The prior accepted GPU samples remain: normal RGB565 40, ARGB1555 29,
ARGB4444 42, fog 15, historical fixture 29, plus LFB/context/depth/lifecycle tests.
The new line samples number19. Native CPU/ABI tests include 71 Python tests,
eight isolated Node/WASM controller cases, real COM input initialization,
thread/TLS retirement, Modern APIs, memory protection and configuration.
The launcher Node double checks temporary storage, default/opt-in diagnostic
flags, unchanged-view DOM suppression and a 15,000-record append through the
bounded ring; it does not execute the game.

## One manual follow-up

Open the game-preview URL above (without diagnostic query parameters), click
Start game, and return manually to the same menu/action that previously stopped
at grDrawLine. Observe it for 20–30 seconds, then Download log. Report whether
responsiveness improved, whether trails/overlays remain, and any first failure.
The log must show this build ID and its five-second aggregate/performance/log-cost
records. A race, settings change, marker or complete playthrough is unnecessary.
Do not read this request as validation of menu quality, speed, audio or fidelity.
