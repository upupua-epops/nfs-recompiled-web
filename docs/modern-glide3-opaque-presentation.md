# Black sky band: opaque window presentation

## Real race evidence

Input: the user's manual race log
`nfs3-glide3-game-preview-20261031T164332Z-browser-log.txt`, SHA-256
`84b430cfa7232883cd57be7524cbf9102e46bc7649ed19af611ec26e2b93d803`.
The version2 capture is complete, with no unsupported states or truncated CPU
rejections: 2,048 submitted/WebGL draws, zero CPU culls, four readbacks and three
retained operations affecting the selected pixels. The automatically selected
points are (330,88), (433,88), (536,88), in the persistent zero-alpha band.

| Stage | Evidence at all three points |
| --- | --- |
| Guest target clear, diagnostic FBO3 | RGB120,182,239; alpha0; full 640x480 scissor, all color writes enabled |
| Remaining 2,048 draws | None covers these points; no later RGB/alpha overwrite |
| Native front-to-SDK intermediary copy, FBO3 to FBO2 | RGBA120,182,239,0 unchanged |
| SDK intermediary-to-default copy, FBO2 to physical default | RGBA120,182,239,0 unchanged |
| Final comparison | Zero differing RGB pixels and zero differing alpha pixels |

The seed and traced frame keep the same RGBA at those points. The exported
opaque RGB image shows blue sky where the user sees the black band. The actual
borrowed context reports **alpha:true, premultipliedAlpha:true**. This is the
first verified measurement of those attributes in the integrated preview.

For these pixels, the trace rules out black source color, a later black
overwrite, a failed framebuffer copy, and an alpha/depth rejection of a
covering primitive. They contain the native clear's correct sky RGB and retain
its zero alpha through publication. No covering draw exists to reject. This is
not a claim about every pixel, culling rule or primitive in the scene.

## Native contract and root cause

The pinned Modern driver SHA-256 is
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
Read-only disassembly of the DLL confirms THRASH_clearwindow at original
0x60002860 (guest0x01002860):

```text
60002860 push dword ptr [6000fcb0]  ; depth
60002866 push 0                     ; alpha
60002868 push dword ptr [6000fcac]  ; color
6000286e call dword ptr [60011030]  ; grBufferClear function slot
60002874 ret
```

Alpha0 is therefore a real, unconditional argument of the driver's clear; it
must not be changed to alpha255 to hide the symptom. The game presents a normal
opaque desktop window. Guest texture/framebuffer alpha implements internal
graphics operations, not desktop-window transparency.

The standalone WebGL backend requested alpha:false, but the integrated route
borrowed SDL3's context without overriding its default alpha_size8. SDL's
Emscripten backend converts that into alpha:true. Consequently guest framebuffer
alpha leaked into page composition. A zero-alpha background made the correct
sky RGB disappear against the canvas background. This is a window/context
contract mismatch, not a need for more sky triangles or another clear.

The primary [WebGL context-attribute specification](https://registry.khronos.org/webgl/specs/latest/1.0/#WEBGLCONTEXTATTRIBUTES)
distinguishes page composition alpha from internal framebuffer operations.
Premultiplied composition also requires consistent color/alpha; raw GPU RGB
readback alone does not prove the displayed color when page alpha is enabled.
No claim about undocumented nGlide implementation details is needed for this
fix, nor is a Windows visual-parity claim made.

## Controlled Safari reproduction

Isolated probe **nfs-glide3-frame-capture-composition-20261031T171000Z** repeats
the captured clear and the two RGBA8 copies in two contexts. The only relevant
creation difference is canvas alpha:true versus alpha:false; both request
premultipliedAlpha:true and preserveDrawingBuffer:true. No game is run.

| Observation | alpha:true (old integration) | alpha:false (required window) |
| --- | --- | --- |
| Guest RGBA8 sample | 120,182,239,0 | 120,182,239,0 |
| Physical default sample | 120,182,239,0 | 120,182,239,255 |
| Actual Safari compositor screenshot | Black | Blue |

One screenshot of this technical A/B page was taken, not a race screenshot.
Its decoded centers are RGB0,0,0 versus RGB119,174,231; the screenshot color
encoding differs from GL readback, so those encoded screenshot values are not
used as an exact shader-color oracle. Both GPU RGB samples remain exactly
120,182,239. The source-over-black Canvas2D readback returned blue for **both**
contexts, illustrating why it cannot replace the actual compositor observation.
This reproduction demonstrates the old failure and the opacity correction on
the current Safari implementation without a synthetic change to game colors.

## Minimal correction

`experiments/modern-glide3/game_preview.cpp` requests
`SDL_GL_ALPHA_SIZE=0` immediately after SDL_Init, before either DirectDraw or
Glide creates the shared window context. Failure is explicit. This is scoped to
the experimental executable; shared Window/Renderer code and the functional
main route are unchanged.

`webgl_device.h::attachSDL` queries the **actual** borrowed WebGL context on the
browser thread once, logs its attributes and rejects an unverified/alpha-bearing
canvas. It does not issue another per-draw query or alter context leases.
The default window has no compositing alpha; guest RGBA8 FBOs, source textures,
alpha test/blending, depth, fog, clears, shaders and drawing order are unchanged.
This also preserves destination-alpha operations on our explicit guest FBOs.

## Tests, build and remaining validation

Build: **nfs3-glide3-game-preview-20261031T165638Z**.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T165638Z/nfs3hp.html>

The real-DLL raster probe now also calls THRASH_clearwindow and THRASH_pageflip
with the captured sky color. It asserts exact guest RGBA120,182,239,0 and
opaque-canvas RGBA120,182,239,255. It adds no shader override or extra production
clear. Existing five native-quad cases remain unchanged. The standalone
capture/compositor probe retains coverage, alpha/depth, masks, blending, state
restoration and bounded-readback checks.

83 Python/native tests and the strict temporary-launcher Node regression pass.
Real-DLL GPU regression `nfs-glide3-opaque-regression-20261031T165400Z` passes
pattern, contracts, query-contracts, tmu-reuse, serialized-state, dispatch-scope
and menu-sequence (all isolated probes, not game menu input). It retains 40
normal, 29 ARGB1555, 42 ARGB4444, 19 line, 15 fog and five native-quad checks,
plus LFB, opening/cleanup, depth, state/context leases and the new
`DRIVER-OPAQUE-SKY-PASS` real-DLL clear/publication test.

An initial165006Z Start-only run observed100 seconds of real movie/LFB activity,
with successful context attachment/opening, visible/focused page, no persistent
storage and no recorded fatal markers. It did not navigate menus or start a
race. Final165638Z adds the full actual-attribute record to Download log (the
initial revision only wrote that detail to the browser console); the opacity
check itself is unchanged.

The final165638Z Start-only run confirms the real borrowed context reports
**alpha:false** (premultipliedAlpha:true, preserveDrawingBuffer:true), opens
640x480 and performs movie/LFB startup activity during ten observed seconds,
without recorded fatal markers. The page is visible/focused, storage is
temporary, and no game input/menu navigation/race was performed. Five final
artifact hashes and 289 source fingerprints match the staging manifest; HTTP
checks pass on port8001. Packed data and all four main-build hashes remain
unchanged. No real-race visual result is claimed from this startup check.
The probe is not a race or a Windows scene comparison.

The user should manually start a race in the new preview, look at the same sky
area and download the log. A short stationary check is sufficient. Report whether
the black band disappeared. No full race, timing repetition, marker or console
is needed. Capture sky frame remains available, but another capture is not
required unless the band persists. The visual result in the real race remains
pending the user; the technical root cause and its isolated correction are
demonstrated.

Vegetation/cable borders, shadow rectangles/halos and mirror-car transparency
remain separate open issues; no automatic claim that window opacity fixes them.
No physics, clock, FPS, resource, save, main URL or delivery-context optimization
changes. All pending work is retained; no commit or push.

## Subsequent user validation of165638Z

The user manually confirms that the black sky band has disappeared in
**nfs3-glide3-game-preview-20261031T165638Z**, and reports alpha:false in the log.
This validates the sky correction in that tested scene. It does not establish
that vegetation/cable halos, shadows, mirror-car transparency or menu overlays
are fixed, nor Windows visual parity for other scenes.

The supplied final observer values are19.83868018 valid real seconds and
19.8125 simulation/HUD seconds. Independent division gives
**0.9986803466882643**, a deficit of0.02618018 seconds (-0.1319653312%).
The recorded endpoint tolerance0.003113615371 is ±0.3113615371%, giving a
normal-clock comparison interval[0.996886384629,1.003113615371]. The ratio lies
within that interval. This sample provides no evidence of accelerated simulation
clock speed. It is not a validation of every physics, motion or animation path,
nor uniform frame pacing. No timer, physics or FPS-limit change is justified.

The log became readable after the user supplied it again; independent analysis
confirms the fresh final world-clock summary and actual alpha:false. The
separately sampled displayed-HUD interval is19.81755981 real seconds and
19.796875 game seconds, ratio0.9989562381 within tolerance0.003700257691.
The world observer's current-lap field is not that separate display sample.
See [transparency follow-up](modern-glide3-transparency-followup.md) for the
latest17 witnesses and their limits. No other graphic fix is inferred.
