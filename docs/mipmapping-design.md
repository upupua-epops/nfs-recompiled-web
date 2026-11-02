# Mipmapping contract and staged implementation

## Scope correction: original Glide2 route only

This is auxiliary analysis of the web's original Glide2 controller, not a survey
of Windows Modern Patch. Its single-level observations must not be generalized
to the patched Glide3x controller or nGlide/dgVoodoo backends. The subsequent
[Windows graphics route/parity audit](windows-graphics-parity.md) establishes the
patched controller's partial mip-upload loop and conditional wrapper mip-filter
state; complete generation/content policy remains uncertain. It supersedes the
old next-task priority below and selects per-axis addressing as the bounded
proven gap. No reference is inferred to lack mipmaps from thirteen old-route
call setups. Preserve the existing analysis/probes as scoped evidence.

The old baseline description of ignored clamp below is historical: the new
addressing candidate applies Wrap/Clamp per axis. Mip upload/selection/bias remain
unchanged and incomplete. No shared atlas rewrite or synthesized chain is added.

## Checkpoint and current executable status

Graphics checkpoint **34782668f54a8b4588b36eb29cea685d4d82c5a6** was pushed
normally to `origin/port-web`, after 40 Python tests, Release compilation/link,
isolated WASM menu/fog/video/configuration/sampler tests, controlled persistence,
launcher/resource checks and diagnostic-on/off compilation checks.

User validation belongs to **nfs3-modern-fog-advanced-20261029T015505Z**: the sole
Advanced Graphics Fog selector, all five levels, selection, confirmation,
cancellation and persistence passed the requested Safari test. No race completion
or full original-renderer fidelity is inferred. The user no longer reproduces
the brown patch/side geometry symptoms with current settings; cause is unproven.
Those investigations are stopped. One sign, CRT60 and Credits → More are deferred.

The subsequent diagnostic-only rebuild is
**nfs3-modern-graphics-checkpoint-20261029T020829Z**, at
**http://127.0.0.1:8001/nfs3hp.html**, retaining all modes through 1280x720 and
existing preferences. It disables temporary queued-atlas scans/armed material
capture by default. Rendering, fog and sampling behavior are unchanged, but this
artifact has technical checks only. No game/browser is executed by the agent.

**Mipmapping is not activated by this work.** The renderer still uploads and
samples only the largest supplied level. The post-checkpoint increment is a
read-only audit, an isolated native descriptor probe, a CPU contract reference
and a storage/sampling design. It does not claim completion of the mipmapping
objective, shader compilation or visual validation. No post-checkpoint commit
or push is made.

## Existing behavior checked in our code

- `grTexDownloadMipMap` accepts only TMU0, square aspect enum 3, and Glide formats
  10/11/12 (RGB565/ARGB1555/ARGB4444). It discards `evenOdd` after recording it.
- `setTextureData` allocates one tile, converts only the largest level and breaks
  the loop after one upload. The atlas has one GPU level; `texelFetch(...,0)` is
  explicit. Removing that break is insufficient: further GPU levels do not exist,
  their coordinates/metadata are absent, and requested state is not retained.
- `grTexMipMapMode`, `grTexLodBiasValue`, and `grTexClampMode` currently record
  requests without applying them. `grTexFilterMode` asserts bilinear min/mag.
- TMU addresses are virtual descriptor tokens: getTextureMemSize returns one
  pointer-sized token, not the host chain size or physical hardware VRAM layout.
  Preserve this established ABI rather than making addresses advance by texel
  bytes while leaving the pointer array unchanged.
- Queued vertices snapshot the base tile coordinates; actual draws occur at swap.
  A source-slot replacement can therefore require retaining an old generation.
  That is a lifetime requirement for the new representation, not attribution of
  any formerly reported rock/geometry symptom.

## Driver and caller evidence

`scripts/audit-mipmapping.py` verifies generator inputs, binary hashes, relocation
base from generation-info (`0xaa3200`), and instruction bytes against our accepted
PEs. It reuses the earlier import-slot audit rather than guessing adjacent slots.

| Operation | Actual driver site / data | Established result |
| --- | --- | --- |
| Descriptor allocation | THRASH_talloc, `sub_aa54b0`, `aa54b0..aa5623` | Width/height logarithms and fifth argument construct large/small LOD. Fifth argument is the number of **smaller** levels, so 0 means one level. A count beyond the final size clamps smallLod to enum 8 (1x1). |
| Input formats | Driver table at `ab3348` | THRASH indices 3/4/7 map to Glide 11/10/12 respectively. These are separate from the bridge's TextureFormat ordinals. |
| Upload | THRASH_tupdate `aa565b` → slot `ab46c8` | Forwards the descriptor, TMU0, mask3/BOTH and the original host pointer. It does not construct smaller images. |
| Source | THRASH_settexture `aa56fa` → `ab46d4` | Selects the token/descriptor and mask3. |
| Selection | THRASH_state `aa5e39` → `ab46bc` | Mode comes from the state argument; lodBlend from `ab2f24`. Do not assume every branch always has the historical values. |
| Bias | THRASH_state `aa60ba` → `ab46ec` | Forwards float argument bits; bias is separate from in-level filtering. |
| Filtering / clamp | `aa5d84` / `aa5bf9` | Separate driver state calls, not properties inferred from the texture dimensions. |

The executable's verified `_THRASH_talloc@20` loader entry is at `4f8470`, with
destination `9ef968`. All **13 distinct static indirect-call sites** to that slot
have fifth argument zero. Twelve push literal zero; at `4d6601`, the fallthrough
from `test ecx,ecx / jne 4d663a` proves ECX=0 before the two pushes. The calls are:
`49c612`, `4d0cf9`, `4d3fbf`, `4d3fe5`, `4d4356`, `4d4391`, `4d49f6`, `4d4a34`,
`4d4fad`, `4d4fe3`, `4d6054`, `4d60dc`, `4d6601`.

This establishes those **static argument setups**, not a complete runtime chain
inventory. Modern adapters/function-pointer substitutions or other descriptor
producers must be closed before claiming every resource uses one level. The
next source-flow question is whether those layers change count/data; it is not
answered by an observed mip mode alone.

The available historical bridge log (SHA-256 recorded in ignored audit output)
has **32 bounded upload records**, all largeLod==smallLod: 0..0, 3..3, 4..4 or 8..8,
covering all three bridge formats. It records NEAREST=1, lodBlend=0, bias=0,
BOTH masks=3, bilinear min/mag=1, and both clamp=1 and wrap=0 requests. The records
are capped and belong to a historical session, not a new game run or complete
material inventory. Clamp/wrap must therefore be represented per axis/state,
not assumed to be uniform for a frame.

## Original resource data: what is and is not known

Original local resources remain intact. Direct inspection of Hometown `sky.fsh`
finds 11 records; eight payload spans match one width*height*4 image exactly,
while three have additional 24/28/36-byte suffixes. This is not evidence of a
complete lower-resolution pyramid. The prior decoded Hometown FSH derivative
contains 176 records; 172 spans fit one 16-bit base image exactly. Three have
24-byte suffixes and one has a different pixel format/span. That derivative is
not used as proof that every original QFS or every consumer lacks mip data.

No existing lower-level contents are replaced, no resources are regenerated and
no `glGenerateMipmap` is called. A compatible sampler must clamp to a single
supplied level when smallLod==largeLod. Automatically synthesizing extra levels
would change that descriptor's meaning, not merely implement its requested mode.
Before activating chain sampling, establish a real multi-level producer and its
host length/packing, or explicitly scope any future generated levels as a separate
behavior decision. No such decision is made silently here.

## Primary contracts and independent derivation

The [3dfx Glide 2.2 Reference Manual](https://www.gamers.org/dEngine/xf3D/glide/glideref.htm)
specifies DISABLE, NEAREST and NEAREST_DITHER separately from lodBlend.
NEAREST truncates the biased LOD; +0.5 bias can instead round. DISABLE selects the
largest supplied level. The [Glide 2.2 Programming Guide](https://www.gamers.org/dEngine/xf3D/glide/glidepgm.htm)
describes ordered host images, dimensions halving down to 1x1, square/rectangular
aspects and EVEN/ODD/BOTH masks. Bias is bounded to [-8,7.75] in quarter steps.
These API rules do not make missing host images exist.

The original [3dfx Glide source, gtex.c](https://raw.githubusercontent.com/sezero/glide/master/glide2x/sst1/glide/src/gtex.c)
independently shows separate mode/bias/clamp/filter state, source bounds and the
largeLod clamp for disabled mipmapping. It is inspected as contract evidence;
no implementation is copied. The [SST-1 specification, textureMode/tLOD](https://device.report/m/e3306908ac4da148a70fcc27f6847fce6ee2fe7b959953a463dd53c424c2bdbf)
distinguishes bias/clamping/filter selection and per-axis wrap/clamp. Exact
hardware logarithm/fixed-point rounding/dither equivalence is not established by
our CPU reference.

Our projection uses screen-space X/Y with constant clip-W=1. Therefore sow, tow
and reciprocal-W q are screen-linear varyings, and texture position is S=sow/q,
T=tow/q. A future LOD calculation must derive the quotient, for example
`dS/dx = (d(sow)/dx*q - sow*dq/dx)/(q*q)` and similarly for T/Y, in native texel
units. It must not interpolate W instead of q, apply a second perspective divide,
or derive LOD from atlas UV jumps. The 256-coordinate Glide reference and a
texture's largeLod affect the absolute/relative conversion. A derivative of the
normalized atlas address alone would include unrelated tile offsets/atlas size.
The hardware-specific footprint/log calculation remains an explicit implementation
question; the prototype tests bias and selection **given** an absolute LOD.

## Proposed storage and lifetime design — not wired yet

Avoid a broad renderer rewrite and keep the existing TMU token/base-tile scheme:

1. A texture generation owns its validated descriptor, supplied chain layout and
   immutable contents. Track available levels, never infer availability from mode.
   Reject/diagnose unsupported shapes, formats or masks at the boundary.
2. Keep the base allocation. Manually store each material's relative level i in
   an explicitly allocated GPU atlas mip plane i, at `(tileX>>i,tileY>>i)` and
   `(baseWidth>>i,baseHeight>>i)`. A tile stops at its supplied last level.
   Adjacent aligned base allocations remain disjoint in every shared plane.
   This is **not** automatic atlas mip generation or hardware filtering across tiles.
3. A 2048-square RGBA atlas needs 16,777,216 bytes at level0; all nine required
   planes through 8x8 need 22,369,536 bytes, +5,592,320 bytes (+33.33%). No
   per-material 2048 texture or nine new atlas allocations are required. CPU
   ownership/copy buffers and versioned metadata add separate bounded costs.
4. Each queued texture reference must retain its generation, bounds and available
   levels. Prefer holding replaced generations until their final queued use; if
   in-place overwrite is necessary, submit **only when a written region aliases
   pending references**, including mip planes. Do not present/swap/advance game
   time, drain every upload or use a long blocking wait. The existing allocator's
   fixed descriptor pool and lack of consolidation must be budgeted; do not
   reserve nine unrelated slots blindly or silently evict a pending generation.
5. Snapshot mode, quantized bias, in-level filtering and S/T clamp in vertex or
   draw-batch state. Select an available level, then fetch nearest/bilinear taps
   wrapped/clamped within **that level's own tile**, with explicit `texelFetch`.
   Mixing between levels is a distinct operation; unverified dither/trilinear
   paths stay explicit limitations. Fog/alpha/depth snapshots remain independent.
6. Source/upload state changes must preserve old queued references and ownership;
   new mip data may not contaminate HUD/menus/mirror materials. Restore, source
   switching and unsupported requests need bounded diagnostics and explicit errors.

This touches allocation lifetime, queued submission and shader state together;
removing the current upload break or enabling global atlas mipmaps is unsafe.
Accordingly this task delivers the design and first isolated increment before
changing that shared storage path, as requested for a larger change.

## First increment implemented and checks

Post-checkpoint files:

- `scripts/audit-mipmapping.py`: fingerprinted PE/call/argument audit and bounded
  historical-state evidence; writes reports only to a new ignored destination.
- `scripts/generate-mipmap-probe.py`: verifies translated fragment bytes against
  the relocated driver, extracts complete talloc/tupdate functions unchanged and
  their descriptor tables into an ignored fixture. Only dependencies are modeled.
- `tests/web_mipmap.cpp` / optional CMake `NFS_WEB_MIPMAP_FIXTURE`: real translated
  descriptor construction and pointer/mask forwarding, not game execution.
- `scripts/mipmap_contract.py`, `tests/test_mipmap_contract.py`: independent CPU
  prototype for square/BOTH/16-bit host offsets, owned levels, explicit-level atlas
  regions and truncation/bias selection. Not imported by the game/runtime.

The native test exercises **135 cases**: square sizes 1..256, every valid smaller-
level count and each of the three relevant formats. It additionally checks the
real driver's oversized-count clamp. The current bridge's virtual token-size and
allocator dependencies are clearly modeled, and upload endpoints only capture
arguments: this is not GPU allocation, texel decoding, real resource upload or
shader validation.

CPU tests verify the full 256..1 chain's **174,762 host bytes**, every offset,
truncation/length failures, immutable copies with distinct synthetic levels,
NEAREST truncation/bias bounds and On/Off/On nonaccumulation, adjacent/mixed-size
atlas regions, intentional overlap detection, and wrapped/clamped tile taps.
Non-square/masked/dither/trilinear or unquantized-bias inputs fail explicitly.
These tests do not make those unsupported runtime paths compatible.

Executed: 44 Python tests passed; the isolated native descriptor probe compiled,
linked and passed all 135 forwarding cases plus the endpoint-clamp check. The
static audit passed all thirteen call sites. HTTP verified all four served
artifact hashes/sizes and build-ID/isolation/no-store headers. No new renderer
behavior, shader execution, Safari run or audible evaluation was performed.

Reproduction without executing the game:

```sh
local/modern-tools-py313/bin/python -B scripts/generate-mipmap-probe.py \
  --patch-directory local/web-data-modern \
  --generated build/modern-fog-menu-v2/disassembly_modern \
  --output build/NEW-mipmap-fixture/native_mipmap.h
# Configure a separate Emscripten probe build with NFS_WEB_API_TESTS=ON and
# NFS_WEB_MIPMAP_FIXTURE pointing to that header's directory.
# Build web_mipmap_test only, then use scripts/run-web-probe.cjs on its JS.
local/modern-tools-py313/bin/python -B -m unittest discover -s tests -p 'test_*.py'
```

## Next bounded step and manual validation

Next trace the native texture-creation adapters feeding the thirteen talloc
sites and the actual upload buffer lengths, to establish whether/where original
multi-level data can be supplied without inventing it. Then implement owned
chain metadata/upload first, with selective lifetime tests, before adding shader
LOD selection. Preserve all single-level materials unchanged. CPU LOD/prototype
or successful linking is not acceptance of a Safari shader.

No manual mip comparison is requested yet because no mipmapped rendering is
active. For the diagnostic-only checkpoint rebuild, an optional single regression
check is 15–20 seconds in the usual scene/camera with unchanged saved settings,
then Download log: check that image/fog and the Advanced selection remain as
before. No marker or race completion is needed. A later actual mip candidate
will request one same-scene texture-recession comparison, not a geometry retest.
