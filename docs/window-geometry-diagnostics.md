# Modern window geometry contract

This geometry state was saved and pushed as
**0f4cd84b4774dc599cd49b0c1274920276e8f7cb**, **Fix web window geometry and
preserve display aspect ratio**. Its tested artifacts remain preserved. The
subsequent active build is documented in [VirtualProtect contract](virtual-protect-contract.md);
the serving commands below identify this historical geometry artifact.

Investigation date: 2026-10-25. The preceding DirectSound/manual-validation
checkpoint is **7f1456557f732426bfde14b27469ad5f4e61eda0**, titled
**Fix DirectSound lifecycle and validate consecutive races in Safari**. Its normal
push to `origin/port-web` succeeded before geometry edits. Origin was verified as
`https://github.com/upupua-epops/nfs-recompiled-web.git`. The reviewed checkpoint includes
the actual DirectSound runtime files, headers, controlled test and documentation;
see [source/checkpoint review](directsound-lifecycle-diagnostics.md).

This geometry follow-up is being saved in the user-authorized checkpoint
**Fix web window geometry and preserve display aspect ratio**. No physics,
simulation clock, timer, audio, translator/CRT instruction, texture, Glide version,
persistence or performance optimization was changed. Modern remains the sole
active target at **http://127.0.0.1:8001/nfs3hp.html**.

## Confirmed problem, not just an unsupported-call warning

The supplied two manual audio-build logs contain six identical geometry requests
(two in the first log, four in the second): handle 0x2001d, insertion handle 0,
x=80, y=60, width=640, height=480, flags=0x14, returning FALSE. Those successful
manual races establish that failure was tolerated, not that the geometry API
was consistent. The previous [functional audit](modern-functional-audit.md) left
this as W1, an evidenced risk requiring a contract probe.

A **real Safari 26.2 / SDL3 / WebGL2 probe before the correction** now demonstrates
the inconsistency. This uses a synthetic application and the same window backend,
canvas CSS and pthread/proxy settings as the game, without game assets or game
main. Its explicit baseline mode reports a broken contract, not a validation pass.

| Operation | Requested | SDL logical | GetClientRect | Canvas backing | CSS display | ClientToScreen origin |
| --- | --- | --- | --- | --- | --- | --- |
| Before: create | 800x600 | 800x800 | 800x600 | 800x800 | 800x800 | 0,0 |
| Before: SetWindowPos | 640x480 at 80,60 | 800x800 | 800x600 | 800x800 | 800x800 | 0,0; FALSE/error 50 |
| After: create | 800x600 | 800x600 | 800x600 | 800x600 | 800x600 | 0,0 |
| After: SetWindowPos | 640x480 at 80,60 | 640x480 | 640x480 | 640x480 | 800x600 | 80,60; TRUE |
| After: CSS-only resize, following a request for 800x600 | unchanged game size | 800x600 | 800x600 | 800x600 | 400x300 | unchanged |

DevicePixelRatio was **2** in these Safari checks. Small fractional CSS rounding
(e.g. 600.000061) is allowed; it is not a game-resolution change.

Evidence, logs, binary-consumer metadata and captures are ignored under
`local/geometry-contract-us2pk4ty/`. The before build is
`nfs3-modern-geometry-before-20261025T192111Z`; its artifacts are preserved.

## Cause in the installed SDL backend and in our Win32 bridge

SDL 3.4.2's Emscripten CreateWindow implementation temporarily makes the intrinsic
canvas **1x1** to detect external CSS sizing. Our page has `width:800px;
max-width:100%; height:auto`. The temporary intrinsic square therefore measures
as **800x800**. SDL detects external CSS sizing and replaces the requested
window dimensions with that square. This was reproduced before the fix; it is
not an inference that a square canvas alone makes all rendering wrong.

Separately, GetClientRect returned an unconditional 800x600, ClientToScreen was
a successful no-op, and SetWindowPos always returned FALSE. Thus no single client
rectangle/origin tied the translated window to the SDL window. Renderer::present
already preserved the game texture aspect inside the backing surface; its
viewport math was not the cause and was not changed. Previously a 4:3 texture
inside the square backing could have extra outer letterboxing.

The old SDL_WINDOW_RESIZABLE flag also enabled SDL's browser-resize handler to
replace logical/backing sizes with responsive CSS dimensions. That confuses a
page-layout change with a new game client resolution. This backend path is
verified in installed `SDL_emscriptenevents.c:518..564`.

## Consumers verified against the pinned Modern executable

The instruction/call inspection reused the existing translation and checked the
local PE import addresses. No Android code or generated C++ was edited.

- `sub_4cd350` creates the main window at `0x4cd46e`. Its fullscreen branch calls
  GetSystemMetrics(0/1) at `0x4cd388/0x4cd39a`; these remain the existing guest
  virtual desktop 800x600. The other branch calls AdjustWindowRect at `0x4cd414`.
- `sub_4cdb10` obtains GWL_STYLE (-16) at `0x4cdb33`, calls AdjustWindowRect with
  no menu at `0x4cdb3f`, and calls SetWindowPos at `0x4cdb64`. It pushes 0x14 and
  ignores the result (the following LEA overwrites EAX). GetClientRect at
  `0x4cdb76` and ClientToScreen at `0x4cdb88/0x4cdb9a` then convert both corners.
  Their differences/origin are stored in `0x9f38e4/0x9f38e8` and
  `0x9f3d34/0x9f3d38`.
- `sub_4ec870` has the analogous sequence: initial client/corner queries at
  `0x4ecb88/0x4ecb9e/0x4ecbb4`, screen metrics for centering, style/adjust calls
  at `0x4ecc3e/0x4ecc4e`, SetWindowPos at `0x4ecc84`, and fresh client/corner
  queries at `0x4ecc9a/0x4eccb0/0x4eccc6`. It also pushes 0x14 and ignores the
  positioning return. These are distinct consumers; `0x533c10` is an import thunk.
- Other demonstrated geometry readers include `0x4ccf72/0x4ccf84`,
  `0x4cd535/0x4cd541`, and the software driver's `0xa631b8/0xa631db` and
  `0xa633ea/0xa63410`. Their existence does not validate the software rendering
  route or untested modes.

The supplied log does not carry caller PCs, so its six identical requests cannot
all be assigned dynamically to one of those two SetWindowPos sites. The recorded
game run after the correction logs the request/applied result and thread.
SetWindowPos ran on the SDL main/game pthread (`SDLmain=1`); DOM operations still
use the browser main-thread proxy. The canvas remains untransferred. No thread
architecture was replaced.

## Implemented browser equivalence and limits

The reference semantics are
[SetWindowPos](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos),
[GetClientRect](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getclientrect),
[ClientToScreen](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-clienttoscreen)
and [SDL_SetWindowSize](https://wiki.libsdl.org/SDL3/SDL_SetWindowSize).

- `Window` sets an explicit CSS aspect ratio from the **requested dimensions**
  before SDL's 1x1 detection, then restores/verifies the exact requested SDL client
  size after creation if external layout constrained it. The existing CSS display
  width/max-width policy is preserved; no fixed new game aspect is imposed.
- Browser windows omit SDL_WINDOW_RESIZABLE: responsive page resizing changes
  CSS presentation only. Programmatic game size requests still call SDL. Native
  builds keep their previous window flag; native SetWindowPos remains unsupported.
- SetWindowPos supports the demonstrated NOZORDER | NOACTIVATE (0x14) subset,
  optionally NOSIZE (1) and NOMOVE (2). It validates the handle and flags before
  changing state, rejects unsupported activation/Z-order/decorating/async flags
  with FALSE/error 50, invalid sizes with error 87, and invalid handles with 1400.
  SDL failure or an unapplied size returns FALSE/error 31 with diagnostics.
  Ignored parameters for NOSIZE/NOMOVE are genuinely ignored. NOZORDER means
  hWndInsertAfter is ignored, as required.
- Successful requests change the SDL client size and/or the **guest virtual
  origin**. They do not move the browser window, scroll/reposition the canvas in
  the document, raise a window or change focus. Returning TRUE means this explicit
  functional subset was applied, not full desktop Win32 behavior.
- GetClientRect validates the window and output, queries SDL and returns
  `(0,0,width,height)` with an exclusive bottom/right corner. Success preserves
  the prior Win32 last error. ClientToScreen adds the stored guest origin, with
  handle/null/overflow failure checks; e.g. `(640,480)` at origin `(80,60)` becomes
  `(720,540)`, still an exclusive corner.
- AdjustWindowRect keeps zero padding for the canvas window: no non-client frame
  is drawn. Null output and unsupported menu decoration fail explicitly.
  GetWindowLongA's existing effective borderless style and GetSystemMetrics'
  guest desktop remain unchanged. Other GetWindowLong indices or Windows APIs
  were not broadened. No GetWindowRect/ScreenToClient implementation was needed
  by this inspected sequence.

SDL logical client size, canvas backing and WebGL drawing-buffer size now agree
for the tested requests. The game texture/video mode remains chosen by the game;
the existing renderer still letterboxes if its aspect differs from the client.
CSS scaling is a separate final display step. DevicePixelRatio is recorded, not
multiplied into game resolution; the existing non-high-density SDL policy remains.
This task adds no fullscreen/desktop placement, arbitrary resolution, style/
notification or general WM_WINDOWPOS/WM_SIZE compatibility claim.

## Input coordinates

The installed SDL browser backend maps canvas-relative CSS pointer positions
using `window.w / cssWidth` and `window.h / cssHeight`. Keeping SDL's client size
stable while CSS scales preserves this mapping. A probe sends a **synthetic**
PointerEvent at 25%/75% of the CSS canvas; after scaling to 400x300, actual SDL
MOUSE_MOTION reports `(200,450)` for an 800x600 logical client. This exercises the
real SDL event handler/queue, not just a duplicated arithmetic formula.

It is technical coordinate evidence, not a trusted native-pointer or game-mouse
test. The game's existing incomplete DirectInput mouse-data bridge was not changed
or declared fixed. Keyboard navigation and SDL text/WM_CHAR handling are unchanged.
Guest virtual desktop coordinates are not CSS page/screen coordinates and must
not be applied as an extra DOM offset.

## Tests and actual Safari observations

`tests/web_geometry.cpp` and `web/geometry-probe.html` use a real SDL window and
WebGL2 context. CMake builds the standalone probe and the Debug build script
includes it. The final Release probe passed in **Safari 26.2**:

- Before/after requested/SDL/client/canvas/CSS comparisons above.
- Supported resize/origin, NOSIZE/NOMOVE, negative virtual position, preserved
  last error, invalid handle/null/size and unsupported-flag cases.
- Actual resized 640x480 drawing-buffer query and **four colored corner pixels
  read from the committed canvas**. This catches a stale worker/offscreen FBO,
  rather than trusting canvas attributes or a successful syscall alone.
- 800x600 resize, CSS-only resize preserving logical/backing dimensions, correct
  CSS aspect and the real SDL synthetic-pointer mapping.
- Borderless AdjustWindowRect and explicit rejection of unsupported inputs.

Result: **GEOMETRY-CONTRACT-TEST-PASS**; zero exit. The baseline result was explicitly
**GEOMETRY-BASELINE-BROKEN-CONTRACT-CONFIRMED**, not an earlier passing build.
The probe's canvas is cleared by SDL_Quit after completion; inspect the emitted
stage measurements and explicit assertions, not the empty post-exit canvas.

The actual **game main** also ran in Safari with the new ID and no recorded fatal
error: canvas 640x480, CSS 800x600, DPR 2. Real canvas captures show the menu without
the old square backing's outer letterbox. Native Escape opened the exit-confirmation
dialog; it was canceled. Native arrows changed the visible selection. No multiplayer
mode or race was activated; no full race or audible judgment was automated. These
observations cover startup/basic menus, not every selection path or entering a race.
Initial Start was a DOM diagnostic click, not a validated native click.

Fresh Debug and Release game builds/link succeeded and remain separate. Debug
DirectSound lifecycle, Modern API/real-PE, timer and PlaySound probes pass; the
last uses dummy audio and does not establish audibility. Packaged-asset and
launcher checks pass for the new Release build, including **972 assets /
478,688,189 bytes**. Runtime tests do not run game main. The data package is
unchanged; original/patch references and the previously validated audio build are
preserved. No tool was installed. Source changes after the checkpoint are limited
to window/geometry handling, its tests/configuration and documentation.

## Build, serving and manual check

Build **nfs3-modern-geometry-20261025T192733Z** is under
`build/web-modern-geometry` (Release -O3 -g2, assertions 1; existing MMX/FPU and
diagnostic settings preserved). Debug is separate under `build/web-modern-debug`.
The project server was identified by PID, command and checkout before each
restart; no unrelated process was stopped and port 8001 never changed.

```sh
python3 scripts/serve-web.py --directory build/web-modern-geometry
# Main: http://127.0.0.1:8001/nfs3hp.html
# Technical probe: http://127.0.0.1:8001/web_geometry_test.html
```

The server is already running with that explicit directory. The default older
performance directory remains preserved; use the explicit command for this exact
artifact. A later standard build receives its own new ID. Server/HTML/JS/WASM/data
coherence checks remain; no generated JS/WASM/C++ was edited manually.

The user subsequently confirmed that this exact build preserves display
proportions when resizing Safari. The supplied message summarizes a matching
page/server/WASM log, applied 640x480 client at virtual origin 80,60, no recorded
fatal errors and zero counted audio shortages. No new attachment path was
available for an independent file audit. This is not a manual completed-race
or listening validation. See [manual validation](manual-validation.md).

Checkpoint checks were repeated without replacing the manually tested artifacts:
eight translator regression tests passed using the existing local Capstone
environment; packaged-runtime/assets and launcher coherence checks passed for
this exact geometry build; existing Debug Modern API and controlled DirectSound
lifecycle probes exited successfully. Shell syntax and Git whitespace checks
passed. The initial default Python lacked Capstone and Node was not on PATH;
the checks were rerun with the already approved local Python and activated SDK,
without installing tools. Prior real Safari geometry-probe results above remain
separate from these Node/Python checks.

Remaining manual checks for this build:

1. Reload the main URL, verify the new ID, and start normally in Safari 26.2.
2. Check undistorted framing, full visibility of menu edges/text and selection
   highlights. Resize the browser narrower/wider: CSS should scale the picture
   without stretching it or selecting a new game resolution.
3. Navigate One Player, edit/confirm the name with actual keys and select car/
   course. Confirm RACE only after visually checking its highlight.
4. Enter the race and check HUD/framing and control response. Complete races and
   assess audio manually as desired; this build does not inherit the preceding
   audio build's race result. Download the log before reloading if anything fails.

## Remaining issues

- Browser resize proportions are manually confirmed for this build. Selection,
  race-entry, other image checks and audible evaluation remain separate;
  other resolutions, fullscreen, desktop Z-order/activation and full window-message
  semantics are not validated or supplied by this subset.
- 60 CRT instruction sites remain explicit fatal unsupported paths, with no NOPs
  or removed destinations.
- MEMFS saves/settings remain temporary. Persistence is not implemented.
- VirtualProtect remains A/P2: fake success and missing old-protection output;
  the demonstrated software-driver caller ignores the result. No active Glide
  dependency was demonstrated and the API was not changed.
- PlaySound retains its resident async PCM subset; broader sound/3D/conditional
  DirectSound modes, including the existing SetCurrentPosition assertion, are not
  declared compatible from this run. The prior two-session listening result stays
  attached to the audio build.
- Dangling HUD menu references, required-versus-probe file-error context and sticky
  intro phase labels retain the audit's earlier limitations; none was hidden here.
