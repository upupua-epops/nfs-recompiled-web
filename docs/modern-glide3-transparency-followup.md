# Transparency follow-up after opaque sky validation

## Validated scope and timing

The user confirms the black sky band is gone in
**nfs3-glide3-game-preview-20261031T165638Z**, with alpha:false reported by the
log. This validates that sky defect in the tested scene only. It does not
establish that the remaining transparency/material problems share its cause.

Independent arithmetic from the user-supplied summary:

| Quantity | Value |
| --- | ---: |
| Valid real time | 19.83868018 seconds |
| World-clock and current-lap advance | 19.8125 seconds |
| Simulation/real | 0.9986803466882643 |
| Difference | -0.02618018 seconds (-0.1319653312%) |
| Recorded endpoint tolerance | ±0.003113615371 (±0.3113615371%) |
| Comparison interval around1 | [0.996886384629,1.003113615371] |

The ratio is inside the recorded tolerance. This sample provides no evidence of
an accelerated simulation clock, not a validation of all physics/animations or
uniform pacing. No timing/FPS correction was made or is justified.

The now-readable log independently confirms a fresh final publication and those
world-clock values. The **sampled displayed HUD** has a separate interval:
19.81755981 real seconds,19.796875 game seconds, ratio0.9989562381 with
tolerance0.003700257691. It is also inside its bound. The current-lap field in
the world observer is not the separately sampled displayed-HUD total. World
updates are1268, presentation requests1269; neither is assumed to count unique
visible frames. No recorded abort, assertion, missing-contract or browser-error
marker appears in this file. These facts do not certify audible/visual quality.

## Automatic-menu observation

The existing165638Z preview was opened in Safari26.2, Start was clicked and one
Escape was sent only after the script proved active MAD introduction playback
and before any menu resource was opened. There was no further game input, menu
navigation, options change or race. The page was visible/focused, at640x480,
with no persistent-storage object.

One final screenshot of Game Setup does not show the previously reported logo
trail/superposition. This is an observation of one idle menu screen/sequence,
not proof that overlays never occur elsewhere or that the user's race symptoms
are fixed. The existing script collected its normal aggregate windows; these
are not interpreted as race performance or used to justify FPS changes.
Evidence remains ignored under
`local/glide3-feasibility/menu-query-comparison/post-opacity-visual-audit.*`.

## Checked contracts, not a new graphics fix

Read-only verification used the pinned Modern DLL and the existing primary
Glide source/header reference. The accepted combiner calls are:

- `(LOCAL, ZERO, ITERATED, CONSTANT, false)` selects iterated RGB/alpha;
- `(SCALE_OTHER, LOCAL, ITERATED, TEXTURE, false)` multiplies iterated RGB/alpha
  by the corresponding texture component;
- `(SRC_ALPHA, ONE_MINUS_SRC_ALPHA, ONE, ZERO)` blends straight RGB and replaces
  destination alpha with source alpha;
- GREATER/reference0 discards zero alpha; filtering can produce nonzero partial
  alpha. Alpha test and blending remain distinct operations.

The represented cases in `draw_contract.h`/`draw_pipeline.h` match those
specific formulas. Native calls around original0x60002eb9/0x60002ecc set the
textured color/alpha combiners, and0x60002fc3 sets the standard alpha blend.
This is not a proof that every scene selects those cases, or that precision and
the full draw sequence match the Windows reference.

The vertex shader's color/Q followed by gl_FragCoord.w recovers screen-affine
iterated color; its ST handling remains separate and perspective-correct.
The existing state cache compares combiners, filter/addressing, depth, clip,
blend, alpha test and fog values. Upload, clear, native-scope/lease boundaries
invalidate/reapply the state as documented. Static review did not demonstrate
a new cache or blending defect; this is not an exclusion of sequence-specific
errors in a frame not captured.

ARGB1555/4444 conversion preserves transparent RGB rather than premultiplying
or zeroing it. Bilinear sampling of straight color and alpha can itself produce
edge color, including a bright fringe when transparent texels contain bright
RGB. The existing GPU probes explicitly demonstrate that behavior. It is not
evidence that these particular game assets contain the responsible texels or
that the Windows reference differs. Do not add a threshold, premultiply uploads
or erase transparent RGB without a demonstrated contract mismatch.

## Latest log: access resolved and witness scope

The current user log is visible as
`/Users/gago/Downloads/nfs3-glide3-game-preview-20261031T165638Z-browser-log.txt`
(163,712 bytes) became readable after the user supplied it again. Its SHA-256 is
`3307096a51ef3e4a3e553eed8b7e3324861e7890ff503d15f9475e5f8dcb8b19`.
An intact analysis copy is now under ignored
`local/glide3-feasibility/manual-165638-browser-log.txt`. The previous access
blocker is resolved; no additional copy, file or timing run is requested.

The previous122846Z analysis contains17 early-race witnesses. It identifies
ARGB1555 horizon/cutout-style states and some world alpha states, but no texture
pixel neighborhoods, identified shadow primitive or mirror-car draw. The one
mirror sample is a sky/background primitive. These remain historical facts,
not substitutes for the latest165638Z manual session.

The latest log also contains17 witnesses, all at world tick513 and presentation
request4343. Their vertices and previously parsed state fields match the
122846Z sample after excluding the presentation counter. They do not provide a
later frame showing the user's remaining defects:

| Records | Reached CPU-command state | Scope |
| --- | --- | --- |
| 1–2 | Combine0/0, vertex alpha1, fog0, depth ALWAYS/no write | Untextured background; bound texture alpha does not determine output |
| 3–8 | ARGB1555, combine1/1, GREATER0, SRC_ALPHA/ONE_MINUS_SRC_ALPHA, fog2, depth ALWAYS/no write | Horizon/cutout-style geometry, not positively identified nearby vegetation/cables |
| 9–14 | ARGB4444, same alpha/blend, LEQUAL/Z write, fog2 | World surfaces, not positively identified shadows/effects |
| 15–16 | ARGB1555, same alpha/blend, LEQUAL/Z write, fog2 | Small right-side world primitives, no texel content or resource identity |
| 17 | Main target, mirror clip224,2..416,67, combine0/0, vertex alpha1, fog0 | Mirror background only; not a car |

All recorded vertex alpha is1, none is CPU-culled, and every texture metadata
range spans0..255. That range is global metadata, not the alpha/RGB at a sampled
pixel. The first two misleading `alpha-pass` labels arise because the witness
selector considers a bound texture even when the combiners ignore it. The
16-alpha-record quota is consumed in that first tick. A missing later car/
shadow witness must not be interpreted as a missing draw or an opaque car.

The raw records also include **filter1 (bilinear), clamp0,0 (wrap)**. The offline
parser had lost these fields because the producer places them after `vertices=`
and before the first vertex. `scripts/analyze-glide3-race-log.py` now retains
them. Three targeted tests pass, including before/after-marker layouts and old
logs without sampler metadata. This is an analysis correction, not a renderer
fix. No new game instrumentation or generated C++ change was required.

The available CPU records establish requested states, not effective GPU state,
texture pixels, post-blend colors or a complete restoration sequence. For
example, standard bilinear straight-alpha blending can produce a colored edge
from transparent RGB, but this log cannot establish those texels exist at the
observed vegetation/cable edge or that its Windows appearance differs. It does
not justify premultiplying texels, changing alpha thresholds, clamping every
material or altering blend/depth behavior.

| Symptom | What still needs identification |
| --- | --- |
| Vegetation/cable halos | Actual edge draw/state and sampled transparent RGB/alpha, not merely a bound texture's global alpha range |
| Shadow/effect rectangles | The responsible primitive/material, effective blend/depth/fog and relevant texel data |
| Mirror-car transparency | Actual car draw(s), vertex/texture alpha and mirror-pass state transitions; the background sample cannot establish this |
| Menu overlays | Not visible in the current automatic-menu observation; other screens/sequences remain unvalidated |

Next minimal evidence: one image of a **remaining vegetation/cable halo in
165638Z after the opaque-canvas fix**, with the same camera and unchanged
settings. Prefer the stationary starting scene after GO so it can be compared
to the recorded first-tick geometry; no driving interval, another log, marker
or complete race is required. Older screenshots predate alpha:false, so they
cannot establish which of the other symptoms persists after that fix. The sky
validation is not generalized to them.

Once a current offending edge is identified, correlate its primitive and retain
only its actual texel neighborhood and effective GPU state for a native-THRASH
replay. That is the missing data, not another global rejection counter. No new
visual cause is demonstrated by the present log, and no speculative runtime
fix/new build was introduced. The functional main route, isolated165638Z
preview, context optimization and real saves remain unchanged. All pending
work is preserved without commit or push.

The requested starting-scene image has now been supplied. It does not show the
old obvious bright shadow rectangle, but shows checker-like mirror ground and
no nearby mirror car. No more screenshot is requested. The next increment
captures that specific mirror region from its real clip and shader state;
see [targeted mirror capture](modern-glide3-mirror-frame-capture.md). The cause
remains unproven; no graphics behavior has been changed.
