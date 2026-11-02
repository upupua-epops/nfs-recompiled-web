# Modern Glide3 Original fog: contract and execution evidence

Current comparison: [Fog levels in Glide2 and Glide3](modern-glide3-fog-levels-review.md)
identifies the missing custom-level capture, uniform and state-delta wiring. The
five-level menu/persistent preference now exists in Glide3, while its renderer
still applies Original only to enabled passes. Startup/blocker statements below
describe the historical first fog integration, not the current runnable preview.

**Follow-up:** the [DirectInput initialization report](modern-glide3-input-initialization.md)
identifies and fixes the separate startup recursion described below. The fog
contract/results remain unchanged; current startup still has no visible game frame.

## Result and scope

Integrated build **nfs3-glide3-game-preview-20261030T105701Z**:
http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261030T105701Z/nfs3hp.html

Safari 26.2 executed actual NFS startup after one **Start game** click. The
previous boundary, grFogMode(2), now succeeds. The game subsequently requests
grFogMode(0); this is an actual native pass transition, not a forced override.
Startup then fails with **RangeError: Maximum call stack size exceeded** in
alternating NFS sub_434f20/sub_4350a0. No textured game triangle or recognizable
introduction/menu is verified. No menu/options/race interaction was performed.

This preview remains **temporary MEMFS**, with no IDBFS mount, restoration,
transaction or writes to the user's persistent saves. Its 640x480 initialization
does not change the main build's available resolutions or settings. Main
`/nfs3hp.html` remains **nfs3-modern-texture-clamp-20261029T025113Z**. All four main
and five preview HTTP artifacts match their separate manifest hashes. The
parent server's build header identifies the functional build; the preview uses
its own page/compiled build ID and manifest. No main artifact was replaced.

## Primary contract and checked local consumers

Sources inspected as interface/behavior evidence, not copied implementations:

- Released [Glide3 header](https://github.com/sezero/glide/blob/glide-devel-sezero/glide3x/h3/glide3/src/glide.h):
  DISABLE=0, WITH_TABLE_ON_Q=2 (WITH_TABLE_ON_W is an alias), GrFog_t is a byte;
  void stdcall FogMode(int32), FogColorValue(uint32), FogTable(guest pointer).
- Released [state and table implementation](https://github.com/sezero/glide/blob/glide-devel-sezero/glide3x/h3/glide3/src/gglide.c):
  global Q supplies the FBI W iterator in window coordinates without an enabled
  separate fog coordinate. Table upload retains entries and adjacent deltas;
  the last delta is zero. Other modes and MULT2/ADD2 remain explicit failures.
- Released [query implementation](https://github.com/sezero/glide/blob/glide-devel-sezero/glide3x/h3/glide3/src/diget.c):
  GR_FOG_TABLE_ENTRIES=4 writes the entry count with a four-byte output and
  returns four bytes. The backend exposes its implemented 64-entry virtual
  table for an initialized selected device, not a host hardware capability.
- [3dfx programming guide, fog](https://www.gamers.org/dEngine/xf3D/glide/glidepgm.htm):
  table nodes, interpolation, post-color-combine RGB fog before framebuffer
  blending. This older guide is used only for the table equation shared with
  the checked Glide3 contract, not for Glide3 enum/layout assumptions.
- [GLSL ES 3.00](https://registry.khronos.org/OpenGL/specs/es/3.0/GLSL_ES_Specification_3.00.pdf):
  perspective interpolation and fragment reciprocal clip W.

Exact controller remains Modern THRASH Glide3x 1.3.0, native base 0x60000000,
experimental guest base 0x01000000. Read-only input SHA-256:
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
No local reference executable, DLL or menu resource was edited.

Checked native instruction boundaries, now pinned by Capstone regression tests:

| Native consumer | Established behavior |
| --- | --- |
| 60001590 | Node W(i)=2^(3+(i>>2))/(8-(i&3)); local doubles are 3 and 2. |
| 600015d0 | Generates 64 bytes proportional to 1-exp(-density*W), normalizes last entry to 255, converts with x87 integer rounding. |
| THRASH_setstate key 14, 60002d78..60002dc2 | Nonzero distance selects mode2, density=1/distance, generates a stack table, queries entry count and uploads it. Native return is zero on this path; tests do not invent a success return. Zero distance disables fog. |
| key 15, 60002de7 | Forwards packed fog color; current context color format is ARGB. |
| key 21, 60002ca3 / 60003110 | Native mode selector: tested value0 disables; value1 selects table-on-Q. Other native cases are not rewritten. |
| key 105, 60002bbc | Queries table count, forwards the caller's 64-byte table. |
| Triangle 600037c0 and analogous copies | Copies input offset12 Q unchanged. A separate Q*256 scales texture ST; it does not change fog Q. |

## Equivalence proof and implementation

Only the shared **node lookup and Original RGB extraction** from
`include/lib/glidefog.h` are reused. That file and its custom-level formulas are
unchanged. No Glide2 shader or attribute layout is transplanted.

For the existing Glide3 shader, clip W=1/Q. Consequently gl_FragCoord.w equals
screen-linear Q=sum(lambda_i*Q_i). A smooth varying containing Q would instead
produce sum(lambda_i*Q_i^2)/sum(lambda_i*Q_i), which is wrong for this contract.
The new fog lookup consumes gl_FragCoord.w directly. It is independent of
screen Z, reference W-depth normalization and texture perspective division.

Nodes are q_i=(8-(i&3))/2^(3+(i>>2)). Lookup finds adjacent entries, interpolates
in q, clamps to endpoint entries outside the table and divides opacity by 255.
This is an API-level floating-point implementation, not a claim of bit-exact
Voodoo fixed-point delta quantization or physical fog dithering. CPU and GPU
tests use independent ordered-node search oracles.

The fragment shader preserves alpha and mixes only RGB:
`out.rgb=(1-f)*combined.rgb+f*fogRGB`. Alpha test retains its original result;
framebuffer blending follows fog. Fog alpha is not density. ARGB byte extraction
matches the verified context format. There is no new gamma/color-space change.

DrawState owns its 64 bytes. FogTable validates a non-null mapped 64-byte guest
range and live context before copying; no guest pointer is retained. Draws are
submitted immediately with a value snapshot and their own uniforms. Updating
the table/color does not mutate earlier submissions. Mode0 and missing tables
produce zero fog; a retained table cannot enable a disabled pass. Context open
starts with Off and no table; existing close/reopen tests still pass.

Diagnostics add at most eight table records and eight active-fog draw records
per pipeline, recording hash/color/Q and **CPU predictions**, not GPU readings.
Existing explicit unsupported-state diagnostics remain. No generic stubs or
fabricated successful returns were introduced.

## Custom port levels

The experimental backend currently implements **Original only**. Medium, High
and Extreme do **not** apply their density transforms here. The existing port
preference and formulas are neither duplicated nor changed. Native Off and
passes disabled by the game are honored. The preserved experimental menu may
still display the port levels, but their additional strength is not supported
by this backend; this is not a new menu/preference implementation. Temporary
session choices do not restore or overwrite real user preferences. The main
functional Glide2 route retains all its existing level behavior.

## Technical results

GPU probe **nfs-glide3-fog-probe-20261030T105726Z**:
http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-fog-probe-20261030T105726Z/index.html?mode=pattern

Safari 26.2 passes **15 new GPU readback checks**. Three directly exercise the
backend (missing table, variable Q, preservation after state mutation); twelve
cross actual translated THRASH entry points. Native table upload, density-table
generation, color/mode transitions, talloc/tupdate/settexture/triangle and
pageflip execute. The generated table matches an independent exponential
oracle within one byte. These are synthetic data, not a game frame.

Representative RGBA results (expected and measured agree):

| GPU case | RGBA |
| --- | --- |
| Screen-linear variable Q, ramp table | 116,40,80,128 |
| DLL constant Q=.001, ramp table | 115,40,80,128 |
| DLL far saturation, ramp table | 35,63,126,255 |
| New flat128 table, Q=.001 | 143,32,64,128 |
| DLL-generated exponential table, Q=.001 | 114,40,81,128 |
| Fogged texture then source-alpha blending | 57,20,41,128 |
| Off retaining a loaded table | 255,0,0,128 |
| Alpha-test discard with fog enabled | 0,0,0,0 (clear color) |

Also checked: near endpoint, original draw surviving later table upload, alpha
independent of fog-color alpha, On/Off/On without accumulation, texture combine,
depth occlusion, invalid query lengths and unmapped query output.

Regressions pass: 65 Python tests (and the final 20-test driver subset after
adding native fog callsite pins), eight Node/WASM harness cases, real SDL guest
child-thread FS+4/TLS/VM-lock tests, Modern API, memory protection and config
probes. Four Safari scenarios pass: lifecycle/contracts including LFB, normal
initialization, normal pattern **40** samples plus ARGB1555 **29** plus fog
**15**, and the separate historical **29**-sample fixture. Existing depth,
LFB GPU preservation, actual DLL lock/unlock, shutdown and reopen checks pass.
Debug/probe and performance builds remain separate. Known SDK memory-growth
and large resource-package warnings remain visible.

No visual Windows parity, fog appearance in a game scene, audible quality,
menu navigation or race is validated by these numbers. Historical nGlide1.05
and candidate nGlide2.10 remain distinct references; no wrapper was translated.
Provisional 16 MiB / 256-edge limits are unchanged, not final Modern limits.

## Actual startup and next boundary

Actual game log and symbolized trace are retained under ignored
`local/glide3-feasibility/game/nfs3-glide3-game-preview-20261030T105701Z.*`.
Sequence: coherent temporary runtime → real DLL attach → THRASH discovery →
normal 640x480 open → serial graphics ownership/LFB/present → mode2 accepted →
native mode0 → additional game initialization → call-stack overflow.

The real game has not uploaded a fog table or emitted a textured triangle at
this stop. Those paths are proven only by the synthetic real-DLL GPU probe.
The new failure stack starts with sub_4e0721/sub_4e070c and alternates
sub_434f20/sub_4350a0. Source inspection confirms a conditional call from
434fb6 to 4350a0, and reentry at 4350b3 while guest global 0x554ee4 remains
zero. Why initialization leaves it zero is **not yet established**. This is a
separate guest initialization/callback/translation investigation, not evidence
of bad Q, fog-table math or texture memory exhaustion. No stack increase,
forced initialization, loop suppression or unrelated runtime fix was made.

Next minimum: inspect the failing initialization's actual call target, return
and write to 0x554ee4 against the native code and current module/import mapping;
isolate a reproducer before deciding a correction. No new manual race or generic
reproduction is needed now. A recognizable screen still awaits this blocker.

## Files and reproducibility

Changed experimental sources: `draw_contract.h`, `draw_pipeline.h`,
`draw_api.h`, `draw_api_impl.h`, `glide3_environment.h`, `contracts.json`,
`loader_harness.cpp`, `draw_probe.h`, and new `fog_probe.h`.
Generator binding change: `scripts/glide3_harness.py` registers typed FogTable.
Checks: new `tests/glide3_fog_contract.cpp`, updated draw/precision tests and
`tests/test_modern_glide3.py`; Safari checker requires the fog acceptance marker.

Generation v4 in `build/modern-glide3-game-driver-generation-v4` and adapted
game v4 in `build/modern-glide3-game-generation-v4` were produced by the existing
generation/preparation scripts, then compiled/linked in
`build/web-glide3-game-preview-v1`. Resources were reused read-only from
`local/web-data-glide3-game-preview-v1`; no source resource transformation was
needed. No generated C++/JS/WASM was edited manually. The existing staging
scripts retain source/header and artifact hashes in immutable preview folders.
HTTP evidence is recorded in `local/glide3-feasibility/fog-http-results.json`.
All changes remain uncommitted; prior pending work is preserved.
