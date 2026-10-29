# Object appearance and texture-motion diagnosis

**Subsequent manual result:** both the right-rock brown patch and distant-object
onset persist. The bilinear correction is not a demonstrated fix for those
symptoms. [Focused follow-up](rock-transition-diagnostics.md) analyzes the supplied
log, separates pending counts from true overlap, and replaces unreliable
`return=` labels with stack-word diagnostics. Earlier call-return labels in this
historical record must not be used as runtime PCs.

## Scope and manual evidence

Reference **nfs3-modern-fog-levels-20261028T113513Z**: the user confirms that
Original → Medium → High visibly increases fog in Safari. The supplied 273-line
log contains one page/runtime session, applied Medium/High states and completed
IndexedDB writes for both. **Restoration after reload is not established.** No
assertion, abort or fatal-exception signature was found in this log. This does
not establish a completed race or other configurations.

The user also reports objects appearing on approach and nearby textures changing
strangely in motion, including in earlier builds. No recording or identified
surface/object was supplied. Their common cause is not established. The current
task preserves saved preferences, original fog tables/default, all resolutions
through 1280x720, culling, draw distances, physics and clocks. The agent runs no
game, browser, screenshot capture or visual inspection. All previous pending work
and checkpoint e346c6a remain; no commit/push is made.

## Verified native flow before WebGL

`scripts/audit-object-texture-flow.py` verifies generation provenance and exact
pinned PE inputs, then checks instruction bytes/decoding at 45 native sites and
the import-result pairing/call sites for 11 Glide APIs. In-memory relocation is
the translator's existing 0xaa3200 driver base. Results stay ignored under
`local/texture-diagnostics/native-flow.json`; this is static evidence, not an
execution trace of the reported object.

1. Modern `sub_419c20` uses the `.frd` suffix, path builder `sub_41d8a0`, file
   loader `sub_4e0ec0`, and cursor/copy helper `sub_419bf0`. At 0x419c82/89 it
   reads the header's last block index into **0x5dd83c**; the inclusive loop at
   0x419c8e processes the block records, per-block counts and allocations.
   Hometown's supplied `tr00.frd` has last index **119** at file offset 28,
   hence 120 loop entries, not 119. No FRD resource is modified or published.
2. Block selection in `sub_41cdc0` scans the candidate list, skips signed index
   -1, computes a **0x5c0**-byte native block stride from base 0x571370 and tests
   squared X/Z separation against the current view's range at offset 0x34.
   0x41ce6a branches to the next candidate on rejection. `sub_41bf30` supplies
   another geometric rejection test before the distance-detail selector
   `sub_41aa60`. Exact semantics of every bound and visible-tree identity are
   not established merely by naming this candidate path.
3. `sub_41aa60` compares squared distance with two native thresholds at view
   offsets 0x44/0x40 and returns **0, 1 or 2**. This is direct evidence of
   discrete native LOD selection. Per-object path `sub_4cbc90` separately uses
   viewlevel-dependent multipliers (1, 1, about .85, about .70); a failed threshold
   at 0x4cbde4/0x4cbde9 clears the object's submission flag. It is not yet proven
   that a particular reported tree uses that exact per-object path.
4. Menu bindings identify **viewlevel → 0x6fbc28**, **hrzlevel → 0x6fbc2c**,
   **sfxlevel → 0x6fbc30**, plus car/mirror detail. `sub_41d620` chooses the
   native range-table row at 0x41d6e4 by viewlevel, applies night/mode offsets
   and mirror detail, and converts fixed-point view fields. Horizon has separate
   consumers at 0x47a8fe and 0x47b380. Graphics High is not assumed to remove
   these original range, LOD or pass-selection rules. Numeric initialization
   snapshots are not a complete record of every in-race UI setting.
5. Projection, object submission and most world/frustum decisions precede Glide.
   The bridge receives screen-space triangles, reciprocal W and texture s/w,t/w.
   Having the resource in MEMFS does not submit a culled block, instantiate an
   omitted object or make a texture resident in the GPU atlas.

## Texture path and independently demonstrated defect

Native game resource loading/decompression feeds the driver's texture descriptors;
the renderer receives their decoded 16-bit texel pointers, not QFS file paths.
`THRASH_talloc` / `sub_aa54b0` allocates driver descriptors;
`THRASH_tupdate` / `sub_aa5630` uploads through `grTexDownloadMipMap` at
**0xaa565b → slot 0xab46c8**. `THRASH_settexture` / `sub_aa56d0` selects through
`grTexSource` at **0xaa56fa → slot 0xab46d4**. Import lookup/result stores are
interleaved: the audit must skip the preceding lookup's result before associating
a new symbol. Both slots are independently checked against these argument setups.

`glide2x.cpp` accepts square RGB565/ARGB1555/ARGB4444 data. `setTextureData`
converts the largest supplied level to RGBA, byte-swaps for WebGL upload and puts
it in a tile of the single **2048x2048, one-level atlas**. Smaller mip levels are
not uploaded. `grTexSource` captures tile coordinates/size in each queued vertex;
Z-test, Z-write, destination blending and fog are captured in draw batches.
Draws are actually submitted at swap. GPU residency is separate from the
browser's preload/MEMFS and native resource allocations.

**Confirmed port sampling defect:** `grTexFilterMode` requires both arguments
to be bilinear, yet the previous shader always averaged four nearest samples
at +/-0.25 with equal weights. That is a box approximation with discontinuities,
not the requested bilinear interpolation. On a synthetic 0/1 stripe, moving s
from **1.249 to 1.251** changed the old result **0.5 → 1.0**; the correct weighted
result is **0.749 → 0.751**. At s=1.125 the old result .5 should be .625.
This reproduces a defect without running the game or GPU. Its contribution to
the user's particular surfaces remains a manual visual question.

The isolated correction uses the existing native coordinate scale
`(sow/oow,tow/oow)*width/256`. For each axis, the first neighboring texel is
`floor(coordinate-.5)` and the weight is `coordinate-.5-first`. Four integer
`texelFetch(...,0)` taps are wrapped inside their own atlas tile and combined
with the two fractional weights. It changes neither tile allocation nor texture
content, alpha-test threshold, mip selection, fog, projection or draw distance.
RGBA channels use the same weights. No hardware Voodoo quantization/dithering
equivalence is claimed.

Primary contract: the [3dfx Glide Programming Guide, texel coordinates and filtering](https://www.gamers.org/dEngine/xf3D/glide/glidepgm.htm)
defines texel centers and bilinear weighted sampling; its mipmapping discussion
explains the separate minification requirement. A correct level-zero sampler
does not replace a mip chain. No external implementation code is copied.

## Separate hypotheses and discriminating evidence

| Symptom / hypothesis | Code evidence / status | Discriminator and missing evidence | Smallest next test |
| --- | --- | --- | --- |
| A: native block range/frustum selection | Verified distance comparison and rejection before Glide; known behavior, not proof the port matches native execution at every branch. | Whole silhouettes appear at repeatable world positions; loading earlier cannot repair a deliberate rejection. Need the actual object/location/camera. | Same 15–30-second approach with unchanged settings; pause/stop around first appearance. |
| A: native discrete model/block LOD | Three native detail results and object thresholds verified; assignment of the reported vegetation to a path is uncertain. | A standing object's shape changes versus an entirely absent silhouette appearing. Need a clip showing that boundary. | Include road-side trees and the full horizon while approaching slowly. No distance increase. |
| A: alpha-cutout or texture sampling visibility | Vegetation can depend on alpha texturing; largest-level-only filtering and fixed alpha discard are bridge limitations. Actual affected material is unproven. | If triangles exist but foliage pixels change with subpixel motion, the silhouette can look like a geometry pop. No triangle/object-to-clip identity yet. | Compare the same approach with the corrected sampler; report whether silhouette onset or only edge shimmer changed. |
| B: wrong level-zero bilinear weights | **Defect demonstrated and corrected** by the stripe fixture. | Near magnified detail should vary smoothly; does not establish distant minification fidelity. | Short clip of the same nearby road/verge surface before/after, if an old clip exists; no need to rerun an old artifact. |
| B: missing mip selection / bias | Only largest level uploaded; `grTexMipMapMode` / `grTexLodBiasValue` ignore requests. Driver call sites 0xaa5e39 / 0xaa60ba are verified. | Distant/receding detail shimmer can persist without an upload or slot change. Need actual requested mode/bias and material. | New bounded state logs plus the same moving surface. Do not implement all mip modes speculatively. |
| B: atlas overwrite before deferred draws | **Static lifetime risk**, not a demonstrated occurrence in the supplied session. Upload returns the old slot immediately; queued vertices retain its coordinates but not a copy of its texels. | A→queue triangle→replace A in overlapping tile→swap can make the queued triangle sample B. Need an actual overlapping replacement while textured old vertices are queued. | `[texture lifetime]` with `queuedOldVertices>0` and `overlap=1`; correlate epoch/time with a visible texture substitution. No premature allocator/draw-order change. |
| B: ignored clamp / material state | Native clamp call 0xaa5bf9 reaches an ignored API; vertices currently force wrap on both axes. Clip/cull/chroma/alpha-reference requests are also incomplete. | Seams/repeated patches on tile edges differ from general shimmer. Missing cull mostly permits extra faces, not by itself missing distant geometry. Need actual state values and affected pass. | Inspect bounded `[glide requested]` records; fix only a demonstrated consumer next. |
| B: decode/UV/depth error | Source formats and byte order are explicit; UVs divide by reciprocal W. No temporal decode error or extra perspective correction is demonstrated. | A stable channel error differs from changing material identities; coplanar depth flicker differs from a scrolling texture. | Clip the affected surface and name whether it shimmers, flickers between textures or slides. Avoid assigning one cause to all three. |

Independent static capacity risks remain: the virtual TMU address lookup has
2048 host pointer entries while the API advertises a much larger virtual range;
addresses are pointer-sized tokens, not real byte budgets. The descriptor pool
is also bounded and its free-list does not consolidate. This audit does not
demonstrate exhaustion in the supplied run or increase those capacities. New
upload/bind addresses help decide whether a targeted address/lifetime test is next.

## Bounded diagnostics and changed sources

- `include/lib/glidetexture.h`: shared C++/GLSL texel-center/weight expressions
  and CPU numerical reference; no game or resource-format rewrite.
- `src/lib/gliderenderer.cpp`, `include/lib/gliderenderer.h`: corrected level-zero
  sampler and read-only diagnostics. First eight uploads, eight further replacement
  reports, eight binds, sixteen pending-replacement inspections and twenty-four
  distinct requested states **per renderer**, with resource handle, virtual TMU
  token, source guest pointer, call return PC, tile, size, format and LOD range.
  Native requested states are labeled with the actual partial/ignored effect.
- `src/lib/winapi/glide2x.cpp`: forwards only diagnostic source/call identity and
  requested filter/mip/bias/clamp/clip/cull/alpha/chroma/mask values. It does not
  add unsupported state semantics or change state return values.
- `tests/web_textures.cpp`, `CMakeLists.txt`, `scripts/build-web.sh`: isolated
  numerical regression target. `scripts/audit-object-texture-flow.py` reproduces
  static evidence against verified local PE inputs.
- Manual validation, active-development and fog-level records preserve the
  user's limited new evidence and point here.

No per-frame dump, texture readback, global keyboard log, new UI-refresh timer or
unbounded image/data/hash dump is added. Pending-atlas scanning is limited to
sixteen replacements with queued vertices, excludes untextured vertices and does
not reorder, block or present frames. A guest pointer/token is **not a filename**;
mapping a particular compressed archive to a surface still needs native consumer
identity. Absence from a capped trace is not proof that a state was never used.

## Build and technical checks

Candidate **nfs3-modern-texture-diagnostics-20261028T223703Z** is separate in
`build/web-modern-texture-diagnostics`, served at
**http://127.0.0.1:8001/nfs3hp.html**. Previous fog/720p and Debug artifacts remain.
1280x720 and all previous supported modes are unchanged. No preference is silently
modified; Original remains the default and High is not made the default.

Release compilation/link passes. The isolated WASM sampler probe reproduces the
old jump and passes **16,218** independent two-axis tent-weight cases, all square
sizes 1..256, exact texel centers, negative coordinates, wrap/clamp reference
edges and single-texel tiles. The runtime still uses wrap; testing the pure clamp
reference does not claim native clamp support. Shader strings extracted read-only
from the old/new WASM verify the fixed-tap/weighted change and retained q divide,
fog gate and alpha threshold; this is **not GPU shader compilation**.

The fog probe/36 synthetic captures, video capacity and six-mode selection probes,
native config adapter, controlled storage/fog controls/launcher/fullscreen tests,
27 Python regressions and runtime initialization pass. Runtime checks load the
pthread pool and 972 assets without calling game main. Remaining 60 CRT sites
retain explicit fatal diagnostics; Credits → More remains deferred. No frame-rate,
audible, game-startup or visual result is inferred from these tests.

The fixed-port server's previous project identity was verified before replacement.
HTTP sizes/SHA-256 for HTML, JS, WASM and data match the candidate manifest and
return the candidate ID, no-store and pthread-isolation headers. These checks and
source/artifact correspondence stay ignored in
`local/texture-diagnostics/http-artifacts.json` and `source-state.json`. The data
bundle matches the reference fog-level build; prior artifacts remain intact.

## Manual comparison: no full race

1. Confirm the candidate ID at the main URL and 1280x720. Keep the same circuit,
   car, camera, weather, direction and graphics settings as the reported symptom.
   Explicitly choose **Original** (or Off for both comparisons) in the launcher;
   do not use Medium/High to hide the horizon. Record your choice. Existing saved
   preferences are not changed by the build itself.
2. Record **15–30 seconds**, starting from a repeatable landmark before the
   problematic trees. Keep the same forward driving camera, horizon/tree line
   and nearby road/verge visible. Approach slowly, briefly stop where an object
   first appears, then continue. No need to finish the race. If the symptom is
   elsewhere, use that actual circuit/landmark instead of assuming Hometown.
3. Report circuit, car, camera, weather and relevant View Distance/Horizon/detail
   values in text, plus the landmark or approximate clip second for each symptom.
   Distinguish a whole object appearing from foliage edges, and road shimmer from
   a visibly different texture being substituted. An existing old clip is useful
   but not required; do not clear saves or switch to an older schema-1 build.
4. Download the full log after that short approach. Needed records are build
   identity, `[glide requested]`, `[texture upload]`, `[texture bind]` and
   `[texture lifetime]`. Return the clip and log; no automatic visual inspection
   or additional complete race is requested. New sampler/near-detail behavior
   and any remaining object pop still await this evidence.

Next bounded correction depends on evidence: a positive pending-overlap event
prioritizes a real renderer-queue lifetime fixture and a minimal atlas lifetime
barrier. Otherwise, persistent receding-surface shimmer with an enabled native
mipmap request prioritizes that used mip subset. For whole-object onset without
texture events, first trace the identified native block/object rejection; do not
increase its distance or implement an unrelated Glide state to mask it.
