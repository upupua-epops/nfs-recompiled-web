# Modern Patch 1.6.1 compatibility audit

Initial read-only implementation audit against checkpoint
`ebdbde222da80aa5f852d086a154c390942bff42`, November 2, 2026, followed by the
documented scoped Full HD implementation/user acceptance. The initial audit
itself changed no code, build, browser, test suite, resources or database.
The updated resolution rows reflect that later evidence. Native saved games, statistics,
ghosts and replays are outside this audit.

## Compatibility matrix

**V** = implemented and verified in the stated scope; **U** = implemented but
the particular behavior has not been verified; **P** = partial; **A** = absent;
**N** = not applicable to this platform/selected route. V does not mean all
cars, tracks, cameras, modes or Windows pixel equivalence are validated.
Technical CPU/GPU verification and user observations are distinguished below.

Owners: **E** translated Modern executable; **D** selected THRASH DLL;
**R** Win32/SDL/Glide-WebGL runtime; **Aset** staged resources; **L** launcher.
The main URL still uses the original Glide2 DLL with the Modern executable;
the isolated Glide3 profile uses Modern THRASH Glide3x 1.3.0. They are not the
same controller or capability profile.

| Documented feature / correction | Owner | Glide2 | Glide3 | Evidence and actual boundary |
| --- | --- | --- | --- | --- |
| Modern executable, portable CD data and no original installation/CD check | E + Aset + R | V | V | Hash-pinned 1.6.1 executable, derived overlay and real startup/races. This is not blanket verification of every patched instruction. [S1, S2] |
| Resolution selection, native widescreen through1280x720 | E + D + R | V | V |640x480,800x600,856x480,1280x720 retained. Native menu/Done/cancel/reopen and THRASH/GPU tests; user720p race logs establish real internal size, and the later Full HD test also accepts720p regression. No CSS/DPR substitution. [S3] |
| Native1920x1080 | E + D + R | A, current profile | V, scoped | Glide3 uses the Modern packed mode, checked FBO/depth/LFB storage and native projection/HUD. User accepts a Safari High/Full/Original race, mirror/HUD/minimap,93.24 valid seconds at0.999982x with zero discontinuities, and reload persistence. No all-camera/circuit or Windows pixel claim. [S3] |
| Additional5:4/16:10 modes and broad desktop/custom resolution support | D + R | P | P | Other unadvertised modes remain absent. Executable ratio acceptance and host GPU dimensions do not make arbitrary modes supported. This is a profile restriction, not evidence of a browser inability. [S3, S4] |
| H+ Automatic View Angle, corrected vertical FOV, Frame Size/camera shift | E | U | U | Native Modern math/options are retained; scoped widescreen operation works. Dedicated matched camera/FOV comparisons, including non-default choices, are not documented. Scaling the canvas does not implement these features. [S1, S3, S5] |
| HUD positions, fonts, borders, map points and gear layout at different aspects | E + Aset + R | V, scoped | U, broader appearance | User's Glide2 720p image/HUD/mirror approval is specific. Glide3 has real 720p targets and native HUD rebuilds, but not a complete visual checklist for all HUD layouts/cameras. Native layout fixes are present, not independently recreated in WebGL. [S3, S5] |
| Browser fullscreen, proportional resizing and focus/exit handling | L + R | V | V, technical/scoped | Standard Fullscreen API and CSS are shared; user fullscreen evidence and actual-dimension logs exist. This is the port equivalent, not the Windows wrapper's Alt+Enter implementation. [S3, S6] |
| High opponent/traffic model detail and better use of original car textures | E + Aset + D/R | U | U | Modern's selection logic is present; High is recorded in manual sessions. A setting/log alone does not verify every model/texture improvement. The readme requests a game restart after Car Detail changes; a live toggle is insufficient evidence. No external HD pack is implied. [S1, S5] |
| Rotating wheels, retained side mirrors and improved second-player models | E + Aset + D/R | U | U | Documented native High behavior is retained; no isolated moving-wheel/side-mirror or split-screen acceptance record. Not classified absent because of an old Low session. [S1, S5] |
| Rear View Detail geometry/distance, clouds, lightning, headlights and police flashers | E + Aset + D/R | P | P | Native levels and consumers exist; mirror rendering is exercised. Full material/effect fidelity is not established. Medium/High can change geometry as well as lighting, independently of the main view. [S1, S5, S7] |
| Rear View Camera locking and aspect-correct mirror projection | E | U | U | Native `rearcamera` and mirror detail consumers are retained. No controlled camera-lock/all-aspect comparison. The captured ground checkerboard was traced to an original material, not a demonstrated backend error. [S5, S7] |
| Full View Distance, including its mirror/night/split-screen improvements | E | V, scoped / U remainder | V, scoped / U remainder | User confirms Full removes the tested abrupt lateral-geometry changes in both routes. No definitive geometry cause or all-track/culling/night/split-screen validation follows. Residual sign popping stays deferred; no distance increase is justified. [S5, S8] |
| Original Fog On/Off | E + D + R | V | V, contract | Shared table math and native gates; Glide3 uses fragment reciprocal clip-W, not a transplanted Glide2 varying. CPU/GPU oracles and real fog-state calls exist. Matched Windows intensity/scene fidelity is still unverified. [S9] |
| Off / Original / Medium / High / Extreme in Advanced Graphics | E adapter + R + Aset | V | V, technical | One shared menu/preference, native boolean adaptation, Done/Cancel and restoration coverage. Medium/High/Extreme are port additions, not VEG features. Original preserves native inputs; the retired sixth preference alone migrates to Original. [S9, S10] |
| Alpha Intensity, transparent effects, shadows, vegetation/cables and shiny materials | E + D + R | P | P | Glide2 retains a limited material/alpha bridge. Glide3 has verified straight-alpha formats, comparators/blends, affine color, depth and state snapshots. Remaining scene-specific appearance is not Windows-validated; no universal cause/fix for halos is established. [S4, S7, S11] |
| Sharp menu text, dropdown priority, logo animation, HUD previews and other menu layout fixes | E + Aset + D/R | P | P | Native fixes and resources are included; menu drawing and name entry work. One later idle-menu observation did not show earlier trails, but not every animated/menu sequence is certified. Credits -> More is a known user-reported freeze, expressly deferred. [S1, S11] |
| Consistent keyboard menu navigation, Tab/Shift+Tab and keypad digits | E + R | P | P | Names/navigation have manual evidence; current Glide3 pause is manually validated. Complete key-state behavior is not implemented: GetKeyState/GetAsyncKeyState return zero. The pinned keypad path queries NumLock at 0x4ccacd. This does not prove a Shift+Tab failure. [S12] |
| Player-name, Graphics and Audio settings restoration in the browser | E writer + R/L | V | V | User-validated settings persistence with native configuration writers and acknowledged IndexedDB transactions. Separate namespaces are deliberate. This is port infrastructure, not a new VEG feature or validation of other save mechanisms. [S10, S14] |
| Multicore compatibility and reliable pause input | E + R | P; pause scope not newly audited | V, pause / P concurrency equivalence | Real SDL pthreads/TLS and guest serialization are implemented. FIFO fixes demonstrated VM starvation and the user confirms normal pause navigation. Guest execution is still serialized: Windows wrapper multicore performance is not reproduced just by enabling pthreads. [S13] |
| Native faster loading, optional loading splash and skip/abort behavior | E + R | U | U | Existing native code/INI options and successful real loading remain. No controlled claim of the readme's Windows loading-speed multiplier, all abort paths or cold browser loading; initial asset download is a separate cost. [S1, S2] |
| INI settings, driver validation, module paths and mode initialization fixes in 1.6.1 | E + R + staging | P | P | Profile reader, validated module identity and real initialization exist. Each profile deliberately selects a supported controller and disables native screenshots. This is not arbitrary driver loading or validation of every INI option/error path. [S2, S12] |
| Six languages and updated language-file checks | E + Aset + R | P | P | All six language resources are staged and the native language machinery remains; English has direct use evidence. Other languages are not manually validated. New port Fog labels are intentionally English in every language. [S1, S10] |
| Music playlist/random modes, volume/cancel/fade and intro-volume fixes | E + audio R | U, specific fixes | U, specific fixes | Corrected native routines remain; basic audio/Audio options and their restoration have user evidence. Individual playlist, random-category and audible fade cases are not thereby verified. [S1, S14] |
| EAX/3D-audio availability and fallback handling | E + R | P | P | Native fallback exists, but the runtime does not provide a complete EAX/DirectSound3D implementation; listener methods still assert. Do not advertise EAX from a menu entry or infer all audio uses PlaySoundA. [S14] |
| Built-in Print Screen export and shutter sound | E + GDI/WinMM R | A, disabled feature | A, disabled feature | Staging sets ScreenshoterEnabled=0. A limited resident PCM PlaySoundA subset exists, not complete screenshot encoding/export. Diagnostic framebuffer captures and Download log are not this player feature. [S2, S14] |
| Experimental 512/1024/2048 textures, additional formats and texture chains | E + D + R + assets | P | P | Modern DLL contains the larger dimension table and partial-upload loop; the backend permits only the supported square <=256 single-level formats. AllowHugeTextures=0, provisional 16-MiB virtual TMU and descriptor limits remain. No added HD resources. [S4] |
| Filtering, addressing, mip selection, color-key, gamma and precision fidelity | D + R; Windows wrapper in reference | P | P | Wrap/Clamp and supported bilinear paths are verified. Glide3 chains/trilinear/nonzero LOD bias, enabled color-key, non-identity gamma and other states remain unsupported. Dither state is represented in the RGBA8/depth24 profile; exact D3D9/Vulkan output is not established. [S4, S15] |
| Larger high-poly engine geometry buffer | E, then R/resources | U | U | The supplied patch documents the 0.8 -> 8-MiB engine-buffer increase. That is distinct from host vertex queues, texture budget and native heap setting. No high-poly add-on stress/visual acceptance exists; larger textures remain independently restricted. [S1, S4] |
| Full-HD/High/Full Windows-like performance | E + D + R | U, broad equivalence | P | Several scoped clock samples are near 1x; heavy-scene deficits and transient delays are documented. FIFO's short post-resume sample is not a comprehensive performance acceptance. No quality/timing reduction is warranted. [S8, S13] |
| Extended x87 precision and complete translated CRT/error paths | E + CPU R | P | P | The patch requests extended precision, but WASM uses `double` and rejects the Linux-only pedantic x87 implementation. 60 game CRT sites and 21 driver CRT sites retain explicit limitations. No observed physics divergence is inferred; no FPU change is proposed. [S16] |
| Other native fixes: loading termination, race-type selection, unlocked Ferrari/Mercedes in pursuit, camera-list handling | E + resources/runtime | U | U | Present in the documented, hash-pinned executable, without per-fix functional tests. “More than 200 changes” is not a count of independently verified web fixes. [S1, S2] |
| TCP/IP multiplayer, selectable port 9803/1030 and network-menu corrections | E + network R | A, usable network path | A, usable network path | Executable UI fixes do not supply a browser transport. No working multiplayer is implemented/validated; not classified N merely because browser networking differs. No network work proposed here. [S1; src/lib/winapi/wsock32.cpp] |
| Windows versions, SDB/UAC/WER, process affinity, desktop minimize and DWM flags | Windows OS/wrapper | N, exact OS mechanisms | N, exact OS mechanisms | Browser focus/fullscreen, worker diagnostics and resource staging are the relevant equivalents. Alt+Tab/context-loss/suspension recovery is not automatically certified by a Windows fix. [S1, S6] |
| DX5/6/7/8-specific texel alignment, fog/light-beam and Old Church fixes | Other Windows drivers | N, those drivers | N, those drivers | Neither selected route executes those patched DirectX controllers. Their release-note fixes must not be credited to our Glide bridge or assumed to fix a different artifact. [S1, S4] |

## Evidence hierarchy and reference index

The primary feature inventory is the supplied **Modern Patch 1.6.1 readme**,
`local/resource-audit-egqtxajs/patch-files/readme_en.txt`, not assumptions from
other games/ports. It identifies VEG and the 2016-10-28 release. Relevant lines:
6–19 key features; 64–109 settings; 144–158 v1.6.1; 160–176 FOV/HUD;
179–205 music/mirror changes; 208–277 cameras/models/engine/menu;
279–367 keyboard, screenshots and loading; 395–420 older executable fixes;
463–548 original widescreen/High/heap changes and driver ancestry.
This cumulative changelog is grouped by consumer above; not every minor
historical correction has a dedicated native-instruction or functional audit.
Native fix presence and correct downstream execution are separate claims.

No new web research is needed to identify this fixed local release. Existing
audits already contain primary Glide/nGlide/VEG references. The Windows route
remains **Modern 1.6.1 -> THRASH Glide3x Modern 1.3.0 -> nGlide 1.05/D3D9** as
the historical package reference; **nGlide 2.10** is the documented updated
candidate with explicit D3D9/Vulkan backend/configuration, not a tested visual
baseline. Greater recency or an API function name is not proof of fidelity.

| Source | Existing evidence / concrete code |
| --- | --- |
| S1 | Local readme sections/lines above and supplied nfs3.ini; no redistribution of resources. |
| S2 | [Modern integration](modern-web-integration.md), [Windows binary/route audit](windows-graphics-parity.md); nfs3.exe SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`, Modern DLL `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`; `scripts/prepare-modern-web-data.py:47–73`, `prepare-glide3-game-preview.py`. |
| S3 | [Glide3 720p](modern-glide3-720.md), [Full HD implementation/acceptance](modern-glide3-1080.md), [manual validation](manual-validation.md); `src/nfs3hp/web_video_modes.cpp`, `experiments/modern-glide3/open_contract.h`, `webgl_device.h`, `video_mode_probe.h`. Real G3 values are7/8/10/0x02d00500/0x04380780, not Glide2's private enum. |
| S4 | [Windows graphics parity](windows-graphics-parity.md), [architecture decision](graphics-architecture-decision.md); current `draw_contract.h:41–88`, `draw_pipeline.h`, `texture_arena.h`, `backend_profile.h:54`. Older initial-boundary statements in reports are historical, not current absence claims. |
| S5 | [Scoped graphics follow-up](modern-graphics-followup.md); pinned native reads: Car Detail 0x4b9fb9/0x4bbb70, mirror detail 0x47b38e/0x41c68c, rear camera 0x422922/0x45d957. Native selection precedes Glide submission. |
| S6 | `web/fullscreen.js`, `src/lib/window.cpp`, `src/lib/winapi/user32.cpp`; manual resize/fullscreen records in [manual validation](manual-validation.md). |
| S7 | [Transparency review](modern-glide3-transparency-followup.md), [mirror material reconstruction](modern-glide3-mirror-material-review.md). The latter reproduces 2,127 interior pixels from the original material; it does not close unrelated transparency issues. |
| S8 | [720p incident/LOD review](modern-glide3-720-incident-review.md), [scene load](modern-glide3-scene-load-review.md), [stationary comparison](modern-glide3-stationary-race-review.md), [draw sampling](modern-glide3-draw-sampling.md); `race_graphics_config.h`, `race_scheduler_audit.h`, `native_visibility_audit.h`. Full is independent of other High settings. |
| S9 | `include/lib/glidefog.h`, `draw_pipeline.h:100–110,337,398`, `draw_contract.h:41`, `state_delta.h`, `src/lib/gliderenderer.cpp`; [five-level review](modern-glide3-five-fog-pause-review.md) supersedes the older Original-only investigation. |
| S10 | `scripts/fog_menu_resources.py:8–9,94–103`, `src/nfs3hp/web_fog_menu.cpp`, `web/fog-state.js`, `web/user-storage.js`; [in-game menu](in-game-fog-menu.md), [Glide3 settings persistence](modern-glide3-persistence.md). Existing settings validation is in scope; other save mechanisms are not. |
| S11 | `draw_contract.h`, `draw_pipeline.h`, `line_geometry.h`, `src/lib/gliderenderer.cpp`; ARGB1555/4444, line/raster/state GPU reports and the opaque-presentation review. No scene-wide fidelity is inferred from synthetic probes. |
| S12 | `src/lib/winapi/profile.cpp:102,111`, `kernel32.cpp` module paths; `window.cpp` event translation; `user32.cpp:258–265,300–307` zero-return key queries. Existing generated instruction evidence: `sub_4ccaa0`, call at 0x4ccacd pushes VK_NUMLOCK=0x90, then tests AL bit0; async consumers include 0x451a51 and 0x45bd4e. This audit read existing translations/PE imports only, without regeneration or execution. |
| S13 | [FIFO proof and technical results](modern-glide3-pause-admission.md), `src/lib/mutex.cpp:24`, `serialized_bridge.h`, `tests/web_vm_admission.cpp`, `web_pause_input.cpp`, `web_glide3_threads.cpp`; **new user report after the checkpoint** supersedes that report's pending manual status. |
| S14 | [Functional audio review](modern-functional-audit.md), [settings persistence](modern-glide3-persistence.md); current DirectSound/audio lifecycle sources, `src/lib/winapi/playsound.cpp`, `dsound/idirectsound3dlistener.cpp:130`. The old pre-fix lifecycle finding is historical: consecutive-race audio was subsequently manually validated on Glide2. That does not validate every Modern music/EAX path in Glide3. |
| S15 | [Normal initialization/precision](modern-glide3-normal-initialization.md), [ARGB1555 and nGlide reference update](modern-glide3-argb1555.md), `draw_contract.h:78–85`, `contracts.json`. Interface inventory contains more entries than implemented operational contracts. |
| S16 | `include/fpu.h:319` (`Float=double` without pedantic mode), `CMakeLists.txt:109–113` (pedantic x87 unavailable for WASM); [CRT review](modern-crt-review.md), [driver translation inventory](modern-glide3-translation-feasibility.md); existing fatal diagnostics remain. `VirtualProtect` also explicitly fails unsupported requests (`kernel32.cpp:1314`); do not infer host protection from SDK mprotect success. |

### Latest manual pause acceptance

The user reports that **nfs3-glide3-pause-admission-preview-20261102T160549Z**
allows pause navigation normally in Safari. The supplied follow-up description
also reports pause keyboard activity without diagnostic loss and approximately
**1.00208x** accumulated simulation/real after resume, from a short sample.
This is user-supplied validation, not a new log independently parsed in this
audit. The previously established Node/WASM A/B is 4540 -> 0 barging acquisitions
and 26.889 -> 0.167 ms maximum input-thread wait, with matching GPU RGBA.
FIFO is now functionally accepted for that tested case. Do not reopen pause
or change its admission/synchronization absent a reproduced regression. The
short clock sample neither proves all physics nor settles heavy-scene pacing.

## Gaps that affect priorities

1. **Reference material fidelity remains the first graphics gate.** Current G3
   alpha/depth/filtering contracts are substantially more complete than G2's,
   but Windows parity for cutouts, cables, shadows and reflective/translucent
   vehicles is not established. Some evidence predates opaque presentation;
   the sky fix is accepted, the checkerboard has an original-material cause,
   and a later idle menu did not show trails. Require a current, identified
   material/primitive and matched reference before changing a shader. Do not
   count those as four proven active backend bugs or apply cosmetic fixes.
2. **Native High is not an HD pack or a missing feature to rewrite.** Its car
   texture/model/animation, mirror and FOV decisions are already upstream in
   the executable. The next step is a narrow scene/camera acceptance checklist,
   not replacement LOD, geometry, fog or camera logic. Full has already removed
   the tested lateral symptom; that investigation and the residual sign stay
   deferred. Follow the readme's game-restart requirement after changing Car
   Detail; do not infer full texture changes from a live toggle.
3. **There are confirmed capability gaps.** Unadvertised resolutions, textures
   above256, mip chains, nonzero LOD bias, color-key enabled and non-identity
   gamma do not become supported because the native DLL contains their code.
   Conversely, a native mip-upload loop does not prove effective lower-level
   use in the reference scene. Do not expand all Glide APIs preventively.
4. **There are shared runtime fidelity limits, not G3 regressions.** NumLock
   querying is concretely incomplete. Extended x87 arithmetic is also not
   faithfully represented. These facts warrant bounded consumer/risk analysis;
   neither establishes a reproduced keypad/physics defect in the latest test.
   Preserving current physics/timing and deferred CRT diagnostics takes
   precedence over speculative emulation changes.

## Ordered next tasks — proposals only

| Priority / bounded task | Impact | Effort / risk | Dependency and acceptance gate |
| --- | --- | --- | --- |
| P1 — Close one current reference-material difference | High visible-fidelity impact | Small investigation, medium implementation risk | Use existing frame/witness tools; if current evidence does not identify a material, one matched still/short scene, Fog Original, equal resolution/High/Full. Only then a failing CPU/GPU reproduction and minimum contract correction. Preserve all other pixels/states. |
| P1 — Finish heavy-scene Full performance acceptance separately | High playability impact | Medium, medium risk | Existing attribution and clock observer; one fixed 720p/High/Full scenario when authorized. Distinguish presentation, native update time and waits. Optimize only a measured bridge cost, with exact-image A/B; no pacing/physics/quality changes. The FIFO short sample is insufficient. |
| P2 — Verify native High cars/wheels, mirror and camera features | Medium/high fidelity, prevents unnecessary work | Low implementation effort: initially manual acceptance only | One nearby moving opponent plus a mirror/camera comparison using original assets. Identify a missing effect before implementing it. This audit does not request or execute that test now. |
| P2 — Inspect keypad/modifier consumers and one reproducible gap | Medium control correctness; shared G2/G3 | Low/medium, medium input-regression risk | Existing VK_NUMLOCK consumer is concrete. Isolate native behavior and SDL/browser state availability first; preserve confirmed names, navigation, driving and FIFO. Do not infer broken Shift+Tab from a stub alone. |
| Completed, scoped — Native Full HD | Medium feature coverage | Technical and user acceptance recorded; broader resource/performance cases remain scoped | Explicit THRASH enumeration/IDs, native FOV/HUD rebuild, checked color/depth/LFB/pitch/ranges, failure cleanup and lifetime tests pass. User accepts1080p race/settings restoration and720p regression. No DPR scaling or Windows parity claim. [S3] |
| P2/P3 — Add an actually required sampler/format/gamma contract | Scene-dependent | Medium/high, high visual-regression risk | Demonstrate a consumer/reference difference first; choose one of chains, bias, color-key, gamma or format, not a renderer-wide rewrite. Large textures require data/budget/lifetime evidence; no external pack is required for baseline compatibility. |
| Deferred / decision first — x87/CRT, EAX, screenshot export, locales | Conditional, not the current graphics bottleneck | Variable; full x87/CRT especially high risk | Preserve known limits. CRT only resumes for a reproducible required path. No physics arithmetic change under this audit. Screenshot/language extensions need an explicit user goal; Credits -> More stays expressly deferred. |
| Deferred / separate project — multiplayer | High scope, independent architecture | High effort/risk | Requires browser transport/session design, not merely port selection or transplanted WinSock. No network implementation proposed in this increment. |

No promotion of the experimental driver, implementation, new tests/builds,
manual-test demand, save-data access, commit or push follows this report.
