# Local browser configuration and saves

The active [in-game Fog menu](in-game-fog-menu.md) retains schema 2 and the same
named preference, accepting Extreme alongside the four existing names. It does
not reset IndexedDB or native settings. Menu edits are drafts; only outermost
Done updates the stored preference and checked runtime mirror. Transaction
completion remains the boundary for a saved message. Medium/High now use the
user-requested powers 2/3, and Extreme uses 5; this is an explicit rendering
semantics change, not an index migration. Original remains the default.

The [bridge visibility diagnosis](bridge-geometry-diagnostics.md) adds read-only
View Distance logging at validated restore, native config close and completed
IndexedDB commit. This records the DWORD at config offset 0xe8 separately from
the renderer's applied range/LOD. It does not change schema, preferences, native
config bytes or transaction timing. Controlled tests preserve Full/Far/Medium/
Close; the earlier manual log does not establish its final effective setting.

## Current fog-preference extension

The [four web fog levels](fog-levels.md) extend the existing manifest to schema 2
with `preferences.fogLevel`, retaining the same `/nfs3-user` IDBFS database,
compatibility key and native payloads. Validated schema-1 saves migrate in place;
a committed native Fog Off migrates to Off, otherwise the default is Original.
Restore applies this preference before Start; edits are confirmed saved only
after the existing IndexedDB transaction callback. Failed saves retain pending
metadata for retry. The older schema-1 procedure below is historical; older builds
cannot read schema 2 and block instead of clearing it. Controlled transaction
tests pass; this candidate's Safari migration/durability awaits the user.

The VirtualProtect checkpoint is **2f6ae2da8f9922db5eeb97a22aa418bd7f84176a**,
**Correct VirtualProtect failure semantics for the web runtime**. Its normal
push to `origin/port-web` was verified before persistence edits; origin is
`https://github.com/upupua-epops/nfs3-web.git`. The user's manual startup,
navigation/name, race-entry/driving and listening sample for that checkpoint
does not establish a completed race or validate this new storage build.
The persistence checkpoint is titled **Persist player settings and fix audio
menu callback translation**. Its validation scope is recorded below and in
[manual validation](manual-validation.md).

## Reviewed source inventory

- Runtime file-close/error/delete publication: `include/lib/file.h`,
  `src/lib/sdl-backend/file.cpp`.
- Storage implementation and page integration: `web/user-storage.js`,
  `web/shell.html`.
- Menu commits and checked indirect dispatch: `src/nfs3hp/web_config.cpp/.h`,
  `include/lib/winapp.h`, `src/lib/winapp.cpp`, `disasm/application.py`,
  `disassemble_nfs3hp_modern.py`, `scripts/modern-layout.json`.
- Build/link configuration: `CMakeLists.txt`, `cmake/Web.cmake`,
  `scripts/build-web.sh`.
- Tests: `tests/web_storage.cpp`, `web/storage-probe.html`,
  `scripts/check-safari-storage.py`, `scripts/check-web-launcher.cjs`,
  `tests/web_config.cpp`, `tests/test_modern_menus.py`.
- Documentation: this file, `docs/modern-active-development.md`,
  `docs/modern-functional-audit.md`, `docs/manual-validation.md`,
  `docs/virtual-protect-contract.md`.

No generated JS/WASM/data, resources, binaries, DLLs, logs, screenshots, local
reference files or credentials belong to this source inventory.

## Active builds

Active Release build: **nfs3-modern-storage-fixed-20261026T225248Z**, directory
`build/web-modern-storage-final`; separate Debug build:
**nfs3-modern-storage-fixed-debug-20261026T225248Z** under
`build/web-modern-storage-fixed-debug`. The failed storage build and its exact
symbols remain preserved in `build/web-modern-storage`. See
[the regression investigation](storage-regression-diagnostics.md).
Modern remains the only active target at **http://127.0.0.1:8001/nfs3hp.html**.
Release retains -O3/-g2/assertions 1 and existing MMX/FPU/performance settings.
No physics, timing, graphics, CRT instruction semantics or multiplayer behavior
was changed. Callback entry registration and explicit web menu save points were
added in the generator to correct the reported regressions.

## Identified data and deliberately bounded policy

Static findings refer to the fingerprint-checked Modern translation and local PE;
generation output was inspected, not edited. Investigation notes are ignored in
`local/persistence-audit/`. Paths below are relative to `/game`, after the existing
Win32 drive/root/slash/case resolver. There is no new file format for the game.

| Persistent path | Readers/writers and format | When it can actually be saved |
| --- | --- | --- |
| `fedata/config/config.dat` | Reader `sub_472980`: existence/open and 0x20f0 length/header checks, with game defaults when absent. Writer `sub_472820` copies the complete 0x20f0-byte block at `0x6fbb40`, refreshes its 12-byte header from `0x55e8a0`, clears the existing transient field at +0x1860 and uses `sub_4eeae0`. The pinned header starts `f0 20 00 00 06 00 00 00 00 00 00 00`. | Existing guarded writer, not every menu click. Calls include `0x4730b4` (normal quit path), `0x4c4823` and save/load helpers `sub_4466a0/446990`. The later web commit adapter invokes this same writer after the accepted initial Single Race name, the separate Player 1 Name editor acceptance, and Audio Done. Other in-memory changes still require an existing game writer; capture alone cannot save unwritten data. Normal menu quit was observed creating the actual 8432-byte file and receiving an IndexedDB confirmation. |
| Name/profile and controls **inside the same config file** | Initial Single Race confirmation `sub_44af90`, and SET_PLAYERNAME1 setup `sub_45cef0` / confirmation `sub_45cdd0`, edit `0x6fd2fc` (config offset 0x17bc); the second name is `0x6fd368` (offset 0x1828). Dialog limit is ten characters plus terminator. Config copies include these fields and controller parameters; for example `sub_43d4d0` reads controller state at `0x6fc970`, within this block. Existing game normalization/default-key logic remains. | No fictional separate player-name or controls file. Persistence preserves bytes the game writes, not every transient input/device state; individual binding/device restoration still needs UI tests. |
| `fedata/stats/records.dat` | `sub_44f510` loads/checks table marker 0x10; `sub_44f5f0` writes 0x4197c (268668) bytes through `sub_4eeae0`. Callers include `sub_450950`, `sub_455410` and `sub_4cef00`. | Game statistics/result/lifecycle paths. An unchanged baseline rewrite was actually observed and excluded from IndexedDB. A new race record has not been produced/validated in this task. |
| `fedata/stats/carspecs/player1.spc`, `player2.spc` | Filename builder `sub_4dc800/4dc85c`; reader `sub_4dc940`; writer `sub_4dca50` selects player1/player2, obtains a block through `sub_4dc710`, and writes 0x960 (2400) bytes through `sub_4eebb0`. These are raw per-player car-specification blocks, not a separate name/profile database. | Both real files were written during game startup and committed locally. Packaged blocks start with 1, but the real writer also emits blocks starting with zero. The first word was initially misidentified as a version; real Safari exposed that overly strict validation. Final validation checks the proven size, not an invented version field. |
| `fedata/save/<name>.kot`, `<name>.trn` | `sub_446550` writes `%s%s.kot`; `sub_4468c0` writes `%s%s.trn`, both 0x20f0-byte config/progress blocks after the game helper accepts them. Existence/load paths include `sub_446510`, `sub_4466a0`, `sub_446950` and the load/save enumeration helpers. | Explicit game Knockout/Tournament save actions; `postgame.mnu` exposes Save_KO/Save_Tourny. No such progress save or reload was exercised through game UI here. |
| `fedata/save/<name>.gst`, `<name>.rp3` | `sub_446780` copies the real `ghost.gst` temporary payload into the named save; `sub_446a10` copies `replay.rp3`. `sub_446740/446950/446a90` and the file enumeration/load helpers consume named paths. Menu resources expose Save_Ghost/savereplay and corresponding load lists. | Only an actual named save is captured. Opaque variable-size payloads retain their native bytes; this task does not invent their full internal format or validate replay/ghost playback. |

The explicit whitelist is those three fixed data classes and the four save
extensions. Save basenames are currently limited to **1–32 lowercase ASCII
letters/digits/spaces/underscore/hyphen**, after game-path normalization. Other
filename alphabets are not silently promised supported. Each payload is capped
at 16 MiB, the complete snapshot at 32 MiB/128 manifest entries, including deletion
markers. A limit violation is an unsaved error, never a truncated successful save.

Excluded:

- Game/patch EXE/DLL/assets, `install.win`, `nfs3.ini`, `platcfg.dat`, car archives,
  textures, audio and other resource directories. No whole `/game` persistence.
- Temporary root `ghost.gst` / `replay.rp3`, `gamedata/temp.mus`, speed/debug dumps
  and generated car FEC sidecars. Only confirmed named saves enter the whitelist.
- Bundled `fedata/stats/prh/*.hst`: present in reference data, but a writer/load
  lifecycle for these history files was not established in this Modern audit.
  They are deliberately **not** promised persistent until their consumer and
  meaning are verified. This is narrower than treating all statistics as saves.

Baseline resources stay in the preload and local reference/staging directories.
The module records the allowlisted packaged record/specification bytes in memory
and skips identical rewrites when no user override exists. It does not copy an
untouched original table to IndexedDB merely because the game rewrites it. Once
the game changes an allowed file, the whole native user-data file is retained;
the immutable asset package itself is never modified.

## Restore and filesystem/thread integration

The integration uses the installed Emscripten legacy filesystem and bundled
IDBFS (`-lidbfs.js`, exported as Module.IDBFS), not WasmFS or new dependencies.
[Emscripten documents IDBFS mounting and explicit syncfs](https://emscripten.org/docs/api_reference/Filesystem-API.html).
The installed implementation reuses MEMFS and invokes its save callback after
the IndexedDB reconciliation transaction completes. Its optional autoPersist
mode is deliberately disabled: it does not provide the snapshot/error handling
required here.

There is one separate IDBFS mount/database named `/nfs3-user`, containing only
`manifest.json` and allowed native user files under `files/fedata/...`.
The game continues reading/writing its normal MEMFS paths. A small explicit copy
bridge is necessary because configuration/stat directories contain original
resources and because the worker can reopen a file while persistence is async.
No parallel game-save serializer or server storage endpoint was introduced.

1. Preload initializes the ordinary game resources. Start remains disabled.
2. The main browser thread checks IndexedDB, Web Crypto and Web Locks capabilities
   and takes an exclusive origin-local Web Lock for this save namespace. A second
   cooperating tab cannot overwrite it from a stale snapshot.
3. Mount IDBFS; inspect its remote records **read-only before populate**. Require
   schema 1 (migrated) or 2 with a valid web fog preference, compatibility tag
   `nfs3-modern-240a083a-config20f0`, bounded/unique
   whitelist paths, regular files/directories, native size/header checks where
   established, and SHA-256 payload matches. Reject orphan/unexpected paths,
   symlinks and incompatible data. Otherwise malformed absolute keys could escape
   the mount during IDBFS's populate operation.
4. Run syncfs(true), then copy the validated snapshot into the expected game paths.
   The original loader still owns defaults, settings interpretation and native
   format semantics. A fresh empty database leaves the packaged defaults intact;
   it does not manufacture config.dat.
5. Log restore completion, query StorageManager.persisted(), then enable Start.
   The click handler checks readiness again before callMain. A 20-second restore
   watchdog blocks rather than treating an unknown result as empty storage; any
   late filesystem population affects only the isolated mount.

The guest runs on a pthread. The existing filesystem syscalls already proxy to
the main browser thread. `File` tracks successful writes/truncation and publishes
only after close; its synchronous MAIN_THREAD_EM_ASM notification copies the
closed file before the guest worker can reopen it. The callback does no IndexedDB
waiting. Remove publishes a deletion marker. An incomplete/failed write or close
is reported as unsaved, not published as a good file. Existing Win32 file-call
returns continue to describe **MEMFS I/O**, not asynchronous durability.

## Commit queue, confirmation and errors

Closed-file notifications capture independent byte copies. A 150 ms debounce
batches adjacent closes. One async flush takes a batch, stages its bytes and
manifest in IDBFS, then waits for syncfs(false). New changes remain in a distinct
pending batch until the first transaction finishes; they cannot mutate its
snapshot. Explicitly changed timestamps avoid IDBFS missing two same-millisecond
writes. Deletions use manifest tombstones and remove only allowlisted files on
restore.

Revision/pending counters, per-file unpublished errors and **lastSavedPaths** distinguish in-memory changes
from committed data. The UI says which class was saved: settings/player data,
statistics or named saves. A statistics save is not evidence that the game wrote
the edited name. A successful older commit cannot hide a newer game-file error.
Saving a different file cannot clear that error either: the failed path requires
a successful close of its own before retry can publish the pending data.
No unload/beforeunload operation is required for correctness; reload during a
pending save can still lose that unconfirmed change.

- Restore/capability/lock/schema/integrity failure blocks Start. Existing remote
  data is not replaced by defaults. The user may reload to retry or explicitly
  choose **Continue without saving**. Temporary mode never syncs new game data
  into the existing database.
- Save/access/quota/sync failure retains the latest pending bytes, exposes
  **Not saved locally**, and pauses automatic retries. **Retry saving** is an
  explicit bounded attempt. A failed game write with no valid closed snapshot
  needs the game to write that file successfully again; the module cannot invent
  its missing bytes. No unlimited retry loop or success-before-callback message.
- Unknown/incompatible data stays in IndexedDB for later investigation/recovery;
  no automatic migration, reset/delete or export/import UI is implemented.
  The versioned native-file manifest keeps future export/import independent of
  engine pointers, but that interface is outside this task.

Only IndexedDB stores user files; the local HTTP server still serves static build
artifacts. No profile/save upload, account or server synchronization exists.

## Durability and browser scope

The **Request durable local storage** button invokes the standard
[StorageManager.persist() API](https://developer.mozilla.org/en-US/docs/Web/API/StorageManager/persist)
from a user action and logs its real boolean/error result. A false/unavailable
grant does not disable normal IndexedDB saving. The real Safari checks reported
persisted()=false; the final game page also received a **trusted native click**
on the durability button and its actual persist() result was **false**. A denied
grant was separately injected in the isolated test and
ordinary commits still worked. No indefinite-retention guarantee is made.

Data belongs to the **origin**, browser profile and device. HTTP/HTTPS,
127.0.0.1/localhost and different ports have distinct storage. Keep using
**http://127.0.0.1:8001/nfs3hp.html**. Deleting site data, browser eviction policies
or private-browsing lifecycle can remove saves. Private browsing was not tested
and must not be advertised as equivalent durability.

Safari WebDriver uses isolated automation browsing data, not the user's ordinary
profile; [Apple documents that isolation](https://developer.apple.com/documentation/safari-developer-tools/webdriver).
The reload checks stayed within one WebDriver session. A newly created automation
session started empty again, as expected from that isolation. These results do
not establish durability across restarting normal Safari or grant behavior in
the user's ordinary profile. No normal-profile saves were deleted for the tests.

The design uses standard IndexedDB, Web Crypto, StorageManager and
[Web Locks](https://developer.mozilla.org/en-US/docs/Web/API/Web_Locks_API), with
capability checks rather than browser-name detection. Safari, Chrome, Edge and
Firefox are intended targets. **Only Safari was opened/automated/tested.** No
other browser was installed or validated. Missing required capabilities offer
the explicit temporary mode; StorageManager's optional durability APIs may be
missing without disabling ordinary saves.

## Technical validation and its limits

`scripts/check-safari-storage.py` creates a Safari WebDriver session and unique
`/nfs3-storage-test-<uuid>-<case>` namespaces, using `web_storage_test.html`.
The page rejects a missing/non-test namespace. Synthetic records/specifications
are generated by the test, not copied game assets. The worker fixture uses the
actual File backend to close config/specification files and reads the restored
configuration after a real page navigation. Its JMG/setting markers are synthetic
fixture bytes, **not** proof of editing the game's UI.

Final suite result: **SAFARI-STORAGE-TEST-PASS**, evidence under ignored
`local/storage-test-0h6u1no_/`:

- Fresh storage preserves defaults; no config is invented; unchanged baseline
  table is not queued. Real pthread writes produce confirmed commits.
- New page/runtime restores those bytes and the worker reads them correctly,
  including a valid zero-prefix raw SPC block.
- An explicit sync barrier holds the first transaction; another update arrives,
  then release proves both revisions commit and the latest bytes survive. The
  test does not rely on arbitrary sleeps to obtain that interleaving.
- A newer file error during an older commit stays visible; a later valid close
  and explicit retry recover. Saving another file alone cannot clear the failed
  path; a synthetic named KOT snapshot commits with the recovered configuration.
- Injected quota/access errors preserve pending or existing bytes. persist=false
  permits successful normal saving. These are controlled faults, not deliberate
  exhaustion of the user's disk/quota or a real browser-policy denial.
- Actual IndexedDB schema incompatibility, altered payload checksum and an
  outside-mount key block restoration before modifying the fixture resource.
- An immutable fixture remains intact. Packaged-runtime checks separately verify
  all **972 assets / 478,688,189 bytes** in Debug and Release before game main.

Debug/Release build and link succeeded. Launcher tests cover build mismatches,
diagnostics and the pending-restore Start gate. Modern API/PE, memory-protection,
controlled DirectSound, timer and PlaySound regressions pass with the shared
file changes. Audio probes use dummy output; their results are not listening.
No full race, new score, progress save, replay or ghost playback was automated.

Real game observations from the preceding storage build ending `234333Z` are
separate, under `local/persistence-game-final/`:
matching page/server/WASM IDs, restoration before Start, actual menu visuals and
trusted keyboard events. The window was initially hidden; it subsequently became
visible and the Game Setup/exit dialog were inspected. The game wrote both SPC
files and IndexedDB confirmed them. Confirming the visible normal-quit dialog
with Enter caused the **actual** 8432-byte config.dat write and a separate
IndexedDB confirmation for settings/player data. A subsequent real navigation
restored all three files before the next callMain. No name/setting was assigned
through memory or DOM. A changed-name/changed-setting UI roundtrip and audible
evaluation still belong to the user's manual check below.

The final **235943Z** build was then checked separately under
`local/persistence-final-build/`: matching IDs, visible 640x480 canvas / 800x600
CSS at DPR 2, actual menu and native Escape interactions, no recorded fatal error,
real SPC commits and the trusted durability request described above. The initial
captured frame was still an intro frame; a later capture shows Game Setup. These
observations do not count as a completed race or listening validation.

## Repeating checks and manual validation

### Regression follow-up: 2026-10-26

The user reported that the first storage build did **not** retain the confirmed
name and crashed in Options → Audio. Earlier synthetic storage checks did not
validate those game UI flows. See [the diagnosis](storage-regression-diagnostics.md)
for the two independent causes and exact stack/artifact correspondence.

For the final Release build **nfs3-modern-storage-fixed-20261026T225248Z**:

- Generation preserves all **60 unsupported CRT sites**, with explicit fatal
  diagnostics. Generation, Release compilation/linking and separate Debug
  compilation/linking completed; this is not a complete-translation claim.
- All ten host generator/instruction/branch tests pass. The padded-entry fixture
  executes generated synthetic code; local PE consumers are checked against the
  pinned hash. The inherited generator emits a ResourceWarning about its output
  file lifetime during that fixture; it is not a guest instruction failure.
- Both build/runtime/package and launcher checks pass, including all
  **972 assets / 478,688,189 bytes**, exact DLL/PE hashes, restore gating and stale
  build rejection. Modern API, memory protection, controlled DirectSound,
  timer, config-adapter and PlaySound probes pass. Missing-target/invalid-stack
  negative probes terminate with the expected diagnostics. Dummy audio output
  in technical probes is not listening validation.
- Real Safari, native keyboard: initial Single Race name dialog → erase Player1
  → type JMG → OK. The original game writer closed the real 8432-byte config file,
  then IndexedDB confirmed revision 3 at `23:09:09.166Z`. After reload, its
  SHA-256 is unchanged:
  `3183233ee8fc33bcc2d3efa0a0d02e70398f66dcf13ecc3fcec789ae190443a2`.
  The game subsequently displays JMG in One Player / Single Race. These are real
  UI/consumer observations, not synthetic offsets or direct name assignments.
- The final Safari storage suite reports **SAFARI-STORAGE-TEST-PASS**, evidence
  in `local/storage-test-dupunp6h/`. It reuses the owned session but writes only
  unique `/nfs3-storage-test-*` namespaces. Explicit transaction barriers test
  consecutive writes and pending acknowledgment. Declined game writer, older
  commit versus newer error, distinct-file recovery, denied durability, injected
  quota/access errors, incompatible schema, altered checksum and outside-mount
  keys behave as expected. The real `/nfs3-user` config's same hash and JMG survive
  returning to the game afterward. No application database deletion/reset or
  rename was used, and the user's normal-profile database was not accessed.
- Page/server/WASM identity matches the final ID. The affected old artifacts
  remain untouched; Release and Debug remain separate. Configuration, generation,
  build/test logs, metadata and source hashes are ignored under
  `local/storage-regression-audit/`.

Audio UI evidence must be kept narrower: the intermediate corrected build
**nfs3-modern-storage-fixed-20261026T223609Z** really opened Audio in Safari,
changed Menu Sounds from 65% to 66% with a native key, and returned to Options
without a fatal exception. That build's initial Done predicate failed to save
the action list with its `escape` prefix. The final predicate is corrected and
covered by contract tests. The user has now manually confirmed that the final
build opens and operates Options → Audio and retains its changed settings after
reload. The user also confirms name retention after OK, saving and reload.
These results supersede the earlier pending-manual status. Automated activation
of some controls was unreliable despite SDL/Win32 input delivery; the user result
validates the reported physical UI flows, not every automated input path.

The separate Player 1 Name editor's callback/save point is PE-verified and
generated, but the user report does not separately identify every editor path.
Neither result validates all settings, progress saves, retention across restarting
normal Safari, audible quality, a new race or other browsers. No race was started
or completed by this regression test. Prior user race/listening results apply to
their own recorded builds.

**Deferred, low priority:** the user reports a freeze in
**Options → Credits → More**. Cause unknown; deliberately not reproduced or
investigated in this persistence checkpoint or the subsequent CRT task.

### Commands and user checks

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
export NFS_MODERN_DISASSEMBLY_DIR="$PWD/build/modern-storage-final/disassembly_modern"
NFS_WEB_MODE=debug bash scripts/build-web.sh
NFS_WEB_MODE=perf bash scripts/build-web.sh
python3 scripts/serve-web.py --directory build/web-modern-perf
python3 scripts/check-safari-storage.py --directory build/web-modern-perf
# Main: http://127.0.0.1:8001/nfs3hp.html
```

Those commands build fresh artifacts with new IDs. To serve the preserved exact
Release artifact described here instead, run
`python3 scripts/serve-web.py --directory build/web-modern-storage-final`
and pass that directory to the test script. Stop/restart
only a verified project server; do not start a second listener or change port.
Only a verified project server was restarted; port 8001 never changed.
The old `build/modern-active/disassembly_modern` is preserved for diagnosis;
do not overwrite it or reuse its stale generator fingerprint. The build script
can generate the selected new directory when it does not already exist.

1. Reload the main URL in Safari, verify **nfs3-modern-storage-fixed-20261026T225248Z**,
   and wait for restored/first-run readiness. Close another game tab if it owns
   the saves. Start normally.
2. Edit/confirm the Single Race name to JMG using real keys and OK. Separately,
   open **Options → Audio**, change Menu Sounds by one visible step, and confirm
   **Done**. Keep track of the displayed percentage.
3. After each confirmation wait for **Saved locally: settings and player data**
   in the page, then reload. A statistics acknowledgment alone is insufficient.
   Exit Game is **not required** for these supported web commit points. If no
   settings-specific acknowledgment appears, retain the page and download the
   log; do not hide that failure with an Exit Game workaround or a direct field/
   file assignment. Reloading while the UI says pending can lose that change.
4. Start again and check **both** the displayed name and the setting. Download
   the log if either differs, specifying which confirmation appeared. Testing
   completion of a race and judging audio remain manual and separate.
5. For an additional named-save check, use a genuine available post-race **Save
   Replay** or **Save Ghost**, choose a supported basename, wait for the named-save
   confirmation, reload and inspect Load's corresponding list. Creation/load/UI
   compatibility of these modes is not asserted from the whitelist alone. The
   user, never automation, completes any required race.

Still pending: broader changed-setting, filename/format and mode coverage, PRH history consumers, private browsing and the three other
browsers. Existing 60 fatal CRT sites, explicit VirtualProtect limitation and
other limited virtual-memory APIs, partial PlaySound/conditional DirectSound
paths, HUD/file-probe context and phase labels remain. None was hidden or changed
by persistence.
