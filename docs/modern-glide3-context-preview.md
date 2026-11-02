# Modern Glide3: real context and virtual texture-address gate

This records the context checkpoint. The subsequent [translated textured-triangle gate](modern-glide3-textured-probe.md) adds bounded state/upload/draw support; normal mode initialization now stops explicitly at Dither4x4. Its synthetic pattern is separate from a game frame.

Build **nfs-glide3-context-20261029T234606Z**, tested as an isolated probe in
**Safari 26.2**. This is not a game build or a visual-parity result.

- Resource/context test:
  http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-context-20261029T234606Z/index.html
- Real translated-driver initialization/open request:
  http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-context-20261029T234606Z/index.html?mode=driver
- Functional game, unchanged:
  http://127.0.0.1:8001/nfs3hp.html

The main four artifacts retain their original hashes and build ID
**nfs3-modern-texture-clamp-20261029T025113Z**, checked over HTTP after staging.
The existing server/process on8001 was not replaced. Neither the game nor its
menus were executed. No screenshots or races were taken/run.

## Exact input and isolation

The same read-only THRASH Glide3x Modern 1.3.0 PE32 DLL is pinned:
69,120 bytes; SHA256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
It is mapped at guest01000000 with private import tokens70000000, namespace
modern_glide3_thrash, and checked against the operational image union before
heap construction. Generated source remains separate. No PE/generated C++ edits,
nGlide execution/translation or D3D9 implementation were introduced.

Main, the translated CPU and WebGL calls execute synchronously on the **browser
main runtime thread**. Compilation supports pthreads; this executable does not
start a CPU worker. The probe owns #glide3-canvas; it never transfers that canvas
or touches the Glide2 renderer. Foreign-thread graphics calls are rejected.
This establishes this harness's ownership, not future game-worker integration.
No claim is made about a future proxy/OffscreenCanvas migration.

## Observed context vs backend policy

Actual Safari probe results:

| Measured property | Result |
| --- | --- |
| API, canvas drawing buffer at bootstrap | WebGL2,640x480 |
| Default-buffer depth bits | 24 |
| Actual depth/antialias attributes | depth=true,antialias=false |
| MAX_TEXTURE_SIZE / MAX_RENDERBUFFER_SIZE | 16384 /16384 |
| MAX_VIEWPORT_DIMS | 16384x16384 |
| Fragment texture image units | 16 |
| GL error after required queries | NO_ERROR |

No host renderer/vendor string is used for the virtual Glide identity. Querying
these limits is not a VRAM measurement. They do not establish supported texture
decoders, mip uploads, drawing, performance or fidelity.

Backend policy, explicitly separate from those observations:

- One experimental device with a verified context/resource provider; still
  **operational=false** because texture/state/draw contracts are incomplete.
- One logical TMU0 with a default 16 MiB virtual address budget. CMake
  GLIDE3_TMU_BUDGET_MIB accepts1..64 MiB;16 MiB keeps this first allocator bounded
  and matches the current port's order of magnitude without inferring host VRAM.
- Separate16 MiB virtual framebuffer budget, no unified texture/framebuffer arena.
  The largest currently enumerated target,800x600, requires4,800,000 bytes for
  two RGBA8 color images plus one 16-bit depth image, within that policy budget.
- GR_NUM_FB=1 describes the single logical framebuffer backend, not a detected
  physical Voodoo chip. MEMORY_FB and MEMORY_TMU are byte budgets; MEMORY_UMA=0
  means these are separate pools. NUM_TMU=1 and TEXTURE_ALIGN=16 describe only
  this address contract.
- Texture descriptor sizing is limited to maximum256 and aspect ratios up to8:1,
  intersected with measured GL limits. GR_MAX_TEXTURE_SIZE=256 is this virtual
  descriptor limit, not16384 and not proof of working uploads. No upload format,
  texture extension, PIXEXT or PALETTE6666 support is advertised.

The default Node provider exposes zero devices. Controlled catalog tests remain
explicitly labeled synthetic and cannot be promoted into the measured provider.
Only WebGLDevice's verified probe can construct the measured catalog; context
loss/destruction invalidates it. Node without a context is not evidence about
Safari availability.

## Interface revision, backend version and native routing

Identity remains our own, profile nfs-webgl2-experimental-v1, hardware
"NFS WebGL2", renderer "NFS Glide3 WebGL2 (experimental)", vendor "NFS Web Port".
The interface revision is **3.00**, backend version **0.2**; the version string
reads **"3.00 experimental subset; NFS backend 0.2"**. It states the interface
ABI and its incompleteness, not full Glide conformance or project version3.00.

The exact native THRASH_is path was executed against the real provider after
DllMain. RVA1dcc requests VERSION, then its CRT comparator compares the first
numeric version suffix lexicographically with "3.00" atf4a0. Our explicit suffix
sorts greater, so the unmodified driver's heuristic returns **95**, not100.
This native availability score is not a conformance test. Previously putting the
project's0.1 version there tested the wrong concept. Missing functions still
terminate explicitly; the experiment is not selected in the game.

HARDWARE takes the existing generic104 row, not any Voodoo/nGlide special case;
the empty extension string avoids optional palette/32-bit-context branches.
Identity strings remain guest-owned, stable across init/shutdown, and bounded.

## Opening and lifetime contract

grSstWinOpen takes seven 32-bit stdcall slots and returns a guest-owned context
token only after allocation, framebuffer completeness and backing-size checks.
grSstWinClose takes one 32-bit token and returns BOOL32. The tests check stack
cleanup and preserved registers through the actual wrappers. GrResolution is
exactly16 bytes, alignment4, with offsets0/4/8/12. VIEWPORT requires16 output bytes;
scalar grGet queries require4. Query failures leave output untouched.

Supported experimental opening subset:

- A single explicitly bound preview window token2001d. Unknown/zero windows
  fail; there is no arbitrary host-pointer conversion or desktop window.
- Modes7=640x480,8=800x600,10=856x480. Every mode's FBO storage was actually
  allocated successfully during the real probe, with and without depth.
- Refresh enum0 (nominal60Hz; does not force browser presentation timing),
  ARGB color-format0, upper-left guest origin0, two color buffers, zero/one aux.
- Two independent RGBA8 color textures/FBOs and optional shared DEPTH_COMPONENT16
  renderbuffer are allocated. The depth precision refers to the requested FBO
  storage, distinct from the default canvas's measured24bits. Top-left guest
  coordinates still require draw/LFB adapters; opening does not implement them.
- No active-context replacement. Invalid formats, origins, buffer counts,
  modes, refresh, stale handles or wrong order fail rather than choosing a fallback.
- Close releases actual objects, clears virtual reservations and invalidates
  the token. New tokens prevent a stale close from destroying a later context.
  Shutdown closes an active context, resets selection and preserves the callback
  registration contract. Init/shutdown/open/close may be repeated.
- Partial allocation failures delete partial objects before returning0. A
  labeled injected failure after creating the first FBO on real WebGL verified
  glIsFramebuffer/glIsTexture/glIsRenderbuffer are false after deletion, followed
  by successful opens. This is a controlled failure, not an observed GPU shortage.
- Context loss invalidates tokens/catalog and logs an explicit non-recoverable
  state. No restoration is promised. Owner retirement deletes buffer objects,
  unregisters callbacks, clears the current context and destroys the Emscripten
  handle. The missing-contract path performs that cleanup before fatal abort.

grQueryResolutions filters16-byte records, supports GR_QUERY_ANY=-1, and returns
**bytes**, including when output=NULL. The native driver's initial template with
7fff7fff fields correctly matches nothing; its own wildcard retry returns48 bytes
for three two-color/one-depth modes. No list capacity or driver index is patched.

This preview deliberately does not enumerate1280x720 yet. The functional game
retains1280x720 and all its previous modes and preferences without rebuilding.

## Virtual TMU contract

These are **virtual byte offsets**, never guest/host pointers and never inferred
from MAX_TEXTURE_SIZE. For budget B, minimum=0, storage interval=[0,B), alignment
16, and grTexMaxAddress=B-16: the greatest valid aligned texture **start**, following
primary Glide ditex.c. It is neither B nor B-1. TMU1 and absent providers cannot
yield a fictitious valid range. THRASH's native budget calculation (RVA1995..19b3)
reads both functions; no translated instructions are patched to make it fit.

TextureArena validates alignment, nonzero reservation sizes,64-bit range ends,
pool bounds, both neighboring overlaps and exact release/reuse. Whole-context
retirement clears reservations. Currently the ledger has no actual texture
uploads to track: a successful query or reservation does not make texture data
resident on the GPU. Glide leaves address allocation to its consumer; this
ledger will validate actual upload lifetimes in the next texture increment.

Sizing is independently implemented from Glide's documented log2 conventions:
LOD0..8, aspect -3..3, standard8-bit formats0..5 and16-bit8..14. Reserved/unknown
formats fail. For BOTH, sum true host dimensions of each mip level, multiply by
bytes/texel, then round the whole chain to16 bytes. The independently tested mask
helper also represents primary Glide's padded tiny-level storage for split
ODD/EVEN masks; these are not interchangeable with source-file byte counts.
grTexCalcMemRequired uses BOTH. Examples:256-square RGB565 full chain 174768 bytes;
256/128/64 at8:1 RGB565 21504 bytes. Calculating sizes does not implement palette,
NCC, ARGB decoding, partial uploads, source binding or mip filtering. All actual
uploads/source calls remain explicit fatal boundaries.

## Observed real THRASH sequence and next boundary

```text
one browser-main translated CPU/TLS context; PE/relocation/IAT/collision checks
DllMain PROCESS_ATTACH ->1, real CRT
THRASH_is ->95 (actual init/query/version/shutdown and native comparison)
THRASH_init ->1
  resolve 56 entry addresses, init, register pinned Watcom callback
  NUM_BOARDS=1, select0, NUM_BOARDS=1
  own HARDWARE -> generic104
  NUM_FB=1, MEMORY_FB=16777216
  TexMax(TMU0)=16777200, TexMin(TMU0)=0
  extensions="", MAX_TEXTURE_SIZE=256
  QueryResolutions initial template0 bytes; wildcard retry48 bytes, then records
THRASH_setstate(25,2001d) ->1 (real window-setting consumer, no memory injection)
THRASH_setvideomode(index1,colors2,aux1)
  grSstWinOpen ->token30000001, actual640x480 FBOs/depth
  VIEWPORT ->16 bytes [0,0,640,480]
  treset reads TexMin(TMU0)
  grTexCombine(TMU0,LOCAL,ZERO,LOCAL,ZERO,false,false) at native60002236
    explicit missing-contract fatal; buffers/context cleaned up first
```

The window callback table is left unset. The native synchronous fallback uses
sub_1002110 via the real setvideomode export; no semaphore/message pump is faked
to reach the opening call. State25 and the enumeration/index preconditions are
pinned against the exact native instructions in technical tests.

The saved .symbolized.log maps Safari's WASM indices through this exact build's
symbol map: sub_1002400 ->sub_1002110 ->failGlide<36> ->missingGlide. None of the
21 deferred DLL CRT sites or 60 game CRT sites were observed. They remain fatal;
absence here is not evidence of general unreachability.

Next minimum: implement the **coherent initial fixed-function/vertex-state
contract**, beginning with the reached texture-combine state, enable/coordinate
space and the five vertex-layout calls at2223..2282, with batch/state ownership
and tests. Do not turn them into no-op successes. Texture upload and eventual
first-draw work remain separate acceptance gates. No game frame is validated.

## Tests, artifacts and reproduction

- Generation: build/modern-glide3-context-generation-v1; separate from all
  Glide2/previous Glide3 generated sources; pinned hash and manifest checks pass.
- Compile/link: build/modern-glide3-context-wasm-v1, Emscripten 6.0.13, O2/g2,
  pthread/SIMD, SDL3, ASSERTIONS2, Werror; existing separate shared-core archive.
  The compiler emits its known pthread+memory-growth performance warning; no
  performance tuning is attempted.
- 58 Python tests pass, including native resource-contract execution and exact
  PE callsite pins. Eight Node/WASM modes pass (two expect explicit fatal stops).
- Existing isolated Modern API, logical-memory-protection and configuration
  probes pass. Their unchanged shared source/archive hashes are verified;
  these are runtime regressions, not a new game execution.
- Safari 26.2 real context: all three experimental modes, aux0/1, invalid requests,
  stale tokens, repeated open/close/shutdown/init, injected partial cleanup.
  Four synthetic depth tests leave pixelRGBA255,0,0,255 after a farther green
  triangle with LESS. This is actual GPU readback, not CPU prediction, but not
  NFS rendering, color-pipeline parity or a presentation/audio validation.
- Safari real DLL path reaches the explicit TexCombine boundary above; no
  controlled catalog or ABI callback double is used in that execution.
- Context-loss state retirement is technically tested in the token model;
  no real Safari context-loss/recovery or future worker case is claimed.

Safari did not provide the optional desynchronized attribute; Emscripten 6.0.13's
get_context_attributes tried to write undefined into integer memory, triggering
an assertion. The source-level probe now checks only required standard booleans
on the same existing WebGL2 canvas context. It does not edit the SDK/generated
JS, disable assertions or invent unsupported attribute values.

Regenerate using the existing pinned generator into a NEW ignored directory,
then configure the experimental CMake project with the approved Python, that
directory, GLIDE3_BUILD_LOADER_HARNESS=ON, the reference directory and explicit
NFS_EXISTING_CORE. Set GLIDE3_PROBE_ID and optionally the bounded
GLIDE3_TMU_BUDGET_MIB. After build:

```sh
node scripts/check-modern-glide3-harness.cjs build/modern-glide3-context-wasm-v1
local/modern-tools-py313/bin/python -B -m unittest discover -s tests -p 'test_*.py'
local/modern-tools-py313/bin/python -B scripts/stage-modern-glide3-probe.py \
  --build build/modern-glide3-context-wasm-v1 \
  --generation build/modern-glide3-context-generation-v1 \
  --served-directory build/web-modern-texture-clamp \
  --id nfs-glide3-context-20261029T234606Z
```

Staging refuses an existing destination or source newer than WASM. It records
source/generation/core/artifact fingerprints and checks the original artifacts
before/after copying. Page startup independently verifies preview metadata and
JS/WASM/symbol hashes. The existing server X-NFS-Build-ID header continues to
identify its functional root build; preview identity comes from its separately
verified probe-info.json, visible page ID and compiled C++ ID. Build ID is visible and emitted by compiled C++.

The authorized Safari checker clicks only the probe launcher. WebDriver's click
may be undelivered; its documented fallback invokes that **diagnostic** button
through DOM, never game input. These results do not validate native keyboard,
mouse or gesture/audio activation. No user manual intervention is required for
the present context/init boundary. Optional manual inspection is only: open the
driver URL, click Start probe, expect the named TexCombine stop and Download log.

Logs/provenance remain ignored under local/glide3-feasibility/context and
context-results.json. All preceding pending work is preserved; no commit/push,
new dependency, functional-build replacement or driver swap is performed.

## Source changes in this increment

- experiments/modern-glide3: new webgl_device.h, texture_arena.h,
  open_contract.h and preview.html; updated backend_profile.h,
  glide3_environment.h, loader_harness.cpp, contracts.json and CMakeLists.txt.
- scripts: updated glide3_harness.py and check-modern-glide3-harness.cjs;
  added stage-modern-glide3-probe.py and check-modern-glide3-preview.py.
- tests: added glide3_resources.cpp and extended test_modern_glide3.py.
- Documentation: this report, the historical backend-profile cross-reference,
  modern-active-development.md and manual-validation.md. All previously
  pending runtime/renderer/generator work remains present without another commit.

The shared Win32 runtime, Glide2 renderer, game launcher, reference resources
and functional server script were not edited by this increment.

## Primary contracts

- [Glide3 declarations](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/glide.h)
  (local blob e0d0a3c93485d3ede6e340b08ef8236992ea7f1b).
- [Texture sizing/address contract](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/ditex.c)
  (local blob ac1a958768ec3cb3560025a38a29e11165d53641) and fxglide.h
  e9a71526d8ff3eb0f00be879c3f399c429d97caa (alignment16).
- [Resolution/query semantics](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/diget.c)
  and [opening/closing](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/gsst.c).
- [Khronos WebGL2](https://registry.khronos.org/webgl/specs/2.0.0/) and
  [Emscripten context/thread API](https://emscripten.org/docs/api_reference/html5.h.html).

These references establish API semantics. Native instructions and real probe
logs establish the callsites/results above; no external implementation code is
copied, and no visual equivalence is inferred from static analysis.
