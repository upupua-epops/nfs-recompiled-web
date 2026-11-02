# Single-level ARGB4444 through Modern THRASH

Integrated preview **nfs3-glide3-game-preview-20261030T230350Z**:
http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261030T230350Z/nfs3hp.html

GPU probe **nfs-glide3-argb4444-20261030T230415Z**:
http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-argb4444-20261030T230415Z/index.html?mode=pattern

The functional main route, its resources and persistent saves are unchanged.
The integrated experiment still uses temporary MEMFS, cold preview settings,
and its own translated driver/context state. No additional formats, mip chains,
texture-size budget, shader effect, game speed or physics change is included.

## Contract and references

- [Released Glide3 interface](https://github.com/sezero/glide/blob/glide-devel-sezero/glide3x/h3/glide3/src/glide.h):
  GR_TEXFMT_ARGB_4444=0xc. TexInfo/LOD/row-upload arguments and return conventions
  are unchanged. The real menu requested TMU0, LOD8, aspect0, BOTH mask3 and
  complete rows0..255, followed by a single-level source with small=large=8.
- Pinned Modern controller SHA-256
  `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`:
  table at native60010104 maps **THRASH format7 → Glide12**. Native tupdate
  retains the caller data pointer in its descriptor and helper60002660 submits
  compact rows through600110dc. For this16-bit format, pitch is width*2, with
  no independent pitch argument.256×256 therefore consumes131072 source bytes;
  the virtual reservation matches, without extra levels.
- [GLES3 texture upload](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Refpages/main/es3.0/glTexImage2D.xml):
  RGBA4 with RGBA / UNSIGNED_SHORT_4_4_4_4 is the backend storage/input contract.
  Point and linear sampling use normalized components; no sRGB conversion or
  alpha-dependent RGB replacement is introduced.

The guest word is little-endian **A[15:12], R[11:8], G[7:4], B[3:0]**. The
adapter permutes it to GPU **R[15:12], G[11:8], B[7:4], A[3:0]** using
`((word & 0x0fff) << 4) | (word >> 12)`. All65536 words round-trip. Each component
normalizes to n/15, equivalent to n*17 in RGBA8 readback. Transparent texels retain
their original RGB; samples are straight alpha. Alpha combines with vertex
alpha, is tested independently, and only then participates in framebuffer
blending/depth behavior under the current state.

### Windows evidence and limits

Historical Windows reference remains Modern1.6.1 → THRASH1.3.0 → supplied
nGlide1.05 → D3D9. The read-only wrapper hash is
`87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6`.
Its actual Partial upload export jumps at100011fe to10012860. The format12
branch at10014043 reads a16-bit word and multiplies each independent nibble by
0x11, writing BGRA8 components at destination offsets0..3. The shared tail at
10014c38 advances the destination four bytes and source two bytes. This branch
does not premultiply or clear RGB for alpha0. New pinned instruction checks
in `scripts/glide3_argb4444_reference.py` verify19 boundaries against that hash.
No wrapper code is executed, copied into the backend or translated.

This conversion agrees algebraically with RGBA4 normalized n/15. It is static
conversion evidence, not measured Windows filtering, output precision, GPU
rounding or visual parity. [Microsoft's format definition](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dformat)
also specifies most-to-least-significant ARGB order; the comparison does not
assume that a format's name alone establishes wrapper execution behavior.

Candidate nGlide2.10 remains separately documented, with explicit D3D9 versus
Vulkan configuration and pending binary/visual comparison. No relevant
ARGB4444 redefinition is established by the existing official-notes review.
The historical conversion is not presented as observed2.10 behavior or a
ceiling on fidelity; no installer/binary2.10 was downloaded or executed here.

## Storage, update, binding and lifetime

Support remains TMU0/BOTH, a single full square level, edges1..256. Sizes reuse
TextureArena's existing16-bit calculation. Little-endian source bytes are copied
synchronously, losslessly permuted and uploaded to RGBA4. UNPACK_ALIGNMENT=1
handles tightly packed two-byte1×1 rows and is restored afterward. No guest
pointer is retained by the GPU backend. The native controller still retains
its caller's pointer for later native reuse requests, so those callers must
keep that data alive if requesting reuse.

Exact-start replacement validates the virtual interval and overlap constraints
and uploads a new GL object before committing. Failure preserves the previous
resident descriptor/source/image. Later format changes check the resident
format and LOD on binding; mismatches cannot silently select another decoder.
Old pending draws retain their image through GL command order and object
lifetime. Native treset frees CPU descriptors/resets its cursor; raw TMU contents
remain until replacement or context retirement, matching the existing model.
Context close releases all owned GL texture objects and reservations.

Rejected requests now log a reason **at the upload**, together with original
arguments: unsupported TMU/LOD/format/aspect/mip mask/partial rows, unmapped
source, missing live context, unaligned/out-of-budget or overlapping TMU range,
pixel count or GPU allocation failure. GPU errors include the actual error code.
The original FALSE remains. A subsequent grTexSource for an absent/incompatible
image still fails explicitly; that later error no longer obscures the first
recorded cause. No rejected request is converted into success.

The16 MiB virtual interval and edge256 remain provisional backend policy,
not final Modern Patch capabilities, measured VRAM or a256-object limit.

## GPU acceptance through the actual DLL

The pattern runs after a **fresh normal THRASH_setvideomode**, in the existing
close/shutdown/reinitialize regression. No special context/layout bootstrap or
operational game state injection is used. All42 samples traverse:

`THRASH_talloc(format7) → tupdate → settexture → drawtri → Glide3/WebGL2
→ THRASH_pageflip → front-buffer and opaque-canvas reads`.

Expected front RGBA and measured RGBA agree (tolerance1, or2 at filtered edges):

| Case | Representative expected/measured front |
| --- | --- |
| Actual256×256 quadrants/orientation | Red255,0,0,255; green0,255,0,68; blue0,0,255,136; white255,255,255,255 |
| Transparent independent RGB |17,34,51,0 |
| All16 alpha nibbles |17,34,51,A with A=0,17,34,…255 |
| Alpha136 test versus reference128 | Pass; opaque red color retains alpha136 and writes Z |
| GREATER versus equal reference136 | Discard; behind green remains visible without a discarded Z write |
| Alpha8/15 blend over blue |136,0,119,136; behind geometry remains occluded when Z writes are enabled |
| Texture alpha times vertex alpha128 |68,0,187,68 |
| Alpha0 with/without Z writes | Blue remains with invisible Z write; behind green is visible with writes disabled |
| Linear transparent red/green edge |126,129,0,126, demonstrating retained hidden RGB and interpolated alpha |
| Same filtered edge blended over blue |62,64,129,126 |
| Clamp/wrap and alpha-test edge transitions | Independent expected samples pass; alpha test is not substituted for blending |
| Full replacement, rejected ranges/rows/source | Earlier draw and valid image survive; updates own their bytes |
|1×1 same-address changes | RGB565 blue → ARGB1555 red → ARGB4444 green(alpha136) |

The opaque canvas keeps alpha255 while its RGB agrees with the front buffer.
Those are GPU samples, not just CPU predictions. The256×256 native upload uses
a512-byte compact row; all16 alpha levels and nibble packing have independent
CPU checks. The exhaustive permutation, size/rejection and filter/blend tests
do not substitute for GPU or game execution.

Existing expectations remain: normal RGB56540, ARGB1555-suite29, fog15,
historical fixture29, LFB/finish/depth and context-close/reopen checks. An old
ARGB1555 negative test used format12 as unsupported; it now uses still-unsupported
format14, preserving the original rejection test's purpose and pixel expectation.
No old successful image expectation was weakened.

## Reproducibility, files and validation scope

Private driver generationv5 and adapted game generationv6 were produced by the
existing generators from the same pinned binaries. Updated contract metadata
records ARGB4444 support. Separate resources are reused read-only; generated
C++/JS/WASM is not manually edited. Debug/probe and performance configurations
remain separate, with build IDs and staging manifests.

Runtime changes: `draw_contract.h`, `draw_pipeline.h`, `draw_api_impl.h`.
Acceptance harness: new `argb4444_probe.h`, include in `loader_harness.cpp`, call
from `draw_probe.h`. Metadata: `contracts.json`. Technical checks: new
`tests/glide3_argb4444.cpp` and the pinned Windows-reference script, updates to
`tests/test_modern_glide3.py`, the ARGB1555 rejection fixture and
`scripts/check-modern-glide3-preview.py`. Documentation links this report.

69 Python tests, eight Node/WASM controller cases, COM initialization, actual
guest-thread FS+4/TLS, Modern APIs, memory-protection and config probes pass.
Safari GPU results above are technical acceptance, not a complete-menu, control,
race, audible-quality or Windows visual-parity claim. Main artifacts and user
saves remain untouched. No new dependency, installation, commit or push occurs.

## Integrated startup outcome

The preview is launched with Start game only and the introduction is allowed
to finish naturally. The actual final screen/next boundary is recorded below;
upload success alone is not counted as a visible or interactive menu.

Safari26.2 reads and closes all15,506,568 bytes of titleav.mad in1893 reads,
then reaches a **recognizable Game Setup menu** automatically. One final
screenshot shows One Player, Two Players, Load, Options and Exit Game. No
menu option, keyboard sequence, configuration change or race was invoked.
The observed window contains no rejected upload, missing Glide contract,
assertion, overflow or fatal exception. The live source request includes
small=large=8, aspect0, format12; binding succeeds only with a resident matching
image. The rolling log does not preserve every successful upload line, so
missing log lines are not counted as zero runtime uploads.

**Visible does not mean visually correct or interactive-validated.** The same
screenshot contains repeated/trailed brand lettering and other overlay
artifacts. Their cause is not established by this snapshot, and they were not
silently attributed to ARGB4444, blending, depth or presentation. No unrelated
state/culling/clear change was made to conceal them. The isolated ARGB4444
contract passes, while game-specific visual parity remains open.

There is no next explicit absent contract in this observed menu. The next
small task is to isolate the menu's visible overlay/trailing behavior and
confirm one manual menu interaction before claiming usable menus. Requested
manual action: after Start and the natural introduction, click **One Player
once**, then return the resulting log and one screenshot without starting a
race. That action has not been automated or claimed passed.

The technical run is retained under ignored
`local/glide3-feasibility/game/nfs3-glide3-game-preview-20261030T230350Z-argb4444.*`.
The42-sample GPU record is under
`local/glide3-feasibility/context/nfs-glide3-argb4444-20261030T230415Z-*`.

Subsequent work: see [Aggregated diagnostics and THRASH lines](modern-glide3-diagnostics-and-lines.md). Per-primitive traces are now explicit opt-in; menu trails remain a separate unresolved defect.
