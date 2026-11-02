# Modern Glide3 normal initialization and presentation

Build **nfs-glide3-normal-20261030T005601Z**, technically tested in Safari 26.2.
The real translated **THRASH_setvideomode returns 1**, followed by textured GPU
tests and presentation through the real controller. No game entry is executed;
this is not a game frame, Windows screenshot parity or an audible validation.

## Separate previews

- Normal initialization plus pattern:
  http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-normal-20261030T005601Z/index.html?mode=pattern
- Normal initialization and full restore only: same page with ?mode=driver.
- Direct context/FBO tests: ?mode=contracts.
- Preserved historical fixture and its 29 samples: ?mode=fixture.

All use Start probe and Download log. The functional game at
http://127.0.0.1:8001/nfs3hp.html remains the unchanged
**nfs3-modern-texture-clamp-20261029T025113Z**. The four functional artifacts are
verified by hashes over HTTP. The existing server on 8001 is retained. Reference
resources and saved preferences are untouched. Preview IDs/metadata/compiled C++
and JS/WASM/symbol fingerprints are checked separately from the parent server ID.

## Windows evidence and precision contract

The exact read-only THRASH 1.3.0 and nGlide 1.05 binaries remain pinned to the hashes
in [windows-graphics-parity.md](windows-graphics-parity.md). The nGlide SHA256 is
`87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6`.
scripts/glide3_precision_reference.py independently checks 37 native instructions
and numerical constants. No Windows wrapper code is executed, translated into
our runtime, or copied as implementation code.

| Layer | Established evidence | What it does not establish |
| --- | --- | --- |
| Requested mode | THRASH enumerates a logical 16-bit mode; grSstWinOpen receives ARGB color format 0, which specifies channel convention, not a 565 framebuffer format | Logical mode labels are not physical wrapper storage |
| Color storage | nGlide 100052e4/10005308 pass format 21 to two CreateRenderTarget calls at vtable 0x70: A8R8G8B8 | Not proof of 565 output quantization or an HDR/float render target |
| Dither | grDitherMode export 100010a5 jumps to 100116b0. Modes 1/2 both call SetRenderState(DITHERENABLE=26,TRUE); 0 calls FALSE. Requested enum is cached separately at 13261ed0 | No independently selected 2x2/4x4 software Bayer matrix; no measured Windows GPU pattern |
| Calculation | Native x87 math stores transformed values into float fields; D3D performs subsequent shader/raster operations | An 8-bit color target is not 8-bit arithmetic, nor proof of a particular Windows GPU's rounding |
| Depth storage | Wrapper allocation selects D24S8(75) or D16(80) based on a runtime flag | We have no capture proving which branch a particular Windows machine selected |

The API-format/render-state interpretation follows Microsoft's
[D3DFORMAT](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dformat),
[CreateRenderTarget](https://learn.microsoft.com/en-us/windows/win32/api/d3d9/nf-d3d9-idirect3ddevice9-createrendertarget)
and [render states](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3drenderstatetype).
The author's [general nGlide FAQ](https://ww.zeus-software.com/downloads/nglide)
also describes 32-bit rendering; this current FAQ is corroboration, not a
version-pinned substitute for inspecting the supplied 1.05 DLL.

The selected backend contract uses **linear RGBA8 storage**, highp shaders and
explicitly normalized float vertex depth. grDitherMode retains 0/1/2, and maps
0 to glDisable(GL_DITHER), 1/2 to glEnable(GL_DITHER) for every draw/clear snapshot.
It does not ignore the request, reduce colors to 565, add random noise or invent
a visible Bayer pattern. The two enabled enum values collapse only because the
exact Windows wrapper collapses them to the same native boolean. Requests for
another framebuffer-precision profile remain unsupported rather than inheriting
this policy by assumption. A Windows D3D9 dithering pattern and a Safari GLES
pattern are implementation dependent; equivalence of their final pixels remains
unmeasured. An unchanged integer-color sample does not prove dithering is absent.

The experimental depth attachment now uses **DEPTH_COMPONENT24**, validated as
24 actual bits after allocation. This represents a supported Windows depth branch
without inventing stencil behavior; the driver subset uses no stencil calls.
The earlier 16-bit attachment is retained in historical artifacts. Storage 24 is
separate from the currently supported 16-bit logical depth input/range.

## Correct depth mapping, not W aliased to Z

The exact nGlide Z path multiplies input by **2^-16**, not 1/65535. This corrects
the earlier probe's normalization. Clear depth uses the same 16-bit input scale.
New GPU equality tests distinguish 65535/65536 from 1. The original 29 color tests
retain their expected results; that oracle alone could not detect this error.

The actual nGlide triangle function is exported via 100011d6 -> 1001db30. Its
WINDOW/Q, zero-bias W branch starts at 1001e800 and:

1. Keeps a per-context scale S, initialized to 1 at opening.
2. Unless the first Q is 65536, updates S to max(S,Q0,Q1,Q2); S>10 resets to 1.
3. Uses `(S-Q)/(S*1.7999999523162842)` for the supported zero-bias path.
4. Handles Q=65536 with the exact sentinel 0x3f7fff00 =1-1/65536.
5. Applies the in-band coordinate depth clamps seen in the wrapper.

The backend computes and stores the normalized float per vertex before GPU
submission, avoiding an extra perspective interpolation of depth. Texture
perspective and screen-affine color remain separate. The current W subset
requires finite positive Q, WINDOW coordinates, zero bias and Y in [-2048,2047].
Other coordinate/bias modes fail explicitly. Modes 3/4 are not advertised as
supported. The scale is reset with the owning pipeline/context and persists
across draws/clears as in the inspected path. It is not the hardware Voodoo
floating-depth representation and is not a generic replacement for all Glide W.

## Coherent normal initialization

Implemented or completed related contracts:

- grDitherMode: actual native-enable mapping and retained enum.
- grFogColorValue: retain full ARGB state while Fog OFF remains OFF; active fog
  is still an explicit unsupported request in this experimental renderer.
- guGammaCorrectionRGB: typed three-float stdcall; exactly (1,1,1) is the identity
  mapping and is retained. Other gamma values fail explicitly. This is not a
  generic ignored gamma function or a claim about external display/config ramps.
- grDisable(AA_ORDERED): retains disabled AA in the non-MSAA context; enabling
  AA is unsupported. Mipmap-dither registration retains its previous contract.
- grDepthBufferMode: distinct reference Z/W behavior, enabled only for the
  established window-coordinate subset.
- grSstWinOpen establishes the relevant **documented opening defaults**: back
  buffer, full clip rectangle, alpha reference 0, ONE/ZERO blend and supported
  initial states. These follow primary Glide gsst.c assertDefaultState and
  clearBuffers; they are not harness memory writes. Unsupported default combiners
  remain unset until the driver supplies a supported combination.

Observed actual controller flow:

```text
real DllMain ->1; THRASH_init ->1
THRASH_setstate(25,owned-preview-window)
THRASH_setvideomode(index1,2 color buffers,1 aux)
  real 640x480 context; viewport
  combine, layout, culling, filter, alpha, sole-level mip state
  dither4x4, fog off/color, clamp, identity gamma, zero biases
  W depth, LEQUAL, depth writes
  return 1; supported draw state ready
```

The normal pattern no longer opens a context, installs the vertex layout or
injects initial fog/blend/depth/combine state itself. For the retained Z/point/
cull-off 29-sample scenario, it selects those three scenario choices using real
THRASH setters **after successful normal initialization**. Its other state
transitions are the existing test cases, not substitutes for initialization.
The historical fixture remains separately labeled and separately executed.

## Presentation and lifecycle

THRASH_pageflip calls grGet(PENDING_BUFFERSWAPS), then grBufferSwap. We expose
zero **deferred Glide swap commands** because swapping submits synchronously;
this is not a GPU-completion or browser-compositor measurement. Output size and
guest buffer validity are checked; unavailable providers do not fabricate 0.

grBufferSwap rotates the actual front/back images, blits the new front to the
opaque canvas drawing buffer and checks GL errors. The supported 0/1 interval is
retained/logged; the browser controls display cadence. No precise refresh wait,
unrestricted immediate display or compositor/monitor presentation is claimed.
Clipping of later draws does not crop presentation. Depth remains the owned
shared attachment. Front and default-framebuffer reads verify the copy.

The lifecycle test initially attempted to reopen after THRASH_restore without
reinitialization and correctly got 0. Native inspection established that restore
closes video, closes its semaphore and shuts down Glide. The test now follows
both actual contracts, without changing native code or forcing a return:

- THRASH_setvideomode(0,0,0): returns 0 as the native close-only request, releases
  video, keeps the controller initialized; normal setvideomode can reopen.
- THRASH_restore: full shutdown; actual THRASH_init is required before reopening.

Three normal openings yield distinct context tokens and ready state. Texture,
program, buffer and FBO resources retire before closing. Partial-allocation
failure injection and invalid-open tests remain separate direct technical tests.
Main-browser-thread ownership and no claimed context-loss recovery remain.

## Technical results

Actual Safari 26.2 results in this build:

- Normal setvideomode returns 1, and native close/restore paths complete.
- **40 GPU samples pass after normal initialization**, including all 29 previous
  expectations without alteration, plus W/Z and dither checks.
- The separate old fixture still passes its 29 samples.
- W occlusion deliberately uses a Z ordering that would produce the opposite
  color if W were accidentally mapped to Z.
- W-sentinel / Z equality confirms 65536 normalization in the actual GPU path.
- Independent Z threshold planes bracket both constant-Q W depth and the
  mixed-Q/S=4 interpolation (approximately 0.25520834 at the selected pixel).
- Dither 0/1/2 retain requested values; glIsEnabled(GL_DITHER) matches the Windows
  boolean mapping. RGB 128,64,32 remains 128,64,32 in all three integer samples,
  without 565 quantization. This does not measure Windows driver dithering.
- Native pageflip copies red to both the front and canvas drawing buffers.
  Blended front RGBA 128,128,255,128 becomes 128,128,255,255 in the opaque canvas.
- GPU object deletion checks and repeated normal openings pass. Direct context
  tests still verify all three experimental modes, partial cleanup and retry.

61 Python tests pass, including native CPU precision tests and the pinned
Windows audit. Eight Node/WASM harness modes pass (two expected fatal no-device/
unsupported-query boundaries). Existing API, memory-protection and configuration
probes pass with unchanged shared runtime/archive hashes. No deferred CRT
instruction was executed, removed or converted to a NOP.

## Provisional limits and next step

The configured 16 MiB TMU budget and maximum texture **edge 256** remain provisional
backend decisions. They are not measured VRAM, a 256-object table or limits of
Modern Patch. Driver discovery, talloc/tupdate, descriptor sizing and range
checks retain the same coherent subset and bounded uploads. The current pattern
uses 2x2 RGB565. Larger sizes/formats require expanding these related contracts
together; the normal-mode success must not freeze the probe policy as a fidelity
ceiling.

No missing contract remains in this tested normal initialization path. The
renderer still explicitly rejects active fog, nonidentity gamma, ordered AA,
unhandled depth/bias/coordinate modes, other upload formats, general partial
updates and mip chains. None is declared compatible from the initializer result.
The first unsupported contract in an actual game frame is **not yet observed**.

Recommended next minimum: extend this real-driver pattern to the controller's
ARGB1555 texture path (native format 3), checking transparent texels and alpha
test/blend results while keeping RGB565 and normal initialization as regressions.
Do not replace the main driver or claim Windows visual parity on that basis.

## Sources, artifacts and reproduction

New: experiments/modern-glide3/precision_contract.h,
scripts/glide3_precision_reference.py, tests/glide3_precision_contract.cpp and
this report. Updated: experimental draw_contract.h,draw_pipeline.h,draw_api.h,
draw_api_impl.h,draw_probe.h,loader_harness.cpp,webgl_device.h,contracts.json and
preview.html; scripts/glide3_harness.py/check-modern-glide3-preview.py; native
draw-contract tests and test_modern_glide3.py; documentation links/validation log.
Shared game runtime, functional renderer, resources and saves are unchanged.

Generation: build/modern-glide3-normal-generation-v1. Compilation/link:
build/modern-glide3-normal-wasm-v1, O2/g2, pthread/SIMD, SDL3, ASSERTIONS=2, Werror.
No SDK/generated C++/JS/WASM edits or tools/dependency installation. The existing
pthread+memory-growth warning remains; no performance tuning is attempted.

```sh
local/modern-tools-py313/bin/python -B -m unittest discover -s tests -p 'test_*.py'
node scripts/check-modern-glide3-harness.cjs build/modern-glide3-normal-wasm-v1
python3 -B scripts/check-modern-glide3-preview.py --id nfs-glide3-normal-20261030T005601Z
```

Use the SDK environment and local caches as in the preceding reports. Generate
into a new ignored directory; configure the experimental CMake project with the
pinned input, explicit shared core and build ID; stage through the existing
hash-checking script. The preview manifest records compiled inputs and artifacts.
No commit/push is performed and all preceding pending work is preserved.

Ignored evidence: local/glide3-feasibility/normal-windows-reference.json,
normal-results.json, normal-*-summary/build/test logs and context/<build>-*.log/json,
including symbolized traces. No further user manual test is required for this
technical gate. No browser game/menu/race interaction or repeated screenshots
were used.

Primary API references also include [Glide3 opening defaults](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/gsst.c)
and [D3D depth modes](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dzbuffertype).
The Windows wrapper uses a custom W transform with ordinary D3D Z enabled,
not D3DZB_USEW. The numeric constants and control flow come from the exact local
binary; a Windows GPU trace/screenshot remains distinct evidence not obtained here.
