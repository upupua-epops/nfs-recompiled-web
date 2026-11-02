# Fog levels: Glide2 versus Modern Glide3

Historical investigation baseline: its proposed wiring is now implemented and
tested in the [six-level candidate](modern-glide3-six-level-fog.md). The
Original-only implementation descriptions below refer to persistent preview
021746Z, not the new candidate. Existing manual evidence retains its original scope.

## Conclusion and scope

The missing Glide3 custom levels are a demonstrated backend wiring gap, not a
missing menu, missing saved preference, need for stronger original tables, or
fundamental Glide3/WebGL2 limitation. The five-level menu and confirmed setting
already exist. Glide3's shader consumes only the original table opacity, and its
state-reuse machinery does not include the selected port level.

This is investigation/documentation only. No code, build, renderer, resource,
preference, database, physics, timing or performance policy was changed. No game,
browser probe or test executable was run in this increment. External reference
documents were read; existing local technical/manual evidence was inspected.
The save-coverage investigation is closed pending its separately documented
manual restoration tests.

The comparison refers to the functional Glide2 clamp route and the delivered
Glide3 persistent preview 021746Z. Current relevant C++/JS fingerprints match the
Glide3 staged manifest. Both resource overlays declare `advanced-only`, zero Fog
selectors in `graphics.mnu`/`psgraph.mnu`, one in `advgrph.mnu`, and the same five
labels. Historical four-level launcher documentation is not the current UI.

## Effective levels

Let `f` be the opacity obtained from the actual native table and fragment Q.

| Level | Current intended formula | Glide2 | Glide3 |
| --- | --- | --- | --- |
| Off | 0 | Native boolean Off plus explicit renderer-level suppression | Native boolean/pass Off and Glide mode 0 supported; no independent port-level shader override |
| Original | f, exact identity | Implemented | Implemented at the floating-point Glide table-contract level |
| Medium | 1-(1-f)^2 | Implemented | Selected/restored/confirmed, but no density transformation in the shader |
| High | 1-(1-f)^3 | Implemented | Selected/restored/confirmed, but no density transformation in the shader |
| Extreme | 1-(1-f)^5 | Implemented | Selected/restored/confirmed, but no density transformation in the shader |

For identical input Q/table/color and a fog-enabled native pass, the three custom
Glide3 selections currently still mix with `f`. This is a source/dataflow result,
not a newly observed visual A/B of independently moving game scenes.

Medium/High/Extreme are port enhancements, not extra original NFS III/Modern
Patch settings. The earlier web powers 1.5/2 were superseded by the current
requested 2/3/5; `include/lib/glidefog.h` is authoritative. Original is the
unchanged default when no preference exists. A general High graphics setting
does not establish that the Fog preference or every native pass is High/fogged.

## Original game and driver contract

The original Modern executable has an On/Off Fog boolean at `0x6fd1d4`, not a
five-valued density field. Native `sub_431c1c` combines it with driver capability
and another gate into the pass-eligibility cache at `0x7a3a64`.

For Hometown, the existing PE/resource analysis identifies HRZ selection by
day/night/weather, base color/density and dynamic track regions. Horizon passes
can alter/restore their density parameters. Therefore Original is not one global
constant opacity. View Distance changes visibility; the custom fog levels must
not change draw distance, geometry, culling or those native parameters.

The original Glide2 driver and translated Modern Glide3 driver expose the
relevant table/color/mode contract. The latter uses THRASH state 14 for density
distance/table generation, 15 for color, 21 for the mode, and 105 for a supplied
table. Existing native driver checks pin its table-node generator and Q copies.
The released [Glide3 header](https://raw.githubusercontent.com/sezero/glide/glide-devel-sezero/glide3x/h3/glide3/src/glide.h)
defines mode 0 as disabled and mode 2 as table-on-Q, with table-on-W an alias;
`GrFog_t` is an unsigned byte. These names are not custom density-level ordinals.

The supported subset uses 64 byte entries, endpoint clamping and interpolation
in reciprocal W/Q. Node coordinates are
`q(i)=(8-(i&3))/2^(3+(i>>2))`; raw interpolated opacity is normalized by 255.
The raw table and ARGB-derived RGB color remain native reference data.
Fog blends RGB after color/texture combination, preserving alpha; framebuffer
blending follows. Current alpha tests/depth behavior must not be replaced by
fog-specific discards or clears. Unsupported alternative fog modes stay explicit
limitations rather than becoming invented density controls.

## Shared menu, confirmation and persistence

The sole selector remains **Options -> Graphics -> Advanced Graphics -> Fog**.
The shared adapter `src/nfs3hp/web_fog_menu.cpp` redirects only Fog's label and
variable pointers to an owned five-entry list/draft. It never stores ordinal
2/3/4 in the original boolean. Off derives boolean 0; the other levels derive 1.

Opening Graphics copies the confirmed atomic `webFogLevel()` into a draft.
Advanced Done retains a provisional edit until parent Graphics Done. Child
Cancel/Escape restores that child's entry state; parent Cancel discards all
unconfirmed edits. Confirming the outer scope calls `Module.nfsFogState.commit`,
syncs the boolean/cache and requests the existing native configuration writer.
The overlay explicitly routes Escape to Cancel in these graphics menus.
Editing is not a live graphical preview.

`web/fog-state.js` bridges the confirmed named preference to the checked atomic
mirror in `src/lib/webfog.cpp`. The existing controller stores the same lowercase
names in schema 2. Glide2 and persistent Glide3 use their separate namespaces;
010101Z's temporary profile retains only session changes. No second selector,
localStorage preference or new schema is needed to enable the missing rendering.
The Glide3 launcher currently and correctly warns that stored custom preferences
do not yet imply implemented custom visual density.

The user's new settings-persistence confirmation does not separately demonstrate
a visual five-level Fog comparison in Glide3.

## Renderer differences and precise gap

### Glide2

`GlideRenderer::triangle()` reads the confirmed level (`gliderenderer.cpp:835`),
captures it in `GlideFog`, and closes the preceding state when it changes.
`GlideFog` equality includes the level, so queued calls keep their owned table,
color and density choice. Submission uploads `u_fogLevel`; the fragment shader
uses the shared `NFS_FOG_LEVEL_GLSL` expression after table interpolation.
Original bypasses enhancement arithmetic and Off suppresses mixing explicitly.

### Glide3

- `draw_contract.h` owns a `GlideFog` value but explicitly documents Original
  only. Its level stays at the default; no operational capture reads the
  confirmed `webFogLevel()` into the submitted state.
- `DrawState::sameGPUState()` compares native fog mode, table-loaded flag, color
  and table, **but not the level**. `StateDelta` likewise has no level delta.
- `ProgramUniforms` caches eight existing locations and has no density-level slot.
- `draw_pipeline.h` includes `NFS_FOG_POSITION_GLSL`, but not
  `NFS_FOG_LEVEL_GLSL`. Its fragment shader interpolates raw `f` and immediately
  calls `mix(result.rgb,fogColor,f)`.
- The effective fog-enabled uniform depends on native mode 2 and a loaded table;
  it does not depend on the port level. Native Off is honored through the game
  gate/driver state, rather than through an independent renderer level check.
- Its bounded fog-draw diagnostic hardcodes `level=Original` and reports
  `originalFactor`; it cannot prove an applied Medium/High/Extreme transform.

Merely adding the shared formula or setting one uniform is insufficient. Without
capturing the level and including it in equality/deltas, reuse can retain the old
uniform or combine submissions that need different opacities. This is a required
integration boundary, not evidence that current Original-only batching is broken.

### Coordinate handling must stay different

Glide2's orthographic output has clip W=1; its q varying is therefore screen-linear.
Glide3 outputs clip W=1/Q, and its fog lookup correctly uses `gl_FragCoord.w`.
[GLSL ES 3.00](https://registry.khronos.org/OpenGL/specs/es/3.0/GLSL_ES_Specification_3.00.pdf)
defines that fragment component as reciprocal clip W and ordinary `smooth`
varyings as perspective-correct. A smooth Q varying in this Glide3 shader would
produce `sum(lambda*Q^2)/sum(lambda*Q)`, rather than the required screen-linear Q.
Do not transplant the Glide2 varying/vertex shader to enable custom levels.

This coordinate distinction is already handled; it is not a reason the custom
density formula cannot be reused. Neither implementation establishes bit-exact
Voodoo quantization/dithering or full Windows/nGlide scene fidelity through static
analysis. Different drivers may also supply different native tables/pass states.
Preserve each driver's Original inputs instead of forcing Glide3 to use Glide2
tables merely to make screenshots resemble one another.

## Minimal proposed implementation, not performed

1. Reuse the existing atomic preference and `FogLevel` enum. Capture the confirmed
   level in the drawing-state snapshot before comparing/reusing/flushing batches.
   Queued primitives retain their captured level; no new locks, proxies, menu
   messages or per-frame preference writes are needed.
2. Include that level in consumed-state equality and the fog-level delta. Flush
   pending vertices before a differing level is applied, preserving order,
   textures, transparency, context ownership and existing synchronization.
3. Add one integer uniform through the existing program/context-owned location
   cache. Resolve it once at link, invalidate on relink/context retirement, and
   update only when required by the full/delta state path. No per-primitive
   `glGetUniformLocation` or additional diagnostic timing is justified.
4. Keep the current Glide3 Q/table lookup. Use the shared density expression on
   the interpolated `f`; Original remains the identity branch and Off produces
   no mix. Native mode 0 or missing table stays unfogged regardless of a custom
   level. Keep RGB color, alpha, blend/depth ordering and native pass exclusions.
5. Update only the bounded applied-level diagnostics and, after implementation
   and validation, the currently accurate launcher limitation notice. Do not
   migrate/reset saved preferences or change formulas/defaults/resources.

Transforming table entries instead would be wrong for the established nonlinear
levels: with endpoints 0/1 and midpoint t=0.5, applying Medium after interpolation
gives 0.75, whereas interpolating transformed endpoints still gives 0.5. Likewise,
do not increase native distance/density parameters or add RGB constants to mimic
the requested effect.

Expected implementation files are `draw_pipeline.h`, `draw_contract.h`,
`state_delta.h`, `program_uniforms.h` and focused tests, with the existing
`include/lib/glidefog.h` helper reused unchanged. No THRASH translation, new Glide
entry point, renderer replacement or full Glide3 implementation is necessary.

## Evidence boundaries and acceptance for a later increment

Existing Glide2 evidence includes the 18 independently checked raw-table samples,
manual Original -> Medium -> High visible increase, and five-level Advanced-menu
selection/confirmation/cancellation/persistence. Those are not comprehensive
Windows visual-fidelity results or a separately established Extreme scene A/B.

Existing Glide3 evidence includes the 15 Original/Off GPU fog checks, twelve
crossing the real translated THRASH DLL, and later preserved pattern/state
regressions. They cover Q interpolation, native generated/uploaded tables,
colors/alpha, Off/On transitions, textures and depth. They do not cover custom
levels that the shader does not implement. No tests were rerun here.

The smallest sufficient later acceptance should cover:

- existing numerical formulas, limits/invalid values, different tables and
  nonaccumulating Original -> custom -> Original;
- state equality/deltas, queued draws across level/table/mode changes, and uniform
  lifetime/invalidation with existing ownership/thread guarantees;
- real-THRASH GPU patterns: **exact Original RGBA equality against the current
  backend**, expected custom-opacity pixels, preserved alpha/depth/transparency,
  Off and fog-disabled/missing-table passes, and representative mirror/HUD states;
- unchanged native menu Done/Cancel/Escape and persistence behavior;
- one short manual same-scene/camera/weather comparison of the five levels, not
  a complete race. The request for that comparison belongs after implementation,
  not to another generic diagnostic reproduction now.

There is sufficient evidence to propose this bounded wiring change; no new
capture, stronger table or broader graphics audit is needed to identify the gap.
