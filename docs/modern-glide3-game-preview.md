# Integrated Modern Glide3 startup preview

Current preview: [High-quality timing and ordered vertex submission](modern-glide3-high-quality-performance.md),
**nfs3-glide3-game-preview-20261031T212323Z**. The following startup milestones
are historical. Sky alpha=false and context improvements remain; High race
performance and remaining transparency reports are not declared validated.

**Latest:** [ARGB4444 single-level support and visible Game Setup](modern-glide3-argb4444.md),
build **nfs3-glide3-game-preview-20261030T230350Z**. The natural introduction
finishes and a recognizable menu is visible in Safari26.2, with overlay/trailing
artifacts still present. No menu interaction, race or Windows parity is validated.
Historical missing-ARGB4444 startup reports below are superseded for this subset.

**Latest image finding:** [MAD introduction and menu texture boundary](modern-glide3-startup-image.md).
The original input-fixed preview shows Dolby Surround at eight seconds; the
15-second black capture was insufficient to establish a persistent failure.
Automatic playback finishes after about100 seconds, then menu texture binding
reaches an explicit unsupported-upload/source boundary. No menu interaction or
visible menu/race validation is claimed. Latest diagnostic build:
**nfs3-glide3-game-preview-20261030T120218Z**.

**Latest:** [DirectInput initialization fix](modern-glide3-input-initialization.md),
build **nfs3-glide3-game-preview-20261030T111308Z**, removes the demonstrated
NULL-success COM initialization recursion. Startup continues for the observed
15 seconds, but the canvas remains black; a visible game startup is pending.

**Follow-up:** [Original Glide3 fog implementation and next startup failure](modern-glide3-fog.md)
supersedes the fog boundary below. Build
**nfs3-glide3-game-preview-20261030T105701Z** accepts mode2, then reaches a
separate guest initialization recursion. The report below retains the first
preview's historical evidence; it is not the latest startup result.

Build **nfs3-glide3-game-preview-20261030T103001Z**:
http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261030T103001Z/nfs3hp.html

This is an opt-in **temporary session**, not the main game build. Safari 26.2
executed real NFS startup, opened the translated Modern controller, accessed both
color surfaces and presented two cleared buffers. It then stopped explicitly at
**grFogMode(2)** (GR_FOG_WITH_TABLE_ON_Q). No textured game draw, introduction/menu, controls, race, audio
quality or Windows visual parity is validated. No menu/race navigation or
screenshots were performed. The single game interaction was Start game.

The functional main URL remains /nfs3hp.html with
**nfs3-modern-texture-clamp-20261029T025113Z**, including its resources and saves.
No main artifact was overwritten, server restarted or port changed. All
accumulated pending work and checkpoint 34782668f54a8b4588b36eb29cea685d4d82c5a6
remain intact; no commit or push was made.

## Isolated profile, inputs and reproducibility

Root CMake option NFS_GLIDE3_GAME_PREVIEW defaults OFF. When ON, the profile uses
experiments/modern-glide3/game_preview.cpp instead of nfs3hp_main.cpp and links the
separate Modern translation selected by NFS_GLIDE3_GENERATED_DIR. The game and
isolated probes share runtime_api.h, the backend, typed wrappers and contracts;
the probe's entry/tests do not run in the game.

The 69,120-byte controller remains the pinned Modern 1.3.0 PE32, SHA-256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
No new x86 instruction semantics were introduced. The 21 driver CRT sites and
60 game CRT sites remain fatal/deferred, without a reachability claim.

- Driver generation: build/modern-glide3-game-driver-generation-v3.
- Adapted game generation: build/modern-glide3-game-generation-v3.
- Derived resources: local/web-data-glide3-game-preview-v1.
- Compile/link output: build/web-glide3-game-preview-v1.
- Separate staging: build/web-modern-texture-clamp/glide3-game-preview/<build ID>.

prepare-glide3-game-preview.py verifies both generations, copies the game sources
and applies one structural constructor transformation: append the Modern image
sections before MemMap creates the guest heap. This is a source adapter, not a
hand edit of generated C++. Every changed/generated file is fingerprinted.
The original translated image set and registries remain available to satisfy the
existing executable's layout; original Glide2 THRASH about/init/setvideomode
exports are guarded to abort on fallback in this profile. They do not initialize
or draw. Glide3 has separate state, texture reservations, programs and FBOs.
DirectDraw shares the SDL context, not the Glide2 renderer or its atlas.

The combined image has 27 sections and ends at 0x01016600. Static generation checks
reject overlaps and duplicate methods/imports; runtime registration rejects
collisions and checks 1,607 relocated HIGHLOW cells, 60 IAT slots, 514 Modern
entries and zero BSS before execution. The game retains its resource image.
Modern is registered under a private library and bound to the verified
C:\drivers\nglide\voodoo2a.dll path. Module lookup and GetModuleFileNameA use real
bindings/handles; the captured module handle is passed to actual DllMain.
Original eacsnd/softtria remain their existing translated modules. The neighboring
nGlide DLL is resource/path evidence only, never translated or executed.

The resource tool copies the existing prepared layer and the pinned nglide
folder without changing references. Only the derived nfs3.ini changes selection
from webglide2 to nglide; NoMovies=0, AllowHugeTextures=0 and the supplied menu/
assets remain. --reuse-data checks an already derived layer without rewriting it.
The source nfs3.exe/controller/reference archives remain intact.

A fresh reproduction uses existing tools only:

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
# Use NEW ignored output paths; see the generator's --help.
local/modern-tools-py313/bin/python -B scripts/generate-modern-glide3.py \
  --dll local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll \
  --harness-control-generation build/modern-fog-menu-v2/disassembly_modern \
  --output build/modern-glide3-next-driver
local/modern-tools-py313/bin/python -B scripts/prepare-glide3-game-preview.py \
  --game-generation build/modern-fog-menu-v2/disassembly_modern \
  --driver-generation build/modern-glide3-next-driver \
  --data local/web-data-fog-advanced --output build/modern-glide3-next-game \
  --output-data local/web-data-glide3-next
emcmake cmake -S . -B build/web-glide3-next -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DNFS_GLIDE3_GAME_PREVIEW=ON -DNFS_WEB_FLAVOR=glide3-game-preview \
  -DNFS_GLIDE3_GENERATED_DIR="$PWD/build/modern-glide3-next-driver" \
  -DNFS3_MODERN_DISASSEMBLY_DIR="$PWD/build/modern-glide3-next-game" \
  -DNFS3_WEB_DATA_DIR="$PWD/local/web-data-glide3-next" -DNFS_WEB_API_TESTS=ON
cmake --build build/web-glide3-next --target nfs3hp -j4
local/modern-tools-py313/bin/python -B scripts/stage-glide3-game-preview.py \
  --build build/web-glide3-next --served-directory build/web-modern-texture-clamp
```

Release uses the existing O3/g2/pthread/SIMD game profile with assertions and
symbol map. The O2/g2/ASSERTIONS2 isolated probe remains a separate build. Debug
can be configured in another directory; it does not replace the main/performance
artifacts. No SDK, toolchain, MMX/FPU, physics, timers or speed changes were made.
Existing pthread/memory-growth and 458 MiB asset-bundle warnings remain.

## Temporary storage and coherence

The accepted 010101Z reference and the default preview option remain temporary.
An explicitly separate opt-in [persistent Glide3 profile](modern-glide3-persistence.md)
now uses `/nfs3-glide3-user`, without reading or importing Glide2's database. The
temporary-profile guarantees below still apply to the original/default profile.

The preview loads neither user-storage.js nor the production persistent-storage
controller. It does not mount/read/sync IndexedDB, restore preferences, migrate a
schema or open the user's database. All game writes stay in its fresh MEMFS and
are discarded on reload. Existing saved names/video/fog preferences are untouched.
The preview uses cold configuration and Original port fog, not the user's saved
profile. It creates real empty fedata/config, fedata/stats/carspecs and fedata/save
directories, exactly the writable structure needed before startup; it does not
fabricate config.dat or return success for a missing resource/API. File-close
notifications have no persistent controller to notify. Temporary fog commits
remain session-only if reached. The launcher explicitly rejects an existing
persistent mount/controller.

The first attempted preview lacked fedata/save and reached the still unsupported
CreateDirectoryA. The production storage setup creates this folder. Preparing
that same empty MEMFS directory corrected the preview setup without pretending
CreateDirectoryA was implemented or changing the shared filesystem contract.

Every preview has its own HTML/JS/WASM/data/symbol hashes and manifest. The launcher
checks its ID and JS/WASM/symbol hashes; the large data package is verified during
staging/HTTP without another 480 MB browser hashing copy. The parent server's header
still identifies the unchanged functional build; the preview uses its own
manifest and compiled build log. Sources, generated manifests, compiled header
dependencies and artifact fingerprints are retained. Staging refuses overwrite
and checks main artifacts before/after copying. No cache explanation is inferred
from a mismatch that was not observed.

## Real threads and context ownership

Actual NFS calls THRASH_about before creating its window. Discovery therefore
uses an actual temporary browser WebGL2 context and verifies the advertised FBO
modes, then retires it. BackendCatalog keeps an owned measured discovery snapshot,
explicitly labeled SDL-context-pending; it does not retain a dangling device
pointer or claim a live game context. Opening the real mode rechecks the actual
SDL context/FBOs and attaches the live provider without resetting selection,
registered callback or lifecycle generation. Synthetic Node catalogs stay distinct.

The real SDL window is created by guest thread 4; graphics subsequently run from
primary guest thread 1. A fixed-thread probe owner check correctly rejected this
sequence until the integration adopted a serialized context lease. Each Glide
export now verifies that its caller has the actual guest execution mutex and a
matching FS+4 thread identity. The try-lock check reads ownership under the SDL
mutex and does not busy-wait. Under that lock it makes SDL's shared context
current for the caller, executes the correctly typed wrapper, restores the
neutral FBO/scissor state and releases it. Physical WebGL execution stays on the
browser via the existing proxy/OFFSCREEN_FRAMEBUFFER mechanism. There is no
concurrent guest graphics access or canvas transfer between workers. Unlocked
or foreign contexts are rejected, not accepted by dropping the owner check.

The final startup log observes host 95784616 then 6868392 as serialized callers,
with guest IDs 4 and 1 and distinct FS mappings. These IDs are session-local, not
requirements for future runs. The SDL default context reports 16 depth bits;
our owned auxiliary FBO is independently allocated/verified at 24 bits. Do not
conflate those storage objects. Native pageflip and changed front-surface writes
commit the proxied framebuffer through SDL and emscripten_webgl_commit_frame.

WinApplication::runThread has an optional lifecycle hook (null for the functional
route). It registers/retire DriverTLS before the FS mapping is freed. Actual
DllMain PROCESS_ATTACH executes once, in the same primary context as NFS entry
0x4f7fa0; TLS survives that transition. Game and DLL TLS imports share the bounded
64-slot implementation. The native callback table and translated guest methods
remain intact; no uniform guessed ABI replaces the callbacks. The primary guest
exit has owner-context cleanup, but a normal game exit is not exercised here.
Full Win32 loader refcounts and every DLL thread/process notification remain
outside this observed subset. New future guest/host thread routes are not
certified solely by this successful prefix.

## Surface and completion contracts

Primary evidence: [released Glide LFB implementation](https://github.com/sezero/glide/blob/glide-devel-sezero/glide3x/h3/glide3/src/glfb.c),
its header, pinned Modern callsites3270..3376 and
[Khronos glFinish contract](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Refpages/main/es3.0/glFinish.xml).
Modern's native lockwindow first locks READ and then WRITE on the same buffer,
returning the READ pointer to NFS. The reference implementation also shares the
raw read/write pointer for 565, upper-left and pixelPipeline FALSE. Separate
unrelated staging copies would silently lose caller writes.

| Contract | Implemented and checked subset |
| --- | --- |
| grLfbLock | Independent READ0/WRITE1 locks; front/back; ANY resolves RGB565; upper-left; pixelPipeline FALSE; mapped 20-byte GrLfbInfo with size/pointer/pitch/format/origin at 0/4/8/12/16. Other flags/origins/formats/pipeline modes return diagnosed FALSE, output unchanged. |
| Staging | Actual GPU read and idle completion, little-endian tight width×2 pitch, owned guest allocation. Both lock types on the same surface share one pointer. Lock owner/type/buffer/context token are checked. Pointer remains valid until its final unlock or context retirement. |
| READ unlock | Never publishes CPU modifications; frees only when no matching lock remains. Guest memory is not host-enforced read-only. |
| WRITE unlock | Compares packed logical 565 contents, merges changed pixels into the original RGBA snapshot, preserving untouched high-precision color/alpha. Publishes color only, preserving Z. Front changes publish without swapping; back changes wait for swap. Commands are ordered, not claimed compositor completion. |
| Safety | Invalid info/range, duplicate/wrong locks, stale owner/context, unsupported flags or failed GPU operations do not return fabricated success. Draw/clear/swap while locked fail explicitly. Context retirement releases owned staging/resources. |
| grFinish | Real owner-context glFinish, not glFlush. The SDK's webgl1.c uses VOID_SYNC_GL_FUNCTION for both Finish and ReadPixels. Return to a pthread occurs after that browser API invocation. This guarantees GL completion per the API, not refresh/compositor/monitor timing. |

The format field at +8 in THRASH's own 24-byte lock record is **enum 4 (RGB565)**,
not 16 bits-per-pixel. Native 0x600021f9 establishes 4. An initial DLL probe expectation
was corrected against that instruction; the renderer was not altered to satisfy
it. The API GrLfbInfo.format remains Glide 565 enum 0, a separate structure.

The game executed READ+WRITE and unlock of both front and back buffers, with
pitch 1280 and shared pointers. These startup probes changed no pixels. GL finish
was executed through LFB idle/readback. The standalone exported Finish path is
also tested; a real NFS THRASH_sync consumer is not claimed observed in this log.

## Last reached point and next increment

Actual sequence in Safari 26.2:

1. Coherent preview, temporary folders and measured scratch discovery.
2. Combined image registration, real DllMain returns 1, real NFS entry.
3. Native THRASH_about discovery before window; lifecycle/callback/queries.
4. SDL window, live borrowed context and native 640x480 mode initialization.
5. Serial guest-thread ownership transition, actual front/back LFB probes.
6. Geometry/clip setup, color clears and two native presentations.
7. **grFogMode(2)** is rejected before enabling an unsupported render state.

Symbolized chain:
`NFS sub_4b5a58 → THRASH sub_1002ab0 → sub_1003110 → draw_grFogMode → explicit abort`.
Arguments, x86 stack pointer and full C++/WASM-symbolized traces are retained.
Owned GPU/staging resources are retired before stopping. Later worker traps are
consequences of the deliberate fatal boundary; no independent proxy cause is
claimed. No original resource, culling distance, user fog setting or error was
changed to bypass it. No textured game triangles were emitted before this stop.

Next minimum: implement the actually requested Glide3 table-fog contract (mode 2
and the relevant table/color consumers) with numerical and GPU tests, using the
existing fog math only after checking the Modern vertex/Q contract. Then repeat
this same startup. Do not force Fog Off or expand to unrelated states/renderer
features. FogTable is a static known consumer, not yet reached beyond this fatal
mode setter. Mipmapping and chroma key remain incomplete comparison areas.

Historical nGlide 1.05 and explicitly configured candidate 2.10 remain separate,
as documented in [the reference update](modern-glide3-argb1555.md). No wrapper
code, nGlide translation or D3D9 implementation was added. Virtual 16 MiB TMU,
edge 256 and the bounded FBO/mode profile are provisional, not final Modern limits.

## Verification and files

64 Python tests pass, including constructor-adapter rejection tests and a Node
launcher double that rejects IDBFS/persistent restoration/mounting and checks
real temporary-directory creation. Real Node/WASM SDL child-thread tests use
semaphores plus VM-lock ordering, verify FS+4/TLS isolation and context retirement/
reuse, and reject unlocked/foreign FS ownership. Shared API, memory-protection and
configuration probes pass. These are technical tests, not gameplay.

The final isolated regression **nfs-glide3-integration-regression-20261030T103504Z**
uses the same runtime/bindings/shared core. Its
four Safari scenarios retain 40 normal RGB565/depth/alpha samples, 29 ARGB1555-suite
samples and the separate historical 29-sample fixture. Direct LFB tests verify
read/write, unchanged RGBA precision/alpha, orientation, front publication,
lifetime/invalids, read-only no-write and depth preservation via far/near GPU
triangles. The real DLL lockwindow/unlockwindow path also changes a guest pixel
and verifies GPU/front publication. Discovery snapshot lifetime and transition
to a live provider are separately checked. No tests infer Windows visual parity.

Changed files include:

- CMakeLists.txt, cmake/Web.cmake; new prepare/stage/check-glide3-game-preview.py.
- Experimental game_preview.cpp/html, game_image_sections.h, runtime_api.h
  (extracted shared contracts), loader_harness.cpp, backend_profile.h,
  glide3_environment.h, webgl_device.h, lfb_surface.h/lfb_probe.h,
  draw_api.h/draw_api_impl.h, draw_probe.h, contracts.json, glide3_harness.py.
- Shared include/lib and src/lib winapp, mutex and window: optional thread hook,
  checked execution ownership and shared SDL-context acquisition.
- tests/web_glide3_threads.cpp, glide3_temporary_launcher.cjs,
  test_modern_glide3.py; strengthened check-modern-glide3-preview.py.
- This report and active-development/manual-validation links.

Ignored evidence: local/glide3-feasibility/game/<build>.{json,log,symbolized.log},
game-results.json, game-*-tests/build/configure/regression logs; each staged
manifest records exact artifacts and sources. The data/reference layer remains
outside Git. No commits, push or dependency installation occurred.

No user interaction is needed to diagnose this boundary. Optional manual
confirmation: open the preview, confirm Temporary session and build ID, press
Start game once, then Download log after the expected grFogMode(2) stop. Do not
navigate menus, change options or start a race. The main URL remains available.

Subsequent work: see [Aggregated diagnostics and THRASH lines](modern-glide3-diagnostics-and-lines.md). Per-primitive traces are now explicit opt-in; menu trails remain a separate unresolved defect.

Subsequent increment: [TMU reuse, menu publication and dispatch cost](modern-glide3-tmu-dispatch-and-menu.md). It keeps texture failure, overlays and submission performance separate.

Current ownership/diagnostic follow-up: [manual race evidence and submission](modern-glide3-race-submission.md). Race and automatic-menu measurements are explicitly separate; overlays remain open.
