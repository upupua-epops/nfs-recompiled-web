# Explicit 1280x720 internal mode

## Status and validation boundary

The widescreen checkpoint is **1b475e6719fd12b88f9da9a4bbb596c9bdbe0fc4**,
**Add validated widescreen rendering and preserve explicit video modes**, pushed
normally to verified `origin/port-web` before these edits. The user confirmed
856 Done/reopen, real 856 targets/backing/viewport, active-aspect fullscreen,
complete HUD and apparently greater lateral coverage on
`nfs3-modern-mode-selection-20261028T004747Z`. That does not validate every
camera/track, audible quality or a complete race on that build.

The user-tested performance build is **nfs3-modern-720-20261028T011421Z**, in
`build/web-modern-720`, at **http://127.0.0.1:8001/nfs3hp.html**.
The user confirms actual 1280x720 target/viewport/drawing buffer/backing, good
image/HUD/mirror appearance, fullscreen, Done/reopen and reload retention, and
working controls and audio in Safari. Their log summary records no abort,
assertion or fatal exception. No separate raw log/capture was attached here;
these are the user's observations, not an independent image/log audit. No
completed race or all-camera/all-track/all-mode validation is claimed.
See [manual scope](manual-validation.md). The preceding validated artifact remains
intact in `build/web-modern-mode-selection`; Debug stays separate. The agent ran
no game startup, browser, WebDriver, capture or visual inspection.
All 60 CRT sites retain fatal diagnostics and remain deferred;
Credits → More remains deferred and was not investigated.

## Pre-change audit: layout, copies and memory

The audit preceded capacity changes. Renderer previously reserved 1,920,000
logical bytes for two CPU banks (1,921,024 bytes after 4 KiB page rounding).
Only explicitly supported layouts may exceed the old bounds: 856x480 and now
1280x720. Existing aligned layouts up to 800x600 remain supported; this does not
advertise additional menu modes. 1024x768, 960x720, 1280x600, 1280x721, unsupported
formats, misaligned widths and overflowing dimensions remain rejected.

| Allocation or operation | 1280x720 budget / contract |
| --- | --- |
| RGB565 CPU row / frame / two banks | 2,560 / 1,843,200 / **3,686,400 bytes**. |
| P8 CPU row / frame | 1,280 / 921,600 bytes. Existing 1,843,200-byte bank spacing remains; two banks occupy 3,686,400 bytes including gaps. No P8 HD gameplay mode is advertised. |
| P8 to RGBA conversion temporary | 3,686,400 bytes, allocated for the active layout. No additional conversion is introduced for the RGB565 Glide path. |
| DirectDraw offscreen / primary / back | Offscreen owns checked pitch*height; primary/back borrow their Renderer banks. Whole-layout copy validation rejects mismatched sizes or short buffers rather than stretching or converting. DirectDraw still advertises only its existing 640/800 modes. |
| Renderer CPU growth | Legacy reservation stays in ordinary/menu Renderers. Only a requested HD Renderer grows; the new mapping is staged before changing ownership. Failure leaves the old mapping intact. |
| CPU transition peak | Old mapping 1,921,024 + new 3,686,400 = 5,607,424 bytes for a growing Renderer. With a separate legacy menu Renderer: **7,528,448 bytes** temporarily, 5,607,424 steady. This is a Renderer budget, not the whole application's allocation within the existing 64 MiB guest pool. |
| Glide color / depth target | RGB565 and DEPTH16 each need 1,843,200 bytes: 3,686,400 nominal GPU attachment bytes together. Existing completeness/allocation failures remain explicit. |
| Presentation and browser drawing buffer | RGBA nominally needs 3,686,400 bytes each. Browser implementation buffers, driver alignment and additional buffering are outside this budget. |
| Texture atlas / vertex staging | Existing 2048x2048 RGBA atlas: 16,777,216 bytes. Existing 32,000 vertices * 56 bytes: 1,792,000 CPU staging bytes plus GL buffer storage. Neither capacity nor texture-upload formats change. |

Dimensions and supported 8/16-bit formats are validated before unsigned 32-bit
pitch/offset multiplication. A 64-bit check bounds two-bank capacity. Both row
pitches are 4-byte aligned. Native 16-bit preference fields can represent 1280
and 720. This does not imply support for 32-bit game surfaces. Copy and buffer
helpers validate active bank offsets, whole frames and source/destination bounds.

`VideoReservation` stages growth with `MemMap::tryAllocate`, releasing its candidate
on rollback. Renderer commits it only after successful color-texture allocation
and SDL client resizing. Smaller requests can reuse an existing larger mapping;
Glide close/reopen destroys its Renderer and frees the mapping. The Glide Renderer
is separate from the menu's DirectDraw Renderer, so its growth does not relocate
the menu's borrowed surfaces. The extended mode table owns a separate 4 KiB page
(792 requested bytes) and is released with its application resource.

Before allocation, Renderer checks positive `GL_MAX_TEXTURE_SIZE`,
`GL_MAX_RENDERBUFFER_SIZE` and `GL_MAX_VIEWPORT_DIMS` against both dimensions.
Existing target/depth allocation checks and resource destruction remain. These
checks are technical evidence; the user's subsequent log summary separately
confirms the actual 1280x720 target for their tested session.

## Explicit THRASH and Glide extension

The pinned original `voodoo2a.dll` has 16 native rows and no 1280x720 row. Its
1280x1200 row and original Glide enum retain their meaning and stay unsupported.
An application-owned copy preserves row IDs 1..16, appends **THRASH ID 17** for
1280x720x16, and publishes count 17 / the owned table through THRASH_about. The
new row declares the two color banks and one auxiliary buffer already provided
by this bridge. Native filtering still masks unsupported old rows. Original
table storage and adjacent DLL data are not overwritten. A snapshot refreshes
the copy only when the original driver's rows change; no per-frame table copy
or log is introduced. Release restores the original about pointer/count.

The original `sub_aa5180` independently reads hard-coded physical tables. The
generator adapts exactly these verified indexed reads:

| Instruction address | Native read | Adaptation for ID 17 |
| --- | --- | --- |
| `0xaa51c9` | Auxiliary count, base `0xab3030`, scaled EAX | Owned row +24; original CMP and flags remain. |
| `0xaa5200` | Fallback enum, base `0xab32e8`, EAX | Owned enum slot 17. |
| `0xaa5239` | Width, base `0xab3018`, scaled EAX | Owned row width. |
| `0xaa5240` | Height, base `0xab301c`, scaled EAX | Owned row height. |
| `0xaa5338` | Normal enum, base `0xab32e8`, EDI | Owned enum slot 17. |

For IDs <=16, each read retains its original physical base. ID 17 uses only the
owned extension; invalid IDs fail explicitly. The generator verifies the pinned
memory operand and replaces its base expression, preserving the original MOV/CMP,
index scale, calling convention and subsequent native driver flow. No generated
C++ was edited manually. Driver mode messages keep a 32-bit native ID separate
from packed color/auxiliary flags; ID 17 requires no truncation or repacking.

The private web Glide enum is **0x10000** (65536), outside the legacy enum set.
The actual renderer-facing `resolveVideoMode` converts it to 1280x720x16; legacy
enum 7/8/10 still mean 640x480/800x600/856x480. Unknown enums and formerly
unsupported legacy dimensions still fail. No Glide 3 implementation is needed.

The existing generated Done adaptation retains an explicit last-row selection
instead of writing the native maximum-area sentinel. Tests still reproduce the
old 856 defect with the adaptation disabled, then verify all six available modes
with it enabled. Enumeration, sorting, depth preference, cancellation and the
native nearest-mode resolver are retained. No label-only or forced-index fix is
used.

## Native projection and presentation

The pinned PE evidence/model in `scripts/modern_widescreen_evidence.py` now also
evaluates 1280x720. For single view, Full/Centered frame and Automatic angle:

| Quantity | 1280x720 result |
| --- | --- |
| Physical aspect and clip | Exactly 16:9; clip `(0,0,1280,720)`. |
| Virtual projection rectangle | `(0,-120,1280,960)`, the native 4:3 projection rectangle with a separate physical clip. |
| Automatic horizontal angle | 106.2602047083 degrees, compared with 90 at 4:3 and about 106.431749 at 856x480. |
| Projection focal magnitudes / center | 480 / 480; center `(640,360)`. |
| Visible vertical angle | 73.7397952917 degrees, preserved from 4:3. |
| HUD normalized X scale / UI rectangle | 0.75; `(160,0,960,720)`. |

Thus 720 adds horizontal coverage relative to 4:3 and detail relative to 856,
but its exact 16:9 aspect is **slightly narrower** than 856/480. No second FOV,
camera or HUD correction was added. The equations establish the inspected path;
they do not prove every camera's scene culling, minimap or rear-view clipping.
Existing ignored `grClipWindow` and unsupported LFB region calls remain unchanged.

Renderer, Glide targets, viewport and SDL backing take actual requested
dimensions, independently of CSS. Existing windowed CSS can display 1280 samples
at 800x450; fullscreen fits the active aspect. Neither controller multiplies by
devicePixelRatio or changes the requested internal mode. SDL's existing mapping
converts CSS-local pointer coordinates to logical coordinates. Menus retain
their own 4:3 requests. The user reports working controls in the tested session;
this does not cover every pointer location or input path.

Pixel count is 3 times 640x480, 1.92 times 800x600, and about 2.243 times 856x480.
This predicts more allocation/render work, not a measured FPS result. No FPS,
physics, timer, precision or simulation-speed changes were made.

## Configuration and technical verification

Native preferences remain in the same 8,432-byte config block: width/height at
offset 0xd8, current dimensions at 0x16a4/0x16a8. The writer, save points, config
whitelist, compatibility key, storage format and IDBFS controller are unchanged.
1280/720 fit those fields. Successful Done/reopen is an in-memory test; reload
retention requires an actual game save followed by a confirmed storage commit.

Ignored evidence is under `local/video-720/`:

- **Generation:** separate output `build/modern-720/disassembly_modern`; verified
  inputs and generator fingerprints. Expected exit 2 / status `incomplete`, with
  the same 60 unsupported CRT sites and their fatal diagnostics.
- **Compile/link:** separate Release candidate, `-O3 -g2`, assertions 1,
  pthreads/SIMD, existing performance aggregation. Debug artifacts are untouched.
  Existing pthread/memory-growth and 456 MB bundle warnings remain visible.
- **23 Python regressions PASS**, including pinned driver instruction operands,
  source-generation adaptation, the native sentinel defect, projection math,
  callbacks, jumps and retained unsupported-instruction diagnostics. Existing
  fixture-writer ResourceWarnings remain visible.
- **Isolated selection probe PASS:** 12 translated native menu/resolver routines
  plus the five translated driver instructions use synthetic mapped memory and
  stubbed UI/string/HUD services. Six modes roundtrip twice through Done/reopen,
  config-byte snapshot/restore and native ID getter. Actual Glide conversion
  matches each mode. Cancel, four-mode fallback fixture, original row storage,
  old unsupported enums, resource release and CMP flags are checked. Invalid
  ID 18 is a separate expected fatal test. No game main/startup/race is run.
- **Video contract probe PASS:** checked layouts, both formats, bank/copy canaries,
  invalid dimensions, actual offscreen surfaces, staged rollback, deterministic
  pool exhaustion, successful growth, transition/reuse and mapping release.
  No SDL window or GL target is created by these tests.
- **Config probe PASS. Storage-controller fixture PASS:** the existing real JS
  controller validates, snapshots, hashes and restores preferences for 640, 800,
  856 and 720, including controlled failure/retry. Its filesystem and transaction
  backend are in-memory fixtures: this is not actual IndexedDB, native writer
  execution or Safari durability validation.
- **Fullscreen/launcher controlled DOM checks PASS:** 4:3/856/720 transitions,
  DPR independence, focus/Escape behavior and stale-build rejection. Simulated
  DOM is not native browser fullscreen/input validation.
- **WASM runtime/package check PASS without invoking game main:** build ID,
  pthread pool, 972 assets / 478,688,189 bytes, configuration and writable MEMFS.
  Four artifact hashes are recorded in build-info and checked before serving.
- **HTTP artifact check PASS:** the verified previous project server was replaced
  on port 8001. HTML, JS, WASM and data streamed from that URL match all four
  candidate hashes; build ID, no-store and isolation headers match. The previous
  user-validated artifact's four hashes remain unchanged. Final Ninja check finds
  no work. `local/video-720/source-state.json` records source/artifact fingerprints;
  these checks do not execute downloaded JavaScript or the game.

Sources: `include/lib/videolayout.h`, new `include/lib/videomemory.h`,
`src/lib/renderer.cpp` implement bounded growth; `include/lib/winapp.h`,
`src/nfs3hp/web_video_modes.cpp/.h`, `include/winapi/glide2x.h`,
`src/lib/winapi/glide2x.cpp` own and resolve the mode. Generator changes are in
`disasm/application.py`, `disasm/dll.py`, `disassemble_nfs3hp_modern.py`.
The fixture generator, CMake target, video/selection/Python tests, projection
evidence script, fullscreen test and new `scripts/check-video-settings-storage.cjs`
cover these contracts. Generated fixtures/code, binaries and resources stay ignored.

## Reproduction with existing tools

Use NEW ignored generation destinations; do not overwrite historical artifacts:

```sh
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  disassemble_nfs3hp_modern.py --patch-directory local/web-data-modern \
  --output build/modern-720/disassembly_modern
# Expected exit 2 only for the existing unsupported CRT sites.
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  scripts/generate-video-selection-probe.py --patch-directory local/web-data-modern \
  --output build/video-selection-fixture-720/video_selection_fixture.h
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
emcmake cmake -S . -B build/web-modern-720 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DNFS_WEB_FLAVOR=modern-720 -DNFS_WEB_PERFORMANCE=ON \
  -DNFS3_VARIANT=modern -DNFS_WEB_STACK_TRACE=OFF \
  -DNFS_WEB_API_TESTS=ON -DNFS_WEB_DIAGNOSTIC_TESTS=OFF \
  -DWITH_MMX=ON -DWITH_PEDANTIC_FPU=OFF \
  -DNFS3_MODERN_DISASSEMBLY_DIR="$PWD/build/modern-720/disassembly_modern" \
  -DNFS_WEB_VIDEO_SELECTION_FIXTURE="$PWD/build/video-selection-fixture-720" \
  -DNFS3_WEB_DATA_DIR="$PWD/local/web-data-modern"
cmake --build build/web-modern-720 --target \
  nfs3hp web_video_selection_test web_video_test web_config_test -j 4
PYTHONDONTWRITEBYTECODE=1 python3 scripts/write-web-build-info.py build/web-modern-720
node scripts/run-web-probe.cjs build/web-modern-720/web_video_selection_test.js
node scripts/run-web-probe.cjs build/web-modern-720/web_video_test.js
node scripts/run-web-probe.cjs build/web-modern-720/web_config_test.js
node scripts/check-video-settings-storage.cjs
node scripts/check-web-fullscreen.cjs
node scripts/check-web-launcher.cjs build/web-modern-720
node scripts/check-web-build.cjs build/web-modern-720
python3 -B scripts/serve-web.py --directory build/web-modern-720
```

Port is always 8001. Before replacing a server, verify its process command and
working directory; stop only this checkout's server. To restore the preceding
validated artifact, serve `build/web-modern-mode-selection` instead. Its artifact
hashes remain verifiable even though its earlier generator fingerprints are now
historical. Do not regenerate it with newer sources or transfer its acceptance
to this new build.

## Manual procedure and subsequent result: Safari

The user subsequently confirmed the selection/reload, effective dimensions,
image/HUD/mirror, fullscreen, controls and audio results recorded above. These
steps remain the reproducible procedure; paired all-camera comparisons and
culling across every track have not been established.

1. Open the main URL and confirm **nfs3-modern-720-20261028T011421Z** in page/log.
   Graphics → 1280x720 → Done → Graphics again, without reloading: it must still
   show 1280x720. Capture this settings screen.
2. Start a race manually. Confirm the log requests Glide enum **65536**, then
   applies **1280x720** with target, viewport, drawing buffer and backing matching.
   CSS can be smaller; a 640x480 menu is expected. Do not infer success from the
   label or a fullscreen screenshot alone.
3. Compare 856x480 and 1280x720 with the same camera and stationary location.
   Return paired captures, preferably compared at the same displayed image height.
   Expect more detail and nearly equal lateral coverage, slightly narrower at
   exact 16:9. Check proportions, missing objects/edges, HUD, minimap and mirror.
4. Check selection/pointer alignment and driving controls briefly; report audible
   behavior separately. Enter/exit fullscreen and return to the menu: active
   proportions should follow the mode without cropping or held controls.
5. Return to 640x480 or 800x600 and verify selection/image, then select 1280x720
   again. After a real game save and confirmed storage completion, reload and
   check Graphics. Report any save error; no forced reload while saving.
6. Download the **whole browser log**, including build/storage/mode diagnostics,
   and return it with the settings and paired scene captures and observations.
   No complete race is required for this first acceptance. Wait for user evidence
   before declaring HD rendering, culling, input, sound or retention validated.
