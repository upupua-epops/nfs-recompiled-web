# Targeted mirror-floor frame capture

The requested user capture is now complete and reviewed in the
[mirror material analysis](modern-glide3-mirror-material-review.md). Its
checkerboard matches original Hometown texture0130 and2,127 captured GPU pixels;
no renderer change or further capture build was needed. The preparation and
original request below are retained as historical diagnostic context.

## Current visual evidence and scope

The user's new stationary starting-scene image (HUD0:04.54,0KPH) is accessible
in the conversation. It shows continuous sky and a dark car shadow without the
earlier obvious bright rectangular border. No blanket claim is made that all
vegetation/cable halos or shadow/effect defects are fixed. No nearby car is
visible in the mirror, so its opacity cannot be evaluated from this image.

A conspicuous checker-like pattern is visible on the mirror ground. It is a
concrete region for the next bounded investigation, **not yet a demonstrated
backend defect**. Texture content, per-vertex shading, overlapping geometry and
the native mirror-detail path remain possible. The image alone cannot identify
a missing texture, failed upload, depth conflict or erroneous blend state.

The previous log's17 witnesses stop after the mirror background. They do not
record its ground draws. Asking for another screenshot would not supply that
missing command/state history.

## Read-only investigation

Modern's mirror-detail consumers at0x47b38e,0x41c68c and0x4ba392 select different
native paths. The supplied Modern readme documents original-equivalent Low,
more geometry/distance at Medium and added effects at High. This does not
establish this temporary session's effective detail value or that its visible
ground is correct at any given level. No setting was changed.

The native0x47b850 routine builds a13x13 vertex grid and up to12x12 cells via
0x47b4f0 and submits them through0x4bbf40. Its caller is gated by0x47b380; the
related code contains animated offsets and weather/effect consumers. This is
a candidate sky/effect path, **not an identified source of the mirror-ground
checkerboard**. Grid dimensions or visual resemblance do not justify changing
its geometry, colors or timing.

The existing original Hometown texture archive and FRD are available read-only,
but a GPU source/material has not yet been associated with the mirror ground.
No texture has been declared missing or wrong based on the screenshot. The
deferred main-view visibility/culling investigation is not reopened.

## Diagnostic increment

Build: **nfs3-glide3-game-preview-20261031T182931Z**.

Opt-in automatic capture URL:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T182931Z/nfs3hp.html?capture=mirror>

The query arms exactly one capture; it waits for active racing. It does not
start the game/race, navigate menus, change settings or create a preference.
Without the query, capture is off until **Capture mirror frame** is clicked.
The button can cancel it. The preview retains temporary MEMFS and never reads
or writes the user's IndexedDB saves. The main URL and earlier previews remain
unchanged.

The existing one-frame tracer now has an explicit mirror target. It first
observes actual scissor and recognized shader uniforms for at most three
publications. It accepts a local-color, scissor-enabled top-interior rectangle
matching the mirror-shaped layout (width greater than twice its height, at
least1/8 of frame width, height at least8 pixels, entirely in the top quarter).
Conflicting candidates fail explicitly. These constraints are diagnostic
selection only; they do not modify rendering/culling. No224,2..416,67 constants
or screenshot coordinates are used as the target.

Three points in the lower portion of the observed rectangle are then followed
through the next native publication interval. The trace retains real THRASH
entry/call/primitive IDs, vertices, effective GPU uniforms, sampler state,
color/alpha/depth/blend/scissor state, source-before-blend RGB(A), before/after
pixel values and the final image/copy. The same clipped background must also
be observed in the traced frame, otherwise the result is incomplete. For a
mirror target `candidateStillMatches` means region re-observation, **not** that
pixels are black or a material is defective.

This answers a specific question: which operation first produces the ground
colors, and do the colors originate in its shader output, change through
blend/depth/scissor/masks, get overwritten, or change on publication? It does
not automatically identify an asset or prove Windows fidelity. A textured
shader result may still require that material's actual texels; the next step
will follow the first stage identified by this frame rather than another
global counter.

The GPU history/probes remain bounded:128 retained operations,48 point-probe
sets,256 CPU rejects,4M pixels/image and the existing PNG limits. No CPU pixel
read or query-result wait is added per draw. Region discovery has no readback;
the successful one-frame path normally needs four CPU readbacks total. Queries
are polled later and temporary state/resources are restored. The idle path has
no WebGL wrappers. Discovery adds at most three main-thread notifications while
the explicitly armed diagnostic is locating its region; it is not continuous
per-frame instrumentation. Diagnostic capture is not a timing benchmark.

No shader, combiner, sampler, alpha threshold, texture format/size/mipmap,
depth equation, clear, physics, timer, FPS or presentation-opacity behavior was
changed. This is diagnostic preparation; the mirror's cause remains open.

## Tests and changed files

- `frame_capture.js`: actual-clip selection, bounded discovery, per-frame
  region validation; the old sky target remains available to technical tests.
- `frame_capture_impl.h` and `frame_capture_packet.h`: explicit discovery phase
  separate from recording, so native boundaries cannot restart the pending
  discovery. Vertex packet layout/stride/values remain unchanged.
- `game_preview.html`: mirror control, opt-in URL arm and existing Download log
  evidence path. No new storage or in-game option.
- `frame_capture_probe.html`, `check-glide3-frame-capture.py`: GPU regression for
  a shifted, nonblack clipped region, before/after/source samples, state and
  presentation preservation, missing-region timeout, plus retained sky/alpha
  checks. All markers in this synthetic capture are synthetic, not game draws.
- `check-glide3-game-preview.py`: optional Start-only check that automatic mirror
  capture remains armed outside racing. It never starts a race.
- `analyze-glide3-frame-capture.py`: explicit target/region-match meaning.
- CPU packet/selection tests and strict temporary-launcher tests cover dynamic
  coordinates, discovery not counting as recording, opt-in arm/cancel and no
  persistent storage.

83 Python/native tests and launcher checks pass. Safari synthetic probe
**nfs-glide3-frame-capture-mirror-20261031T183600Z** passes the retained18-event/
24-point sky tests and a complete mirror trace with8 real GL draws,12 point
probe sets and4 readbacks. It discovers rect40,2..120,26 in a160x120 frame with
a160x144 backing, rather than the game's rect. Before/after/source colors and
RGB-exact presentation are verified. An absent region returns no coordinates
after three publications. This is not a real race or native-DLL draw test.

Two earlier synthetic attempts correctly exposed the fixture retaining scissor
on publication and then failing to re-enable it for the next mirror draw. The
fixture now matches the real runtime's disable-on-present/reapply-on-draw
sequence; no speculative production scissor change was made.

Real-THRASH regression **nfs-glide3-mirror-regression-20261031T183900Z** also
passes pattern, contracts, query-contracts, tmu-reuse, serialized-state,
dispatch-scope and menu-sequence. It retains40 normal,29 ARGB1555,42 ARGB4444,
19 line,15 fog and5 native-quad cases, LFB/depth/lifecycle checks and the exact
native clear-to-opaque-canvas sky test. This remains separate from the synthetic
mirror tracer test and does not validate a race scene.

A Start-only ten-second run of the actual new game preview confirms
alpha:false, visible/focused page, no persistent storage, and capturePending:true
with captureCount:0 throughout the observed introduction. No recorded fatal
markers, menu input or race start occurred. Its purpose was to verify arming
waits outside racing, not to evaluate the mirror. Five artifact digests and289
source fingerprints match the staging manifest; HTTP isolation/length/HTML
checks pass on port8001. Packed game data are byte-identical to165638Z, and the
four main-route artifact digests remain unchanged.

## Original user check (completed)

Open the opt-in URL, start the same Hometown race manually and stay stationary
after GO. Wait for **Capture ready** (or its explicit partial/not-found result),
then **Download log**. Send that file and say whether the mirror checker pattern
is visible. No extra screenshot, marker, manual coordinates, console, driving
interval or completed race is requested. The embedded image is the frame being
analyzed. If capture is partial, send it as-is.

All pending work is preserved. No commit, push, dependency installation or
promotion of this driver to the main route.
