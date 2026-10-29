# Modern visual features and Glide table fog

The subsequent [four-level implementation](fog-levels.md) closes the supplied
reference log's numerical verification and adds Off/Original/Medium/High in the
launcher. Medium/High are reversible web enhancements, pending manual validation.
Native pass exclusions, original tables and colors remain authoritative.
The next [object/texture diagnosis](object-texture-diagnostics.md) verifies native
block/LOD decisions and corrects a demonstrated level-zero sampling defect.
Object-pop attribution, mip usage and atlas lifetime remain separate questions;
no draw distance or fog density is increased.

The subsequent [interpretation and bounded-capture review](fog-interpretation.md)
records the user's subtle-fog sample with settings High, checks q interpolation
and Hometown resources, and prepares a new diagnostic candidate. It does not
change the original table, density or blend to increase visibility. Original
intensity fidelity is still open; the earlier procedure below is historical.

## Scope and evidence

720p was saved and pushed before this follow-up as
**e346c6a7418b68a2efa3b971d83487f0a61ce6a5**, **Add validated 1280x720 rendering
with persistent video settings**. The user's Safari result covers the dimensions,
image/HUD/mirror sample, fullscreen, reopen/reload retention, controls and audio
of `nfs3-modern-720-20261028T011421Z`, not a completed race or all cameras/tracks.
No game or browser is run by the agent. Graphics preferences and local resources
must not be changed by this investigation. Post-checkpoint edits stay uncommitted.

The earlier [graphics audit](modern-graphics-audit.md) remains historical evidence.
A Low setting in its old session is not proof of a missing implementation.
VEG's [patch description](https://veg.by/en/projects/nfs3/) and the supplied
`readme_en.txt` document executable-side car LOD/textures, wheel animation and
mirror improvements. Those claims require scene-specific validation in this port;
original-resource detail is independent of external HD texture packs.

## Required fog contract, established before renderer changes

The active pinned original Glide 2 driver resolves `_grFogColorValue@4`,
`_grFogMode@4` and `_grFogTable@4` to relocated slots **0xab468c**, **0xab4690**
and **0xab4694**. `sub_aa5990` forwards color through 0xaa5c60; its density path
at 0xaa5c18 enables mode 2 and calls native `sub_aa4870` to generate a normalized
64-byte exponential table, then uploads it at 0xaa5c3d. The explicit-table path
at 0xaa5a82/89 enables mode 2 and uploads the supplied table. Zero density/table
and the disable state select mode 0. No iterated-alpha, ADD2 or MULT2 fog call
is established in this driver's fog-mode paths. Open uses ARGB color format 0.

Primary contract: 3dfx's [Glide Programming Guide, Special Effects/Fog](https://www.gamers.org/dEngine/xf3D/glide/glidepgm.htm)
specifies a persistent 64-byte opacity table, interpolation in the reciprocal-W
representation, and RGB fog after texture/color combination and before framebuffer
alpha blending. Original alpha is preserved. For node i, the documented eye-space
W is `2^(3+floor(i/4))/(8-(i mod 4))`; indexing is not uniform in world distance
or screen Z. The driver implements that same node formula at `sub_aa4830`.
The [released Glide table uploader](https://github.com/sezero/glide/blob/glide-devel-sezero/glide2x/sst1/glide/src/gglide.c)
uses a zero final delta, so values beyond the final node retain entry 63.
These references are read for semantics, not copied into the runtime.

The supported subset will be modes **0 (Off)** and **2 (table)**, driver-provided
ARGB color and a copied 64-byte table. Unsupported modes/formats must fail with
a diagnostic. Compute from the screen-linearly interpolated **GrVertex.oow**
(global reciprocal W, already carried by the texture-coordinate varying), not
`ooz`, texture alpha or a distance guessed from screen position. Exponent and
mantissa select adjacent nodes; interpolate their opacity, clamp endpoints, then
mix post-texture RGB with fog RGB. Preserve alpha/discard and existing blend/depth
state. This is the API-level floating-point blend, not a claim of bit-exact Voodoo
fixed-point quantization/dithering.

Each queued draw must retain its own mode, color and table snapshot. State changes
must close the preceding batch before changing the current state; they must not
recolor already queued geometry or keep a pointer to a driver's stack table.
No world/menu/mirror heuristic is needed: follow the original submitted states,
including Off. New contexts start Off; clearing/swapping does not reset Glide's
persistent logical state. GPU shader compilation and visual transitions remain
manual acceptance, irrespective of numerical test results.

## Updated visual-feature status

| Feature | Current status | Evidence / owner | Remaining work |
| --- | --- | --- | --- |
| Opponent models and original textures | Executable-side implementation/settings present; High visual result pending | Pinned `cardetail` binding at 0x5566f4 → 0x6fbc1c; Modern readme v1.0.0 describes improved opponent/traffic texture and model selection at High. Web bridge handles its existing <=256 square texture formats. | User comparison at High after a gameplay reload; do not infer absence from the historical Low session. No external HD pack is required or installed. |
| Wheels and side mirrors | Executable model/animation improvement documented; moving-scene validation pending | VEG and supplied readme describe improved High car LOD, rotating wheels and retained mirrors, including rear view. Animation/model selection occurs before Glide submission. | Compare a nearby moving opponent with Car Detail High; a stationary capture cannot establish wheel animation. Do not promise every car/view from one sample. |
| Rear-view detail | Native setting/logic implemented; effects bridge partial and enhanced levels visually pending | `mirrorlevel` at 0x556564 → 0x6fd1d8; translated logic such as sub_47b38e. Readme specifies different geometry, distance, clouds and lighting per level. User confirms a good mirror image in the 720 sample, not every High effect. | Compare Medium/High at the same camera/location. Clip, texture and lighting limitations below remain independent. |
| Rear-view camera | Native setting implemented; comparison pending | `rearcamera` at 0x556550 → 0x6fd1cc; Modern's documented In Car/Active Camera option changes viewpoint upstream of Glide. | User comparison from an external main camera; do not add another camera transform in the bridge. |
| Fog | Table subset implemented; user reports a subtle visible effect at High; intensity fidelity pending | Three previous no-op wrappers and shader omission confirmed in sources. Eight pinned driver fog calls, table generator, option consumer and primary API contract verified. | Capture the complete real table and matched scene On/Off; see the interpretation review. Unsupported modes remain explicit failures. |
| Widescreen projection/HUD | Native implementation and reported 720 sample validated, broader visual coverage pending | Pinned projection/HUD math, actual 1280x720 dimensions, user's good HUD/mirror image and fullscreen/reload results. | All cameras/tracks, scene culling and edge clipping are not established. No higher mode is enabled here. |
| Clipping | Partially implemented | Game-side projection/clip exists; `grClipWindow` still ignores its rectangle. | Separate demonstrable clipping defect needed before changing scissor/coordinate/state handling. This task does not fix it. |
| Filtering/mipmapping/texture shapes | Partial bridge | One TMU, RGB565/ARGB1555/ARGB4444, square <=256 upload, one uploaded mip level; mip selection/LOD bias/clamp state are incomplete. | No claim of full Glide filtering or large individual textures from the 2048 atlas. Keep AllowHugeTextures=0. |
| Gamma, dither, color key and AA | Missing/limited API effects | Gamma/dither/color-key setters ignore arguments; alpha test uses the existing threshold and limited comparator; AA draw calls remain explicit failures. | Their impact depends on actual consumers; no new visual diagnosis or blanket compatibility claim. |
| Lighting/chrome/special effects and high-poly resources | Executable features with partial material/driver support; detailed appearance pending | Gouraud/texture modulation, alpha/additive destination blending and depth exist; combiner subset, ignored states and batch capacity remain limited. Readme documents improved mirror headlights/flashers; this is not proof of all effects in WebGL. | User may compare High settings, but keep results specific. No extra resources, model capacity increase or projected-light rewrite is introduced. |

The evidence report also pins actual option reads/branches, not just menu labels:
Car Detail at 0x4b9fb9/0x4bbb70, mirror detail at 0x47b38e/0x41c68c, and rear-camera
choice at 0x422922/0x45d957. Their visual effect in every scene is not inferred
from these branches. The `cardetail` entry address is checked against that report;
setting names/variables are the stable evidence, not old screenshots. The old
observed defaults are historical, not a read of the user's current preferences.

## Implemented candidate and limits

Candidate **nfs3-modern-fog-20261028T014837Z** is built separately in
`build/web-modern-fog`, keeping `build/web-modern-720` intact. The only new visual
behavior is table fog. 1280x720 and earlier modes remain available; preferences,
projection, physics, clocks, audio, persistence, assets and texture limits are
unchanged. The default build script also builds the focused fog technical target.

- `include/lib/glidefog.h` owns value snapshots and a shared C++/GLSL reciprocal-W
  table-coordinate expression. Clamp q to [1/65536,1]; exponent/mantissa map the
  exact documented nodes, then interpolate adjacent entries and retain entry 63
  at the far endpoint. This introduces no guessed screen-distance density.
- `src/lib/winapi/glide2x.cpp` forwards mode/color/table instead of ignoring them.
  The table argument remains a 32-bit stdcall guest pointer; validate all 64 bytes
  against the existing mapped-memory model before copying. The caller can reuse
  its stack buffer immediately. Formats other than the pinned ARGB and modes
  other than Off/table fail explicitly instead of claiming compatibility.
- `include/lib/gliderenderer.h` and `src/lib/gliderenderer.cpp` snapshot fog into
  each queued draw. A state change records the old batch before assignment.
  Empty/duplicate endpoints are omitted: a mode-before-table setup with no
  submitted triangles must not create a fake draw with an uninitialized table.
  Actual fogged geometry requires a loaded table and finite reciprocal W.
- Fragment shading uses the existing smooth global-oow varying; the orthographic
  output has clip W=1, so its interpolation is screen-linear. RGB blends after
  texture/color combination; the existing alpha/discard and framebuffer blending
  remain. Depth-test enable does not substitute for fog enable. Fog Off bypasses
  this computation. No HUD/menu/mirror exemption or forced-On state is invented.
- Uniforms use each draw's snapshot, not the last frame state. Only changed
  snapshots need uploading; swapping keeps logical state, and a new renderer
  defaults Off. Mode/color/table change diagnostics are capped at 16 per renderer,
  plus one first-fogged-triangle report. No per-frame keyboard/geometry logs.
  `include/lib/webglperformance.h` counts the added uniform calls in the existing
  aggregate diagnostics. This is not an FPS optimization or performance claim.

No code was copied from the Android/Vita or released Glide implementations.
They supply comparison/contract evidence only; the runtime change is authored
against our pinned driver. GPU fixed-point rounding/dithering and the unsupported
fog modes are outside this subset. Numerical tests do not establish visual quality.

## Technical checks and reproduction

Evidence is ignored under `local/graphics-followup/`.

- `scripts/modern_fog_evidence.py`: all four input fingerprints and generation
  provenance; 33 pinned instruction boundaries/constants, all eight direct fog
  call sites, resolved slots, ARGB open argument, the Modern Fog option consumer
  and six graphics bindings. Static analysis only; unknown indirect callers are
  not declared unreachable.
- `tests/web_fog.cpp`: all 64 nodes and adjacent reciprocal-W midpoints, endpoint
  clamps and a 20,001-point independent frexp reference sweep; Off, unsupported
  mode predicate, copied upload ownership, immutable snapshots and the real
  draw-queue helper's empty/Off/On/color/table transitions. No window/GL/game.
- Release compile/link and unchanged 720 mode/config/buffer probes pass. Existing
  **23 Python regressions**, controlled launcher/fullscreen/storage checks and the WASM
  runtime/package probe run without game main. CRT generation still has the same
  60 unsupported sites; no CRT implementation changed.
- Main-URL HTTP checks pass for all four candidate artifact hashes, build ID,
  no-store and isolation headers. The verified previous project server alone was
  replaced on port 8001. The validated 720 build's artifact hashes are unchanged;
  final Ninja check finds no work. Source/artifact correspondence is recorded in
  ignored `local/graphics-followup/source-state.json`. Neither HTTP nor the runtime
  probe executes downloaded game code or proves shader compilation/rendering.
- Actual GLES shader compilation/linking, fragment output, camera state order,
  High detail appearance, Safari input and audible regression remain manual.
  No other browser, game startup or automatic race was run.

```sh
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  scripts/modern_fog_evidence.py --patch-directory local/web-data-modern \
  --generated build/modern-720/disassembly_modern \
  --output local/graphics-followup/fog-pe-evidence.json
# Activate the existing SDK and local caches as documented in internal-resolution-720.md.
# Configure a NEW Release build directory, keeping the validated 720 artifact:
emcmake cmake -S . -B build/web-modern-fog -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DNFS3_VARIANT=modern -DNFS_WEB_FLAVOR=modern-fog -DNFS_WEB_PERFORMANCE=ON \
  -DNFS_WEB_STACK_TRACE=OFF -DNFS_WEB_API_TESTS=ON -DNFS_WEB_DIAGNOSTIC_TESTS=OFF \
  -DWITH_MMX=ON -DWITH_PEDANTIC_FPU=OFF \
  -DNFS3_MODERN_DISASSEMBLY_DIR="$PWD/build/modern-720/disassembly_modern" \
  -DNFS_WEB_VIDEO_SELECTION_FIXTURE="$PWD/build/video-selection-fixture-720" \
  -DNFS3_WEB_DATA_DIR="$PWD/local/web-data-modern"
cmake --build build/web-modern-fog --target nfs3hp web_fog_test \
  web_video_test web_video_selection_test web_config_test -j 4
PYTHONDONTWRITEBYTECODE=1 python3 scripts/write-web-build-info.py build/web-modern-fog
node scripts/run-web-probe.cjs build/web-modern-fog/web_fog_test.js
python3 -B scripts/serve-web.py --directory build/web-modern-fog
```

Only replace a verified server from this checkout. Port is fixed at 8001.
To return to the validated checkpoint artifact, serve `build/web-modern-720`.
Debug/performance stay separate. No sources or generated artifacts in that
historical build need to be overwritten for rollback.

## Small manual comparison: Safari only

Keep 1280x720, the same original car/track, daylight/weather, main camera, Frame
Size and View Angle throughout each comparison. First capture existing Graphics
and Advanced values so the user can restore them. The agent changes none of them.
No completed race is required.

1. On the new build, first compare **Fog Off / On** at a stationary location with
   near and distant scenery (for example the start of Hometown, if both foreground
   and distant objects are visible). Keep other values fixed and re-enter the
   same gameplay after changing the setting. Return paired images with HUD and
   mirror, plus the whole log. If the location/course produces no fog commands,
   that is inconclusive; do not increase density or force a different table.
   The log should identify the build, actual 1280x720 dimensions and `[fog]`
   table/mode/color/first-draw evidence. Report any shader error or fatal message.
2. With fog fixed to the same value for both samples, compare current **Car Detail**
   against **High** using nearby original opponents/traffic. After changing detail,
   save and restart the game (reload the page only after confirmed storage completion):
   the readme explicitly warns a game restart is needed because textures load once
   with gameplay. A menu-only change is not a valid texture comparison. Compare the same
   car/distance/camera, body texture and side mirrors. Brief motion is necessary
   to assess rotating wheels; report observations, or provide a short clip if useful.
3. Compare **Rear View Detail Medium / High** without changing main camera/location.
   From an external main camera, the existing **Rear View Camera From: In Car Camera
   / Active Camera** setting can be compared separately for blind-spot coverage.
   These options already have native consumers; High is an available test, not
   an assertion that all of its effects are complete. No HD texture pack is needed.
4. Return to menus, check HUD/mirror/cockpit and transparent surfaces for unintended
   tint/opacity, then briefly verify controls/audio and fullscreen entry/exit.
   Restore original preferences if desired. Do not visit Credits → More.

For the first return, the Fog pair, settings capture and complete downloaded log
are sufficient; High/mirror pairs can follow separately to avoid changing several
variables at once. Include track/car, weather/time, camera and exact settings in
observations. User listening is required for any audio result. Wait for evidence
before calling this build or a High effect visually validated.
