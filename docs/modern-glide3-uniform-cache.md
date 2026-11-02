# Glide3 program reflection and draw-error checkpoints

Status: 2026-10-30 local time / 2026-10-31 UTC. Experimental preview only.

## Delivered builds and scope

- Game: `nfs3-glide3-game-preview-20261031T001435Z` at
  <http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T001435Z/nfs3hp.html>.
- GPU probe: `nfs-glide3-query-cache-20261031T001433Z` under
  `/glide3-context-preview/` on the same port 8001.
- The functional main route remains `nfs3-modern-texture-clamp-20261029T025113Z`.
  Its four artifact hashes and the preview's five artifact hashes were checked
  by HTTP against their respective manifests. No main file was replaced.
- Release optimization, shader arithmetic/precision, initial 640x480 backing,
  resources, guest executable, translated DLL, all draw/state values and buffer
  selection are unchanged. The preview remains cold temporary MEMFS: no user
  IndexedDB data is read, restored, migrated or written.

## Cause and minimal change

`DrawPipeline::submit` queried eight uniform locations for every nondegenerate
triangle or expanded line: viewport, combine, alpha function/reference, fog
enable/table/color and sampler. The installed Emscripten SDK's
`system/lib/gl/webgl1.c` declares `glGetUniformLocation` as a synchronous proxied
call. A location is invariant for a successful program link, unlike its value.

`ProgramUniforms` now resolves those eight required locations after compilation
and linking. Location 0 is valid; a negative required location rejects the entire
candidate. Shader status, link status, GL errors and VAO/VBO creation are checked
before committing a usable program. Partial GL objects are deleted on failure.
No fallback locations, ignored missing uniforms or fake successful links exist.

The cache belongs to one program and context token. Every link invalidates old
locations first; retirement clears them. A context/token mismatch rejects use
instead of issuing uniforms with stale locations, and old GL names are not
deleted in a different context. Normal close/reopen destroys the pipeline and
resolves fresh locations, even if host GL names could be recycled.
Context loss still makes the provider unavailable and requires reload; cache
invalidation does not implement automatic WebGL context recovery. There is no
independent external relink path: setup owns the only pipeline link operation.

Only locations are cached. Viewport dimensions, combiners, alpha reference,
fog table/color/enable and texture sampler are still submitted from each draw's
state snapshot. No batching, value-state caching, draw omission, filtering,
precision reduction, texture change or thread-ownership redesign was added.

## Error validation and synchronization

Default mode no longer queries `glGetError` after every primitive. Submitted
draws set a pending-validation flag, retaining the last primitive serial,
revision and texture source as bounded error context. Validation occurs before
buffer swap/publication, clear, texture upload, LFB lock, explicit finish, valid
context close, open and shutdown. Pipeline retirement also checks pending work.
Thus an upload cannot consume a pending draw error and silently turn it into
an ignorable upload failure. Invalid close handles retain their prior behavior.

A failed boundary reports the actual GL error and the preceding draw window,
then preserves fatal termination through the existing worker-compatible failure
path and translated stack. The last primitive is a breadcrumb, not a claim that
it is necessarily the exact offending draw. Normal draw logs say
`deferred-to-boundary`, not an invented `error=0` for unchecked work.

`?drawChecks=primitive` restores per-primitive validation **without** per-draw
logs. Explicit `?diagnostics=verbose` also validates each primitive. The default
has neither parameter. Snapshots expose the effective `primitiveChecks` policy.
Existing creation, upload, clear, FBO and presentation checks remain. The steady
menu has three checks per published frame: color clear, pending-draw validation
before swap and publication validation.

This is GL command/error validation, not GPU completion. `grFinish` still calls
`glFinish`; LFB still finishes/readbacks before returning guest-readable data.
Neither was changed to flush or removed. The SDK copies small `glBufferData`
and `glUniform1fv` payloads for async proxy calls and falls back to synchronous
execution if allocation fails; stack array lifetime does not rely on the old
per-triangle error query. GL command ordering, SDL leases and resource updates
retain their previous semantics.

## Controlled foreground menu comparison

`scripts/measure-glide3-menu.py` activates Safari, clicks Start, waits for actual
MAD movie reads and an unlock report with at least 30 presented movie frames,
then sends exactly one normal WebDriver Escape down/up pair. No menu input,
options or race are used. It waits for two consecutive five-second windows
with drawing/presentation, zero uploads, zero LFB readbacks and no front writes,
then measures six more windows. Hidden documents invalidate a run.

All three included runs used Safari 26.2, a visible/focused document, the same
temporary default configuration, 640x480 backing, aggregate diagnostics and the
same automatic Game Setup showcase. The data package is unchanged. All had 30
seconds of stable measurement. The showcase animation is not a deterministic
replay; requested triangle counts averaged 856–894 per frame. These are menu
publication rates, not compositor, race, physics or audio validation.

| Measurement | A: previous build | B: cached, primitive checks | C: cached, boundary checks |
| --- | ---: | ---: | ---: |
| Published frames / 30 seconds | 87 | 246 | 369 |
| Presentations/s | 2.90 | 8.20 | 12.30 |
| Uniform location queries in measured windows | 567,302 | 0 | 0 |
| Error queries/frame | 817.08 | 819.37 | 3.00 |
| Legacy proxy calls/frame | 41,831.97 | 35,171.81 | 34,760.97 |
| Legacy synchronous waits/frame | 9,419.99 | 2,829.25 | 2,035.32 |
| Proxy wait wall ms/frame | 296.02 | 100.85 | 64.36 |
| Draw submission wall ms/frame | 267.72 | 47.97 | 5.79 |
| Context acquire/release wall ms/frame | 71.55 | 68.71 | 70.47 |

A uses immutable `nfs3-glide3-game-preview-20261030T235819Z`; B/C use the delivered
build. A predates the `drawChecks` switch, so its URL parameter is ignored and
its source/counters establish the original per-primitive behavior. B isolates
the location-cache change while retaining that error policy. C then measures
the boundary policy separately. Eight lookups still occur for every new link,
before the stable sample; zero in the table does not mean reflection was skipped.

The observed throughput improvement is about 2.83x for B and 4.24x for C against
A in these short runs. Proxy counts are normalized per published frame: more
frames can increase calls/second even while per-frame cost falls. Draw, lease
and proxy times overlap and must not be added together. In particular, removing
the draw error query shifts queued-command wait into context release; the 5.79 ms
draw figure does not mean the remaining frame only costs 5.79 ms. Context leases
remain an important measured cost, outside this increment's implementation scope.

Raw bounded evidence is ignored under
`local/glide3-feasibility/menu-query-comparison/`: `before-stable`,
`cached-primitive`, `cached-frame` JSON/log files and `comparison.json`.
An early intro-key attempt and a hidden visual run failed the observation
criteria; neither contributed to this table. A separate three-window visible
repeat published 12.4/s and took one screenshot **after** measuring.

## Tests and remaining menu defect

- 72 Python tests pass. The new native cache test covers location0, a second
  link of the same program, changed context identity, invalidation, invalid IDs
  and rejection of a partially resolved uniform list.
- Real THRASH GPU tests verify eight fresh lookups per context and none for 128
  repeated triangles plus a line. Close/reinit/reopen resolves another eight.
  Both primitive and boundary error policies preserve the expected red pixel.
- A valid, deliberately incomplete GPU shader program is rejected by the cache;
  no partially populated locations survive. This is a direct cache/GL negative
  test, separate from the actual-DLL drawing tests.
- A deliberate GL_INVALID_ENUM after valid THRASH drawing causes an explicit
  `grBufferSwap` checkpoint failure, translated trace and abort before pageflip.
  It is an expected technical negative test, not a real-game missing contract.
- Normal RGB565 40, ARGB1555 29, ARGB4444 42, fog 15, line 19 and fixture 29 GPU
  samples, plus LFB/depth/context/lifecycle checks, pass with boundary checks.
  Normal pattern/line/cache regressions also pass with primitive checks.
- Eight isolated Node/WASM loader/ABI cases, launcher/storage/diagnostic-flag
  doubles, COM input initialization, real thread/TLS retirement, Modern API,
  memory-protection and configuration probes pass. No game race was automated.

The new screenshot still shows multiple CHEVROLET/ITALDESIGN logo silhouettes
and menu overlays. They are **not fixed**. The measured menu requests one
back-buffer clear and swap per published frame, has no LFB activity, and keeps
depth/blending enabled. This excludes ongoing movie-LFB writes or a blanket
absence of clear requests for those windows; it does not prove full clear
coverage or correct geometry/texture/alpha state. No speculative clear, depth,
blend, geometry or texture fix was applied. The capture is not a Windows parity
comparison, nor an audible test.

## Files and manual follow-up

Production changes are experimental-only: `program_uniforms.h` (new),
`draw_pipeline.h`, `draw_api.h`, `draw_api_impl.h`, `runtime_api.h`, `diagnostics.h`,
`gl_diagnostics.h`, `game_preview.{cpp,html}`. Fixtures/tools/tests:
`query_cache_probe.h` (new), `loader_harness.cpp`, `preview.html`,
`scripts/measure-glide3-menu.py` (new), `scripts/check-modern-glide3-preview.py`,
`tests/glide3_program_uniforms.cpp` (new), `tests/test_modern_glide3.py`,
`tests/glide3_temporary_launcher.cjs`. No generated C++/JS/WASM was hand-edited.
All earlier pending work is preserved; no commits or push were made.

Open the delivered preview without diagnostic parameters, Start, skip the intro
normally and observe the menu for 20–30 seconds. Manually repeat the action that
previously reached grDrawLine, then download the log. Report responsiveness and
the first error, if any. Overlays remain a separate known defect. No complete
race, settings change or diagnostic marker is needed for this check.

Subsequent increment: [TMU reuse, menu publication and dispatch cost](modern-glide3-tmu-dispatch-and-menu.md). It keeps texture failure, overlays and submission performance separate.
