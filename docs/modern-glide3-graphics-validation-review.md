# Modern Glide3 graphics validation review

## Conclusion and scope

The supplied evidence does **not establish a new graphics defect requiring a
renderer change**. It verifies scoped operation, not visual equivalence with
Windows Modern Patch 1.6.1. Several backend capabilities remain incomplete;
their absence is not sufficient evidence that this scene renders incorrectly.

This is an analysis-only follow-up to the
[compatibility audit](modern-patch-161-compatibility-audit.md) and
[graphics validation procedure](modern-glide3-graphics-validation.md).
Only this report is added. No code, instrumentation, build, browser execution,
database access, commit or push is performed.

## Evidence and its limits

- Manual build: `nfs3-glide3-graphics-validation-preview-20261102T194504Z`.
  Input: `nfs3-glide3-graphics-validation-preview-20261102T194504Z-browser-log-2.txt`,
  676,833 bytes, SHA-256
  `bede693d711493a25e3f59fb8f3157f2f6bb18e652d17e4ba7aed1d492f7e4d4`.
- `[graphics-audit-mode] enabled` at 20:08:55.596Z; 24 unique
  `[graphics-validation]` publications. Seventeen include an observed race
  configuration: 1280x720, High Car/Rear View/Horizon/Effects, Full View Distance.
  Earlier publications with `graphics:null` do not establish those settings.
- The two inline screenshots available in the preceding message show the red
  Corvette near the rock wall and a side/three-quarter view with visible wheels,
  rivals and vegetation. The user reports three captures; a third distinct image
  is not available for this review. These images belong to the earlier session
  of the same build, not the enabled log's frame sequence. No particular sampled
  draw, texture or setting is assigned to a pictured pixel.
- Categories prove main-track, mirror-track and vehicle-pipeline submissions in
  both views. They do not identify car models, wheel geometry, asset names or
  the selected camera. `graphics_audit.h:13–36` retains three rotating state
  representatives per category, first then every 128 submissions. There are
  22,121 omitted state variants; this is not a complete material inventory.
- Across all 24 windows, including loading/menu activity: 693 upload events,
  zero recorded upload failures and zero binding failures. Formats are RGB565,
  ARGB1555 and ARGB4444, with recorded edges from 2 through 256 pixels. The
  complete size histogram counts events, not unique assets. Only 36 detailed
  events are retained; 657 are omitted from that detailed list.
- `race-clock-final.configurationTotal`: 77.12963989 real seconds,
  77.125 simulation/current-lap seconds, ratio 0.9999398429, inside the
  recorded tolerance 0.0009108042005. The separate displayed-HUD ratio is
  1.000030862. There are 4,936 world updates and 4,937 presentation requests,
  not a count of unique visible frames. The current configuration has zero
  discontinuities; the lifetime total also records an excluded initialization
  discontinuity and visibility breaks. This does not validate all physics,
  frame pacing or configurations.

## Prioritized findings

“Confirmed” below identifies the stated fact, not universal Windows parity.
Acceptance gates are proposals, not tests executed in this review.

| Priority / feature | Expected and observed; certainty | Evidence / responsible component | Visual impact and correction risk; acceptance gate |
| --- | --- | --- | --- |
| P1: material fidelity, transparency, shadows and lighting | Expected: the same material response as Windows. Supported straight-alpha/depth states are exercised; no current faulty material is identified. **Mismatch not demonstrated.** Earlier halos/transparent-car/menu-overlay reports are not automatically current failures. | Retained `audit.states`: alpha GREATER/ref 0, modulated texture/iterated color, ordinary and additive blend tuples, Z LEQUAL. `draw_contract.h::DrawState::set`, `draw_pipeline.h`; executable chooses material, THRASH translates state, WebGL2 implements it. Screenshots do not show a general failure. | Potentially high impact; high risk from speculative blend/threshold changes. Gate: identify one differing material in a matched Windows image, then reproduce its actual states through THRASH with a failing GPU oracle before fixing it. |
| P1 evidence gap: filtering and mipmaps | Expected: the reference's effective minification. Bilinear is selected in retained track/vehicle samples. **Single-level support is confirmed; a resulting visual incompatibility is not demonstrated.** | `audit.mipContract`, sampled equal large/small LODs; `draw_contract.h:75–82`, `draw_pipeline.h:257–265,294–304,439–442`; Modern THRASH supplies levels, WebGL2 owns sampling. See detailed analysis below. | Possible distant shimmer/aliasing if Windows actually uses lower levels. Medium/high implementation and image-regression risk. Gate: establish reference lower-level use or a reproducible minification mismatch before adding chains. |
| P2: widescreen, FOV and HUD | Expected: native Modern aspect-aware scene/HUD, not stretched CSS. **Real 1280x720 operation confirmed; exact FOV/HUD parity unverified.** The pictured HUD is legible, without an obvious general aspect failure. | Race requested/target size, sampled main clip `(0,0,1280,720)`; `webgl_device.h::bindTarget` sets the full target viewport. Native mode/HUD/FOV path in [720p report](modern-glide3-720.md); Modern executable + mode adapter + WebGL2. | No demonstrated fault to fix. High risk from replacing native projection. Gate: matched existing exterior camera, same Frame Size/View Angle, compare framing and HUD placement at equal resolution. Raw camera-option indices do not establish camera identity or degrees. |
| P2: rear-view mirror | Expected: native mirror projection/detail and correct materials. **Mirror drawing confirmed; camera/detail fidelity remains unverified.** | Mirror categories, High setting, target 1280x720 and native clip `(447,3,833,100)` in retained samples. The mirror uses the main target with its own view/projection/clip; this does not imply a missing small framebuffer or viewport. Modern executable + THRASH/WebGL2. | Medium impact, high risk from changing projection or state without reference. Gate: matched mirror framing and one identifiable reflected material. The [original checkerboard material](modern-glide3-mirror-material-review.md) remains closed and is not reopened. |
| P2: cars, wheels, model/texture LOD | Expected: documented native High selection and wheel animation. **High consumption and vehicle rendering confirmed; specific models/LODs/rotation not demonstrated.** Visible rims in a still cannot verify animation. | `graphics.nativeIndices`, vehicle categories; native consumers documented in the compatibility audit S5; original resources + Modern executable choose geometry, THRASH/WebGL2 render it. GL/TMU IDs are not model IDs. | Medium/high potential impact; high risk from unnecessary model/LOD replacement. Gate: matched original car and native view; moving-wheel behavior needs a short motion comparison, not a free camera. The patch requires restart after Car Detail changes. |
| P2: texture loading and resources | Expected: correct original texture contents and association. **693 successful recorded upload events and zero recorded binding failures confirmed; every asset/content is not verified.** | `audit.uploadShapes`, `uploadFailures`, `bindFailures`, retained format/LOD fields; THRASH upload paths and `DrawPipeline::upload/bind`. | No missing-texture fault identified. Medium/high risk from speculative upload/lifetime changes. Gate: a named or otherwise securely identified resource with a reference/content mismatch. Different small images are not automatically mip levels of one texture. |
| P3: terrain distance/LOD and effects coverage | Expected: native configured distance/LOD and effect states. Full is effective here; final native visibility has `bufferReject=0`. **No new loss/corruption demonstrated.** | `nativeVisibility`, Full configuration and prior user confirmation that Full removed the tested lateral changes; Modern executable selection precedes backend drawing. Horizon/Effects High does not prove every night/weather effect. | No distance/culling change justified. Residual sign popping stays deferred. Gate for any future fix: a reproducible missing piece at Full, correlated to native selection and emission. No new generic visibility test is requested. |

## Why a missing mip chain is not yet an effective incompatibility

The backend has a real, explicit capacity limit: `DrawPipeline::bind` rejects
`small != large` with `mip chain not implemented`. Uploads establish level 0
only; there is no generated chain. The supported Glide mip modes DISABLE and
NEAREST select the sole supplied resident level, with GL_LINEAR/GL_NEAREST
within that level. Trilinear filtering and nonzero LOD bias are not supported.

In this log, retained valid textured LOD pairs are equal, from `(1,1)` through
`(8,8)`. `0xffffffff` fields are unknown/untextured sentinels, not rejected mip
requests. No binding failure establishes an attempted chain. Sampling cannot
prove every resource's descriptor, but failures are separate counters.

The [Windows route audit](windows-graphics-parity.md:125) checks the pinned
Modern DLL: `THRASH_tupdate` at native `0x600026e0`, helper `0x60002660`, loops
over **supplied** levels through `grTexDownloadMipMapLevelPartial`;
`THRASH_settexture` at `0x60002780` passes their range. No downsampling generator
was found in that loop. The thirteen inspected static executable allocation
setups pass zero for the additional-level argument. This is useful evidence,
not proof of all dynamic producers or wrapper behavior.

Bundled nGlide 1.05's mip-state function at `0x10011ef0` contains conditional
D3D9 mip-filter selection and a quality/bias branch. That proves code exists,
not which branch ran or whether lower-level contents were generated. Therefore
Windows could still differ internally; the present evidence does not resolve
its effective texture contents/minification in this scene. nGlide 2.10's notes
are not a substitute for that measurement. Keep 1.05/D3D9 as historical and
2.10 with explicit backend/configuration as an unvalidated candidate.

## Fidelity versus optional scope

Full HD, experimental textures above 256, additional formats and complete
Glide API coverage are capability gaps, not demonstrated failures of this
1280x720 original-resource test. Native High detail is distinct from external
HD packs. Medium/High/Extreme fog are port enhancements; comparison with Windows
must use Original. No new feature, altered fog, distance, physics or pacing is
justified by this report.

## One recommended next step

Obtain **one matched Windows/WASM still pair** at Hometown's starting grid,
using the red Corvette, the same existing exterior camera and original assets,
1280x720, High/Full, Fog Original, and equal View Angle/Frame Size. Identify the
Windows Modern/THRASH/wrapper version, backend and filtering configuration.
Prefer the pinned historical 1.05/D3D9 setup; keep a 2.10 result separately
labelled if that is the available reference. Include the road receding into
the distance, nearby vegetation/cables, car/shadow and mirror in that pair.

This is one bounded reference comparison, not another general race test or a
request for new instrumentation. It can identify a concrete material/framing
candidate; it cannot alone prove temporal wheel animation or mip generation.
If no matched reference is available, retain the stable implementation and
leave parity unverified. Do not choose a speculative renderer change instead.
