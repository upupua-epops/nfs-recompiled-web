# Graphics architecture decision: Windows Modern parity

## Decision and status

**Recommend B: translate the supplied Modern Glide3x THRASH 1.3.0 driver and
implement its required Glide3 contract over WebGL2.** Preserve the current
Glide2 route as the comparison/recovery implementation during migration. This is
a proposed architecture, not permission to replace the served driver now.

The historical baseline is **Modern 1.6.1 → Modern THRASH Glide3x 1.3.0 →
nGlide 1.05 → D3D9** at equal internal resolution, assets and game configuration.
The updated candidate uses nGlide 2.10 with an explicit backend/configuration and
is pending comparison, as recorded below. The historical wrapper does not limit
the fidelity objective. Generic Glide conformance, newer APIs, stronger fog,
smoother filtering or a successful link are not substitutes for reference evidence.
Use **Fog Original** for all reference comparisons. Medium/High/Extreme remain
optional port features, excluded from reference-fidelity acceptance.

This decision makes documentation changes only. The clamp candidate
**nfs3-modern-texture-clamp-20261029T025113Z** remains available. The user's later
manual test reported no anomalies, without exhaustive material coverage. All pending source/tests/resources/builds are preserved;
checkpoint **34782668f54a8b4588b36eb29cea685d4d82c5a6** is unchanged. No new driver
translation, migration implementation, build, game/browser execution, capture,
tool installation, commit or push is performed for this decision.

## Updated reference scope

The architecture remains option B. nGlide 1.05 is now the historical supplied
reference; nGlide 2.10 with explicitly selected Direct3D9 or Vulkan is a separate,
unvalidated candidate. This does not restart the migration or certify greater
fidelity from a version number. The [ARGB1555 report](modern-glide3-argb1555.md)
records the relevant release differences and comparison conditions.

## Evidence that determines the decision

[Windows graphics parity](windows-graphics-parity.md) records exact local paths,
PE versions, sizes, hashes and the preceding scope correction. In particular:

- The Modern executable is already the same accepted Windows executable. Its
  opponent-detail, wheel/mirror, projection and HUD paths should be retained.
- Current translated original driver: 93,382 bytes, SHA-256
  `f65f00e6fa6a5a67e11ff38d661b3d493474d0e075c9183a7b244b1143cea88e`.
  Reference Modern driver: 69,120 bytes, SHA-256
  `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
  They are different implementations, not two names for the same controller.
- Modern's verified dimension tables reach 2048, it negotiates maximum size with
  the wrapper, and its partial-level uploader preserves supplied rows/levels.
  These are static implementation facts, not a rendered 2048-texture result.
- nGlide 1.05 contributes independent sampler/backend behavior: per-axis
  addressing and conditional mip-filter/quality-bias state are established.
  Automatic lower-level generation, effective quality globals, precise depth,
  color/gamma and all texture-content policies are not closed by the audit.
- The thirteen original-route talloc argument setups and capped Web uploads do
  **not** establish what the complete Windows path does with mips. Finding an
  upload loop or an API name equally does not prove effective multi-level use.
- Current limits are implementation limits: square textures <=256, three 16-bit
  formats, one uploaded mip level, limited combiners/depth/alpha, ignored clip
  window/cull and other states. The clamp subset is numerically tested; the user
  later tested the candidate and reported no anomalies, without exhaustive
  material coverage. WebGL2's own capabilities are a separate layer.

A narrow static lookup-table check of the pinned Modern DLL finds **56 Glide
entries**, including grVertexLayout, grCoordinateSpace, grGet, context-aware
close, partial uploads and resolution/procedure queries. This is a loader
surface, not 56 newly required implementations or a reachability proof. The
optional `grSstWinOpenExt` string also exists; detection/semantics require a
specific check before advertising that extension.

Layout setup at native addresses `60002252/5e/6a/76/82` enables XY at offset0,
Z at8, Q at12, packed ARGB at16, and ST0 at24. Our Glide2 GrVertex is a fixed
60-byte layout with global reciprocal-W at32. Consequently the Modern vertices
cannot be cast to the old structure. Interpret the declared layout and verify
coordinate/Q/color semantics at the draw consumer before conversion. Do not
infer total stride or an extra perspective correction from offsets alone.

These API distinctions are corroborated by the released
[Glide3 interface](https://raw.githubusercontent.com/sezero/glide/master/glide3x/h3/glide3/src/glide.h).
[WebGL2](https://registry.khronos.org/webgl/specs/2.0.0/) supplies programmable
sampling/blending/depth mechanisms; that does not establish nGlide/D3D9 pixel
identity or the absence of a particular precision restriction in Safari.
No external implementation code is incorporated by this decision.

## Comparison of options

| Criterion | A — extend original Glide2 driver/bridge | B — Modern THRASH + needed Glide3 over WebGL2 | C — also translate nGlide 1.05, provide D3D9 over WebGL2 |
| --- | --- | --- | --- |
| Preserved behavior | Current working driver and Web fixes; same Modern executable/assets | Same executable **and same THRASH controller** as the reference; existing host fixes retained selectively | Same executable, THRASH and wrapper policies, subject to correct translation/backend |
| Behavior to recreate | Modern controller's capability, upload, layout/state and resolution differences, plus nGlide policy | Required Glide3 semantics and reference-specific nGlide backend policy | Windows/nGlide runtime dependencies and a D3D9 backend, including precision/presentation behavior |
| Fidelity risk | Upstream differences remain even after improving the shader; information/capability changes may require modifying or replacing original-driver logic | Removes one major source of differences; wrapper equivalence remains a separate obligation | Best opportunity to retain exact wrapper decisions; D3D9 emulation can still differ, and broad translation introduces new failures |
| Textures/mips | Extend current token/atlas contract and upstream driver limits; original-only audit is insufficient | Preserve actual Modern descriptor/partial-row flow and formats; design storage/ownership for it | Retain wrapper cache/conversion/mip choices if translated correctly; emulate its resource API |
| Translator/runtime work | Small local patches initially, then potentially extensive controller recreation | New pinned PE map, rebase/hints/callbacks and ABI adapter; reuse tested CPU/runtime primitives | Substantially wider executable/API surface, plus D3D9 resources/state/shaders and Win32 dependencies |
| Relative total effort | High and uncertain for **parity**, despite lower initial disruption | Medium-to-high, dependent on the driver-only feasibility gate | Very high/uncertain; no current D3D9 bridge or successful wrapper translation |
| Incremental validation | Good for individual corrections, weaker attribution of remaining controller differences | Strong staged boundary: controller output, graphics contract, then reference pixels | Isolated component tests possible, but much more infrastructure before useful rendering |
| Decision | Keep for recovery/control; not a lower-fidelity acceptance shortcut | **Recommended target architecture** | Contingency only; no migration work proposed now |

C is considered for a concrete reason: nGlide is an identified behavior provider,
with an actual local binary and D3D9 backend. Preserving it could avoid recreating
its mip/cache/quality decisions. It is not evidence that its translation is
feasible or economical. Its imports include D3D9, DirectDraw and numerous Windows
services; those are not supplied by our current Glide bridge. Redistribution/
reuse terms would need review. Other DirectX drivers/direct THRASH reimplementations
have no demonstrated advantage for matching this specific reference and are not
promoted as alternatives.

A is not intrinsically incapable of parity, and WebGL2 is not proven incapable of
representing the required effects. But extending A only at the Glide boundary
cannot recover behavior an earlier controller never forwarded. Reproducing those
Modern controller changes manually effectively adds another implementation to
maintain and compare. Choosing A because it starts with less code would not meet
the stated objective if that behavior is omitted.

B is recommended for preservation of reference behavior and testable boundaries,
**not because Glide3 is newer**. It must still emulate observed nGlide choices,
including intentional or incidental departures from a generic Glide specification
where those affect reference pixels. A standards-correct implementation alone
is insufficient evidence of parity.

## Feature-specific obligations

| Feature | A: required work / risk | B: preserved part and remaining obligation |
| --- | --- | --- |
| Opponent detail, wheels, mirrors | Keep Modern executable/settings; verify old-driver capabilities do not alter texture/detail choice | Preserve the same executable/controller negotiation; model animation is upstream, not recreated in the bridge; appearance remains visually checked |
| Large and rectangular textures | Replace square<=256 allocation assumptions; extend original descriptor/capability flow or explain equivalent forwarding | Modern tables/log2/aspect behavior retained; implement checked dimensions, masks, formats and storage. Static2048 is a candidate bound, not runtime acceptance; expose only verified capabilities |
| Formats, palettes, partial uploads | Current RGB565/1555/4444 subset and absent palettes/partial API need explicit extensions | Follow supplied formats, palette/source updates, row strides and offsets with checked guest ranges. Table presence is not proof all formats run; no fabricated conversion/alpha support |
| Mip content, selection, bias | Obtain actual reference content/selection before extending the one-level atlas | Preserve supplied levels; independently establish wrapper-generated levels and effective bias/filter policies. Do not call glGenerateMipmap as an unproven replacement or announce compatibility from chain support |
| In-level/inter-level filtering, addressing | Existing bilinear/clamp work reusable; user reports no clamp anomalies in the scoped test; mip mixing/precision remain separate | Adapt declared state, batch snapshots and native coordinate scale; match nGlide's active filtering/rounding, not an aesthetically stronger filter |
| Texture memory/lifetime | Current pointer-token ABI, allocator and deferred draw references require coherent redesign for added capabilities | Preserve Modern TMU memory/bank/descriptor semantics through an explicit translation to host resources; validate bounds/overlaps/queued generations. Do not reuse old token addresses as byte addresses |
| Depth/orientation | Current DEPTH16/LEQUAL and ignored bias/cull are known subsets | Retain native requests; implement comparisons/write/bias/culling needed by actual passes. Compare z/w convention, precision and clear/mapping with Windows; no claim current16-bit depth matches nGlide |
| Fog | Reuse tested table math and per-batch ownership, check old-controller equivalence | Verify Modern density/table/color/Q flow then reuse matching primitives. Original only for comparison; intensity/color/tables must not be tuned to conceal differences |
| Transparency/color | Fixed alpha cutoff and limited blend/combine modes need reference-driven completion | Preserve controller color/alpha state; recreate required alpha tests, color key, combiners, blend and gamma/color-format behavior. No opaque substitutes for unsupported passes |
| Lighting | Keep executable lighting; inspect old controller's projected/material path | Same executable/controller light submission retained; bridge still needs actual texture/combine/depth states. More brightness is not parity |
| Clipping | Existing software clipping remains; missing Glide clip/scissor has to be mapped correctly | Preserve native clip requests and layout; implement viewport/scissor/orientation with correct origin and input alignment. No culling-disable workaround or reopening of resolved symptoms |
| Resolution, HUD, fullscreen | Proven explicit modes and presentation stay available; extend only as needed | Replace original-DLL mode hooks with Modern enumeration/query adaptation; retain explicit1280x720 and earlier safe modes, FOV/HUD logic, CSS/DPR separation, fullscreen/focus and storage |

Default Windows AllowHugeTextures=0 and larger configured limits are separate
comparison profiles. Matching the default profile does not validate the optional
2048 path, nor justify silently discarding it from the long-term capability plan.
No HD texture pack is necessary to preserve original-resource detail.

## Migration boundaries and dependencies

No migration code is written now. Future changes must be explicit and isolated:

- Proposed graphics profiles `legacy-glide2` and `modern-glide3` both use the same
  Modern executable, not the retired original-game variant. Use separate generated
  directories, build directories and derived resource staging. Compile one THRASH
  DLL into each artifact; their shared filename/namespace must not collide.
- Pin each driver's hash, PE layout, export/callback map and generator provenance.
  Current `modern_inputs.py`, modern-layout, generator data ranges and known DLL
  subroutines explicitly accept the original DLL. They require a separate profile,
  not a relaxed hash check or reused address hints. Assess new indirect jumps,
  relocations and code/data boundaries; leave unknown instructions fatal.
- Current `web_video_modes.cpp` and five generated mode-read hooks name original
  DLL addresses. Keep the safe layout/allocation checks and user-visible modes,
  but verify Modern's own table/enumeration ABI before adding different hooks.
- Provide the `glide3x.dll` **host library interface** for the required contract;
  do not load the Windows wrapper in B. Distinguish decorated signatures,
  grGet/query results, context handles, grVertexLayout/coordinate space, callbacks
  and optional extension lookup from old Glide2 equivalents. A required missing
  operation must fail diagnostically; an unsupported optional extension can be
  reported unavailable when the driver handles that fallback correctly.
- Use a narrow vertex/state/upload adapter into a tested shared renderer where
  semantics match; do not force the new ABI into GrVertex or promise to keep the
  present atlas. Storage choice follows descriptors, row uploads, level contents,
  queued ownership and truthful memory budgets, not loyalty to an implementation.
- Retain SDL3/Emscripten worker-safe errors, canvas/context proxy handling, clocks,
  input/text, audio, config/persistence and confirmed Fog menu transaction behavior.
  Do not rewrite these while porting the graphics driver. Review Windows imports
  used by its initialization/callback/environment paths in small groups.
- Reproduce rendering-relevant nGlide policy explicitly; the driver filename alone
  does not supply it. Record reference config/environment and active effects.
  Do not silently discard gamma/filter settings or invent successful Windows
  services. Browser desktop/window behavior need not imitate Windows Z order.
- Review rights before incorporating/distributing external code. Local binary
  observations and our existing translator are available; no general source
  license for VEG/nGlide is inferred. New tools/dependencies require consultation.

## Minimum checks, without another general audit

The evidence is sufficient to recommend B. It is **not** enough to promise a
cost, a runnable Modern controller, or complete pixel parity. Two bounded gates
resolve the remaining decisions:

1. **Before migration implementation:** a later driver-only feasibility task for
   this single pinned DLL: establish its retained section/rebase map, export and
   callback entries, code/data boundaries, and the exact 56-entry loader plus
   optional extension contract. Trial generation into an ignored profile should
   enumerate new blockers and test representative descriptor, layout and mode
   fragments with synthetic inputs. This is proposed work, not performed here.
   If a normal required route needs unsupported semantics, document the exact
   blocker before expanding scope; do not reopen deferred CRT instructions merely
   because they occur elsewhere in the image.
2. **Before implementing mip policy:** close the already identified nGlide upload/
   texture-creation branch around `10012860` and conditional filter globals around
   `10011ef0`, rather than surveying unrelated drivers. Minimum distinguishing
   data are the actual backend level count, how lower-level contents are produced,
   the active filter/bias and a matching sample/material. A later authorized
   Windows diagnostic capture could supply these; current static support cannot.
   If still unavailable, preserve the uncertainty and do not choose either
   "no mips" or automatic generation by assumption. This does not block ABI work.

No new visual evidence is required from the user to choose the architecture now.
The user subsequently completed the clamp manual check and reported no anomalies.
This is not exhaustive material validation; no further clamp test is requested.

## Proposed milestones, acceptance and reversal

| Milestone | Scope | Acceptance / evidence |
| --- | --- | --- |
| 0 — freeze control and comparison protocol | Retain checkpoint, all pending clamp work and exact served artifacts; record reference configuration | Identify driver/wrapper hashes,1280x720 actual backing/target, equal track/car/weather/camera/High settings and Fog Original. Do not overwrite the user's saved fog setting automatically. User later tested clamp and reported no anomalies; exhaustive coverage unproven |
| 1 — isolated driver feasibility | New generated Modern Glide3x profile, no default/served replacement | Verified PE ranges/relocations/callbacks and translation tests; all blockers named. No unknown opcode turned into NOP, address hints borrowed or required failure reported as success. Stop here if fundamental translation feasibility is unproven |
| 2 — ABI and truthful capabilities | Host Glide3 lookup/context/layout/vertex/query adapters; limited verified capabilities | Isolated tests for ABI/stack cleanup, declared vertex/color/Q state, descriptor formats/masks/partial ranges and context lifetime; tests for failures and old-backend regressions. Linking recorded separately, not a startup result |
| 3 — executable preview and menu | Only when coherent artifacts exist, stage a clearly labelled preview on the same8001 server | Proposed `/glide3-preview/nfs3hp.html`; main URL keeps current route. User confirms startup/menu/name/options, correct mode selection/backing/CSS/fullscreen/input, no fatal log. No automatic game/browser launch or race completion |
| 4 — material/state fidelity | Reference-driven uploads/storage, needed filtering, alpha/depth/clip/fog/combine behavior | Numeric/synthetic content/offset/batch/lifetime tests and user comparisons of the same short scene with Fog Original, HUD/mirror and relevant effects. No neighboring-tile contamination, level invention, depth workaround or use of "looks stronger" as acceptance |
| 5 — gameplay and storage acceptance | User compares representative gameplay and later completes a race | Correct simulation/controls, presentation and audible behavior, race→results and reuse; preserve name/video/Fog settings across reload. Full races and audible assessment are manual. One run does not validate every track/camera/mode |
| 6 — promotion | Only after the required reference scenarios pass, propose making B the main route | Report unresolved differences explicitly; no silent fallback to A counted as B success. Keep A artifacts/profile recoverable until promotion/retirement is explicitly agreed. No promotion or commit/push authorized by this document |

These are sequential gates, not a schedule or claim that any B stage has passed.
The required reference scenario set must cover normal/menu, road and opponent
textures, transparent/alpha edges, mirror and enabled lighting/fog passes; select
small matched samples rather than a fresh general audit. Equal framebuffer size
alone is not image quality; screenshots must be at comparable in-game state and
capture scaling, not stretched CSS, with no unsupported visual-equivalence claim
from CPU tests. The user supplies visual evidence under the standing restriction.

Rollback is artifact/profile based, not a mid-race hot driver switch. Keep A's
HTML/JS/WASM/data/build-info and staging intact. Experimental B is served under
its own prefix with all relative resources/build IDs coherent; promotion/reversal
switches only the verified project server's directory/routes on8001. Never change
port or terminate an unrelated process. Display backend, build and driver/profile
identity when that future preview is implemented.

Shared saved-game compatibility is a separate gate: initially import a **copy**
of validated current settings into a clearly marked temporary preview session,
without writing the existing IndexedDB records. Do not change the database name,
reset saves or launch competing writers. Check raw config preservation and
resolution/profile-dependent ordinal handling before enabling B persistence;
confirmed names/dimensions/Fog must round-trip before promotion. Rollback must
leave the prior committed browser data usable, not require a user data reset.

## Validation and deferred scope for this decision

Only documentation and bounded read-only source/PE inspection are performed.
There is no new build ID; main remains
**nfs3-modern-texture-clamp-20261029T025113Z** at
**http://127.0.0.1:8001/nfs3hp.html**. The user has tested clamp and reported no
anomalies; no exhaustive material claim or further clamp request follows. Existing
technical results belong to that candidate and are not rerun or credited to B.
Code/source fingerprints are checked to preserve all pending implementation work.

The user no longer reproduces the prior rock/geometry symptoms at current
settings/View Distance Full; their cause is not demonstrated. Do not reopen that
investigation. One residual sign's onset, the60 CRT instructions and Credits → More
remain deferred. No FPS optimization, physics/timing change, new textures,
multiplayer, installation, commit or push is part of this decision.
