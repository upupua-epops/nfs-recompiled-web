# One-frame sky-band capture

## Finding and scope

The black horizontal band is **not yet explained or corrected**. The previous
[manual race log review](modern-glide3-race-log-review.md) ruled out the guest W
sentinel rejection and reproduced nonblack GPU colors for three recorded
sky/background samples. Those samples did not cover the visible band or retain
the complete subsequent drawing sequence. They cannot rule out missing coverage,
another draw overwriting the sky, a state transition, or a presentation defect.
The average simulation-clock result is closed for that manual session; this
increment makes no pacing, physics, timer, synchronization or quality change.

The vegetation/cable borders, shadow rectangles/halos and mirror-car opacity
remain separate open defects. No common cause is asserted.

## Isolated build and user procedure

Current build: **nfs3-glide3-game-preview-20261031T165638Z**.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T165638Z/nfs3hp.html>

The second manual capture identified the presentation-alpha mismatch. See
[Opaque window presentation](modern-glide3-opaque-presentation.md) for the exact
trace, native call, Safari compositor A/B and scoped fix. Race visual confirmation
is still pending; the initial unresolved findings below are historical.

The first manual capture exposed a detector/PNG-export defect, now corrected:
[manual capture review](modern-glide3-sky-capture-log-review.md). It contains the
actual findings and current tests. The historical checks below refer to the
initial162939Z implementation. No cause of the game band is claimed resolved.

This preview uses temporary MEMFS, not the user's IndexedDB saves. The functional
main URL and its artifacts remain unchanged. No race has been started by the
automated checks for this increment.

1. Start a race manually. When the black band is visible, click **Capture sky
   frame** once. Remaining stationary is sufficient if the band remains visible.
2. Wait for the capture status to finish, then click **Download log**. Send that
   file and say whether the band was still visible during capture. A partial,
   failed or no-candidate result should also be sent as-is.

No console, coordinates, phase markers, stopwatch or complete race is required.
The first publication after activation locates a candidate; the following
publication interval is traced. This is not an instantaneous screenshot of the
button-click frame. The control can cancel an outstanding request and only the
last completed capture is retained.

## What the trace measures

Capture is off by default. While idle, no WebGL methods are wrapped. The native
submission path only tests the atomic capture phase. An armed request starts on
the existing real context at a native publication boundary during active racing;
it does not create another game context or alter ownership between threads.

The seed readback locates long, bounded black horizontal components across the
whole virtual source image. Three interior pixel centers are selected from that
image, not from assumed sky coordinates. A default-drawing-buffer fallback also
records candidates that appear only during publication. A candidate outside the
copied virtual rectangle is reported without inventing upstream coordinates.
Nearly all-black images and images without a suitable component return an
explicit no-candidate result. A dark object can be selected: embedded images
allow that ambiguity to be checked before drawing conclusions.

Version2 also considers a bounded zero-alpha component when RGB detection fails,
records the selection criterion and actual context attributes, and exports
opaque diagnostic RGB PNGs with raw alpha samples/statistics kept separately.
This avoids losing hidden RGB through Canvas2D. No-candidate results are not
marked as complete frame traces. Source/default RGB and alpha are compared
separately; an alpha-selected region is not asserted to be raw RGB black.

During the next frame, real WebGL calls are shadowed on the context's browser
thread. The evidence records effective framebuffer, viewport, scissor, program,
VAO/layout, masks, depth, blending, culling, uniforms and texture parameters.
Native THRASH entry/call/primitive identifiers accompany the existing vertex
upload as an unused 32-byte tail; vertex values, stride, draw counts and order
are unchanged. Both emitted triangles of a native quad share one call record.
CPU-rejected primitives are retained separately, including their rejection state.
An unknown draw path/layout is an explicit incomplete trace, never inferred
absence of geometry.

For each potentially covering operation, one-pixel GPU copies retain the color
before and after the actual operation. For supported draw states, bounded
occlusion queries distinguish raster coverage, production-shader fragment/alpha
acceptance, and acceptance with the original depth test. These probes precede
the real draw, so LESS tests inspect the original depth rather than newly
written depth. They write neither real color nor depth. Scissor is isolated and
recorded separately. A private source-color target records the production
combiner/fog result with alpha testing bypassed for diagnosis only; this RGBA8
sample is quantized and is not an independent proof of the alpha predicate.

Queries are queued without per-draw result waits. History is copied entirely on
GPU, then read once after query completion. Four CPU pixel readbacks normally
occur per opt-in capture: seed, final source, final default buffer and compact
history. The default-buffer seed fallback adds one. Query availability is polled
at existing publication/diagnostic boundaries, with a bounded timeout; pending
queries are not classified as rejection. This opt-in diagnostic has transient
cost and must not be used as a performance benchmark.

Final source and default-buffer RGB are compared around the actual presentation
copy, before SDL swap/commit. Virtual top-left pixel centers, WebGL bottom-left
coordinates, actual viewport, drawing-buffer dimensions and CSS/DPR metadata
remain distinct. Different backing dimensions are mapped explicitly. This does
not measure the browser compositor after swap. The report also checks whether
the chosen candidate remained black in the traced frame; a moved/disappeared
candidate cannot establish the cause of the original band.

No extra clear, background replacement, persistent shader change, alpha override
or blending workaround is applied to normal rendering. Diagnostic resources and
method wrappers are removed after completion/cancellation; original API errors
are preserved. If capture fails, normal draws still execute and the error is
reported.

## Bounds and interpretation

Limits are 128 relevant operations, 48 pixel-probe sets, 256 CPU-rejected
primitives, 4 million pixels per image, 2 MiB encoded PNG text per image and
4 MiB encoded image text in total. Repeated unsupported-state messages are
deduplicated and limited to 16 entries of at most 2,048 characters each; a
10,000-message CPU regression verifies that bound. Only one capture is retained. Exceeding a
trace budget, unsupported state/layout, query disagreement or timeout marks the
result incomplete. Event count alone never proves that a polygon is missing.

PNG evidence and detailed history are appended only to Download log as
`[frame-capture-evidence]` JSON. The live log receives one compact completion
summary rather than surfaces or per-triangle text. Offline analysis:

```sh
python3 -B scripts/analyze-glide3-frame-capture.py /path/to/browser-log.txt \
  --output local/glide3-feasibility/sky-capture-analysis.json \
  --images local/glide3-feasibility/sky-capture-images
```

Interpret the timeline before deciding between no coverage, alpha/depth/scissor
rejection, masks/blending, black source color, overwrite and presentation change.
A complete pixel trace can exclude specific stages for those pixels; it does
not establish Windows visual parity or identify an original missing resource.

## Implementation and technical verification

- Capture implementation: `experiments/modern-glide3/frame_capture.js`,
  `frame_capture_packet.h`, `frame_capture_impl.h`.
- Scoped integration: `draw_pipeline.h`, `native_draw_scopes.h`,
  `draw_api_impl.h`, `webgl_device.h`, `game_preview.cpp`, `game_preview.html`.
  The race observer/bridge only expose a passive active-race getter.
- Configuration and provenance: `cmake/Web.cmake`, experiment `CMakeLists.txt`,
  `scripts/stage-glide3-game-preview.py`. Staging checks compiled dependencies
  and fingerprints the inlined capture source; generated output is not edited.
- CPU/launcher/analysis tests: `tests/glide3_frame_capture.cpp`,
  `glide3_frame_capture.cjs`, `test_glide3_frame_capture.py`, and the existing
  temporary-launcher regression. The full Python/native suite passes 82 tests;
  isolated Node loader/lifecycle/catalog and launcher checks pass.
- Synthetic Safari GPU capture probe:
  **nfs-glide3-frame-capture-bounded-20261031T163000Z**, staged separately
  under `glide3-context-preview/`. It passes 18 retained events, 24 point probes
  and four CPU readbacks. It distinguishes known coverage, overwrite, alpha
  discard, depth rejection, scissor, masks and blending, and checks RGB-exact
  publication, mismatched backing dimensions, pack-state restoration,
  cancellation, existing-query rejection and no-candidate/default-only cases.
  Its manually supplied native markers are synthetic, not evidence from NFS.
- Separate real-DLL GPU regression:
  **nfs-glide3-frame-capture-regression-20261031T160332Z** verifies five real
  THRASH_drawquad calls, ten padded uploads and unchanged vertex/pixel oracles.
  The retained suites include 40 normal, 29 ARGB1555, 42 ARGB4444, 19 line and
  15 fog checks, LFB, depth, opening/reopening, texture reuse, query-cache and
  dispatch/context checks. This validates packet transport through THRASH;
  it is distinct from a captured race frame.

The new preview compiles and links. The decisive missing evidence is the user's
one-frame race capture. No visual correction or full-frame game fidelity is
claimed by these technical probes. All pending work is retained without commit
or push.

One Start-only Safari run of candidate162150Z observed 35 seconds of actual movie decoding/LFB
publication at 640x480 without a recorded abort, assertion, missing-contract or
browser-error marker. The page remained visible but the final focus flag was
false. No screenshot or visual menu claim is made; no game input, menu navigation
or race was performed. This verifies limited startup activity, not capture of
the defect. Final162939Z only adds the tested bound on repeated diagnostic
messages and a new build identity. A separate Start-only check of final162939Z
observed five seconds of launch activity with visible/focused page, temporary
storage and no recorded fatal markers; it also performed no game input or race.
The capture controller and export path are separately covered by
launcher tests. Synthetic evidence also passes the offline analyzer and PNG
extraction end to end.

All five preview artifact hashes and 289 source fingerprints match its staging
manifest, including the inlined capture JS. HTTP checks on port8001 verify its
manifest, artifact lengths, isolation headers and HTML digest. The functional
main build remains `nfs3-modern-texture-clamp-20261029T025113Z`; all four artifact
hashes still match its existing manifest. These checks establish artifact
coherence, not visual validation.
