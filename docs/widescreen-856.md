# Native 856x480 widescreen candidate

**Historical milestone:** saved/pushed as
`1b475e6719fd12b88f9da9a4bbb596c9bdbe0fc4`. This document describes that bounded
856 implementation. The main URL now serves the separately user-validated
[1280x720 build](internal-resolution-720.md); historical artifacts stay intact.

**User-confirmed sample:** the corrected
`nfs3-modern-mode-selection-20261028T004747Z` retains 856x480 through Done/reopen
and uses real 856x480 targets/viewport/drawing buffer/backing with Glide enum 10
in the user's Safari race-entry sample. Fullscreen preserves aspect; their
capture summary reports complete HUD and apparently greater lateral coverage,
with no abort/fatal exception in their log summary. No raw images/log were
independently inspected here. No completed race, all-camera or all-track culling
claim is made. See [manual scope](manual-validation.md).

**Manual selection failure:** the user reports that build
`nfs3-modern-856-20261028T001511Z` selects 856 but shows 800 after Done/reopening
Graphics without a reload. Earlier logs do not establish an effective 856 mode.
The [mode-selection investigation](video-mode-selection.md) reproduces the native
last-row/maximum-area inconsistency and prepares a separate corrected candidate:
**nfs3-modern-mode-selection-20261028T004747Z** at the then-current main URL. The analysis below
remains static evidence; it does not establish widescreen acceptance.

## Status and evidence boundary

The 800x600 milestone was committed and pushed normally to `origin/port-web` as
**a4b98046ae0c468296eff383b4105c4df61f2307**, **Support validated 800x600 internal
rendering**. Origin was verified as `https://github.com/upupua-epops/nfs-recompiled-web.git`;
the remote head matched. The user confirmed that build's 800x600, race entry,
return to menu, fullscreen and return to 640x480 look correct. Their log/capture
summary reports real 800x600 dimensions, unchanged internal size in fullscreen,
complete HUD and no fatal errors. No completed race, separate audible result or
reload retention is attributed to it. See [manual validation](manual-validation.md).

Previous candidate **nfs3-modern-856-20261028T001511Z** is preserved in `build/web-modern-856`;
the corrected milestone remains in `build/web-modern-mode-selection`.
The 800x600 and fullscreen artifacts are preserved. The widescreen/mode-selection
changes were subsequently committed in the checkpoint identified above.
This implementation ran no game, browser, WebDriver, screenshots or automatic
visual inspection. Only non-browser technical checks and HTTP are permitted.
The user-confirmed sample above supersedes the initial pending-acceptance status;
all-camera/all-track culling and unreported input paths remain unvalidated.

856/480 = 107/60 = **1.783333333...**: approximately 16:9, not exactly 16:9.
No other HD/wide mode is enabled. CRT's 60 unsupported sites and Credits → More
remain explicitly deferred; all fatal diagnostics remain. No physics, timing,
simulation speed, audio, persistence schema, resources or textures changed.

## What blocked the native mode

Modern already reads the original THRASH driver mode row for 856x480x16.
The pinned original `voodoo2a.dll`, relocated at `0xaa3200`, maps that row to
Glide enum **0x0a**, already recognized by `grSstWinOpen`. Modern's mode predicate
`0x4bee60` accepts integer `100*856/480 = 178`, flags permitting and at least two
color buffers. No Glide 3 call or new arbitrary-resolution enum is required.

The preceding web layout rejected width >800 even though 856x480 uses fewer
pixels than 800x600, so its existing THRASH filter hid the row. Fullscreen also
hard-coded 4:3, which would distort a correctly rendered wide source. Neither
block requires a new projection correction: the accepted Modern executable
already has the native Hor+ path described below.

## Capacity and source changes

`include/lib/videolayout.h` now adds **only 856x480** beyond the existing <=800x600
aligned layouts. The allocation stays **1,920,000 bytes**; it is not recomputed
as maxWidth*maxHeight. Widths >800 require exactly width856/height480, and all
formats/bank arithmetic checks remain. 852x480, 856x481, 856x600, 960x720,
1024x768, unknown enums and unsupported bpp remain rejected.

| Storage | 856x480 | Comparison / handling |
| --- | --- | --- |
| RGB565 row / frame | 1,712 / 821,760 bytes | Both CPU banks occupy 1,643,520 bytes, within 1,920,000. |
| P8 row / frame | 856 / 410,880 bytes | Existing 821,760-byte bank spacing retained; not a new advertised P8 gameplay mode. |
| P8 → RGBA temporary | 1,643,520 bytes | Below 800x600's existing 1,920,000-byte temporary. |
| Offscreen surface | Actual pitch*height | Existing checked independent allocation/copy path; no fixed-width 800 row or shared primary alias. |
| Glide color and depth | 856x480 RGB565 / DEPTH16 | Existing attachment reallocation/check and viewport take actual dimensions. |
| Presentation / input | 856x480 SDL client/backing | CSS and DPR remain independent. Virtual desktop position is not the render size. |

The original mode row becomes usable through the existing bounded-about adapter;
no flag is forced on and no mode/resource list is invented. DirectDraw continues
to advertise/accept only its existing 640x480/800x600 modes. The wide gameplay
path is **Modern → THRASH → original Glide 2 driver → WebGL2**, not a newly claimed
wide software-renderer path. Its LFB stride remains actual width*2. Atlas,
vertices and upload formats have no new width-dependent allocation in this path.

`web/fullscreen.js` fits CSS to the active canvas width/height and observes only
width/height attributes. Mode changes during fullscreen therefore refit without
a browser resize, including a return to a 4:3 menu. It never writes backing
dimensions, calls GL, multiplies by DPR or introduces its own game resolution.
Native `Window::setClientSize` still applies the requested SDL client and CSS
aspect. Windowed width800 CSS can display 856 samples in about 800x448.598 CSS;
that is uniform scaling, not a change in rendering or FOV. SDL's installed mouse
backend maps canvas-local CSS coordinates using separate logicalWidth/cssWidth
and logicalHeight/cssHeight factors. Actual game selection/alignment is manual.
Keyboard and held-key/Escape behavior are unchanged.

`include/lib/winapp.h` adds an optional diagnostic callback, installed by
`nfs3hp_main.cpp`. The first Glide swap after each mode request calls it while the guest VM lock
is still held, before presentation releases that lock. `web_video_modes.cpp/.h` reads the pinned Modern config,
automatic angle, main virtual/clip/UI rectangles and last global projection
coefficients. It writes no guest state. The last coefficients may belong to a
mirror or menu: logs explicitly say **snapshot**, not proven camera identity.
No per-frame hook, new projection matrix or generated-code edit is introduced.
Mode/capacity diagnostic strings in Renderer and the Glide bridge are updated.

## Native projection, clipping and HUD evidence

The read-only `scripts/modern_widescreen_evidence.py` checks accepted PE/DLL
fingerprints and generation provenance, decodes known complete instruction
ranges, checks semantic boundaries/constants and records the real 856 mode.
Its report is ignored at `local/video-856/final-projection-evidence.json`.

1. **Mode/viewport:** `sub_4be570` reads width/height from the native 40-byte
   driver row. `sub_4be5e0` builds separate projection and clip rectangles.
   In single view, **Frame Size Full, Centered** (bits0/1 clear), the main
   projection uses width W, virtual height `floor(3*W/4)` and y origin
   `(H-virtualHeight)>>1`. Clip remains `(0,0,W,H)`. At 856 this is virtual
   **(0,-81,856,642)**, clipped to the physical **856x480** target.
2. **Auto horizontal angle:** `sub_4dbc48`, called at `0x4be748`, calculates
   `clamp(2*atan(0.75*W/H)*180/pi, 90, 107)` and stores `0x55fecc`.
   `sub_4dbc94` selects that value for Automatic or fixed 75/90/105 degrees.
3. **Projection:** `sub_4dbcc0` halves the horizontal angle and derives virtual
   half-vertical angle `atan(0.75*tan(halfHorizontal))`; `sub_4bf260` derives
   focal scales at `0x56009c/0x5600a0`. Vertex projection reads those scales.
   The wrappers `4becd0`, `4bed20`, `4bed50` reach the same projection primitive;
   camera selection `4dbde0` uses the native Auto/fixed-angle selector.
4. **Projected clipping:** `sub_4bebe0` clamps the actual clip to physical driver
   dimensions. `sub_4bf1b0` stores left/right limits at `0x7d34fc/0x7d350c`;
   projected outcode comparisons `0x4bf469..0x4bf489` consume those limits.
   This establishes a dimension-dependent lateral clip, not every upstream
   world-sector/object culling decision. Missing geometry at side edges remains
   a specific manual acceptance risk. Existing `grClipWindow` is still ignored;
   no new scissor/coordinate convention was guessed. Mirror/partial-view clipping
   must be checked visually rather than claimed fixed by this task.
5. **HUD/mirror/UI:** `sub_485680` rebuilds six normalized layouts on selected
   dimension changes (`sub_448400`); its helpers derive X/Y factors from W/H,
   including `(4/3)/(W/H)` for horizontal normalized spans. At 856 the X factor
   is about **0.747664**; multiplying by 856 retains a 640-pixel reference span.
   The UI reference rectangle is **(108,0,640,480)**. Native mirror/cockpit and
   camera branches remain; no HUD/FOV patch is layered over them and no asset
   replacement is added. Their visible correctness is not established by the
   existence of those branches.

The Full/Centered + Automatic mathematical model gives:

| Physical mode | Horizontal coverage | Visible vertical coverage | Focal X / magnitude Y |
| --- | --- | --- | --- |
| 640x480 | 90° | about 73.7398° | 320 / 320 |
| 800x600 | 90° | about 73.7398° | 400 / 400 |
| 856x480 | about 106.43175° | about 73.7398° | 320 / 320 |

The virtual rectangle is a projection construction, **not a rendered 856x642
4:3 image subsequently cropped to fit the canvas**. Rasterization targets actual
856x480. Auto's larger horizontal angle compensates the virtual rectangle so
visible vertical coverage and pixel geometry stay the same while sides expand.
A ray x/z=1.2 maps beyond the 640 clip but inside the 856 clip in this model.
Fixed FOV or other Frame Size choices need not preserve this vertical coverage;
the port does not override those user settings. The model uses ideal math,
not bit-exact x87 emulation or proof that all renderers/cameras ran.

VEG's [official description](https://veg.by/en/projects/nfs3/) documents widescreen
and adaptive HUD as Windows patch features. The supplied `readme_en.txt` v1.6.0
notes call Automatic FOV H+, describe centered horizon and mirror proportions;
earlier notes describe height-based font sizing and HUD recalculation. These
external claims support investigating the existing path, not declaring our WebGL
implementation visually accepted. No Android/Vita implementation was copied.

## Persistence and remaining limits

The native selected dimensions still reside at `0x6fd1e4/e8/ec`, in the existing
0x20f0-byte config block. The writer, guarded native save points, config.dat
close snapshots and IDBFS restore gate are unchanged. There is no localStorage
override or new settings format. Merely leaving Graphics is not a new immediate
save point; see [800x600 persistence analysis](internal-resolution-800.md).
Check an actual config close and IndexedDB commit before reload. Retention of
856 is pending user evidence, not implied by name/Audio validation.

GetSystemMetrics' virtual 800x600 desktop is unchanged: its imported helper
`sub_4f9140` is separate from mode enumeration/client geometry. The native 856
row and active SDL size, not desktop metrics, drive this path. This is not a
claim that every future desktop-query consumer is compatible. Software
VirtualProtect remains unsupported, as do the existing PlaySound forms and fog/
large-texture limits. No new audible-quality or software-renderer claim is made.

## Technical verification and reproduction

Separate configuration: `build/web-modern-856`, `NFS_WEB_FLAVOR=modern-856`.
Use the [800 build commands](internal-resolution-800.md) with those two names
changed, retaining Release `-O3 -g2`, assertions 1, pthread/SIMD, approved local
caches and generated sources. Debug remains separate; no precision, stack or
clock options changed. The ordinary build script includes the video probe.

Results recorded under ignored `local/video-856/`:

- Compile/link PASS; new build has symbols. Existing pthread/memory-growth and
  large-package warnings remain visible.
- Video-contract probe PASS for 640/800/856, P8/RGB565 pitch, banks, suffix canaries,
  rejection/overflow, mismatched copies, real offscreen allocation/free and CPU
  transitions, both native-address/export aliases and read-only diagnostic callback.
  No SDL window, GL context, translated game or native mode transition is run.
- Controlled DOM fullscreen PASS for both fitting directions, 640→ 856→800→640
  changes while fullscreen without stage resize, unchanged backing, DPR changes,
  focus/held-key cleanup, Escape propagation and controls.
- 19 Python tests PASS, including three projection-model regressions: equal X/Y
  scale, retained vertical coverage, wider lateral clip, native centered UI,
  fixed-angle distinction and invalid inputs. Existing fixture ResourceWarning
  is retained. The separate pinned-PE evidence command also PASS.
- Configuration adapter, launcher coherence and runtime/package probes PASS.
  Runtime test verifies 972 assets / 478,688,189 bytes and pthread readiness;
  **game main is not invoked**. No new browser persistence transaction is tested.
- HTTP hashes/IDs/headers are checked without executing JS. The server validates
  all four artifacts before serving; the earlier 800 build remains intact.

```sh
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  scripts/modern_widescreen_evidence.py \
  --patch-directory local/web-data-modern \
  --generated build/modern-mode-selection/disassembly_modern \
  --output local/new-856-evidence.json
```

## Required manual Safari comparison

1. First pass the Done/reopen check in [mode selection](video-mode-selection.md),
   using **nfs3-modern-mode-selection-20261028T004747Z** at the main URL. In Advanced
   Graphics use **View Angle Automatic**, **Frame Size Full, Centered** for the
   comparison. Record all settings; do not change other graphics/camera choices.
2. At 640x480, start a race manually with a recorded car, track, weather/time and
   camera. Stay at the start, do not steer/move; capture the game image including
   HUD/mirror. Fixed terrain/horizon landmarks are better comparisons than AI cars.
3. Return to menus, choose 856x480x16 in Screen Size and repeat the same start and
   camera. Capture the same position. The wide view should add world coverage at
   both sides, preserve central object proportions/vertical framing, and keep the
   HUD, minimap, text and mirror coherent. Different camera/FOV/Frame Size or a
   moved car prevents a reliable comparison. No completed race is needed.
   Compare at equal **game-image height** (or normalize both captures to 480px
   high). The launcher's fixed CSS width scales 640 and 856 sources differently;
   equal browser screenshot widths do not imply equal pixel scale. Object
   width/height proportions and fixed landmarks are more useful than CSS size.
4. Check the usual chase and in-car views briefly; report which you actually
   checked. Look for missing side geometry, stretched cockpit/mirror, cropped
   text/HUD or UI selections offset from the pointer. Check controls and listen;
   counters do not establish audio quality.
5. Enter/exit fullscreen with the launcher. If convenient, keep fullscreen while
   returning to the menu and changing mode. Menus may request640x480; each source
   must keep its own aspect. Return to 800x600 or 640x480 and check framing/selection.
6. If testing retention, wait for a new config save/IndexedDB commit, reload and
   check Screen Size again. If no config write occurred, report that separately.

Return the **whole Download log**, paired 640/856 race images from the same camera/
position, a Graphics/Advanced settings capture and one fullscreen/returned-menu
image. Give car/track/camera and image/input/audio observations. No automation
will inspect those images under the current rule; provide your comparison too.
The log should correlate source/target/depth/viewport/drawing buffer/backing 856x480,
pitch 1712, preserved fullscreen backing and the later 4:3 transition. Native
projection snapshots should show config 856x480 and Auto about 106.43° when ready;
last global coefficients alone do not identify the race camera. A successful
build or correct canvas aspect does not establish wider world coverage.
