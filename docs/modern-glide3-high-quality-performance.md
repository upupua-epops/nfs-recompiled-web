# High-quality race timing and ordered vertex submission

Build: **nfs3-glide3-game-preview-20261031T212323Z**.

Subsequent manual evidence confirms smoother presentation but measures a real
0.8284116981 simulation/real ratio at High, 640×480, View Distance Medium.
It does not validate normal High simulation speed. The observer review,
bounded native-stage diagnosis and next isolated preview are documented in
[Clock deficit and redundant bridge work](modern-glide3-clock-deficit.md).

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T212323Z/nfs3hp.html>

This is the isolated Modern Glide3 preview, with temporary MEMFS and no access
to real IndexedDB saves. The functional main route remains
**nfs3-modern-texture-clamp-20261029T025113Z**. No quality setting, resolution,
physics, timer, simulation step, texture format, mip policy or graphical effect
is reduced/changed by this increment. No commit or push.

## Evidence and bounded conclusion

The user reports an estimated50% real-time speed with high graphics quality.
This is an observation requiring measurement, not a confirmed ratio. Previous
clock results near1 apply to those tested configurations/intervals; they do
not establish normal speed at High. No high-quality race was automated.

The demonstrated backend redundancy is one `glBufferData` allocation/upload and
one GL draw for every accepted triangle, even across consecutive identical GPU
states in one already-held VM/graphics lease. Earlier race logs establish a
large volume of such submissions, but do not identify the user's latest High
configuration. This change removes that repeated submission work. It does not
yet claim to fix a measured High simulation-rate deficit.

## Passive clock and effective configuration

The existing monotonic observer remains independent of guest elapsed time:
worker `emscripten_get_now`, native world clock0x7d3684 and current-lap/HUD
consumers at64 ticks/second. Pause/countdown/load/finish/visibility/suspension,
lap changes and resets remain excluded. No scheduling control or sleep is added.

`race-graphics-config` reports the effective native values when the race loop
is first observed and whenever they change. Each `race-clock` summary repeats
them, together with build, actual THRASH1.3.0 identity, backend profile and a
configuration sequence. It reads the pinned applied globals, not launcher
choices or a guessed "High" preset:

| Fields | Native globals / evidence |
| --- | --- |
| Car / rear-view detail |0x6fbc1c /0x6fd1d8; menu lists High,Medium,Low |
| View Distance / Horizon / effects |0x6fbc28 /0x6fbc2c /0x6fbc30; Full,Far,Medium,Close and High,Low,Off lists |
| Fog, car light/chrome, Z, projected textures, view angle, track light, perspective, frame size, mirror/rear camera | The same pinned menu-bound native fields; raw indices retained without inventing names for unknown values |
| Requested logical dimensions |0x6fd1e4 /0x6fd1e8 |
| Actual target dimensions | Verified device/FBO allocation dimensions; no per-update GL query |

Bindings are checked against the exact Modern executable and existing English
text/list tests. Detail index0 means High; index2 means Low. Unknown values are
reported as Unknown. The original winsize binding's old DLL address is **not**
used as an assumed effective Modern mode index. Before a race-loop sample,
graphics is null rather than falsely reporting default-zero indices as High.
The custom fog levels remain unapplied by this experimental backend, as before;
the report explicitly identifies its Original fog policy.
These option globals do not certify that every High effect/material is visually
correct or identify all resident model/texture LODs. No such fidelity claim is
made from the setting names alone.

Configuration changes restart the valid timing window and exclude its boundary
interval. `configurationTotal` measures only the current configuration epoch;
`total` retains lifetime valid intervals and is explicitly labeled as possibly
mixing configurations. The separately sampled HUD clock remains separate.
The added observer work is fixed-size native reads/comparison and rare config
messages, with no locks/proxies per update. Five-second and fresh Download log
publications are retained in bounded atomic storage.

Backend summaries now carry configuration/session/phase tags and
`entireWindowSameActiveConfiguration`. It is true only when one unchanged
active-race tag spans the entire reset-counter window. Intermediate pauses or
configuration changes advance the generation even when the end phase returns
to racing. A tag transition during collection invalidates the following window
too. Counters remain approximate across their sequential atomic exchanges;
this is not an atomic all-thread performance snapshot.

`analyze-glide3-race-log.py` keeps configuration-tagged timing windows and only
classifies eligible backend windows as race measurements. It does not relabel
menu/load counters from a presentation rate. No manual phase markers are used.

## Ordered batching contract

`DrawPipeline` now retains bounded, owned, **already transformed** GPU vertices
only while the same existing serialized graphics lease is held. CPU decoding,
validation, culling, native Z/W conversion and all input primitives remain.
Consecutive compatible triangles are emitted as one ordered `GL_TRIANGLES`
submission. No sorting, merging of topology, instancing, precision change or
geometry omission is performed. Alpha-blended triangles retain their order.

The chunk holds at most1,536 vertices /61,440 bytes. Filling it flushes and
continues; this is a submission/memory bound, not a game geometry limit. Storage
is reused, and queued vertices do not reference guest/stack buffers.

Pending vertices are submitted **before**:

- A different applied GPU state or texture object, including fog table/color,
  alpha/blend/depth, viewport target, clipping and sampler state.
- A line strip, detailed per-primitive check or diagnostic frame capture.
- Texture mutation/replacement/retirement, clear, LFB access, grFinish,
  swap/publication, teardown or context retirement.
- VM unlock/unmark, host-renderer interoperation, thread handoff or lease end.

CPU-only setters do not modify installed GL state. The pending draw keeps its
old state until it is flushed; the next draw then applies the new value-state
snapshot. Upload barriers preserve the old texture until preceding triangles
have been submitted. No queue crosses a graphics owner or context token.
Lost ownership/state fails explicitly. grFinish still waits for GPU completion;
it is not replaced with flush. Error checks remain at the existing checked
boundaries; detailed checks disable batching. Capture disables batching while
armed/recording/pending, preserving original per-primitive trace metadata.

`?batching=off` is a temporary technical A/B control in the same build, not a
saved preference or quality setting. It retains the previous immediate path
and existing context/state reuse. No user A/B drive is requested now.

## What the metrics measure

The existing exclusive GL categories still sum to `glRequests`: wrapped C GL
entries, not proxy count, GPU instructions or pixels. New counters separate
vertex transfers/bytes, batch flushes/triangles/boundaries/capacity/state breaks,
actual source changes versus repeated bindings, and source upload bytes.
`vertexBytes` counts decoded vertex payload; `uploadBytes` counts original
two-byte texels, not all converted GL/upload/driver memory traffic.

`vertexSubmit` times the GL buffer/draw submission pair; `worldUpdate` times the
native0x4c48d0 function by a preview-only adapter scope. The original translated
instructions/CPU writes remain unchanged, verified by source restoration tests.
These timers, Draw/Dispatch/Present/Lease, proxy waits, graphics-gate acquisition,
VM waits/holds, timer lateness, I/O and audio metrics are **elapsed wall times**.
They can nest/overlap, span waits or accumulate across threads. Do not sum them
or label them CPU utilization. A lock acquisition timer includes uncontended
overhead. Legacy proxy counters do not cover every Emscripten queue.

No reliable isolated GPU execution timer is added. Finish/readback elapsed time
includes completion waits and CPU/transfer work; it is not GPU-only duration.
Presentation requests and their interval histogram are not certified unique
compositor/display frames. The clock observer counts successful grBufferSwap
hooks; backend `presents` also includes any LFB front publication. Those counts
must not be assumed identical when front writes occur. No GPU readback/getError/finish is added per primitive
to the normal path. The existing UI ring and one-second log view remain bounded.

## Controlled GPU A/B result, not race performance

Safari26.2, final probe **nfs-glide3-high-quality-regression-20261031T213115Z**.
Actual translated THRASH allocation/upload/binding/quad/line/pageflip calls use a
controlled logical lease in a standalone real WebGL2 context. No game is loaded.
Both policies use the same640x480 target, precision, states, resources and order.

| Per16 identical synthetic frames | Immediate | Batched |
| --- | ---: | ---: |
| Requested triangles / lines |4256 /16 |4256 /16 |
| Actual GL draws / vertex transfers |4272 |96 |
| Instrumented GL entries |12448 |4096 |
| Submitted vertex bytes |513280 |513280 |
| State applications / reuses |96 /4176 |96 /4176 |
| Timed submission-loop wall time, two rounds |19.46 /11.50ms |8.62 /8.02ms |

The call reductions are deterministic for this workload. The short wall times
include warm-up/driver variation and are not a prediction of race FPS, GPU time,
or a High simulation-rate correction. No synchronous readback or finish occurs
inside these timed loops; full-frame comparison is performed afterward.

Two separate contract frames additionally cross batch capacity, fog/clip/state
changes, alpha test/blending/Z, overwritten guest vertices, texture replacement,
LFB read lock/unlock, grFinish and presentation. All **1,228,800 RGBA bytes** of
the immediate and batched front images agree exactly. The four timed-round
final images also agree exactly over the whole target. This demonstrates
preservation for those cases, not Windows parity or every racing material.

## Verification and visual scope

- All95 Python/native tests pass, including the new bounded vertex queue,
  configuration/phase changes, half-speed detection and mixed-window exclusion.
- Node strict launcher checks pass, including the temporary no-batching control,
  no IDBFS access and fresh log download. No persisted data/schema changes.
- Real SDL/guest-thread Node/WASM test passes explicit semaphore-controlled
  parent/child/host ordering, FS/TLS, recursive unlock/unmark and queue retirement
  before handoff. Its queue is a controlled logical test, **not GL execution**.
- Safari passes all nine isolated scenarios: batching A/B, full normal pattern,
  lifecycle, uniform queries, intentional deferred-error failure, texture reuse,
  serialized state, native dispatch scope and menu-sequence contracts. Retained
  RGB565/29ARGB1555/42ARGB4444/19line/15fog/5native-quad samples, LFB/depth and
  opaque-sky assertions pass. These are technical patterns, not a race.
  The final probe's linked shared-core build identity is explicitly checked
  against212323Z as well as its source/artifact/core-archive fingerprints.
- Integrated preview: Start and one normal intro Escape, then automatic
  post-intro observation without menu navigation/options/race. No recorded fatal
  or snapshot error; real SDL context remains alpha:false, visible page, no
  persistent-storage object. The observer reports reason1, zero valid race time
  and null/unobserved graphics, correctly excluding the session from racing.
  The page lost focus and the one automated screenshot was entirely black,
  including launcher content; it is unusable for visual conclusions. No menu
  visual validation or comparable focused performance result is claimed.
- Release C++/link remain O3/g2, pthreads/SIMD and ASSERTIONS1; Debug is separate
  and untouched. Source/compiled dependency/artifact staging checks pass. All
  four main-route artifact hashes remain unchanged.

The checkerboard is excluded from this increment: the prior captured mirror
material review identifies its original texture/FRD surface. Sky alpha=false
remains validated only for the previously tested sky defect. The latest
post-fix stationary frame does not positively establish an active vegetation
halo, bright shadow rectangle or nearby mirror-car transparency defect; it
cannot establish that none ever occurs. Older pre-alpha screenshots and early
CPU witnesses do not identify a currently broken material. No new visual
workaround, shader change, threshold or extra clear is applied here. Menu
superposition likewise remains unclosed rather than attributed to submission.

## Files and one user test

Implementation: `vertex_batch.h`, `draw_pipeline.h`, `diagnostics.h`,
`race_graphics_config.h`, `race_clock.h`, `race_clock_observer.h`,
`race_clock_bridge.h`, `game_preview.cpp/html`, and the reproducible preview
adapter. Tests/tools: `batch_submission_probe.h`, harness/probe launcher/checker,
`glide3_vertex_batch.cpp`, clock/native-binding/log-analysis tests, thread test
and strict launcher test. No generated C++ or reference resource was hand-edited.

Open the preview above. Set the same High graphics configuration used for the
slow observation, retaining its resolution, then start a race manually. After
GO, drive for approximately45–60 real seconds without pausing/changing tabs and
**Download log while still racing**. No markers, console or manual stopwatch.
The log's current-configuration totals and eligible cost windows will establish
whether simulation keeps real time and which measured work/waits dominate.
Please note if a previously reported halo/transparency defect is actually
visible in this build; no additional image/capture is requested by this increment.
