# Active texture selection: isolated A/B and preview

## Decision and runtime change

The controlled Safari probe demonstrates a small elapsed submission benefit
from suppressing repeated glActiveTexture(GL_TEXTURE0), with exact GPU image
equality in the fixtures. Integrate only this command suppression in the new
isolated preview. No draw merging or batch-key/capacity/material/order change.

In draw_pipeline.h, selection occurs when delta.texture is true and either
delta.full is true or the explicit A/B control disables textureUnitReuse.
Full establishment still selects TMU0. Non-full delta state is usable only in
an uninterrupted verified native drawing scope or serialized graphics lease.
The existing ownership, FS/thread checks, memory validation and error boundaries
are unchanged. There is no new cross-context cache or GL query per primitive.

All operational experimental glActiveTexture callsites select GL_TEXTURE0.
Uploads and cleanup retain their explicit selection. Every foreign host renderer
must use the existing graphics gate/interop hook, which retires the guest epoch;
VM release also retires it before unlocking. Begin/end lease, clear and teardown
invalidate applied state. Context recreation requires full establishment. The
pinned native scope exports cannot invoke callbacks, yield or run foreign GL.
Thus another GL user cannot inherit this guarantee across ownership boundaries.

A source regression guards the operational unit-selection callsites and the
existing VM/host-interop retirement connections. Any future additional TMU or
GL path must revisit that proof. This is not a general assumption about arbitrary
outside code accessing a context without the required ownership protocol.

diagnostics.h adds only the internal textureUnitReuse A/B control and its
snapshot label. It defaults to true in the new preview. The Dispatch selector,
sample weight, Scope implementation and counter/timing schema are byte-identical
to the pre-change source. Detailed diagnostics remain available. No game clocks,
physics, pacing, quality, resource formats, resolution or shaders change.

## Probe and workload

Probe: **nfs-glide3-active-texture-20261101T210540Z**

<http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-active-texture-20261101T210540Z/index.html?mode=active-texture&checks=frame>

The `active-texture-contract` scenario uses a separate fresh initialization:

<http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-active-texture-20261101T210540Z/index.html?mode=active-texture-contract&checks=frame>

Both controls use the same executable, real translated THRASH DLL and operational
handlers. A restores the original active-unit command stream; B omits only
redundant selection inside the proven scope. Both pay the same control check.
Dispatch sampling, cost observer policy, geometry, states and textures stay equal.

The timing fixture reuses the established triangle-cost path: 4,096 fixed
main/mirror terrain triangles via real THRASH quads, 512 short material runs,
plus 500 or 3,000 real THRASH_drawtri calls. It opens a real 1280x720 target,
uses RGB565, fixed varying Q/UV/color, filtering/addressing, alpha test/blending,
depth and a known Original fog table. No game or saved configuration is loaded.

Each of two independent Safari executions runs eight A/B pairs per load, reversing
order between pairs. Each variant warms up before 96 timed frames. There are
16 pairs per load/64 measured rounds in total. The separate cost observer is
disabled equally; Dispatch sampling stays at the operational 1/1024 policy.
Readback, hashing, comparisons and report formatting are outside timed loops.
Each measured round compares its final complete GPU RGBA image to the matching
load oracle, 3,686,400 bytes. It does not read back every timed frame.

The contract scenario additionally covers alternating RGB565/ARGB4444 textures,
transparent texels and blending, alpha test, depth writes/comparisons, occlusion,
fog, clip and front/back transitions, an actual line, uploads replacing GPU
objects, LFB lock/unlock and grFinish. Its two richer frames and four repeated
rounds compare complete 640x480 RGBA images (1,228,800 bytes). Depth behavior is
checked through occluding geometry and the retained independent pixel oracles;
this is not a raw depth-buffer byte dump.

After retiring the serialized lease, the contract fixture deliberately selects
TMU1 and unbinds its texture. The next THRASH draw, without an intervening upload,
must establish TMU0 again. It repeats this for a standalone native scope. Both
variants pass GL_ACTIVE_TEXTURE checks and the image comparison. The unit1 writes
exist only in the opt-in probe, never in the operational runtime.

The initial probe development exposed two harness setup mistakes, not an image
comparison failure: the new mode initially lacked the real capability-probe
classification, and a combined scenario tried to reuse THRASH after its genuine
shutdown. The final scenarios have independent real discovery/init/context
lifetimes. No synthetic capabilities, forced lifecycle state or ignored failure
was used to continue. Intermediate failure logs are retained locally.

## Measured results

Mean complete submission-loop elapsed per synthetic frame, pooling the two
executions with equal counts (16 observations per variant/load):

| Extra THRASH triangles | A: original commands, ms | B: reuse, ms | Paired mean saving | GL entries/frame, A -> B | Draws/frame, both |
| --- | ---: | ---: | ---: | ---: | ---: |
| 500 | 4.056211 | 4.045417 | 10.79 us / 0.266% | 2,108 -> 1,596 | 513 |
| 3,000 | 5.799505 | 5.783867 | 15.64 us / 0.270% | 2,118 -> 1,606 | 518 |

Exactly 512 instrumented GL entries/frame disappear in each load (24.29% and
24.17%, respectively), with an equal reduction in GLBind. All other exact work
counters match pairwise, including vertex bytes, draws, batches, state breaks,
uploads, sampler writes, resource-related operations, swaps, presentations,
queries, syncs and context/ownership counts. Every diagnostic timer's completion
count, including Dispatch, also matches. Random selected sample counts/durations
need not match and are not used as complete elapsed totals.

The 500 case transfers 551,520 vertex bytes/frame and the 3,000 case 851,520,
unchanged by the optimization. It saves **zero draws**. All 64 measured full-image
comparisons pass. Contract-scenario comparisons and foreign-unit recovery pass.

Per-execution paired mean savings are 13.41/8.18 us at 500 and 16.56/14.71 us
at 3,000. Twelve of sixteen pairs improve at each load; some pairs regress
slightly. A descriptive paired bootstrap (10,000 resamples, fixed seed 673)
places the mean savings at about 3.8..17.5 us and 6.7..25.2 us, respectively.
These ranges describe this fixture/sample, not a universal performance guarantee.
The small repeatable mean benefit, rather than the large API-count percentage,
is the basis for the limited integration.

The earlier race estimate was approximately 572 saved entries/presentation,
20.8% of its GL entries. It is not replaced by the synthetic 512/24% as a race
measurement. No race with the new build has yet measured the actual saving.

The probe owns its WebGL context on browser-main, with no worker GL proxy.
Therefore these times measure elapsed CPU-side submission, including any driver
backpressure, not exclusive CPU time or GPU execution. They do not demonstrate
worker/proxy queue savings, race FPS, compositor cadence or simulation recovery.
No overlapping timers are added. The 0.27% synthetic reduction must not be
advertised as a 20% speedup or a demonstrated race improvement.

## Regression and integration checks

- Python translation/runtime suite: 43 tests, one existing skip.
- Race-log analyzer: four tests pass.
- Node launcher and log-download checks pass, including temporary storage,
  active-guest summary failure fallback and a Unicode log over 6 MB.
- Node/WASM real SDL/guest-thread regression passes: FS+4/TLS, recursive VM
  release/unmark, ordered queue retirement, foreign graphics gate and child
  thread ordering. This test exercises real threads without GL or a game race.
- Safari scenarios pass: active-texture-contract, active-texture (twice),
  contracts, pattern, video-modes, sampler-state, state-delta, serialized-state
  and range-validation. The deliberately injected query-fault scenario still
  reaches its required explicit error/fatal boundary.
- Pattern regressions retain RGB565, ARGB1555 (29 samples), ARGB4444 (42), fog,
  lines, depth/alpha, LFB and opaque-canvas presentation. They are contract/pixel
  oracles, not Windows scene-parity or outstanding race-defect acceptance.
- The O3/g2/pthread/SIMD integrated Modern preview compiles and links. Game and
  driver generations remain v18/v7, and the derived resource layer is reused.

Preview: **nfs3-glide3-game-preview-20261101T210744Z**

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261101T210744Z/nfs3hp.html>

It uses temporary MEMFS only, no IndexedDB mount/restore/write/migration.
alpha=false, existing modes including real 1280x720, fullscreen proportions,
batching, resource/synchronization guarantees and the automatic clock observer
remain. The new textureUnitReuse=true snapshot identifies the command policy.

Safari startup was observed for 25 seconds with Start only, no menu navigation,
intro skip or race. Page/server/WASM identity and temporary storage are coherent;
real guest threads and LFB/presentation run, with the new policy and unchanged
schema-2 sampling visible. No fatal/assertion/missing-contract/browser error is
recorded. This observes intro startup, not a validated menu or race.

All 304 source fingerprints match the new manifest. The twelve protected
main/195351Z artifacts/manifests remain byte-identical. No principal-route
replacement or real-save access occurred.

## Files and reproducibility

Operational change: experiments/modern-glide3/draw_pipeline.h and diagnostics.h.
Probe/check changes: batch_submission_probe.h, triangle_cost_probe.h,
loader_harness.cpp, preview.html, scripts/check-modern-glide3-preview.py and
tests/test_modern_glide3.py. This report and the prior batching review document
the result. No generated C++/JS/WASM was hand-edited; no commit or push.

The recorded immutable probe can be checked again with the approved Python:

```sh
local/modern-tools-py313/bin/python -B scripts/check-modern-glide3-preview.py \
  --id nfs-glide3-active-texture-20261101T210540Z \
  --scenarios active-texture-contract active-texture --checks frame
```

The existing configured build is modern-glide3-triangle-cost-wasm-v1, using the
approved SDK/local cache, driver generation-v7 and the selected core archive;
the staged manifest records its exact inputs. Rebuilding changed sources requires
configuring/staging a new unique ID before testing with stage-modern-glide3-probe.py;
never overwrite a recorded probe or the principal page.
Raw runs, arithmetic, artifact seals and build/test logs are retained under
ignored local/glide3-feasibility/active-texture-ab/ and context/.

## One manual race check

Open the new isolated preview. Use the same car/track/camera with 1280x720,
High detail, View Distance Full and Fog Original. After GO, drive about 45-60
real seconds without pausing or hiding the tab; Download log while still racing.
No markers, console or manual stopwatch are needed. Return that log and report
any new visual anomaly. The observer will compare valid simulation/HUD time,
backend work and scheduler debt; performance in this race remains pending.
Outstanding halos/transparencies/shadows/cables and other previously deferred
issues are not declared fixed by this command-only optimization.
