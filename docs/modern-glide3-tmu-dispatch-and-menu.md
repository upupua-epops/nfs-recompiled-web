# Glide3 TMU reuse, menu publication and dispatch cost

Scope: experimental Modern THRASH preview only. No main-route promotion,
changes to game timing, resolution, precision or graphic quality. All previews
use temporary MEMFS with no IDBFS restore or writes. No menu navigation or race
was automated. This report keeps three separate issues and acceptance criteria.

## Evidence supplied by the user

The accessible log is `nfs3-glide3-game-preview-20261031T001435Z-browser-log.txt`,
SHA-256 `01022e6afec0eddd843ef19f4ae442ca5fe68a5832a7f6b938e6c30aaddd06a9`.
It has 2,669 lines and 55 rejected uploads. Its busiest recorded five-second
window contains 49 presentations, 54,140 triangle requests, 40 line requests,
7,338 source bindings, 2,155,779 instrumented GL calls and 63,143 Glide dispatches.
It has 126,286 lease timer samples: **two samples per dispatch**, acquisition and
release, not 126,286 context-owning threads. There are no measured finishes,
readbacks or uniform-location queries in this window. Error checks total147,
three per presented frame.

The log analysis and raw test output remain ignored under
`local/glide3-feasibility/`. The log itself is not a source of instructions.

## 1. First texture failure and correction

The first upload failure is at `00:43:27.207Z`, 73ms before the fatal source
binding: TMU start493568 (`0x78800`), LOD8, format11. A preceding native size query
also has small=large=8, aspect=0, format11: **single-level square256 ARGB1555,
131,072 aligned virtual bytes**. The format comes from the upload arguments,
not from guessing its address. The old backend rejects an overlap with an
existing cached allocation and returns FALSE. Later `grTexSource` at the same
start cannot find a matching resident view and aborts. All55 preceding upload
rejections have the same overlap reason; later failures are not the first cause.
The old fatal log conflates absent descriptor, mismatched format/LOD and invalid
guest pointer. It does not reveal the precise old intersected interval or prove
which of these binding conditions failed last. The new diagnostics separate them.

The backend incorrectly models Glide TMU addresses as permanently exclusive
allocation ownership. The real THRASH `treset` frees its guest descriptors and
rewinds its own allocator; it does not call a Glide texture-free contract or
erase TMU memory. Its later valid uploads can span differently-sized old images.

A full validated upload now invalidates all intersecting **cached views** after
successful GPU allocation/upload, retaining nonintersecting views. The new image
owns a copy independent of guest source memory. Old GL objects are retired in GL
command order, after previously submitted draws; no global finish, dummy texture,
blanket reset or extra flush is added. Validation/allocation failure retains the
previous image. An exact compatible selected replacement keeps its binding;
incompatible overwritten selection requires a valid new binding.

This is not complete byte-addressed hardware alias emulation. Sampling an old,
partly overwritten view with a different layout remains an explicit missing or
overwritten-view failure; reconstruction of such mixed aliases is not claimed.
Full-level replacement/reset/rebind is the demonstrated required subset. The
16MiB virtual budget and supported format/dimension/row/mask limits are unchanged.

The actual-DLL GPU regression allocates a prefix totaling `0x78800`, uploads a
2x2 red view there and a256-square view at `0x78810`, draws red, calls the real
`treset`, allocates again and uploads256-square ARGB1555 blue at `0x78800`.
After native `tupdate -> settexture -> draw -> pageflip`, the earlier red draw
survives and the new blue draw is correct. Guest source bytes were zeroed after
each upload. The overwritten old start fails distinctly; unsupported format14
also fails distinctly. This recreates the error class, not the user's exact
interactive menu sequence. That sequence still needs a short manual retry.

## 2. Menu overlays: narrowed, not corrected

A single authorized diagnostic run reads the entire reused back buffer before
and after its fourth menu clear. Actual target 55, viewport/scissor640x480,
colorMask1111 and depthMask1 agree with the requested full clear. Of 307,200 pixels,
307,200 differ from requested RGBA(0,0,0,0) before clear and **zero differ after**.
This rules out stale pixels surviving that specific clear in that destination.
It does not identify the offending mesh or certify every later frame.

A separate actual-THRASH GPU fixture repeats three alpha-textured menu-like
frames, reusing the two back buffers. Before each native clear it deliberately
leaves hostile color/depth masks, a1px scissor and the default FBO. A front LFB
write/unlock occurs between frames. Old sprite areas are cleared, new alpha
pixels match, and native window/clear/pageflip route and LFB restoration pass.
No extra production full-screen clear is introduced.

The final one-shot `?clearTrace=1` run repeats the full clear proof and compares
full RGB images from the resulting front FBO and default drawing buffer
**before swap/commit**: both hashes are `0xbc97bafd`, with **zero differing RGB
pixels out of 307,200**. The original clear target 55 has become front 55 after swap.
Thus this observed publication copies that rendered image exactly.
It is explicitly excluded from performance runs. Alpha is excluded because the
canvas is opaque. It is GPU publication evidence, not a compositor/monitor read.

The existing capture still contains overlapping manufacturer logo silhouettes.
Thus the overlay defect remains open. Measured steady menu windows have only
back-buffer draws, one full back clear and swap per frame, and no LFB writes or
uploads. Current-frame guest geometry/state, depth, alpha or transformation
remain candidates; clear presence alone was never sufficient to blame or clear
any of them. No speculative depth/blend/culling/coordinate change was made.

## 3. Meaning of counters and bounded bridge changes

`glRequests` counts instrumented C OpenGL entry calls, not primitives, GPU
operations, synchronous round trips or necessarily proxies. It includes bind,
state, uniform, buffer transfer, draw, query and context-release reset calls.
It excludes SDK-internal GL operations. New mutually exclusive categories are
`glState`, `glBind`, `glTransfer`, `glDraw`, `glQuery`, `glSync`, `glReadback`,
`glOther`. Their totals equal GL calls over a quiescent interval; a live snapshot
can split a concurrently recorded event across adjacent atomic windows.
`uniformQueries` and `errorQueries` are subsets, not additional work to add.

The old dispatcher leases/releases the SDL context for every Glide API, even
CPU-only getters, state changes and source selection. Each release makes the
context noncurrent and resets FBO/scissor. Each triangle also repeats the whole
GL state, VAO attributes, target and viewport. No per-primitive readPixels or
finish occurs in the steady menu; these remain at their required explicit
contracts. Boundary error validation is unchanged; detailed primitive checking
is still available.

Changes are limited to proven invariants and ownership boundaries:

- CPU-only contracts update/inspect serialized guest state without an SDL lease.
  They retain validation and explicit unsupported-contract failure paths.
- SDL current-context/window TLS is checked before a redundant MakeCurrent.
- Nine real native draw exports hold one lease across their own execution.
  A CFG proof against DLL SHA
  `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`
  verifies every reachable call is `grDrawTriangle` or `grDrawLine`, with correct
  stdcall pops and no Win32 calls, guest callbacks, yields or indirect jumps.
  Actual VM ownership, guest FS, host thread, imported handler slots, stack and
  nonvolatile registers are asserted. Both relocated entries and separately
  allocated `GetProcAddress` export tokens are adapted; they are not identical
  addresses. The lease is released before the native export returns.
- The private VAO's attribute format is initialized once per VAO lifetime.
- Within those scopes only, unchanged draw revision and source GL texture reuse
  applied state. New scopes, revisions, context/program lifetime, texture
  replacement, clears and retirement invalidate it. Vertex coordinates/depth
  processing, every draw command and their order are retained. No geometry
  batching across guest callbacks, threads, uploads, LFB, finish or presentation
  is attempted.

The GPU mesh test uses both a literal native entry and the published export
alias. Two128-triangle calls issue 256 real draws, apply state twice and reuse it
254 times; changed clipping between calls is verified in GPU pixels. This is
separate from the real game's measured distribution of draw entry points.

`?bridgeMode=per-call` disables CPU-contract/scope reuse as a temporary comparison
control, without changing graphic settings or saved preferences. Shader,
precision, resolution, error boundaries, grFinish and LFB remain identical.
The invariant VAO setup applies in both variants. This switch is not a game
option or permanent backend limitation.

Draw, dispatch, acquisition/release, timer callback and proxy wait wall times
are nested/overlapping and must not be summed as separate frame costs. Async GL
submission time is not GPU execution time. Legacy proxy count wraps `emscripten_async_run_in_main_thread` (including async
requests and SDL/context work, excluding newer queues); `proxyWait` wraps `emscripten_wait_for_call_v` separately in the
existing `src/lib/webperformance.cpp` instrumentation. These are observed SDK
queue/wait calls, not assumed GPU executions or a separate additive frame cost.
The default log uses an O(1) bounded 10,000-line ring, displays only 45 recent
lines at most once per second and reports its append/DOM costs separately.

## Builds, measured comparison and verification

Delivered game preview: **nfs3-glide3-game-preview-20261031T012513Z**:
<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T012513Z/nfs3hp.html>.
GPU regression build: **nfs-glide3-tmu-dispatch-20261031T012523Z** under
`/glide3-context-preview/` on port8001. Main route remains
`nfs3-modern-texture-clamp-20261029T025113Z`; no main resources or user saves
are used by the preview. No commit, push or dependency installation is performed.


### Controlled performance comparison

Both final runs use the **same immutable delivered build**, Safari26.2,
visible/focused document,640x480 backing and identical default temporary game
configuration and resources. Procedure: Start, one normal Escape only during
confirmed active MAD intro, two stable five-second warmup windows, then six
five-second measurement windows with no uploads, LFB, front writes or menu input.
Default aggregate logging and boundary error checks are active; clear/publication
readback diagnostics are **off**. No menus, settings, races or saves are changed.

| Measurement | Per-call control | Safe reuse |
| --- | ---: | ---: |
| Publications /30s | 370 | 721 |
| Presentations/s | 12.33 | 24.03 |
| Requested triangles/frame | 875.10 | 949.53 |
| Actual GL draw calls/frame | 831.58 | 919.53 |
| Instrumented GL calls/frame | 29,505.58 | 17,156.84 |
| Context acquisitions/frame | 1,023.29 | 479.63 |
| Context releases/frame | 1,023.29 | 479.63 |
| SDL MakeCurrent requests/frame | 2,046.58 | 959.26 |
| Native draw scopes/frame | 0 | 477.63 |
| Applied state/frame | 831.58 | 462.63 |
| Reused state/frame | 0 | 456.90 |
| Legacy proxy calls/frame | 29,890.00 | 16,734.93 |
| Synchronous proxy waits/frame | 2,050.58 | 963.26 |
| Proxy wait wall ms/frame | 64.41 | 30.09 |
| Acquisition/release wall ms/frame | 70.59 | 33.06 |
| Draw submission wall ms/frame | 5.41 | 3.52 |
| Uniform location queries/frame | 0 | 0 |
| Error queries/frame | 3 | 3 |
| Finish/readback operations in measurement | 0 | 0 |

The measured publication throughput improves about 1.95x in this short menu
comparison. It remains limited and is not a target race FPS claim. The animated
showcase is not a deterministic replay: its geometry varies with time. Actual
accepted draws increase in the faster run; none are dropped by the optimization.
GL calls per actual draw fall from 35.48 to 18.66. Per-second counts can increase
while per-frame/per-draw work falls, so raw rates alone are misleading.

Exclusive GL categories per published frame:

| Category | Per-call control | Safe reuse |
| --- | ---: | ---: |
| State/uniform/attribute calls | 21,821.68 | 12,054.37 |
| Binds/program selection | 6,015.74 | 3,258.40 |
| Transfers, including presentation blit | 832.58 | 920.53 |
| Draw calls | 831.58 | 919.53 |
| Queries | 3 | 3 |
| Explicit sync/readback | 0 | 0 |
| Other, here clear | 1 | 1 |

Category totals match `glRequests` exactly over both measured intervals.
Dispatch wall time changes from 78.52 to 6.18ms/frame partly because ownership
waits move **outside** each Glide import into the encompassing native export;
that timer alone is not total bridge cost or an exclusive CPU improvement.
Acquisition/release time includes actual synchronous waits and queued-command
processing. `MakeCurrent` counts requests, not physical driver switches.

Over 30s the control appends 2,972 log records in 3.02ms and performs 30 DOM updates
in 2.12ms. Reuse appends 5,780 in 5.18ms and performs 30 DOM updates in 2.18ms.
Existing syscall warnings remain visible. This small measured DOM/log cost is
not the dominant multi-second proxy wait; no error is hidden to improve timing.

A preceding **texture-fix-only** build (`...20261031T010300Z`) measured12.57/s,
still showing the logo overlays in its one capture. This isolates texture
lifetime correctness from the separate bridge change. An intermediate experiment
adapted only literal native entries and consequently had zero game native scopes;
its14.60/s measurement is **not** the delivered scope result. The final test
covers both the literal entry and actual exported alias and verifies nonzero
native scopes during the real menu.

Raw evidence: `menu-query-comparison/final-bridge-{per-call,reuse}.{json,log}`,
`three-issues-final-comparison.json`, and
`final-menu-publication-proof.{json,log}` under ignored local evidence.

### Technical checks and limits

- 73 Python tests pass, including a read-only exact-binary CFG proof of all nine
 native scope boundaries and native texture-arena intersection/adjacency checks.
 Existing unknown-instruction diagnostics remain; no CRT semantics are added.
- Eight isolated Node/WASM loader/ABI/TLS/lifecycle/identity/catalog and expected
 fatal-boundary cases pass; launcher flag/storage doubles also pass.
- Nine Safari GPU scenarios pass with boundary checks: draw scopes, context/LFB
 contracts, normal native mode initialization, normal pattern, historical
 fixture, uniform-query lifetime, intentional GL-error failure, TMU reuse and
 menu clear/LFB sequence. Five scenarios also pass strict per-primitive checks.
- Retained RGB565 40, ARGB1555 29, ARGB4444 42, fog 15, line 19 and fixture 29 samples
 pass, including alpha/depth/state/lifetime and close/reopen. The intentional
 invalid-GL-enum scenario still aborts before publication, as expected.
- Real SDL/guest thread/TLS ordering and retirement, translated DirectInput
 initialization, Modern API/PE resources, memory protection and configuration
 adapter probes pass. These technical probes are not races or audible tests.
- HTTP checks match all four main and five preview artifact hashes against
 their manifests and confirm isolation headers. The preview manifest also
 matches the changed runtime/header source hashes; served main is unchanged.
- No interactive traversal of the previously crashing menu was automated.
 Texture-class correctness is demonstrated; exact user-path closure remains
 pending. Overlays remain unresolved; neither numerical GPU tests nor increased
 throughput establish Windows visual parity or audible quality.

### Files changed in this increment

Experimental production code: `texture_arena.h`, `draw_pipeline.h`,
`draw_api_impl.h`, `runtime_api.h`, **new** `native_draw_scopes.h`,
`webgl_device.h`, `diagnostics.h`, `gl_diagnostics.h`,
`game_preview.cpp`, `game_preview.html` under `experiments/modern-glide3/`.
No shared VM lock, game physics/timers or main renderer is modified by this
increment. Earlier pending shared changes remain intact.

Technical fixtures: **new** `tmu_reuse_probe.h`, `menu_sequence_probe.h`,
`dispatch_scope_probe.h`; updated `draw_probe.h` and `argb4444_probe.h` negative
cases now reject genuinely invalid unaligned/unsupported uploads rather than
asserting that a valid overlap must fail; updated `loader_harness.cpp` and
`preview.html`. Tools/tests: **new** `scripts/glide3_draw_scope_reference.py`,
updated `scripts/check-modern-glide3-preview.py`, `scripts/measure-glide3-menu.py`,
`tests/glide3_resources.cpp`, `tests/test_modern_glide3.py`,
`tests/glide3_temporary_launcher.cjs`. This report plus active-development,
manual-validation and preview documentation link the current evidence.

Many experimental sources are still **untracked** pending the user's checkpoint
authorization. They exist on disk and are fingerprinted in the staged manifest;
a tracked-only `git diff --stat` does not list them. No generated C++/JS/WASM
was hand-edited, nor proprietary resource committed or changed.

### One manual follow-up

Open the delivered preview without diagnostic parameters, verify its build ID
and Temporary session, Start and skip the intro normally. Repeat only the short
menu interaction that previously ended in `grTexSource`, then Download log.
Report whether it advances or the first error and whether logo superposition
still occurs. No race, settings change, manual phase marker or old-build
reproduction is needed. Do not infer that overlays are fixed from responsiveness.


User follow-up: the **012513Z** log includes a manually started race. Its terminal
10–12/s windows are racing, not the automatic menu above. It shows no new texture
rejection in the observed interval, but does not confirm a completed race or
fixed overlays. See [race submission](modern-glide3-race-submission.md) for the
subsequent ownership/state correction and a separate equivalent menu comparison.
