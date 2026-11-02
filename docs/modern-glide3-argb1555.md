# Modern Glide3 ARGB1555 and the game-preview boundary

Build **nfs-glide3-argb1555-20261030T012300Z**. Normal THRASH_setvideomode returns
1. Safari 26.2 passed **29 additional texture/alpha lifecycle samples**, through the actual DLL
and native pageflip. The normal pattern still passes 40 samples including the
original 29 expectations; the historical RGB565 fixture passes its 29 separately.
No game, menus or race were run. This is not Windows visual parity.

## Historical and updated Windows references

Historical: Modern 1.6.1 → THRASH Glide3x Modern 1.3.0 → supplied nGlide 1.05 →
Direct3D9. Hashes and supplied ENV configuration remain in
[windows-graphics-parity.md](windows-graphics-parity.md). The wrapper SHA-256 is
`87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6`.
Its observed behavior is historical, not a ceiling on fidelity or proof of 2.10.

Updated candidate: the same executable/controller with **nGlide 2.10**, pending
binary identification, Windows execution and comparison. Select DirectX/D3D9
explicitly for the first candidate. Vulkan is a separate comparison, never
inferred from Automatic. Proposed controlled configuration: same application
resolution (1280x720 game, 640x480 pattern), wrapper resolution By app, Aspect
correction without integer rendering/scaling, gamma 1.0, no externally forced
AA/AF, splash off, VSync on. Record actual configurator/driver/OS/GPU settings
before claiming a comparison. These settings were not applied to user saves or
Windows. Historical raw THRASH ENV gamma value 5 is not independently verified
as a particular display ramp. Use Fog Original and matching game detail settings.

Official primary evidence reviewed:

| Source | Relevant change and limits of inference |
| --- | --- |
| [1.05 announcement](https://www.zeus-software.com/forum/viewtopic.php?p=5060) | Windowed mode, extended resolutions and edge AA; no published ARGB1555 bit-contract change. Glide3 game-specific fixes do not establish NFS pixel equivalence. |
| [2.00 announcement](https://ww.zeus-software.com/forum/viewtopic.php?f=2&t=2044) | Vulkan added alongside retained D3D9; fullscreen ICC handling changed. Automatic initially prefers DirectX in 2.00, not necessarily 2.10. |
| [Author's mip clarification](https://www.zeus-software.com/forum/viewtopic.php?p=5305) | 2.00 DirectX still disables mipmapping; Vulkan implements it. |
| [2.10 announcement](https://www.zeus-software.com/forum/viewtopic.php?t=2195) | Active mipmapping in both backends, rewritten DirectX chroma key, Vulkan scissor/texturing fixes. Listed depth fixes are under Glide2; Glide3 fixes name other games. No demonstrated universal NFS Glide3 W/Z/precision or one-bit-alpha change. |
| [VEG's NFS thread](https://www.zeus-software.com/forum/viewtopic.php?t=823&start=50) | Historical bundled-wrapper updates targeted NFS; this does not identify 2.10 output or redefine ARGB1555. |

Direct fetches intermittently encounter author-site access denial; official
indexed contents supplied the release evidence. No installer/wrapper was
downloaded, installed or executed. No ARGB1555 change was found in these notes;
this is not proof of identical implementations and does not block established
Glide semantics. Finding mip-chain code or implementation support is not proof
that the game supplies/selects mip levels for a particular draw.

Historical W normalization, dithering and RGBA8 findings remain version-scoped.
Chroma key is distinct from alpha test and remains unsupported experimentally;
we did not guess the rewritten 2.10 algorithm. If a concrete difference needs
resolution, the minimum binary is the extracted **2.10 glide3x.dll**, pinned by
hash/version and explicit backend/configuration, to compare its upload/alpha/
depth path. Windows GPU evidence would still be required for rounding/filtering
and visual equivalence. A 2.10 installer is unnecessary for this increment.

## Controller and texture contract

The read-only controller is 69,120 bytes, SHA-256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
Native base is 60000000; guest base is separately 01000000.

- Format table 60010104 maps THRASH 3 to Glide ARGB1555 (0x0b), and 4 to RGB565
  (0x0a). talloc reads it at 60002557 and stores format at descriptor offset 12.
  The [primary Glide3 header](https://raw.githubusercontent.com/sezero/glide/master/glide3x/h3/glide3/src/glide.h)
  confirms enums and typed upload/source interfaces.
- Little-endian 16-bit A1:R5:G5:B5: A bit 15, R 14..10, G 9..5, B 4..0. Alpha is
  zero or one before filtering/combination. Transparent RGB is retained; source
  pixels are straight, not premultiplied.
- tupdate at 600026e0 retains the guest source pointer at descriptor offset 16.
  Helper 60002660 uploads rows 0..height−1 through slot 600110dc, starting at source
  offset 0. For 16-bit data it advances twice the level texel count between mips.
  There is no independent pitch parameter. One square level uses width×height×2
  compact bytes. Tests pin the native loop and lookup.
- settexture at 60002780 passes GrTexInfo, TMU address and BOTH mask to grTexSource
  at 600027aa, selecting texture-times-iterated color AND alpha.
- THRASH_setstate(10,0) disables chroma key and selects alpha ALWAYS; value 1
  enables keying plus GREATER and remains unsupported. Value 2 keeps keying off
  and selects GREATER. The pattern uses 0/2 through the real DLL, with separately
  controlled alpha reference. An initial test attempted value 1; the explicit
  rejection led to correcting the test, without fabricating keying support.

The adapter owns a synchronous byte copy and reads little-endian words. It
losslessly permutes to R5:G5:B5:A1 using
`((word & 0x7fff) << 1) | (word >> 15)` and uploads **RGB5_A1** with
UNSIGNED_SHORT_5_5_5_1. This preserves normalized 5-bit channels, avoiding an
extra RGBA8 rounding step. See [WebGL2/GLES contracts](https://registry.khronos.org/webgl/specs/2.0.0/).
Resident format is checked on binding; a mismatch retains the previous source.
RGB565 keeps its existing path. GL_UNPACK_ALIGNMENT is temporarily 1 and restored,
including the one-pixel/two-byte row case.

The backend retains no borrowed source pointer after upload. Native tupdate
still retains its caller pointer; callers must keep it valid if requesting
reuse. Exact-start replacement commits only after valid allocation/upload.
Overlapping aliases, unsupported formats/rows and invalid ranges fail explicitly.
treset frees CPU descriptors and resets the native cursor; TMU images persist
until overwrite/context retirement, as previously documented.

Supported subset: TMU0/BOTH, one full square level, edges 1..256. General partial
rows, rectangular textures and chains remain unsupported. The 16 MiB virtual
budget and 256 edge are provisional policy, not final Modern capabilities or a
256-object descriptor cap. No new format is announced as implemented beyond the
two verified formats; size queries alone are not decoder support.

## GPU acceptance through THRASH

All new acceptance samples traverse:

```text
THRASH_talloc(format3) → tupdate → settexture → drawtri
→ Glide3 wrappers → WebGL2 → THRASH_pageflip → front and canvas GPU reads
```

Every sample presents through the native pageflip and checks front RGBA plus
opaque canvas RGB/alpha. A second native pageflip restores the target for further
inspection of the same synthetic scene. This tests GPU submission/copy, not
compositor cadence or a game frame. Initial context/layout comes from normal
THRASH_setvideomode; no special fixture bootstrap is added.

| Case | Representative expected AND measured front RGBA |
| --- | --- |
| Opaque red/blue and row orientation | 255,0,0,255 / 0,0,255,255 |
| Transparent green / middle RGB, replacement blend | 0,255,0,0 / 132,132,132,0 |
| Black/white, alpha 0/1 | All four combinations retained |
| R1/G15/B30 independent channels | 8,123,247,255 |
| Alpha-test discard with Z writes | Behind green remains visible; discarded texel did not write Z |
| Alpha-test opaque foreground | Red occludes behind green |
| Blended zero-alpha foreground with Z writes | Blue remains; invisible fragment still rejects behind green |
| Same blend with depth writes off | Behind green becomes visible |
| Opaque red times vertex alpha 128 over blue | 128,0,127,128 |
| Linear R1/G0 transition | Straight RGB 126,129,0 and alpha 126 |
| Filtered edge blended over blue | 62,64,129,126 |
| Alpha-test threshold 128/124 | Discard/pass, distinct from blending |
| Wrap/clamp and filter transitions | Independent S/T sampling, expected edge values |
| Replacement/rejected upload/bind/reset/reuse | Prior pixels/source survive, reused address has new format/image |
| One-pixel upload and same address back to RGB565 | Two-byte row red, then opaque RGB565 blue |

At x80.5,y32.5 with scale 1 the horizontal weights are .4921875/.5078125; T stays
in the first row. At x128.5,y32.5 with scale 2 both filter fractions are 1/64:
clamp S still interpolates T. Independent CPU math predicts clamp (2,253,2,0)
and wrap (6,249,2,4). The initial outer-edge oracle omitted T filtering and was
corrected mathematically; renderer behavior was not altered to fit that sample.
The scenario resets the alpha reference left by earlier RGB565 tests explicitly.

Straight texture samples multiply RGB and alpha separately; combined alpha is
tested before depth/color writes. Each draw retains its own blend/depth/filter/
address state. No premultiplied substitution, alpha-test/blend substitution, mip
approximation or silent unsupported state. Contract equivalence is established
for this subset; Windows GPU/visual equivalence remains unmeasured.

## Remaining minimum game-preview requirements

The following are consumer-driven boundaries, not a mandate to implement all
Glide3 before trying a controlled game preview:

| Area | Evidence and next boundary |
| --- | --- |
| Modules/dispatch | Harness uses private Modern identity at 01000000 and pre-reserves the image union. The game still loads the original driver. Combined preview must map before heap creation, register the chosen voodoo2a module/exports/imports and preserve real module paths. Never hot-load over a live heap. |
| Callbacks/threads | Game loader calls state 18, window 25 and state 19 before init at 524719/524727/524734/52473a. State18 stores its argument at native 6000fcfc; state 19 can install app callbacks. Their ABI/lifetime and TLS/FS+4 on every guest thread need combined validation. Synchronous browser-main probes do not validate game-pthread/context ownership. |
| Surfaces | Native-checked game locks at 524823/51789b/517a36, unlocks at524900/5178fa/517a74. Modern uses grLfbLock at RVAs 32a5/330b and grLfbUnlock at 336d/3376, still fatal. Readrect at 4c4589 routes to grLfbReadRegion at 33da. Guest mapping, pitch/format/ownership and unlock transfer require an observed contract; no fake pointer. |
| Synchronization | Game sync calls at 434b27/49c5ad/495581; Modern sync uses grFinish at 290a, unimplemented. No success/no-op substitute for completion. |
| Uploads/formats | Game has 13 direct native talloc and 11 tupdate callsites. Modern maps format 7 to ARGB4444 and has palette upload at 2726; these and rectangles/mips/partial rows remain explicit boundaries. Their actual startup ordering is unobserved. |
| Primitives | Direct game line calls at 4c0cc7/4c0f45; line-mesh at 459639/45965c/49bf90. Modern also has point/AA routes. Mesh/quad/fan/strip lowering may reuse triangles but is not GPU-accepted here. |
| States | Modern fog/table at 2bbc/2dc2, chroma key, extra combine/blend/bias/mip consumers. Active fog and unsupported combinations remain explicit failures. First such game-frame call is not observed. |

The loader table and direct-call bytes were verified against the pinned
executable and deduplicated across translated fragments. The ignored
argb1555-game-consumers.json records them. No direct call found does not prove
absence of indirect users. No software route or deferred CRT path is certified.

**Next increment:** an opt-in combined preview with correct module reservation,
identity, callback registration and existing web thread/canvas ownership, using
separate staging and saves. Attempt startup with remaining contracts fatal and
stop at the first demonstrated consumer. If it is surface lock, implement only
its observed usage/format next. Do not preemptively implement the whole list or
require indefinite isolated format probes before making that startup attempt.
Do not promote to the main URL or navigate menus without user authorization.

## Artifacts and verification

Preview:
http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-argb1555-20261030T012300Z/index.html?mode=pattern

Other modes: contracts (direct backend), driver (real initialization), fixture
(historical RGB565). Main remains nfs3-modern-texture-clamp-20261029T025113Z at
/nfs3hp.html. Resources, preferences and save database are untouched.

Generation: build/modern-glide3-argb1555-generation-v1. Compilation/link:
build/modern-glide3-argb1555-wasm-v1, existing O2/g2/ASSERTIONS2 profile. No manual
generated-code/JS/WASM edits; no translator/CRT semantic changes. The existing
pthread+memory-growth warning remains; no performance tuning was attempted.

**62 Python tests pass**, including exhaustive 65,536-word packing, native callsite
pins, sizes and independent filtered-alpha calculations. Eight Node/WASM modes
pass, including expected fatal no-device/unsupported-query boundaries. All four
Safari scenarios pass: three normal opens and resource retirement, 40 retained
normal samples plus 29 ARGB1555-suite front/canvas samples (including the return to RGB565); old fixture 29 separately.
No screenshots, game interaction or Windows execution were needed.

Changed code: experimental draw_contract.h, draw_pipeline.h, draw_api_impl.h,
draw_probe.h, loader_harness.cpp, contracts.json; new argb1555_probe.h;
scripts/check-modern-glide3-preview.py; tests/test_modern_glide3.py and new
tests/glide3_argb1555.cpp. Documentation: this report and reference/crosslink
updates in windows-graphics-parity.md, graphics-architecture-decision.md,
modern-active-development.md and manual-validation.md. Previous work is preserved;
no commits/push or dependencies installed.

Ignored evidence under local/glide3-feasibility: argb1555-*-tests/build/configure/
generation logs, argb1555-results.json, native disassembly/consumer reports, and
context/<build>-{contracts,driver,pattern,fixture}.{json,log,symbolized.log}.
Staging manifests pin source/generation/artifact hashes; final checks verify
unchanged shared core and functional artifact hashes over HTTP. No additional
user manual test is required for this technical format gate.
