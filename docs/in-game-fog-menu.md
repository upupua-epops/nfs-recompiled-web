# Fog levels in Advanced Graphics

Current source again exposes five values: Off, Original, Medium, High, Extreme.
The [five-level candidate and pause review](modern-glide3-five-fog-pause-review.md)
removes the temporary sixth level and migrates only its stored preference to
Original. The six-level candidate references below are historical evidence.

The manual five-level evidence below is historical Glide2 evidence. The new
[six-level Glide3 candidate](modern-glide3-six-level-fog.md) also applies the
shared custom transforms and adds CastillayLeon to the shared Advanced-only
menu. Its technical checks are separate from pending manual scene/menu validation.

## User validation of the Advanced-only Fog menu

The user manually tested **nfs3-modern-fog-advanced-20261029T015505Z** in Safari
and confirms Fog appears only in Advanced Graphics, with Off, Original, Medium,
High and Extreme. Selection, confirmation, cancellation and persistence passed
the requested manual test. This does not establish original-renderer visual
fidelity or a completed race in that build.

With the current graphics settings the user no longer reproduces the brown
patch or the reported geometry problems. Their cause is not demonstrated;
neither the bilinear correction nor View Distance Full is claimed to fix all
symptoms or all culling/tracks. Those investigations are stopped unless a new
reproduction justifies reopening them. One sign's residual onset remains deferred.
CRT60 and Options → Credits → More also remain deferred.

Before the graphics checkpoint, temporary queued-atlas scans and armed material
captures are compiled out by default with `NFS_WEB_TEXTURE_TRACE=OFF`. Optional
visibility hooks remain off; complete table/sample fog traces remain opt-in.
Bounded state/upload summaries, fatal errors and isolated diagnostic tests remain.
This changes diagnostic execution only, not rendering/sampling/fog, but a rebuilt
artifact is distinct from the manually tested build above. It has technical
checks only until the user tests it; no automatic Safari validation is inferred.

## Manual visibility observation and scope

The user confirms that selecting **View Distance = Full** corrects the reported
hillside/bridge geometry problems in their tested Safari session. They report
only residual sudden appearance of one sign. This is a manual observation for
that configuration, not validation of all culling, cameras, tracks or modes.
Visibility, the sign and the brown rock patch are deferred. No further visibility
instrumentation or distance extension is undertaken. Existing evidence/tools
remain intact; this candidate disables the optional visibility observer.

## Menu and single confirmed preference

Candidate **nfs3-modern-fog-advanced-20261029T015505Z**, main URL
**http://127.0.0.1:8001/nfs3hp.html**, retains all modes through 1280x720.
The user validated the menu workflow in Safari as recorded above; no browser/game
is run by the agent. A subsequent diagnostic-only rebuild is separately identified.

**Options → Graphics → Advanced Graphics → Fog** is the sole Fog selector and
offers **Off, Original, Medium, High, Extreme**. The previous candidate added a
second Fog selector to main Graphics; the user reported that duplication. This
resource-only correction removes that added row, restoring all nine original
main rows (0–8) and the Advanced link at ordinal 8. It also removes the existing
pause Graphics Fog row so Advanced is the only location, retaining every other
pause row and its coordinates/links. Advanced keeps its original arrowtab and
cascade, backed by the five-entry label list. There is no separate boolean/
density preference or external selector. The launcher's Web fog level
selector, status element and change handler are removed. The remaining
`web/fog-state.js` is a state/persistence bridge without DOM controls.

The original binding at 0x556924 uses shared On/Off labels at 0x5561be and
native boolean 0x6fd1d4. That shared label list has unrelated consumers and is
left intact. `installWebFogMenu` allocates an owned 16-byte guest resource:
a four-byte draft ordinal and six ushort IDs (five labels plus terminator).
Only Fog's label/variable pointers are redirected to it, and restored on release.
Generic native list counting and left/right wrap logic handle all five entries.
No ordinal 2/3/4 is written into the native boolean.

The storage controller owns the confirmed named preference; the checked atomic
runtime value is its renderer mirror. Opening Graphics initializes a private
draft from that confirmed value. Editing has **no immediate render preview**.
Done at the outermost Graphics scope confirms through the main-runtime-thread
bridge, converts Off to boolean 0 and the other levels to 1, recomputes the
original `sub_431c1c` capability/pass eligibility cache, and invokes the existing
checked native config writer. It does not turn on native passes with fog disabled.

Cancel restores the scope's draft and never commits it. Advanced nested inside
Graphics has its own draft checkpoint: child Done keeps edits provisional until
parent Done; child Cancel restores its entry draft; parent Cancel discards all
unconfirmed edits. Reentering Advanced before parent confirmation retains the
provisional value; reopening Graphics after confirmation/cancellation initializes
from the confirmed level. Pause Graphics retains its existing scope hooks but no
longer exposes a Fog edit control. No runtime draft/commit behavior changes in
this layout correction.

The original resources bind Escape to Done in these menus. The derived resources
move that Escape action to **Cancel**, as explicitly required for this task.
Done remains a selectable action. This change is restricted to Graphics,
Advanced Graphics and pause Graphics, not other menus or browser fullscreen.

## Exact formulas and batching

Let f be the original interpolated fog opacity, normalized to [0,1].

| Choice / ordinal | Opacity |
| --- | --- |
| Off / 0 | 0 |
| Original / 1 | f, exact identity branch |
| Medium / 2 | 1 − (1−f)^2 |
| High / 3 | 1 − (1−f)^3 |
| Extreme / 4 | 1 − (1−f)^5 |

These are the user's explicit replacement formulas. Previous web Medium used
power 1.5 and High used power 2; their names now retain the new requested meaning.
Original stays the default. Medium/High/Extreme are port enhancements, not
original Modern Patch choices.

C++ and GLSL share the expression. Near zero it uses the equivalent geometric
sum `f * (1+r+...+r^(k-1))`, r=1−f, to avoid cancellation. Above 0.5 it evaluates
the complement power directly, avoiding rounding reversals near saturation.
At the switch, all requested integer powers agree exactly. Original bypasses
this arithmetic. Each evaluation starts from raw f; tables/colors are never
modified or transformed repeatedly. Alpha and existing RGB blend order remain.
Per-batch snapshots retain their level; native Off/missing-table paths never
invent fog. Existing fatal diagnostics for invalid fogged submissions remain.
New numeric records carry `formulaVersion=2`; the analyzer keeps historical
formula interpretation for older logs.

## Reproducible derived resources and text boundary

`scripts/fog_menu_resources.py` appends five labels to each of six language tables
(English, French, German, Italian, Spanish, Swedish), retaining every existing
ID and byte string. Original 1955-entry tables become 1960 entries. New IDs
1955–1959 fit the native ushort list. **New level labels are English in all six
languages**; existing localized Fog and other labels stay unchanged. Metadata
and comment tables are not repurposed. New labels are at most eight ASCII glyphs;
actual text clipping and the restored nine-row Graphics layout still require
the manual check.

The native getter at 0x4d1850 has a hard maximum ID 1954 and an embedded fallback
table. A verified generator hook handles **only IDs 1955–1959**, resolves them
from the validated loaded language buffer (0x563a80), validates bounds and label
contents, and follows the original RET convention. Every older ID retains the
original path, including language fallback. Simply increasing a cap without
handling that fallback would read beyond its original table.

The generator adds pinned hooks at menu open, distinct cancellation branches,
exit and native gate application. It preserves original instructions for every
ordinary path. No generated C++ is edited manually.

The overlay changes six text files and three menu files in a **new staging tree**.
No game executable, DLL, FRD, texture, fog table or local reference tree changes.
`web-fog-menu.json` records input/output fingerprints; the asset manifest is
regenerated. The marker is now layout **version 2**, `placement: advanced-only`, with selector
counts main/Advanced/pause = 0/1/0. This is a resource-layout version, not a saved-
preference schema change. Build configuration rejects missing or older placement
markers; the packaged-resource check verifies the actual menu sections as well.
The normal preparation script now includes this transformation. To derive from
the preserved older Modern staging:

```sh
python3 -B scripts/stage-fog-menu.py --source local/web-data-modern \
  --output local/web-data-fog-advanced
```

The destination must not exist. Do not rerun over existing resources. Generate
Modern into a new ignored directory using the approved local Python/Capstone,
select it with `NFS3_MODERN_DISASSEMBLY_DIR`, and build with the derived data path.
The active candidate uses `build/modern-fog-menu-v2/disassembly_modern` and
`local/web-data-fog-advanced`, built in `build/web-modern-fog-advanced`. Separate
Debug and older artifacts, including the duplicated-menu candidate, are preserved.

## Persistence compatibility

Manifest **schema 2**, `/nfs3-user`, origin, compatibility key and native payloads
stay unchanged. The same named `preferences.fogLevel` gains `extreme`; old Off,
Original, Medium and High names are not reindexed or reinterpreted as other names.
No schema migration is necessary for existing schema-2 data. The supported
schema-1 migration still preserves reliable saved Off, otherwise Original.
The change of Medium/High formulas is explicit, not a storage reset.

Restore applies the runtime mirror before Start. Draft edits do not enqueue
saves. Done uses existing serialized transactions and native config-close
snapshots. An in-memory change is not labelled saved: completion is reported only
after the IDBFS transaction callback. Errors and Retry saving remain visible;
temporary sessions remain explicitly unsaved. No extra localStorage/database is
added. Historical four-level builds reject Extreme rather than erase saves.

## Technical checks and limits

Tests cover native five-entry count/left/right wrapping, all five conversions,
open/Done/reopen/cancel, nested Advanced confirmation/cancellation and pause scope paths;
adapter CPU preservation; the actual native capability AND routine; and new text
IDs with both fallback-flag values while preserving the older-ID path.
These isolated fragments do not execute the game UI or real keyboard input.

Math tests check exact Original, Off, endpoints/tiny values, independent powers,
a 100001-point ordered/monotonic sweep, tables, nonaccumulation and separate
batches. Independent Python verifies synthetic table samples, not GPU pixels.
Storage tests preserve old names/payloads, add Extreme, exercise schema-1
migration, held/failing transactions and retry. Resource tests validate table
structure, unchanged strings/IDs, action routing and pinned PE boundaries.
Additional layout checks require no main/pause Fog, exactly one Advanced
arrowtab/cascade with capacity five, all original main ordinals and the Advanced
link at row 8. Other main properties stay byte-identical except the existing
Escape-to-Cancel adaptation. Duplicate selectors/bad bounds/shifted rows fail.
Nested technical probes count commits: child Done/Cancel/Escape never saves;
parent Cancel after child Done does not save; parent Done after child Cancel
saves the restored value. These apply to each of the five levels.
Launcher/config/video/fullscreen/resource regressions are checked outside a browser.

Previous candidate: Release compile/link; 39 Python tests; isolated native Fog menu/navigation/
text/cache probe; 100001-point math sweep and 45 independently verified synthetic
samples; controlled storage/state/fullscreen checks; native video-selection/config/
video/texture regressions; launcher guards and runtime/resource initialization.
The package contains 974 checked assets. All 98 generated C++ files match the
previous translation after removing only the eleven verified Fog hooks and new
header include. The same 60 CRT sites remain unsupported and diagnostic.

No startup, GPU shader compilation, visual intensity, label layout, Safari
IndexedDB durability or completed race is declared validated by compilation or
technical probes; user validation is explicitly identified separately above. CRT60, Credits → More, the sign and rock patch remain deferred.
No commit or push is made.

Files involved:

- `src/nfs3hp/web_fog_menu.h/.cpp`, `src/nfs3hp/nfs3hp_main.cpp`,
  `src/nfs3hp/web_video_modes.cpp`, `include/lib/winapp.h`: binding/draft lifetime,
  text resolution, transaction hooks and removal of external gate notifications.
- `disasm/fogmenu.py`, `disasm/application.py`, `disassemble_nfs3hp_modern.py`:
  pinned reproducible hooks, with generated output kept ignored.
- `include/lib/glidefog.h`, `src/lib/gliderenderer.cpp`: five formulas and bounded
  versioned diagnostics, preserving table/color/alpha and batch state.
- `web/fog-state.js`, `web/user-storage.js`, `web/shell.html`, `cmake/Web.cmake`,
  `CMakeLists.txt`, `scripts/build-web.sh`: one confirmed preference, no external
  selector, restore ordering and active derived data path.
- `scripts/fog_menu_resources.py`, `scripts/stage-fog-menu.py`,
  `scripts/prepare-modern-web-data.py`: nine-resource staging transformation.
- New native/Python/JS Fog-menu tests and fixture generator, existing fog/storage/
  runtime tests, and the version-aware numeric log verifier. The obsolete
  `web/fog-controls.js` and its control-specific test are replaced by state-only
  counterparts. Earlier investigation work remains preserved.

## Advanced-only correction verification

The correction changes resource staging/placement validation, default staging paths,
tests and documentation. Renderer, formulas, color, table handling, runtime menu
adapter and persistence controller remain byte-identical to the previous candidate.
All local reference resources remain intact. No database or native saved-setting
reset/migration is performed.

Current candidate: Release compile/link passed, 40 Python tests passed, and
isolated WASM probes passed for nested Fog edits/commit counts, numerical fog,
video selection/configuration, video buffers and texture sampling. Controlled
storage/state tests passed all five levels, prior preference restoration,
held/failing transactions and retry. Launcher guards and fullscreen simulated-DOM
checks passed. The package check verified 974 asset hashes and actual menu
sections, including main indices 0–8/Advanced link and five-label language tables.

HTTP on port 8001 verified the ID, sizes and SHA-256 of HTML/JS/WASM/data against
build-info.json, plus no-store and isolation headers. Source hashes prove the
renderer/formulas, runtime menu adapter, generator hooks, storage controller,
state bridge and launcher are unchanged from the previous candidate. Compared
with its derivative, only main/pause menus and asset/layout manifests differ;
Advanced menu and six language tables are identical. Reference input hashes and
all four previous build artifacts remain intact.

These technical checks alone cannot establish real Safari navigation, input,
rendered layout or IndexedDB durability; the separate user confirmation above
provides the stated menu/persistence evidence. The agent did not execute the game or open a browser.
The known pthread/memory-growth and large-data-package linker warnings remain;
no new runtime or graphics compatibility claim is inferred from linking.

## Manual Safari check (subsequently confirmed by the user)

1. Reload port 8001 and confirm the candidate ID. The launcher must have no
   Web fog level selector. Main Graphics must have no Fog row; Advanced Graphics
   must contain exactly one Fog selector with all five readable names.
2. In Advanced, select High, Done back to Graphics, then Done to confirm. Reopen
   both menus: High must remain selected. Wait for **Saved locally**.
3. Change to Medium and Cancel/Escape in Advanced: reentry must show High.
   Then select Extreme, Done in Advanced, but Cancel/Escape in main Graphics:
   reopening must still show High. Child Done is provisional, parent Done confirms.
4. Confirm another level through both Done actions, wait for **Saved locally**,
   reload and verify that level in Advanced. Return the ordinary downloaded log
   and report menu duplication, unreadable labels or any wrong restoration.

No complete race, diagnostic marker or new visual-intensity comparison is needed
for this menu-only correction. Existing 1280x720 and other modes remain available.
