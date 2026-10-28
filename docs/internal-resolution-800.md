# Bounded 800x600 internal rendering

This milestone is saved/pushed as **a4b98046ae0c468296eff383b4105c4df61f2307**,
**Support validated 800x600 internal rendering**. Its artifact is preserved;
the main URL now serves the separate [856x480 candidate](widescreen-856.md).
Capacity/mode details below describe this 800 milestone before that follow-up.

## Status and checkpoint

Fullscreen was saved and pushed normally to `origin/port-web` as
**437b9106c56b5ba4a6ee732feff97d6b95e8398a**, **Add fullscreen support with
preserved aspect ratio**. Origin is `https://github.com/upupua-epops/nfs3-web.git`.
The user's validation of `nfs3-modern-fullscreen-20261027T182458Z` covers fullscreen
entry/exit and image appearance, not a complete race or the exact Escape/menu
interaction. The four-cycle/backing/CSS/key-release details come from the user's
supplied log summary, not an independently opened raw log.

User-tested build: **nfs3-modern-800-20261027T185848Z**, `build/web-modern-800`,
**http://127.0.0.1:8001/nfs3hp.html** (historical serving URL). Changes were later
saved in the 800 milestone above. The old fullscreen and storage artifacts and local reference assets
are intact. Existing Debug artifacts remain separate from this Release build.

**No game, browser, WebDriver, screenshot or visual inspection was executed.**
Compilation/linking, Node runtime/package checks and isolated synthetic probes
passed. The user subsequently confirmed 800x600, race entry, menu return,
fullscreen and return to 640x480 in Safari. Their log summary confirms real
800x600 target/drawing buffer/backing/viewport, unchanged internal resolution
in fullscreen, the 640x480 transition and no fatal error. Their capture summary
reports a complete HUD without obvious cropping. No raw log/images were attached
for an independent audit. No completed race, separate audible-quality result or
resolution retention after reload is claimed. See [manual scope](manual-validation.md).

## Evidence and source changes

The [graphics audit](modern-graphics-audit.md) describes the historical baseline.
Static inspection establishes defects, not a reproduced 800x600 browser crash:

- `Renderer::setVideoMode` accepted dimensions without checking its fixed CPU
  capacity. Requested 800x600 did not explicitly resize the shared SDL drawable,
  allowing an 800x600 source to be presented into a smaller backing canvas.
- DirectDraw's SetDisplayMode chose the 800-wide descriptor for any width other
  than 640. Lock/description used a global mode rather than each surface's layout;
  CreateSurface ignored its requested size and aliased the display buffer.
- Blt required literal 640x480 rectangles and returned 1 instead of DD_OK.
- Glide allocated depth storage once, without revalidating attachments after a
  mode/color-target change. Renderer destruction omitted its CPU MemMap; Glide
  destruction omitted several GL allocations, relevant to repeated mode cycles.

Implemented sources, including new files:

| Files | Change |
| --- | --- |
| `include/lib/videolayout.h`, `include/lib/renderer.h`, `src/lib/renderer.cpp` | Checked dimensions/formats/pitch/frame/bank arithmetic and indices; transactional color allocation; follow the active source size through SDL; release CPU memory; bounded presentation diagnostics. |
| `include/lib/surface.h`, `src/lib/surface.cpp` | Separate owned, bounded offscreen storage from borrowed display banks; offscreen unlock does not present; release owned storage. |
| `include/winapi/ddraw/videodesc.h`, `include/winapi/ddraw/idirectdrawsurface.h`, `src/lib/winapi/ddraw/idirectdraw2.cpp`, `src/lib/winapi/ddraw/idirectdrawsurface.cpp` | Exact mode acceptance; actual per-surface descriptions/locks; validate requested pitch and P8/RGB565 format; whole-surface bounded copies without fixed 640x480 rectangles. Reject unsupported partial/stretch/conversion/user-memory requests rather than claiming success. |
| `include/lib/gliderenderer.h`, `src/lib/gliderenderer.cpp`, `src/lib/winapi/glide2x.cpp` | Reject oversized/unknown Glide modes, guard LFB indices, reattach/check color and depth when the target changes, log the draw viewport, delete owned GL resources at close. |
| `include/lib/winapp.h`, `src/lib/winapp.cpp`, `src/nfs3hp/web_video_modes.h/.cpp`, `src/nfs3hp/nfs3hp_main.cpp` | Pre-execution adapter around the verified original THRASH_about, covering both raw guest address and synthetic export thunk; mask only unsupported existing table entries. |
| `tests/web_video.cpp`, `CMakeLists.txt`, `scripts/build-web.sh` | Build an isolated video-contract probe as part of the available API probes. No translated game main or graphics context is executed by this test. |

The adapter calls the original `voodoo2a::sub_aa4c60` first. The pinned DLL at
base `0xaa3200` returns about-info `0xab2f54`; count/table are at +0x3c/+0x40,
40-byte rows starting at index 1. The original PE table is `0xab3018` and has
16 rows. Bit 1 hides a row, while bit 0 and native buffer counts govern native
availability. Only otherwise-available rows outside the bounded layout are
hidden. No row is invented, renumbered or enabled; cached calls remain bounded.
The installer checks the original function identity for both registered aliases.
No generated C++, DLL, executable or packaged resource is edited.

The layout accepts aligned widths up to 800, heights up to 600 and 8/16 bpp.
DirectDraw advertises/accepts only 640x480 and 800x600 at those formats. Glide
keeps its smaller existing modes where capacity permits. 856x480, 960x720,
1024x768 and unknown enum values fail explicitly and are excluded from the
usable THRASH list. This candidate does not implement widescreen or 32-bpp game
surfaces. Lower legacy modes are not newly claimed manually validated.

## Independent sizes and capacity

| Storage / layer | 640x480 | 800x600 | Contract |
| --- | --- | --- | --- |
| RGB565 CPU row / frame | 1,280 / 614,400 bytes | 1,600 / 960,000 bytes | Two banks use 1,228,800 / 1,920,000 bytes. |
| P8 CPU row / frame | 640 / 307,200 bytes | 800 / 480,000 bytes | Existing bank spacing remains width*height*2, even for P8; only frameBytes are copied/uploaded. |
| Renderer CPU reservation | 1,920,000 bytes requested | Same | Page-rounded by MemMap to 1,921,024; dimensions are checked against the requested capacity, not spare page bytes. |
| Owned offscreen surface | Actual pitch*height | Actual pitch*height | Independent MemMap per surface; no shared-primary alias and no assumed second bank. |
| P8 conversion temporary | 1,228,800 bytes | 1,920,000 bytes | Existing per-update RGBA expansion, checked allocation; not another guest bank. No conversion/performance optimization. |
| Glide color / depth | RGB565 / DEPTH16, 640x480 | RGB565 / DEPTH16, 800x600 | Each nominally 2 bytes/pixel; attachments revalidated on size or color-texture identity changes. Driver/host overhead is additional. |
| SDL drawable / presentation | Active source dimensions | Active source dimensions | Follow the game request and restore the menu source when it presents again. |
| CSS / fullscreen / DPR | Aspect-preserving scaling | Aspect-preserving scaling | No automatic DPR multiplication; fullscreen changes CSS only. |

Checked upper bounds precede multiplication, including UINT32_MAX inputs.
RGB565 uses the real 5:6:5 masks; arbitrary 16/32-bit formats and mismatched
caller-specified pitch are not silently accepted. Whole-surface Blt accepts NULL
or full-surface rectangles and optional DDBLT_WAIT, preserving width/height/bpp.
This remains a bounded subset of DirectDraw, not full COM/surface-format support.

There are two Renderer instances sharing one SDL/WebGL context: DirectDraw for
movies/software and the Glide source. Each retains its own requested layout.
Changing the race setting does not force menu requests to 800x600. Present checks
the active source against the existing SDL drawable query, then uses the existing
aspect-fit presentation. The game's projection, FOV and HUD code are unchanged.

The private Glide FBO and Emscripten's `OFFSCREEN_FRAMEBUFFER` are separate layers.
A guest/default framebuffer ID alone is not a GPU attachment-size measurement.
New `[video]` logs report requested mode, applied layout, private color/depth
size and FBO completeness (`0x8cd5`), first actual draw viewport, presentation
drawable/viewport, WebGL drawing buffer query and main-thread canvas backing/CSS/
DPR. Queries run on mode/target changes or first presentation/draw, not per frame.
An allocation/completeness failure remains explicit; it is not converted into a
smaller fallback mode or fake success. Subsequent user evidence reports correct
800x600 dimensions and transitions; the agent did not execute WebGL.

## Existing configuration flow

The pinned Modern PE menu binding `winsize` uses temporary selection `0xa1825c`.
`sub_448348` resolves its 0x114-byte mode row; `sub_448400` copies selected
width/height/bpp into `0x6fd1e4`, `0x6fd1e8`, `0x6fd1ec`. Direct decoding of the
accepted PE confirms the writes at `0x448411`, `0x448418`, `0x448419`.
Width/height have offsets **0x16a4/0x16a8** inside the native 0x20f0-byte config
block starting at `0x6fbb40`. The native writer `sub_472820` copies that block
(`0x472870..0x472889`); its +0x1860 clearing does not overlap these fields.
Existing callers include `sub_4c4820` from `0x4c48be` in the race-entry chain,
and normal exit/save helpers. Saving remains guarded by the game's own state.

The Graphics resource's action is `escape DONE_GRAPHICS_OPTIOINS` (asset spelling).
It is not a newly added immediate web save point. The existing name/Audio save
adapters, native writer, config.dat whitelist, close-snapshot bridge and IDBFS
restore gate are unchanged. Do not assume merely leaving Graphics has flushed
the setting: inspect the log's actual config close/IndexedDB commit and compare
the selected mode after reloading. No alternative preference or serializer was
added. Static inclusion in the saved block is not a manual retention result.

## Reproduction and technical results

Use the existing approved SDK and local caches. The candidate was configured
separately (the ordinary build script also builds the new probe):

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
emcmake cmake -S . -B build/web-modern-800 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DNFS_WEB_FLAVOR=modern-800 \
  -DNFS_WEB_PERFORMANCE=ON -DNFS3_VARIANT=modern \
  -DNFS3_MODERN_DISASSEMBLY_DIR="$PWD/build/modern-storage-final/disassembly_modern" \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DNFS_WEB_STACK_TRACE=OFF \
  -DNFS_WEB_API_TESTS=ON -DNFS_WEB_DIAGNOSTIC_TESTS=OFF \
  -DWITH_MMX=ON -DWITH_PEDANTIC_FPU=OFF \
  -DNFS3_WEB_DATA_DIR="$PWD/local/web-data-modern"
cmake --build build/web-modern-800 --target nfs3hp web_video_test web_config_test -j4
PYTHONDONTWRITEBYTECODE=1 python3 scripts/write-web-build-info.py build/web-modern-800
node scripts/run-web-probe.cjs build/web-modern-800/web_video_test.js
node scripts/run-web-probe.cjs build/web-modern-800/web_config_test.js
node scripts/check-web-fullscreen.cjs
node scripts/check-web-launcher.cjs build/web-modern-800
node scripts/check-web-build.cjs build/web-modern-800
```

Reconfiguring produces a new timestamp ID; it does not reproduce this exact ID.
Observed technical results are in ignored `local/video-800/`:

- Release compile/link PASS, `-O3 -g2`, assertions 1, pthread/SIMD, retained symbols.
  Existing pthread/memory-growth and 456-MB package warnings remain visible.
- Video probe PASS: both sizes/formats/banks, pitch/offset/canaries, short-copy
  rejection without writes, invalid/oversized/overflow inputs, format masks,
  descriptors, actual offscreen MemMap ownership/free and 80 repeated max-size
  allocation/free cycles. Both mode-provider aliases preserve the original
  callee's CPU/RET behavior; invalid tables fail and masking is idempotent.
  This is synthetic memory, no game/window/GPU; mprotect warnings remain visible.
- Config adapter probe PASS: existing action checks and full CPU preservation;
  no native game writer or browser persistence is executed by this probe.
- Fullscreen controller and launcher guard PASS in controlled DOM mocks.
- Runtime/package PASS: matching embedded build ID, pthread pool, 972 assets /
  478,688,189 asset bytes and writable MEMFS; **game main was not invoked**.
- Python translation/evidence regressions: 16 PASS; existing fixture ResourceWarning
  remains visible. Pinned static audit: 119 menu bindings, 16 raw driver modes.
- `bash -n scripts/build-web.sh` and `git diff --check` PASS.
- HTTP GET/hash/header checks PASS for all four served artifacts. The owned
  project server was verified before replacement (PID 55359, fullscreen build);
  PID 56799 now serves the candidate on 8001. No unrelated process was stopped.
- `source-state.json` records the checkpoint, 20 changed source/config file
  SHA-256 fingerprints and candidate artifact hashes. Build logs and compile
  commands identify the inputs; the preserved fullscreen files still match
  their earlier artifact manifest. Logs/provenance and binaries remain ignored.

The server verifies the HTML/JS/WASM/data SHA-256 manifest before serving. The
launcher compares page/server/runtime IDs and retains no-store headers. HTTP
artifact verification does not execute any JS or validate rendering.

## User's Safari acceptance steps

1. Open the main URL, check **nfs3-modern-800-20261027T185848Z**, then Start.
   Keep other graphics, car and course choices unchanged and record them.
2. In the game's Options → Graphics, choose **800x600x16** under Screen Size and
   confirm Done. Do not choose a larger/wider mode. Capture that setting.
3. Start a race manually. Check RACE visually before confirming. The car can
   remain stationary; completing a race is unnecessary for this test. Check the
   full image, proportions, HUD/mirror/text, mouse/keyboard alignment, driving
   controls briefly, and listen for audio continuity. Metrics do not assess sound.
4. Return through the game to the menu. Enter/exit fullscreen using the launcher,
   resize Safari and check framing, focus and selection. Report separately if
   browser Escape also cancels a game menu; this was not previously established.
5. Select **640x480x16**, enter briefly and return again. Verify both transitions.
   For retention, reload only after the existing storage UI/log records completed
   saving; check the selected setting again. If there was no new config close,
   report that instead of treating an older Saved message as a new save.
6. Download the **whole log** after the sequence. Return a screenshot of the
   selected 800 mode, one in-race HUD image and one returned-menu/fullscreen image;
   report image/input/audio issues and whether 640 and the reloaded setting worked.

For 800 rendering the log should correlate a real race screen with applied
800x600x16/pitch1600, Glide color/depth 800x600 with complete FBO, draw viewport
800x600, and drawing buffer/backing 800x600. CSS may be different and DPR must not
multiply backing dimensions. A later menu can correctly request/present 640x480.
Missing/mismatched evidence blocks acceptance; do not infer success from CSS or
an applied-mode message alone. Fullscreen must not itself issue a video-mode
change. The user has since supplied the acceptance summary recorded above; the
steps remain reproducible, while retention/audible details stay unconfirmed.

All 60 CRT sites retain explicit fatal diagnostics and remain deferred. Credits
→ More remains low priority and was not investigated. Software VirtualProtect,
unsupported PlaySound forms, fog/large-texture/model limits and real widescreen
remain as documented; this task does not claim those paths compatible.

Contract references: Microsoft's [DirectDraw SetDisplayMode](https://learn.microsoft.com/en-us/windows/win32/api/ddraw/nf-ddraw-idirectdraw7-setdisplaymode)
and [surface Lock](https://learn.microsoft.com/en-us/previous-versions/ms785091(v=vs.85))
document the relevant modes, failure and surface-description behavior. The
[WebGL specification](https://registry.khronos.org/webgl/specs/latest/1.0/)
distinguishes drawing-buffer dimensions from viewport state. These references
do not establish that this candidate has executed correctly in Safari.
