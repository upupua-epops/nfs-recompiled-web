# Modern Patch graphics audit and staged display plan

Current status: the user validates the [five-level Advanced Fog menu](in-game-fog-menu.md)
and no longer reproduces the brown patch/side-geometry symptoms with current
settings. Their cause is not demonstrated. Those investigations are stopped;
the isolated sign, CRT60 and Credits → More remain deferred. The following
sections are historical observations, not current missing-feature claims.

This is the historical analysis baseline. The current
[bridge geometry follow-up](bridge-geometry-diagnostics.md) separates the user's
reported gap from unproven culling/LOD causes and adds continuous bounded diagnosis.
The later
[856x480 candidate](widescreen-856.md) traces native Hor+ projection, clipping and
HUD adaptation and extends bounded width/fullscreen fitting. The user has since
validated a bounded 856 sample and [1280x720 rendering](internal-resolution-720.md).
The [current visual-feature and fog follow-up](modern-graphics-followup.md) updates
the status table, separates existing High options from missing bridge effects,
and records an unvalidated table-fog candidate. The earlier
[800x600 candidate](internal-resolution-800.md) adds checked layouts, bounded
driver modes, target/presentation diagnostics and transition cleanup; its scope
has since been manually validated by the user in Safari. Historical mode
lists and missing checks described below refer to the audited baseline.

Historical baseline before the [launcher fullscreen candidate](fullscreen-launcher.md).
The current rule permits no game launch/browser automation; the browser
observations below predate that rule. Fullscreen now has a separately built
build whose entry/exit and image appearance the user confirmed in Safari; see
[manual scope](manual-validation.md). HD/widescreen remain unimplemented here.

## Scope and evidence levels

This is an **analysis-only** follow-up to persistence checkpoint `021d9e9`.
No engine, shader, launcher, graphics configuration, resources, generated code
or build artifacts were edited. No commits/push were made. Modern remains served
at **http://127.0.0.1:8001/nfs3hp.html**, build
**nfs3-modern-storage-fixed-20261026T225248Z**. Debug/performance configurations
remain separate. The user's validation of this build covers name and Audio
settings retention after reload, not a completed race or new graphics tests.

The [60 CRT sites are deferred](modern-crt-review.md): all inventory, tests,
evidence and fatal diagnostics remain. A reproducible failure requiring a
specific route is the only trigger to reopen it; missing support in other ports
is not unreachability evidence. Credits → More remains explicitly deferred and
was not opened or investigated.

Evidence labels below:

- **Observed:** this checkout's unchanged build, Safari **26.2**, owned WebDriver
  session, native keyboard input, screenshots and bounded read-only GL queries.
- **Static:** pinned executable/original DLL instructions, current C++/JS and
  derived-resource manifest. A binding or conditional branch is not proof it ran.
- **Documented externally:** VEG's Windows patch description/local readme or
  another port's source; applicability must be checked against our implementation.
- **Pending:** no direct visual/behavioral validation. Do not promote this to
  active support just because the Modern executable is translated and linked.

## Actual Safari measurements

Local captures/reports are in ignored `local/graphics-audit/`. The interpreted
`observations.json` associates screenshots with observed screens. Filenames
`race-loading`, `race-live`, and `race-paused` were provisional: their screenshots
show menus, **not a loaded or paused race**. A native confirmation attempt on
visually selected RACE remained in the selection menu; its cause was not
established or investigated as another task. Escape subsequently returned to
Game Setup. No race was driven or completed, and **current in-race framebuffer,
viewport and FOV remain unmeasured**. Historical manual race success is not a
substitute for those measurements. The owned Safari session was closed afterward.

| Observed screen / window | Game/client evidence | Canvas backing / WebGL drawing buffer | CSS size | DPR / GL viewport |
| --- | --- | --- | --- | --- |
| Ready before Start, 1150×960 browser window | Initial HTML canvas | 800×600 / no context created by the audit | 800×600 | 2 / not queried |
| Intro movie, wide window | Applied SetWindowPos client 640×480, virtual origin 80,60 | 640×480 / 640×480 | 800×600 | 2 / 0,0,640,480 |
| Game Setup / Options, wide window | Same client geometry | 640×480 / 640×480 | 800×600 | 2 / 0,0,640,480 |
| Name, Graphics, Advanced Graphics and race-selection menus, 700×960 browser window | Graphics UI reports race setting 640×480×16; no new mode applied | 640×480 / 640×480 | 654×490.5 | 2 / 0,0,640,480 |
| Actual race | Not obtained in this audit | Pending | Pending | Pending |

The bound depth renderbuffer queried in these menu samples was **640×480**,
format `0x81a5` (DEPTH_COMPONENT16). An FBO was bound; this is not by itself the
identity of the game's private Glide FBO: Emscripten's OFFSCREEN_FRAMEBUFFER
also uses an intermediate framebuffer. Code inspection establishes how the
private color/depth targets are sized, but no attachment was rebound to inspect
or change it during rendering. The sampled scissor box remained 800×600;
`grClipWindow` ignores its arguments. A stale box alone does not establish
active clipping; no clipping behavior was changed in this audit.

Safari reported WebGL 2.0, MAX_TEXTURE_SIZE / MAX_RENDERBUFFER_SIZE **16384**,
MAX_VIEWPORT_DIMS **16384×16384**, antialias false and preserveDrawingBuffer true.
These are this context's host limits, not game/driver compatibility guarantees.
Fullscreen availability flags were true, fullscreenElement absent. **Fullscreen
entry/exit was not exercised or implemented.**

CSS resizing retained 4:3 without changing intrinsic/drawing-buffer dimensions.
At DPR 2, 800×600 CSS occupies approximately 1600×1200 display pixels, but contains
only 640×480 rendered samples. It is scaling, not HD rendering. There is no
automatic DPR multiplication in our window code and no web HIGH_PIXEL_DENSITY or
SDL RESIZABLE flag. The current body width cap and canvas width 800px also keep
ordinary large windows from using all available space.

## Active route and resolution contract

`nfs3.ini` selects `ThrashDriver=webglide2`; its thrash.ini loads the **original**
`voodoo2a.dll`, translated from SHA-256
`f65f00e6fa6a5a67e11ff38d661b3d493474d0e075c9183a7b244b1143cea88e`.
Route: Modern executable → THRASH → original Glide 2 driver → `glide2x.cpp` →
GlideRenderer WebGL2 offscreen rendering → Renderer presentation → SDL commit.
Movies use the DirectDraw/software framebuffer upload path. Existing counters
show software frames during movies and Glide frames in menus; the phase label
remains sticky `intro` and is **not** an engine state detector. Glide counters
alone do not prove race entry.

The game performs projection/culling before submitting screen-space Glide
vertices. GlideRenderer's shader maps pixel x/y through an orthographic matrix;
it is not an independent perspective camera that can recover a wider world from
an already culled 4:3 image. Presentation fits the game texture into an
aspect-correct viewport and uses linear filtering. Resizing that viewport cannot
create more world geometry or new HUD layout.

There are three different mode lists:

1. DirectDraw EnumDisplayModes advertises **640×480 and 800×600, at 8 and 16 bpp**.
   That is not the THRASH gameplay list. No 32-bpp game rendering was validated.
2. Glide bridge grSstWinOpen recognizes 13 legacy enum values, from 320×200 to
   1024×768, including 856×480. An unrecognized value currently logs and falls
   back to 640×480 while returning success; this is not a mechanism for arbitrary
   resolutions and must not silently accept a future HD/custom mode.
3. The translated original driver's 16-entry mode table is recomputed by
   THRASH_about (`aa4c60` / `aa4ac0`). Modern's predicate `4bee60` requires flags
   bit 0 set, bit 1 clear, at least two color buffers, integer `100*w/h` in
   **124..178**, and 16 or 32 bpp. The **observed dropdown** lists:
   **512×384, 640×400, 640×480, 800×600, 856×480, 1024×768**, all 16 bpp.
   Only the existing 640×480 selection was observed running. Listed 1024×768
   is not proof of safe LFB allocation or race operation. 960×720 is recognized
   by the bridge but absent from this dropdown; inspect driver buffer filtering
   rather than treating bridge enums as offered modes. Ratios such as 21:9 are
   outside the inspected Modern predicate; do not promise arbitrary ultrawide.

Renderer reserves **800×600×2×2 = 1,920,000 bytes** for two 16-bit CPU buffers,
but setVideoMode accepts other sizes and lock/getBackBuffer use the requested
width/height. Two 1024×768 buffers need 3,145,728 bytes. This is a **static
capacity risk**, not a reproduced crash: do not enable higher modes before
checking/resizing all LFB/DirectDraw paths, texture/depth targets, guest
allocations and transitions. The host's 16384 limit does not fix these bounds.

## Feature / current state / evidence / required work

| Graphics function | Current state | Evidence and responsible layer | Required work / validation |
| --- | --- | --- | --- |
| Aspect-preserving presentation | Observed working in menus | CSS 800×600 → 654×490.5, backing 640×480 unchanged; Renderer fit viewport. Web presentation layer. | Retain aspect and input mapping in fullscreen; manual race sample still needed. |
| Fullscreen | Browser advertises availability; launcher has no control | Safari flags true, no active fullscreen element; shell has no fullscreen request/control. | User-gesture main-thread Fullscreen API, contained aspect, exit/error/focus handling; separate from internal resolution. |
| Higher internal resolution | 800×600 / 1024×768 offered; only 640×480 observed here | THRASH predicate/table, dropdown, bridge enums, fixed CPU buffer capacity. Executable + driver + runtime. | First validate existing 800×600; checked buffer sizing before 1024×768/custom HD, all attachment/transition dimensions and LFB writes. |
| Real widescreen | Executable/resources support it; not observed in a race | Existing 856×480 mode offered. Modern ratio predicate, FOV/HUD routines and resources. | Validate native 856×480 path first, then an explicitly represented 16:9 mode; check world frustum/culling, mirrors, HUD, cockpit and menus. No CSS stretch shortcut. |
| Opponent model/texture detail | Modern logic available; High not active in inspected session | Car Detail **Low** in UI. VEG documents improved High LOD and original-asset texture use; executable controls selection. | User visual comparison at High after required game/race reload, same scene. Not an extra texture pack. No blanket improved-opponent claim yet. |
| Rotating wheels / side mirrors | Conditional improvement, not visually verified | VEG documents High-detail fixes, including rear view; Car Detail Low here. Game model/LOD/animation logic plus supplied assets. | Inspect moving opponents/wheels at High and multiple views; stationary menu samples cannot prove it. |
| Rear-view detail and camera | Settings/bindings present; enhanced levels unvalidated | Rear View Detail **Low** observed; native `mirrorlevel` → `6fd1d8`, `rearcamera` → `6fd1cc`; modified code e.g. `47b38e` uses detail. | User mirror observation at selected detail/camera; verify projection, view distance, car LOD and effects. Preserve clipping semantics needed by actual driver calls. |
| Fog | UI/config says On/support, **bridge effect absent** | Fog On observed; thrash.ini FogSupport=1; `grFogMode`, `grFogTable`, `grFogColorValue` ignore inputs and fragment shader has no fog. `fog` binding → `6fd1d4`. | Separate future fog contract using actual table/density/color and vertex depth; do not call fog active from the toggle or borrow another port's skipped-table optimization. No change now. |
| HUD layout | Modern bindings/resources present; 4:3 menu observation only | HUD menu layer, patched executable layout logic and `gamedata/dashhud/hud98.fsh`. | Test actual race HUD positions/scales, minimap and mirror at each aspect; 2D menus can stay contained 4:3 independently. |
| FOV / frame options | Automatic and Full, Centered selected in UI; wide-view result unvalidated | `viewangle` → `6fbc40`; `widescreen` (Frame Size) → `6fbc4c`. `4dbc48` computes aspect-dependent automatic value; `4dbc94` selects Auto or float 75/90/105. | Confirm intended angle convention at projection consumer and compare fixed camera/frustum at 4:3 vs wide. Do not apply a second Hor+ correction blindly. Frame Size is not browser fullscreen. |
| Large textures | Disabled; current bridge limited to square sizes up to 256 | AllowHugeTextures=0; `256 >> lod`, LOD indices 0..8, 2048 atlas split into ≤256 tiles, square-only assertions. Driver/runtime limitation. | Full texture-size/format/address/atlas contract before enabling 512/1024/2048. A 2048 atlas and host 16384 texture limit do not mean 2048 individual game textures work. |
| Higher-poly models | Executable patch capacity increase documented; port not stress-tested | VEG readme reports Render_GetTm buffer increase 0.8→8 MiB. Runtime staging array holds 32,000 vertices per batch; drawTriangle has no capacity-triggered flush. | Verify executable allocation and model indexing/loading bounds with legal existing assets/fixtures before claims; check batch capacity and error handling. Not a 32,000-polygon-per-model guarantee. No new models added. |

The inspected session's other values were Car Chrome Off, Car Shading On,
Special Effects Low, Horizon Low, View Distance Medium, Z-buffer On, Headlights
Vertex and Alpha Intensity 75%. The user reports using defaults; no separate
field-by-field manual capture was supplied. We did not change these values.

Texture detail limits also include one TMU, RGB565/ARGB1555/ARGB4444 upload
formats, one uploaded mip level and no full mip-chain selection. The slot pool
contains 2048 descriptors. Driver-advertised texture memory is not an unlimited
host texture allocator. High-poly executable improvements do not remove these
independent upload, batching or memory constraints. No new textures/models were
installed; the prepared manifest has 61 replacements, with only
`gamedata/dashhud/hud98.fsh` under gamedata. Modern's existing-asset quality/LOD
fixes are distinct from third-party HD content.

## Sources and applicability

- VEG's [project page](https://veg.by/en/projects/nfs3/) documents widescreen,
  automatic HUD adaptation, detail/rear-view options and modding improvements
  for the Windows patch. The local supplied `readme_en.txt` gives per-version
  changes and INI semantics, including AllowHugeTextures 1/2/3 for 512/1024/2048.
  Its Glide section explains patched Glide3 driver/extended-resolution support.
  These are external promises, not observations of our web runtime.
- The local patch contains executables/DLLs, INI, readme and resources; no VEG
  assembly/C++ implementation sources were found. We inspected its accepted
  executable through the existing translator and pinned PE decoder. For example,
  the six graphics-list bindings above exist in our **119-entry** table ending
  at `556d34`; sampled code around `45d957`, `47b38e`, `4dbc94`, `4be901`,
  `48928c` and `4bee60` differs from the original executable. Modified bytes and
  bindings are static evidence, not proof every improvement ran.
- Android reference [78ff74cce72a82620ab08a1d9fb79fcdb9fe3aa7](https://github.com/codepdbh/NFS3-HP-AndroidEvolved/tree/78ff74cce72a82620ab08a1d9fb79fcdb9fe3aa7)
  uses the original Glide2 DLL. Its inspected bridge similarly lacks fog and
  uses the legacy resolution switch. Its Android display choices do not validate
  browser fullscreen or real widescreen. No Android runtime code was copied.
- Vita reference [cc7a32d9049937fac34e7f62847e198a6838d919](https://github.com/NDRWhun/NFS3VITA/tree/cc7a32d9049937fac34e7f62847e198a6838d919)
  contains a checked mode-table adaptation, a custom 960×544 enum, THRASH hooks
  and view/projection handling. This is technical evidence that a targeted mode
  contract can avoid a complete Glide3 implementation, not a drop-in web fix.
  Some of its menu-list assumptions differ from our accepted PE: our mirror,
  fog, camera and HUD names already exist. Its fog skip and performance hooks
  were not adopted. Own additions carry MIT terms, while THIRD_PARTY.md retains
  upstream restrictions; no implementation was copied from this reference.
- The [Fullscreen standard](https://fullscreen.spec.whatwg.org/) supplies the
  browser API/activation contract. It does not set game resolution or guarantee
  Safari's particular escape/focus behavior; that needs actual testing.

## Proposed incremental implementation, not applied

1. **Fullscreen with preserved proportions.** Add an explicit user-click control
   on the browser main thread. Fullscreen a wrapper around the existing canvas;
   fit/center the canvas using the active game aspect, with black unused space.
   Keep the canvas's actual CSS rectangle aspect-sized, so SDL's coordinate
   conversion uses the displayed image bounds rather than wrapper padding.
   Keep backing resolution and game mode unchanged at first. Handle request
   rejection, fullscreenchange/exit and focus; never recreate/replace the canvas
   or reset storage/game state. Check pointer coordinates at all corners and
   browser-Escape vs game-Escape behavior in menu and a user-started race.
   A fullscreen flag alone is not acceptance. No Glide3 API is required.
2. **Higher internal resolution.** First exercise already-offered 800×600 with
   bounded memory and same-aspect rendering. Before enabling 1024×768 or custom
   HD, add checked capacity/stride handling and validate LFB, DirectDraw,
   color/depth attachments, client/input and menu↔race transitions. Explicitly
   represent and validate any new mode through THRASH and the Glide bridge;
   unsupported enums must fail clearly. DPR remains a presentation-density
   policy, not an automatic game-resolution multiplier. Offer an explicit
   bounded internal size and keep menu resolution independent where necessary.
   No simulation timing changes. Manual race and visual checks per new mode.
3. **Real widescreen.** Start by testing existing 856×480 without changing the
   driver ABI. Confirm extra world coverage, vertical framing and culling, not
   wider cars. Next provide one explicit 16:9 internal mode through a small
   checked mode-table/bridge adaptation or a narrowly required extension. Use
   Modern's existing Auto/FOV and HUD calculations; verify before adding any
   projection hook. Check all relevant cameras, mirror aspect/clip, HUD anchors,
   fonts, minimap, cockpit edges, loading/menus and input. Preserve 4:3 menus
   without stretching if their resources/layout need it. Do not promise ratios
   beyond the executable predicate. Glide3 is only reconsidered for concrete
   unrepresentable calls/extensions, not as a prerequisite for every stage.

## Reproducible static audit and manual follow-up

```sh
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  scripts/audit-modern-graphics.py \
  --generated build/modern-storage-final/disassembly_modern \
  --patch-directory local/web-data-modern \
  --output local/new-modern-graphics-audit.json
```

The script reads the accepted images only after fingerprint checks, verifies
the generated-source manifest, records all 16 raw driver modes, the terminated
119-entry menu-list table and known projection/mode-predicate boundaries. It
does not mutate guest memory, declare raw entries accepted or run any Windows
file. Output refuses overwrite and stays ignored. Safari logs/captures and
reference source downloads also remain ignored.

No new build or complete-race test is requested for these documentation/tooling
changes. To close the **missing in-race measurement**, the user can start a race
at the unchanged current setting and leave the car stationary. Record the build,
Screen Size, selected car/track/camera and a screenshot of the HUD. In Safari's
console, run this bounded read-only query and retain the output with Download log:

```js
(() => {
  const c = document.querySelector('#canvas'), r = c.getBoundingClientRect();
  // Run only after the game has created its WebGL context, never before Start.
  const g = c.getContext('webgl2');
  return {
    build: document.querySelector('#build').textContent,
    backing: [c.width, c.height], css: [r.width, r.height], dpr: devicePixelRatio,
    drawingBuffer: g && [g.drawingBufferWidth, g.drawingBufferHeight],
    viewport: g && Array.from(g.getParameter(g.VIEWPORT)),
    framebufferBound: g && !!g.getParameter(g.FRAMEBUFFER_BINDING)
  };
})()
```

This does not prove private FBO dimensions or call history by itself; correlate
with the observed race screen and selected mode. Pause/exit afterward; completing
a race or evaluating audible quality is not necessary for this geometry sample.
High-detail wheels/mirror and future fullscreen/HD/wide stages require separate
manual acceptance when those stages are actually implemented. Do not investigate
Credits → More while collecting this sample.
