# Windows Modern Patch graphics parity

The accepted [graphics architecture decision](graphics-architecture-decision.md)
is progressing through isolated [Glide3 identity/capability work](modern-glide3-backend-profile.md); the functional driver is not
replaced. The user manually tested the clamp build below and reported no anomalies;
this is not exhaustive material validation and no further clamp test is requested. This
audit remains the source of binary/behavior evidence; it does not establish
visual parity. Future reference comparisons use Fog Original.

## Reference update: historical and candidate

The supplied **nGlide 1.05 / Direct3D9** route below is retained as the historical,
hash-pinned reference, not a ceiling on fidelity. The updated candidate is
**Modern 1.6.1 / THRASH Glide3x Modern 1.3.0 / nGlide 2.10**, with the backend and
configuration specified explicitly. It has not been run or visually compared.
Direct3D9 and Vulkan are separate candidates; neither is inferred from Automatic.
See [ARGB1555 and the 2.10 review](modern-glide3-argb1555.md) for the official
release evidence, controlled configuration and unresolved comparisons. In
particular, 2.10 documents active mipmapping in both backends; the historical
sampler code alone must not be treated as evidence of effective mip use.

## Scope correction and chosen reference

The target is parity with Windows Modern Patch, not merely completion of the
original Glide2 driver's requests. The earlier [mipmap design](mipmapping-design.md)
and its thirteen-call audit describe **our current original Glide2 driver route**.
They cannot establish absence of mipmapping or other features in patched Windows
controllers/wrappers. Preserve those tools/tests as auxiliary evidence; their
suggested next step is superseded by the route comparison here.

Examined the supplied archive
`local/modern-patch/nfs3_modern_patch_v1.6.1.7z` (1,663,896 bytes, SHA-256
`c023058bde17d1430d874c29dae71b61cf998a66e8a1b6994dae401205b444b3`)
and existing extraction `local/resource-audit-egqtxajs/patch-files` as read-only
data. No archive extraction/replacement, Windows DLL loading, installer/executable
execution, game launch, browser, WebDriver or screenshot is involved.

The concrete Windows route is the **supplied default configuration**:

`Modern nfs3.exe → ThrashDriver=nglide → drivers/nglide/voodoo2a.dll
 → neighboring glide3x.dll (nGlide 1.05) → Direct3D9`.

This is configuration/static binary evidence, not a Windows rendering test.
The sibling Glide3x and dgVoodoo routes use byte-identical Modern THRASH DLLs;
their wrappers/environment differ. The web still uses the original Glide2 DLL
translated with the Modern executable. No Windows driver is swapped into the web.

## Exact binaries examined

Version strings below come from the **local PE resources**, not release-date
inference or current internet downloads. Full file/import/export metadata and
all reference-file fingerprints are reproducible with
`scripts/windows_graphics_reference.py`, saved only under ignored `local/`.

| Relative to patch extraction | Version / metadata | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| nfs3.exe | Product 1.6.1; file 2016.10.28.0301 | 1698304 | 240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6 |
| drivers/nglide/voodoo2a.dll | Glide3x THRASH Modern 1.3.0; API104; file 2016.10.03.0017 | 69120 | f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b |
| drivers/glide3x/voodoo2a.dll | Same bytes/version | 69120 | f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b |
| drivers/dgvoodoo/voodoo2a.dll | Same bytes/version | 69120 | f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b |
| drivers/nglide/glide3x.dll | nGlide v1.05 copyright; file 3.10.00.0658 | 1425408 | 87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6 |
| drivers/dgvoodoo/glide3x.dll | dgVoodoo product 2.5.3.0; Glide file 3.10.0.0 | 89600 | 9b06129d8afcf934f51676f1b8ce3a240fbb5ee0723eaf5de27735516e051d54 |
| drivers/dx5/dx5a.dll | THRASH Modern 1.0.0/API104; file 2016.10.25.0008 | 72704 | 6bd5865b05a7a9918da37ad09f643908d9decdcfdb341a23dd60a8cf70c08b42 |
| drivers/dx6/dx6a.dll | THRASH Modern 1.3.0/API105; file 2016.10.03.0011 | 94208 | bc01ac47bdc6590bb787fbc4b953a1915a386191cfbcf66f3a6636e8e660aca6 |
| drivers/dx7/dx7a.dll | THRASH Modern 1.3.1/API107; file 2016.10.24.0007 | 110592 | 2a3d4bc54471ed351d39d3f10e655ba15162939a850dff6c310ab22d56e4258c |
| drivers/dx8/dx8a.dll | THRASH Modern 1.1.0/API115; file 2016.10.28.0006 | 135168 | ddb8a55514bc650384e349cf3830946c149f71234e90a41327f69aca793e81b8 |
| drivers/softtri/softtria.dll | THRASH Modern 1.0.0/API104; file 2016.10.25.0006 | 277504 | 9479203471f4dd615788769bac365043d903505af370c48df69e5d6a1e6f8732 |

The other DirectX/softtri binaries were inventoried for version, imports/exports
and attribution; their complete texture implementations are not audited here.
The web's **original** voodoo2a.dll is 93,382 bytes, SHA-256
`f65f00e6fa6a5a67e11ff38d661b3d493474d0e075c9183a7b244b1143cea88e`.
It is not the 69,120-byte patched controller above.

The historical readme changelog mentions dgVoodoo 2.5.1/WIP16 in one older entry;
the actual bundled PE says 2.53/product 2.5.3.0. Do not label that binary 2.5.1.
No Windows reference implementation code is copied. VEG and the wrappers retain
their copyright/attribution; package availability is not a general source reuse
license. Our audit and adaptation are independently authored against interface
semantics and local observations. No game/patch payload is added to Git.

## Configuration and ownership

`readme_en.txt` identifies Modern Patch 1.6.1, 2016-10-28. It documents executable
improvements (High opponent/traffic detail, wheels, mirrors, FOV/HUD), upgraded
controllers and separate wrappers. Its [project page](https://veg.by/en/projects/nfs3/)
independently describes those features. Their presence in the executable is not
proof that every downstream effect is supported or visually validated in WebGL.

Supplied `nfs3.ini`: `ThrashDriver=nglide`, `AllowHugeTextures=0`,
`Use32bitModeInMenu=0`, `Hide16bitModes=0`, `OwnHeapLimitMb=32`. The selected
`thrash.ini` specifies `File=voodoo2a.dll`, `Type=voodoo`, `FogSupport=1` and an
ENV section: desktop-resolution override=0, aspect override=0, refresh=0,
vsync=1, gamma=5, splash=0. The real-hardware Glide3x sibling only requests
`FX_GLIDE_NO_SPLASH=1`; dgVoodoo has no ENV section. `dgvoodoo.conf` is a binary
DEGES configuration file, not an INI; it is fingerprinted, not guessed as text.
No default anisotropy/forced-mipmap setting is inferred from it.
The DX5/6/7/8 configurations select their respective d3d DLLs; DX6/7/8 declare
FogSupport=1, DX5 does not. Softtri selects software without FogSupport. These
INI declarations alone do not establish downstream effect fidelity.

nGlide imports Direct3DCreate9 from d3d9.dll; this establishes its backend API.
The dgVoodoo DLL was only inventoried: the readme attributes a Direct3D11 backend,
not independently exercised here. The blocked author-site nGlide pages supplied
no additional version-specific evidence; no current-wrapper behavior is assumed
for the bundled 1.05.

The patch overlay contains menu/text/HUD resources. Better use of the original
car textures is executable behavior; `AllowHugeTextures` is a modding capability,
not a bundled HD texture pack. Neither is a reason to install extra textures.

## Texture flow in the patched Windows controller

Native addresses below use its actual image base **0x60000000**. All cited
boundaries are read from the accepted hash and checked by the audit.

1. `THRASH_talloc@20` at `600024e0` calculates log2(width/height), indexes the
   LOD table at `6000fe34`, and subtracts the supplied smaller-level count.
   Unlike our Glide2 driver's reverse enum, its table is **0..11**. The dimension
   table at `6000fe70` is **1,2,...,2048**. Aspect entries are signed log2 ratios
   (square=0, -3..3 represent the supported 1:8..8:1 shapes). Treating these as
   old Glide2 ordinals would give incorrect dimensions/offsets.
2. Texture formats map through `60010104`: THRASH indices 3/4/7 select Glide
   ARGB1555/RGB565/ARGB4444; entries also advertise paletted/alpha formats. Those
   table entries do not validate every format/consumer. Web currently supports
   only the three 16-bit square formats, with palette download explicitly fatal.
3. Capability setup at `60001a12..60001a20` calls `grGet(GR_MAX_TEXTURE_SIZE=0x0a)`
   and records the wrapper/device answer as maximum width/height. Thus **2048 is
   the statically checked controller-table bound**, not a claim that this Windows
   machine rendered a 2048 texture. The executable additionally gates large
   resources with AllowHugeTextures (1/2/3 → 512/1024/2048 in the readme); default0
   does not enable that experimental path. Web stays <=256/AllowHugeTextures=0.
4. `THRASH_tupdate@12` at `600026e0` retains a non-owning host data pointer in its owned
   32-byte descriptor, then calls `60002660`. That helper iterates from large
   LOD down to small LOD, uploads original rows with
   **grTexDownloadMipMapLevelPartial@40** (slot `600110dc`), advances the host
   pointer by the level/aspect/format footprint and decrements LOD. It preserves
   supplied levels; no filtering/downsampling generator is present in this loop.
5. `THRASH_settexture@4`, `60002780`, passes the selected descriptor/token/BOTH
   mask to `grTexSource@16` at `600027aa` (slot `600110b4`). The descriptor range
   constrains available levels; enabling a mip mode does not create host images.
6. Native state dispatch calls grTexFilterMode (`60002f45`), grTexMipMapMode
   (`60002fff`), grTexClampMode (`60002d5b`) and grTexLodBiasValue (`60003258`)
   separately. Modern's import table pairs each name/slot;
   there is no assumption that old-driver slot addresses transfer to this binary.
7. Texture addresses consume the memory size returned by Glide, enforce the TMU
   range and 2MiB-bank boundary rules. Descriptors form a linked list. `treset`
   at `60002740` resets the allocation head from grTexMinAddress and frees the
   descriptor list. Pixel reads/copies and GPU ownership belong to the wrapper;
   this is not our pointer-token atlas ABI or proof of equivalent lifetime rules.

**Mipmapping conclusion:** this Windows THRASH path has a real supplied-level
upload loop, but that does not prove the game's requests contain multiple levels
in a particular run. The shared executable's thirteen static talloc sites still
have fifth argument0; the earlier bounded Web log belongs to a different driver.
Neither observation rules out adaptations or wrapper-generated GPU levels.

In bundled nGlide, grTexMipMapMode's body at `10011ef0` has conditional D3D9
MIPFILTER calls: value0/NONE in disabled branches, value2/LINEAR in enabled
branches; one quality branch also sets MIPMAPLODBIAS=-1. The numerical D3D filter mapping
is corroborated by [D3DTEXTUREFILTERTYPE](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dtexturefiltertype). This is positive evidence
of wrapper-side mip **selection state**, beyond our original-driver audit. It
is not proof that lower-level contents exist or that this branch ran with the
supplied configuration. The grTexLodBiasValue body at `100123a0` contains no
explicit bias read/store between two common helper calls; API availability alone
must not be equated with faithful application of the caller's bias.

The partial-upload handler at `10012860` has allocation/cache/format-copy and
texture source paths. Its backend level generation/content policy and effective
quality globals have not been closed by this bounded static audit. Consequently
**automatic mip generation in this exact Windows route remains unproven**.
We do not infer absence, add mipmaps by inertia, or port its closed implementation.
The auxiliary CPU mip tests remain, without enabling their model in the renderer.

## Demonstrated missing sampling behavior and minimal adaptation

Windows nGlide grTexClampMode export jumps from `10001023` to `10012170`.
The S and T branches independently map Glide Wrap=0 to D3D value1, Clamp=1 to
value3, then issue SetSamplerState (vtable offset0x114) for ADDRESSU=1 and
ADDRESSV=2. The branches cache each axis separately and call a queue helper when
state changes. Mirror=2 has a separate path; it is outside this increment.

These constants/semantics are corroborated by Microsoft's
[D3DTEXTUREADDRESS](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dtextureaddress),
[D3DSAMPLERSTATETYPE](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dsamplerstatetype)
and [SetSamplerState](https://learn.microsoft.com/en-us/windows/win32/api/d3d9/nf-d3d9-idirect3ddevice9-setsamplerstate)
contracts. This is an existing Windows sampler facility retained by Modern,
not a newly invented VEG feature. It is a demonstrated parity gap in our bridge.

The selected increment implements **only per-axis Wrap/Clamp**:

- `GlideTextureAddress` validates 0/1 and packs two wrap bits into the existing
  vertex word. No vertex buffer growth or new texture allocation is required.
- grTexClampMode forwards TMU0 requests. Invalid/mirror requests log and fail
  explicitly; they are not silently mapped to another mode.
- Every triangle snapshots both bits into all three vertices. The existing flat
  varying preserves prior triangles after state/source changes, without forcing
  an upload drain or changing presentation. Sampler state is independent of the
  source token and must not reset merely because a different texture is bound.
- The shader's four existing weighted bilinear taps wrap/clamp S and T separately
  within the bound tile. Hardware atlas wrap/clamp remains irrelevant because
  sampling uses explicit integer texelFetch. No tap accesses a neighboring tile.
- Color, alpha, fog, depth, UV scale, level0-only selection and upload contents
  stay unchanged. There is no material/HUD/mirror heuristic or new saved preference.
  The old unconditional wrapping changes only where a caller requests Clamp.

This does not solve large textures, complete mip selection, other Glide3 APIs,
or prove Windows pixel-level equivalence. No formerly reported symptom is used
as an acceptance claim or reopened for diagnosis.

## Updated parity matrix

| Windows Modern improvement | Providing component | Web status | Evidence | Necessary adaptation / validation |
| --- | --- | --- | --- | --- |
| High opponent/traffic model and original texture detail | Modern executable and Car Detail; original assets | Implemented selection paths; detailed appearance not fully visually validated | Same Modern EXE hash, pinned detail consumers and VEG/readme High behavior; <=256 bridge available | Compare High in a future appropriate sample after gameplay reload; do not label it absent or install an HD pack |
| Rotating wheels / retained side mirrors | Modern executable model/animation selection | Logic translated; full car/view coverage unvalidated | High-detail changes documented, native model/animation runs before graphics API | Scene-specific visual coverage remains, no duplicate animation added |
| Large textures up to 2048 | Executable AllowHugeTextures gate + Modern driver tables + wrapper capability | Absent beyond256; disabled in current INI | 12 verified log2/dimension entries and max-size query; 2048 statically bounded, not rendered here | Separate atlas/capability/format/memory design before enabling512; no higher limit or resource pack in this task |
| Mip chains / selection / bias | Modern controller supplied-level loop + wrapper state/backend | Largest-level only; complete chain use/generation in reference uncertain | Checked partial-upload loop; conditional nGlide MIPFILTER/quality-bias paths; prior Glide2 audit insufficient | Close wrapper chain/content policy before selecting mip adaptation; keep original contents |
| In-level bilinear filtering | Windows sampler + web manual shader | Weighted bilinear implemented, numerical regression checked | Texel-center/weight tests, old discontinuity reproduced independently | Shader/Safari appearance remains manual; no anisotropy/trilinear claim |
| Per-axis texture addressing | Driver state + Windows sampler | Wrap/Clamp subset; user tested the candidate and reported no anomalies | Pinned driver/wrapper mapping, independent mixed-axis tests and scoped manual observation | No further clamp test requested; exhaustive material coverage unproven; Mirror remains unsupported |
| Rear-view detail/camera/effects | Modern executable/settings, native resources, driver effects | Logic translated, partial downstream effects | Existing mirror/detail consumers; user good 720p mirror sample | High effects/cameras not all validated; do not classify missing from untested visuals |
| Original table fog + port density levels | Executable state + controller table + graphics bridge | Supported table subset; five-level menu workflow manually confirmed | Prior numerical real-table verification and user's Fog/menu test | Original intensity fidelity still open; enhanced powers are port features, not Windows options |
| HD, widescreen, HUD | Modern projection/HUD + driver modes + web presentation | Explicit1280x720, earlier modes and fullscreen have scoped manual validation | User logs/images/settings retention; translated FOV/HUD paths | Broader cameras/tracks not validated; no higher mode added |
| Menu texel alignment | Windows DX6/7/8 v1.6.1 fixes; Glide route already documented sharp | Web texel-center bilinear implemented; appearance scoped | Local v1.6.1 changelog distinguishes drivers | No DX backend or new alignment offset imported blindly |
| Color key, alpha comparators, gamma/dither, projected effects | Driver/wrapper and executable material state | Limited/unsupported subsets remain | Existing bridge no-ops/fatal endpoints and limited combiners | Prioritize only a separately demonstrated necessary consumer; no blanket effect parity claim |

## Tests, artifacts and one manual check

Candidate **nfs3-modern-texture-clamp-20261029T025113Z**, separate
`build/web-modern-texture-clamp`, same derived staging and all modes through720p.
No resources, saved preferences, fullscreen controller or fog levels are changed.
No new DLL, dependency, package, tool install, commit or push is made.

Technical checks include the reproducible **11-PE / 33-instruction** Windows
reference audit, preservation of every reference file fingerprint, all earlier
mip/Fog/menu/configuration/video tests, and new shared CPU/shader axis-mask tests.
The sampler compares all four Wrap/Clamp combinations across sizes1..256,
negative coordinates and tile edges against an independent tent-weight reference;
invalid state cannot change the old state. Captured masks remain immutable over
later transitions. Opposite material neighbors cannot enter the taps.
Executed: Release compile/link, **45 Python tests**, seven isolated WASM probes
(texture sampling, fog, menu, native video selection, config, video buffers and
mip descriptors), storage/Fog-state/fullscreen simulated-controller checks, and
launcher/runtime/resource checks passed. The new address sampler covers **12,996**
independent mixed-axis cases in addition to the existing **16,218** bilinear cases.
The package retains **974 assets**, with unchanged staged data contents. No
reference file changed; metadata fingerprints are rechecked after inspection.
CPU tests are not shader compilation, GPU readback or Safari appearance validation.

The previously requested check is now closed: the user manually tested the build
and reported no anomalies. This does not establish exhaustive material coverage
or a completed race in this build. No further clamp test is requested.

The earlier check described an existing Hometown scene/camera with saved settings
unchanged, looking for seams, repeated borders, blur or transparency changes.
The user's result closes that request. Materials whose samples remain inside a
tile can still look identical; no exhaustive coverage is inferred.

Next increments are evidence-based: large-texture/Modern-driver adaptation needs
its separate storage/ABI design; actual mip-chain content/selection needs a closed
reference flow. Neither is enabled as a side effect of the addressing correction.
