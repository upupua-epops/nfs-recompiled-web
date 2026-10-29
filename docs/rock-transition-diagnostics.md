# Right-rock transition and distant-object follow-up

**Deferred by the user:** [automatic native visibility diagnosis](native-visibility-diagnostics.md)
is now the active task. The launcher no longer arms this wall capture from Mark
phase. The procedure below is historical and is not a current test request.

## Manual result and evidence boundary

The user reports that both symptoms persist with
**nfs3-modern-texture-diagnostics-20261028T223703Z**: a brown patch appears
abruptly on the right rock wall, and distant objects appear on approach. The
prior bilinear correction is **not a demonstrated fix for either symptom**.
The referenced screenshots localize the stretch but were taken from different
positions; they cannot establish a same-position material change or its timing.
No screenshots/browser/game are inspected or executed by the agent.

The supplied 290-line log has SHA-256
`122ab358a08d21809ca7a463d1643b0bbd856a2c3b424e2ebc6306ce86f8799a`.
`scripts/analyze-texture-log.py` checks the logged rectangles independently of
the allocator and summarizes the existing CPU and browser write counters.
Local reports remain in `local/rock-diagnostics/`, outside Git.

## Atlas result: pending vertices do not prove overwrite

There are 32 bounded upload records. Five have pending vertices: renderer
132253, epochs 4..8, new tokens 0xc..0x1c. All are **replaced=0**, 256-square
tiles at y=1792, with x=1024,768,512,256,0. They do not intersect earlier known
tiles at x=1536/1280 or each other: shared edges have zero overlapping area.
The recorded replacements have zero queued vertices. There are **no**
`[texture lifetime]` records. The log's capped uploads/binds do not enumerate
every queued material, so these facts are not a global lifetime proof.

The uncapped aggregate counters provide stronger temporal evidence: **15 complete
windows totaling 73,252.44 ms**, approximately 22:55:26.767–22:56:40.019 UTC,
have both `textureUpload.n=0` and browser `texSubImage2D=0`, while Glide frames
continue. No new atlas upload is supported during those intervals. The log does
not locate the exact brown-patch event, and this does not exclude earlier bad
residency becoming visible later. It does make a new upload at that transition
an unsupported explanation. No unconditional upload flush, queue draining,
allocator replacement or texture-distance change is applied.

The isolated test additionally exercises the **actual GlideTMU allocator**:
reserve the 1x1 dummy, allocate the seven logged 256-square loading tiles,
verify pairwise nonintersection, then separately return/reuse a tile. The
synthetic reuse can intersect an old reference; it does not demonstrate that
the user's wall encountered that interleaving. Three Python tests distinguish
edge adjacency, true intersection, new tokens and pending counts.

## Clamp, borders and mipmapping

The log records requested Clamp/Clamp (1,1), then Wrap/Wrap (0,0); mip mode 1,
blend 0, and zero LOD bias are also requested. Clamp and mip selection remain
unimplemented in the bridge. **These are known contract gaps, not established
causes of the patch.** The old log stores only the first occurrence of each
state value. A later return to an already seen Clamp state was not recorded,
so its timing cannot be inferred from the last unique-state line.

Current shader taps are integer `texelFetch` indices wrapped inside each tile.
Thus the weighted level-zero sampler does not read an adjacent atlas tile at a
seam. With Wrap, however, a tile's opposite edge is sampled. If a material
actually requests Clamp, that is different: a controlled four-texel fixture
with a brown opposite edge gives .4 under Wrap and 0 under Clamp at s=.1.
The fixture establishes the distinction, not the identity of the rock texture.
No clamp, mip, filter, alpha, fog or texture-content behavior changes here.

Another prior diagnostic needs correction: translated C++ calls reserve guest
return space but do not consistently write the real x86 return PC there.
Values such as float bit patterns in the old `return=` field are **not reliable
caller PCs**. New logs call it `stackWord`; it is not used for symbolization.
The pinned static call sites in the prior audit remain separate valid evidence.

## Focused replacement for missing evidence

Extend the **existing Mark phase button**, not the render state or a new control.
When the user explicitly marks phase `race`, an atomic diagnostic request arms
two subsequent submitted frames. Each captures up to 48 distinct texture/state
keys whose depth-tested textured triangle bounds intersect the right-side ROI
(x=60..100%, y=25..85%). It logs at most six ranked materials per frame, with:

- Native TMU token, actual tile coordinates/size and renderer upload epoch.
- Current requested clamp on each axis, mip/blend request, effective Wrap/Wrap.
- Triangle counts, conservative UV extents, vertices touching/beyond the
  texel-center boundary and a conservative coverage rank.

Current requested state is retained even when its existing unique-state log is
capped or repeats a prior value. No captured request is applied to the renderer.
There is no GPU readback or added GL call. Sampling and rendering are unchanged.
The capture is dormant outside two manually requested frames, with a bounded
material vector and no new timer or log-refresh loop. It does not trigger from
automatic startup/intro markers. Main-thread requests use a checked atomic
counter; no worker UI or blocking proxy is introduced.

`[wall material]` identifies submitted candidates, **not pixel visibility or
world-object identity**. A bounding box may include off-ROI vertices and another
surface; rank is not a proof that a material is the wall. A before/after token
change can also reflect normal motion and visibility. Correlation with a
continuous clip is required before choosing a fix or adding a native object probe.

## Distant objects: separate native decisions

The verified candidate decisions remain `sub_41cdc0`: distance rejection at
**0x41ce6a**, geometric rejection via `sub_41bf30` / **0x41ce85**, then discrete
detail choice via **sub_41aa60** (results 0/1/2). View and mirror range setup is
in `sub_41d620`. The per-object path at **0x4cbde9** can clear a submission flag.
These are explicit pre-Glide block/culling/LOD decisions, not GPU texture
residency controls. Which one removes the particular reported horizon object
is still unproven. Do not change range tables or assume it is the rock's cause.

## Sources and technical checks

Candidate: **nfs3-modern-rock-diagnostics-20261028T230640Z**, separate
`build/web-modern-rock-diagnostics`, main URL
**http://127.0.0.1:8001/nfs3hp.html**. 1280x720, fog preference/default, native
tables, stored settings, physics and clocks remain unchanged. Prior artifacts,
all pending work and checkpoint e346c6a are preserved. No commit/push.

Changed for this follow-up:

- `include/lib/glidetexturetrace.h`, `src/lib/webtexturetrace.cpp`: bounded
  capture and atomic manual request, with no graphics-state mutation.
- `include/lib/gliderenderer.h`, `src/lib/gliderenderer.cpp`: read-only material
  snapshots/current requested state and accurate stack-word diagnostic labels.
- `src/lib/winapi/glide2x.cpp`: rename the stack-word helper; no API semantics.
- `web/shell.html`: route explicit race markers to the diagnostic request.
- `tests/web_textures.cpp`, `tests/test_texture_log.py`,
  `scripts/analyze-texture-log.py`, launcher/runtime checks: real allocator and
  overlap cases, Clamp/Wrap reference, two-frame/cap/ROI/state tests, native
  atomic export and manual-only request ordering.
- This record and manual/active-development pointers.

Release compile/link and isolated probes pass; neither game main nor browser
graphics were executed. All **30 Python tests**, the actual allocator/sampler/
capture probe, fog/video/config/storage/fullscreen and simulated launcher checks
pass. Runtime initialization checks the native capture export without game main.
Fragment shader bytes extracted from WASM and the resource bundle match the
preceding candidate: rendering behavior is deliberately unchanged. HTTP sizes/
SHA-256 and build/isolation/no-store headers match the four candidate artifacts.
Ignored `local/rock-diagnostics/source-state.json` and `http-artifacts.json`
record provenance. These checks remain technical evidence, not visual acceptance. Credits →
More and the 60 CRT sites remain deferred with their diagnostics intact.

## One manual test: continuous clip with two marks

Use the same circuit, car, camera, direction, weather, detail, 1280x720 and fixed
Fog Original (or fixed Off). Record one **15–30-second** clip:

1. Stop the car just before the known brown-patch transition, **without opening
   the pause menu**. Select phase **race** in
   the existing launcher and click **Mark phase**; it restores canvas focus.
   Keep recording while approaching slowly, with the right rock and horizon
   visible and without changing the camera or settings.
2. When the brown patch appears, stop the car without opening a menu and click the same **Mark phase** once
   more. Continue recording for a moment; do not finish the race.
3. Download the log. Return that log and the one continuous clip, naming the
   circuit/camera and the approximate second when the brown patch first appears.

The first and second requests should each emit an armed message, two `[wall
capture]` summaries and bounded `[wall material]` rows. These let us compare
candidate material/state/UV identity with the continuous event. No screenshot
pair from different positions will be treated as a same-position comparison.
If the data shows Wrap requested throughout, ignored Clamp is not a demonstrated
cause there; if the material changes with no upload, investigate native geometry,
material or LOD selection next. Missing mipmapping alone is not a diagnosis.
