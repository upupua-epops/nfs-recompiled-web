# Aspect-preserving launcher fullscreen

The later [856x480 candidate](widescreen-856.md) extends CSS fitting to the active
canvas aspect and observes source-size changes while fullscreen. The 4:3-only
details and user validation below describe this earlier fullscreen artifact;
they do not establish acceptance of wide gameplay or fullscreen transitions.

## Current validation rule and status

Until the user changes the rule, **do not launch the game or open/automate a
browser**. Do not use WebDriver, screenshots, visual inspection or automatic
navigation. Builds, technical tests outside a browser and read-only artifact
HTTP checks are allowed. Prepare the build/server, provide manual steps and wait
for user evidence before claiming browser behavior validated. Historical Safari
automation commands elsewhere in this repository are not current authorization.

User-tested build: **nfs3-modern-fullscreen-20261027T182458Z**.
Directory: `build/web-modern-fullscreen`.
URL: **http://127.0.0.1:8001/nfs3hp.html** (now serves the separate
[856x480 candidate](widescreen-856.md); this exact artifact is preserved).
Status: **user-confirmed fullscreen entry/exit and image appearance in Safari**.
The supplied log summary reports four entry/exit cycles, backing 640×480, CSS
800×600 windowed / 1080×810 fullscreen, focus-loss key cleanup and no fatal error.
The portrait display explains the black bands. No raw log was separately attached
for an independent audit. This does not establish a completed race or that Escape
has no effect on the game menu; that interaction remains unverified. See
[manual validation](manual-validation.md).
No game or browser was launched during this implementation. The prior manually
validated persistence artifact remains intact in `build/web-modern-storage-final`;
its acceptance does not transfer to this candidate. Existing Debug artifacts
remain separate and were not overwritten.

The [graphics audit](modern-graphics-audit.md) is the baseline. This task does
not change game resolution, requested modes, framebuffer/viewport, shader,
physics, clocks, audio or persistence. It does not enable HD, 1024×768 or real
widescreen. Keep the current 640×480 race selection for this test. The known
800×600 CPU-buffer capacity limitation remains. All 60 unsupported CRT sites
are deferred with fatal diagnostics retained; Credits → More stays low priority
and explicitly deferred. This fullscreen milestone and its prior analysis/tests
were subsequently saved/pushed as **437b910**, **Add fullscreen support with
preserved aspect ratio**, before the separate 800x600 work.

## Source changes and contract

- `web/shell.html`: one existing canvas inside `game-stage` and `game-shell`;
  persistent launcher toolbar, fullscreen status, Enter/Exit fullscreen and
  Focus game controls. Start/audio/log download remain accessible in fullscreen.
  Diagnostics/local-save controls are in an expandable panel inside the same
  fullscreen subtree. Storage messages and errors remain available; no storage
  logic or file schema changed. An overflowing toolbar scrolls independently.
- `web/fullscreen.js`: standard capability detection, synchronous user-activation
  request, actual-state handling, bounded diagnostics, CSS fitting and focus/key
  cleanup. No generated JS/WASM is edited.
- `cmake/Web.cmake`: injects this source into the configured shell and tracks its
  dependency. Build metadata still identifies HTML/JS/WASM/data coherently.
- `scripts/check-web-fullscreen.cjs`: controlled DOM/controller tests outside a
  browser. `check-web-launcher.cjs` receives the minimal mock attribute support
  needed by the new button; its existing build/storage gates are preserved.

The controller requires `document.fullscreenEnabled`, `requestFullscreen` on the
wrapper and `document.exitFullscreen`. An unavailable standard API leaves the
button disabled with an explicit message; it does not pretend to enter
fullscreen or use a platform-specific legacy fallback. The [standard API](https://fullscreen.spec.whatwg.org/)
is the design target for Safari, Chrome, Edge and Firefox; actual browser/version
behavior is unvalidated here. A real trusted button activation calls the request
directly, before any await, timeout or worker proxy. Programmatic `.click()` is
rejected. Pending requests disable the button; promise rejection, synchronous
exceptions and fullscreenerror are reported without discarding the original
error text. The actual fullscreenElement, not a requested flag, determines state.

### CSS geometry is separate from game geometry

The wrapper, **not `#canvas`**, is the fullscreen element. The toolbar uses at
most 40% of its height and stays scrollable; the remaining stage fits the actual
canvas CSS rectangle to **4:3**, centered against black, without cropping. It
uses fractional CSS sizes to preserve the ratio in portrait/small windows.
ResizeObserver and window resize notifications refit only that CSS rectangle.
Exiting restores the canvas's previous inline width/height; the game's own
aspectRatio style is untouched. The same canvas/context is retained.

The controller never sets canvas width/height attributes, reads or multiplies
by DPR to size them, requests a game video mode, calls SDL fullscreen, or calls
GL/setViewport. In the installed SDL 3.4.2 source, the global fullscreen handler
matches the fullscreen element ID to its canvas ID. Our distinct wrapper avoids
that match. SDL resize handling also has no RESIZABLE/HIGH_PIXEL_DENSITY window
flag in this port. This is source-level evidence for separation, not a substitute
for the user's backing-size/visual checks in Safari.

### Escape, focus and held controls

There is **no fullscreen Escape handler that requests exit, suppresses the key,
prevents its default action, or synthesizes a game cancel/pause**. Escape belongs
to the browser's normal fullscreen handling. Native Escape down/up is observed
only for bounded diagnostics around fullscreen; outside fullscreen the original
game cancel path is left in place. If Safari delivers the same Escape to the
engine, whether it also cancels/pauses must be observed manually before choosing
any different policy. Do not report that interaction fixed just from these tests.

The controller remembers only codes for keydowns delivered to the canvas, plus
Escape while fullscreen. On canvas/window blur, hidden page or fullscreen state
transition it clears the tracked set and dispatches **keyup only** for still-held
entries through the existing DOM-to-SDL route. It never synthesizes keydown,
WM_CHAR or writes game state. Clearing before dispatch makes repeated cleanup
idempotent. Only counts/reasons are logged, not typed names or global key traces.

This follows the installed backend: Emscripten_HandleKey maps event.code and
queues SDL key events without an isTrusted rejection; Window::getMessage turns
KEY_UP into WM_KEYUP and creates WM_CHAR only for keydown. Native SDL window blur
also resets its keyboard. Delivery/ordering in an actual worker/browser and the
engine's reaction remain manual acceptance items. A late real keyup can follow
cleanup; SDL's key-state handling filters a redundant release.

Keyboard events in launcher controls stop before SDL's global window listener
so Enter/Space/Tab activate the launcher UI rather than game actions. Their
native browser default is retained. Escape is explicitly excluded from that
filter. On confirmed fullscreen change, the canvas is focused without scrolling
only when the document is visible and has focus. Focus game is available for
manual recovery; background pages do not steal focus back from other apps.

## Technical checks performed

Local outputs are ignored under `local/fullscreen/`:

- Release build: compile/link PASS, `-O3 -g2`, assertions 1, existing pthread/SIMD
  and graphics flags. No precision/stack/clock changes; existing Debug is separate.
- `check-web-fullscreen.cjs`: PASS for missing capability/methods, trusted vs
  programmatic activation, direct call ordering, overlapping request rejection,
  enter/exit, synchronous/asynchronous failure, 4:3 wide/tall fitting, DPR
  independence, previous CSS restoration, focus/background behavior, held-key
  release/idempotence, Escape propagation and toolbar-key routing. Fake backing
  setters and GL access throw to detect accidental internal-size/context work.
- `check-web-launcher.cjs`: PASS for build guards, deferred storage readiness,
  versioned URLs and retained error/warning diagnostics. Simulated DOM only.
- `check-web-build.cjs`: PASS for WASM runtime initialization without calling game
  main, pthread pool and 972 original/derived assets (478,688,189 bytes), pinned
  binaries, install.win and writable MEMFS. This does not run the game.
- Artifact metadata/HTTP checks and `git diff --check`; no browser automation.

Reproduce the controller check with the existing SDK Node:

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
node scripts/check-web-fullscreen.cjs
node scripts/check-web-launcher.cjs build/web-modern-fullscreen
node scripts/check-web-build.cjs build/web-modern-fullscreen
```

Serve only on the fixed port, after verifying the identity of an occupied
project server before replacing it:

```sh
python3 scripts/serve-web.py --directory build/web-modern-fullscreen
# http://127.0.0.1:8001/nfs3hp.html
```

The prior persistence directory can be served again with the same script and
port if needed; never change the port or stop an unrelated process. No runtime
resources or existing storage need deletion for this feature.

## User-only Safari acceptance steps

1. Reload the main URL and confirm **nfs3-modern-fullscreen-20261027T182458Z**.
   Start the game yourself and reach a safe menu. Keep the current resolution;
   do not choose 1024×768 or visit Credits → More. Click Focus game once to log
   a baseline with the initialized game's backing size (normally 640×480).
2. Click Enter fullscreen with the mouse. Expect the whole 4:3 image, centered
   with black unused space, no stretched/cropped logo or controls, and the
   launcher toolbar available above it. Try menu navigation and mouse selection;
   verify the hit positions match the image. Expand Diagnostics and local saves
   and ensure the image refits without losing its proportions or hiding Exit.
3. Use Exit fullscreen once. Expect normal page layout, the same running game
   state and responsive controls. No reload/restart should be needed.
4. Re-enter and press Escape **once**. Expect browser fullscreen to exit. Report
   exactly whether the game stayed in the submenu, went back or paused; do not
   assume browser Escape and engine Escape are separated. In windowed mode,
   verify normal game Escape cancellation still works in a safe submenu.
5. Resize the window narrow and wide, then re-enter fullscreen. Check the entire
   image remains 4:3 and selection/focus still works. Check no arrow/control keeps
   repeating after release and after using the toolbar or switching away/back.
   If focus is lost, try Focus game and report whether recovery was necessary.
6. If testing in a race, start/drive it yourself and check the same framing and
   control release. A complete race is not needed for this fullscreen check.
   Never change physics/timing or complete races through automation.

Return **Download log after the enter/exit/resize sequence**, two user-taken
captures (windowed/fullscreen showing the entire image and toolbar), and a short
report of Escape's exact game action and any stuck/lost controls. The log's
`[fullscreen]` records include actual fullscreen state, CSS/backing sizes, DPR,
focus, cleanup counts and resize notifications; Download log adds a final sample.
Across display-only transitions the backing dimensions should stay unchanged
once the game is initialized, while CSS dimensions may vary at 4:3. Normal game
startup can change 800×600 to 640×480 before this baseline, which is not caused
by fullscreen. If any transition changes backing size or loses/crops the image,
exit fullscreen and keep that log/capture before reloading. No browser behavior
or gameplay acceptance beyond the specific manual report above is claimed.
