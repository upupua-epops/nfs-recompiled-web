# Explicit video-mode selection after filtering

**Historical milestone:** saved/pushed as
`1b475e6719fd12b88f9da9a4bbb596c9bdbe0fc4`. The main URL now serves the separate
[1280x720 build](internal-resolution-720.md), whose separate manual acceptance
is recorded there. The evidence and manual steps below identify the preserved
five-mode artifact.

## Failure, build and validation boundary

**Subsequent manual result:** the user confirms this candidate works in Safari:
856x480 survives Done/reopen; the race uses Glide enum 10 and actual 856x480 target,
viewport, drawing buffer and backing; fullscreen keeps the active aspect. Their
capture summary reports a complete HUD and apparently greater lateral coverage,
and their log summary reports no abort or fatal exception. See [manual scope](manual-validation.md).
No completed race or all-camera/all-track culling validation is attributed to it.

The user reproduced this in Safari with **nfs3-modern-856-20261028T001511Z**:
Options → Graphics → 856x480 → Done → Graphics, without reloading, shows 800x600.
640x480 works. The earlier log reports only effective 640/800 modes and does not
establish a 856 request to the renderer. Widescreen visuals remain unvalidated.
This is an in-memory failure, before any browser reload; no IndexedDB cause is
claimed.

Candidate **nfs3-modern-mode-selection-20261028T004747Z** is in
`build/web-modern-mode-selection`, at **http://127.0.0.1:8001/nfs3hp.html**.
No game startup/main, browser, WebDriver, screenshot or visual inspection was
executed. Tests run only isolated translated menu routines with synthetic memory
and stubbed UI/string/HUD services, plus non-browser runtime/package tests.
The user subsequently supplied the scoped Safari confirmation above. Remaining
cameras, scene culling and retention still need separate evidence.

Checkpoint **a4b98046ae0c468296eff383b4105c4df61f2307** is unchanged. All later
work, including the earlier856 changes, remains uncommitted; no push was made.
Reference binaries/resources and older artifacts remain intact.

## Demonstrated cause

There are two independent orderings: the menu sorts by width/height/bpp, while
the native resolver's implicit maximum request chooses by **pixel area**.
Filtering removes 1024x768 and wider unsupported rows. The resulting native list
has856x480 last by width, but800x600 has greater pixel area.

| Menu index | Original THRASH ID | Dimensions / bpp | Glide enum |
| --- | --- | --- | --- |
| 0 | 6 | 512x384x16 | 0x3 |
| 1 | 9 | 640x400x16 | 0x6 |
| 2 | 1 | 640x480x16 | 0x7 |
| 3 | 2 | 800x600x16 | 0x8 |
| 4 | 11 | 856x480x16 | 0xa |

This table is reproduced by the pinned native enumeration/insertion fragments
against the existing capacity filter and original driver metadata. Raw driver
count stays16 with holes; the compact menu count is5. IDs are not compact menu
indices. Those separate counts/IDs are consistent; no renumbering is needed.

The accepted PE instructions establish this chain:

1. THRASH_about returns the native 40-byte rows. `sub_4bed90` iterates IDs1..count,
   accepts rows through `sub_4bee60`, and calls `sub_448210`. The latter inserts
   0x114-byte menu rows in dimension order, keeping the native ID in row+0 and
   dimensions at +4/+8/+12. Menu count is `0xa18260`, selection `0xa1825c`, rows
   `0xa18330`. The filter preserves native order and IDs.
2. The non-cancel Done handler `sub_4484bc` gets the selected row through
   `sub_448348`, and the last row through `sub_44837c`. If their pointers match
   (`0x448516`), it stores **0x7fff7fff** at `0x6fbc18` (`0x44851a`), rather
   than actual width/height. Other choices store literal dimensions. Its existing
   depth-policy flags at `0x6fbc14` are separate and remain unchanged.
3. `sub_448400` nevertheless copies the selected dimensions to current config
   `0x6fd1e4/e8/ec`. Therefore Done can temporarily leave current 856x480 with a
   saved preference of 32767x32767. This is not yet a renderer-mode request.
4. Reopening Graphics calls `sub_448394`, which reads the 16-bit preference fields
   at `0x6fbc18/1a` and invokes `sub_4bedcc`. Exact supported dimensions win;
   otherwise the resolver minimizes the absolute pixel-area difference, with
   the existing depth preference tie-break. `sub_4beea4` computes width*height.
   For32767x32767,800x600 (480,000 pixels) wins over856x480 (410,880 pixels).
   Reopen finds native ID 2, sets menu index 3 and copies800x600 to current config.
5. Race setup calls `sub_448374` at `0x4a3408`, stores its native ID in
   `0x55fec4` at `0x4a340d`, then calls `sub_4beeb0`/THRASH setvideomode. The
   original driver's native ID 11 maps to Glide enum 0xa, already supported.
   A reverted menu preference instead produces ID 2 /enum 0x8 /800x600.

The controlled probe first disables the adapter and reproduces precisely:
last menu row 856 → Done → maximum sentinel, current 856 → reopen → 800x600.
With the adapter enabled the same native routines and data retain 856x480.
Thus the original last-row/maximum assumption is incompatible with this filtered
list; merely allowing width 856 in the renderer could not correct selection.

## Correction and diagnostics

`disasm/application.py` gains optional web mode points. The Modern generator
enables them at verified instruction boundaries, guarded by Emscripten/Modern.
At **0x448524**, after the native sentinel store and before its jump, the runtime
validates that this really is the selected last row and that the sentinel was
written. It replaces that implicit maximum request with the row's **actual
explicit width/height**, whatever that supported last mode is. It never forces
every index to 856, changes labels, reorders modes or bypasses the native resolver.

The existing non-last branches, depth policy, selected native ID, config/HUD
update and cancel branch remain intact. Previously saved maximum preferences
still use the native resolver until the user explicitly confirms a new choice.
Choosing an explicit last 800 mode now likewise records 800, rather than a hidden
automatic maximum. A failed validation remains fatal at the adaptation point.

`[video selection]` events record enumeration, Done-selected, explicit-last
correction, Graphics-return and reopen-resolved, with menu index/count, native
ID, selected dimensions, preference, depth-policy flags and current config.
Enumeration also prints the accepted menu rows. They run at menu events under
the guest's existing VM lock, not per frame; no keyboard tracing was added.
Existing requested/applied mode, target/depth, viewport, drawing-buffer/backing
and bounded projection diagnostics remain.

The existing Glide enum switch is extracted unchanged into
`win32::glide2x::resolveVideoMode`, used by both grSstWinOpen and the probe.
This tests the actual renderer-facing conversion rather than a duplicate test
table. Capacity rejection still excludes enums9/12 and unknown enums.

Files introduced/changed for this correction:

- `disasm/application.py`, `disassemble_nfs3hp_modern.py` — generated source
  integration at pinned points; new generation is separate from earlier inputs.
- `src/nfs3hp/web_video_modes.cpp/.h` — explicit last-mode preference and bounded
  diagnostics. No generated C++ was edited by hand.
- `include/winapi/glide2x.h`, `src/lib/winapi/glide2x.cpp` — shared conversion
  function with the same enum cases and existing capacity checks.
- `scripts/generate-video-selection-probe.py`, `tests/web_video_selection.cpp`,
  `tests/test_modern_video_selection.py`, `CMakeLists.txt` — isolated fixture,
  reproduction/roundtrip tests and optional technical target.
- This document and the active/widescreen guides — report the failed manual
  candidate and distinguish memory tests from pending Safari acceptance.

## Tests and reproduction

All local evidence is ignored under `local/mode-selection/`:

- **Native-flow probe PASS:**12 isolated routines decoded/translated from the
  fingerprinted executable, synthetic mapped memory/stack, original driver
  metadata. It executes enumeration, sorted insertion, predicate, Done, current
  config copy, native nearest-mode resolution, reopen and race-entry ID getter.
  UI action matching, label formatting and HUD services are stubs; no game main,
  rendering, input, audio, files, timers or race simulation is run.
- Baseline failure reproduced before applying the adapter. All five permitted
  modes confirm/reopen twice with identical native ID and dimensions. The real
  Glide conversion returns matching dimensions, including640 → enum 7,
  800 → enum 8 and 856 → enum 10. Cancel preserves prior settings; a four-mode fixture
  with 856 unavailable still selects 800 correctly. Unsupported enums still fail.
- Config bytes are snapshot/restored and resolved again in the fixture after
  the memory roundtrip succeeds. This is not an IndexedDB or native file-writer
  execution/retention claim.
- **21 Python tests PASS**, including source-emission order and pinned native
  sentinel/pixel-area instructions. Fixture writer ResourceWarnings remain
  visible. Existing CRT/projection/callback tests remain; no CRT semantics changed.
- Regeneration, Release compile/link, video/config probes, fullscreen controller,
  launcher coherence and runtime/package checks PASS. Runtime test does not call
  game main; it checks 972 assets /478,688,189 bytes and the embedded build ID.
  Existing SDK memory-growth/large-bundle warnings remain visible.
- The generated translation still reports **60 unsupported CRT sites**, four
  instruction kinds, fatal if reached. Generation status remains `incomplete`;
  successful linking does not change compatibility. Credits → More stays deferred.

Reproduce with existing approved tools, using NEW output destinations:

```sh
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  disassemble_nfs3hp_modern.py --patch-directory local/web-data-modern \
  --output build/modern-mode-selection/disassembly_modern
# Expected status 2: existing unsupported CRT instructions remain.
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  scripts/generate-video-selection-probe.py --patch-directory local/web-data-modern \
  --output build/video-selection-fixture-final/video_selection_fixture.h
```

Configure the Release web build with
`NFS3_MODERN_DISASSEMBLY_DIR=.../build/modern-mode-selection/disassembly_modern`,
`NFS_WEB_API_TESTS=ON` and
`NFS_WEB_VIDEO_SELECTION_FIXTURE=.../build/video-selection-fixture-final`.
Build `nfs3hp web_video_selection_test web_video_test web_config_test`, write
build-info using the existing script, then run
`node scripts/run-web-probe.cjs build/web-modern-mode-selection/web_video_selection_test.js`.
The fixture contains translated instructions and stays outside Git. Debug and
performance builds remain separate; no precision/physics/clock settings changed.

## Persistence, after the in-memory fix

The explicit preference is at offset **0xd8** and current dimensions at
**0x16a4/0x16a8** of the same native 8432-byte block starting at 0x6fbb40.
The native writer, guarded save points, config.dat whitelist, close-snapshot
bridge and IDBFS restore are unchanged. No new serializer or immediate Graphics
save point is introduced. A browser reload is unnecessary to test this bug.
First confirm Done/reopen and effective 856 mode. Only afterward, if testing
retention, wait for a real new config write and IndexedDB commit before reloading.

## Required user test in Safari

1. Open the main URL and confirm **nfs3-modern-mode-selection-20261028T004747Z**.
2. Options → Graphics → select **856x480** → Done → return to Graphics **without
   reloading**. It must still show 856x480. Report the displayed value.
3. If correct, start a race manually. Download the whole log after the HUD
   appears. No completed race is needed. It should show menu index 4/native ID 11,
   preference 856x480, reopen selecting 856, Glide request enum 10 at 856x480, and
   actual target/viewport/drawing buffer/backing856x480. A640 menu is normal.
4. Briefly repeat Done/reopen for 640x480 and 800x600. Return the complete log and
   your observations; a screenshot of the retained856 selection is useful.

Do not declare widescreen from menu text or compilation: only an effective 856
race mode allows the separate same-position/camera world-coverage comparison
in [the widescreen plan](widescreen-856.md). The user's subsequent sample supports
apparently greater lateral coverage; it does not establish every camera/track.
