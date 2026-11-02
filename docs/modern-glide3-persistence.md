# Isolated Glide3 local persistence

User follow-up: player-name, Graphics and Audio persistence are now manually
confirmed in Glide3. No broader save-mode validation is implied. The focused
[native save coverage review](modern-glide3-save-coverage.md) compares actual
Glide2/Glide3 writers, the shared allowlist and remaining restoration tests.

## Profile and isolation

Build **nfs3-glide3-persistent-preview-20261102T021746Z**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-persistent-preview-20261102T021746Z/nfs3hp.html>

This is a new Release profile/build directory (`build/web-glide3-persistent-v1`),
using `NFS_GLIDE3_PERSISTENT_STORAGE=ON`. The option defaults OFF and is rejected
outside the separate Glide3 game preview. The existing temporary profile and
accepted Draw-sampling reference `nfs3-glide3-game-preview-20261102T010101Z` remain
available, as do all previously staged artifacts and the functional principal URL.

The fixed IDBFS mount and IndexedDB database name are **`/nfs3-glide3-user`**.
They do not incorporate the build ID or preview URL. Glide2 retains `/nfs3-user`;
there is no automatic import, cross-database migration or sharing. A foreign
IDBFS mount is rejected before restoration and before synchronization, because
`FS.syncfs` normally visits every mount. Locks are named `nfs3-storage:<root>`.
Separate databases still share their origin's quota/eviction policies.

Normal launch has no storage-root parameter. Automated checks must explicitly
use `?storageTestRoot=/nfs3-storage-test-<unique-name>`; all other overrides,
including `/nfs3-user`, are rejected. The page prominently identifies test
storage. The startup runner refuses a persistent build without that test flag
**before opening Safari**. No automated run opens either real user database.

## Reused native/file contract

This reuses [the established controller](local-storage.md), schema **2**, native
compatibility `nfs3-modern-240a083a-config20f0`, validators, hashes, tombstones,
baseline suppression and serialized immutable snapshots. Existing schema-1
migration support remains confined to whichever namespace was explicitly opened;
Glide2 is never opened to perform a migration.

Only the existing whitelist is retained:

- `fedata/config/config.dat`;
- `fedata/stats/records.dat`;
- `fedata/stats/carspecs/player1.spc` and `player2.spc`;
- named `fedata/save/*.kot`, `*.trn`, `*.gst` and `*.rp3` matching the existing
  basename limits.

The existing 16 MiB/file, 32 MiB/snapshot and 128-entry limits remain. Assets,
EXE/DLL files, `nfs3.ini`, root temporary ghosts/replays, generated music and the
rest of `/game` are excluded. No native configuration/save file is fabricated.

Before Start, the launcher verifies the profile manifest, acquires the Web Lock,
validates remote entries, populates IDBFS and restores validated bytes into the
game's MEMFS paths. Empty storage retains the packaged/native defaults. Start is
blocked until successful restoration or an explicit temporary-session choice.

`File` close/error/deletion notifications and `saveModernConfiguration` were
already compiled into the accepted Glide3 reference and remain unchanged. Name
acceptance, Audio Done and outer Graphics Done invoke the existing native writer
through the existing adapters. Menu drafts, child Done, Cancel and Escape keep
their established semantics; none are newly reinterpreted as durable writes.
The game continues receiving MEMFS I/O results rather than fictitious durability.

## Save state and transaction boundaries

| State | Meaning |
| --- | --- |
| `restoring` / `blocked` | Restoration pending or failed; Start remains gated. |
| `ready` with pending flags | Native write or local commit still pending; not saved yet. |
| `saving` | One snapshot is in flight; later changes stay in a separate pending batch. |
| `save-uncertain` | The informational 20-second watchdog fired; the operation still owns the queue. |
| `save-error` | A known failure; pending bytes remain available for eligible explicit retry. |
| `ready` after acknowledgment | `Saved locally` identifies the actually committed file class/revision. |
| `temporary` | Explicit fallback; no new data is written to the database. |

`operationPending`, `outcomeUnconfirmed`, `inFlight` and `hasUnconfirmedChanges`
are published separately from pending-file counts. The watchdog is opt-in for
this profile and never rejects/cancels the underlying save or clears `running`.
Retry is refused while that operation remains pending, even if a separate native
file error occurs. A late completion acknowledges only its own revision and then
drains newer snapshots serially; a late failure retains pending snapshots.

The launcher shows state transitions and bounded five-second storage summaries
in Download log. These read JavaScript state, without guest calls/VM mutexes.
The unload warning is best effort only: it neither synchronously saves nor
promises to preserve unconfirmed changes after a reload, crash or close.
`persist()` remains an explicit optional user action; a denied grant does not
mean an ordinary transaction failed or provide indefinite retention.

### Demonstrated IDBFS request-error defect and narrow protection

The installed SDK's IDBFS request-error handlers call `preventDefault()` and its
reconciliation failure path does not explicitly abort the write transaction.
A controlled **real Safari IndexedDB ConstraintError** reproduced a partial write:
the controller reported `save-error`/false, but the previously committed payload
marker changed from **77 to 88**. This test used only an isolated synthetic DB;
evidence is `local/storage-glide3-integration-v1/request-error-before.json`.

The new profile opts into `strictTransactions:true`. It still delegates to
IDBFS/`FS.syncfs`; no SDK file, storage format or parallel serializer is replaced.
A scoped adapter on this module's selected IDBDatabase connection tracks its
actual readwrite transaction, aborts on request/callback failure, and waits for
`complete`/`abort` before settling the save or allowing retry. It restores the
connection's original transaction property afterward. A watchdog cannot retire
this adapter early. The existing Glide2 default remains unchanged, and its
served artifacts/data are not modified by this work.

The regression must check a request-level failure, not merely inject a failed
`syncfs` callback before a transaction starts. It also checks a real explicit
transaction abort, old committed bytes, queued changes and later explicit retry.

## Fog and graphical scope

The paragraph below records the initial persistence increment. The later
[six-level Fog candidate](modern-glide3-six-level-fog.md) implements the missing
custom density transforms and appends `castillayleon` to schema 2 without changing
the namespace, native save formats or transaction semantics.

`web/fog-state.js` is reused as the sole confirmed-preference bridge. Original
remains the first-run default; valid stored preferences are not reset. The UI
explicitly distinguishes a stored level from its implemented effect: this
Glide3 backend still renders Original/Off and does not yet apply Medium/High/
Extreme density transforms. Persistence does not complete those effects.

No THRASH DLL, generated translation, renderer/shader, resource overlay, physical
model, scheduler, resolution support, context/batching policy or Draw/Dispatch
sampler is changed. Native configuration restored from this new profile can
naturally restore the user's choices; no Glide2 visual settings are imported or
silently forced. Full performance remains open and outside this increment.

## Validation boundaries

Results: **47 host technical tests pass**, plus the existing Node storage/Fog,
temporary-launcher and download checks. **18 isolated Safari storage reports
pass**, including the request-level atomicity regression that failed before the
guard. Evidence is in `local/storage-test-_bhexztl/`; integration/build/source
audits are in `local/storage-glide3-integration-v1/`. All **335** preexisting
served artifact/manifest entries retain their recorded hashes.

Node tests use explicit memory/transaction/lock doubles, not real user files:

- controller namespaces, first run, byte-exact restore, consecutive updates,
  unknown/failed/confirmed outcomes and nonoverlapping retries;
- corruption/schema/foreign-mount rejection and lock release;
- persistent launcher Start/fog restoration gate, explicit temporary fallback,
  fixed/test roots and forbidden Glide2 overrides;
- unchanged temporary launcher, existing video/Fog preference storage and log
  download regressions.

Safari storage tests use only `/nfs3-storage-test-*` namespaces and real IDBFS.
They cover worker close/restore, transaction barriers, schema/checksum/path
corruption, injected access/quota failures, uncertain completion, actual abort,
request-level atomicity, same-namespace exclusion, and two real tabs including
release after closing the first tab. Denied access/quota cases are controlled
faults, not deliberate exhaustion of the user's storage.

Native WASM probes cover configuration token/cancel checks and complete CPU/ABI
preservation, nested Graphics/Advanced Done/Cancel/Escape, and SDL guest threads,
TLS/FS+4 and graphics-gate ordering. Existing Safari GPU contracts/pattern/state
regressions are retained; they run the previously staged backend with identical
C++ source, not a new visual-parity or race-performance comparison.

Real game startup is tested with a **test-root override only**, Start and no menu
navigation or race. Initial native SPC commits are not configuration/partida UI
validation. The final 021746Z startup remained in the introduction, recorded no
fatal error, and confirmed revision 2 for the two native player SPC files in
`/nfs3-storage-test-glide3-guarded-startup-20261102t021746z` only. Schema 4 and both
existing sampling policies remain enabled; opaque canvas presentation remains.
An earlier startup check's report failed while resolving a symbol
URL containing a slash in the test query; parsing now removes the query first.
The captured runtime itself had no fatal error. No user's real database was
opened to investigate that report-processing error.

## Reproduction and manual acceptance

Use the existing SDK/cache, pinned game generation v18, driver generation v7 and
Glide3 resource overlay, with `NFS_GLIDE3_GAME_PREVIEW=ON`,
`NFS_GLIDE3_PERSISTENT_STORAGE=ON`, `NFS_WEB_FLAVOR=glide3-persistent-preview` and
Release. Staging refuses an existing destination; `--storage-probe` additionally
stages the synthetic `web_storage_test` under the new preview's `storage-tests/`.
It never replaces the principal or accepted temporary preview.

First manual test in normal Safari, using the URL above **without test query**:

1. Change the player name, one Audio setting and the resolution through the game;
   confirm each with the normal game actions.
2. Wait for **Saved locally: settings and player data**, with no pending/uncertain
   or error state. A player-statistics-only acknowledgment does not cover settings.
3. Reload the same URL/profile, wait for restoration, and verify all three values.
4. Download the log if a value is lost or confirmation remains pending; do not
   clear site data to retry.

Native Knockout/Tournament save/load is a separate future manual test. Partidas,
ghosts and replay UI/playback are **not validated** by synthetic bytes or startup.
No races are automated. No commits or pushes are made.

## Files changed in this increment

- `web/user-storage.js`: explicit Glide3 namespace, foreign-mount rejection,
  save-state fields, opt-in informational watchdog and selected-DB transaction guard.
- `experiments/modern-glide3/storage_profile.js` (new): fixed/test profile setup,
  restore gate, status/retry/temporary controls and best-effort unload warning.
- `experiments/modern-glide3/game_preview.html`, `cmake/Web.cmake`: separate opt-in
  persistent profile and storage modules, retaining the default temporary path.
- `scripts/stage-glide3-game-preview.py`: profile/root metadata, source hashes and
  optional isolated storage-probe staging in the new directory.
- `scripts/check-glide3-game-preview.py`, `scripts/check-safari-storage.py`:
  isolated-root enforcement, startup checks and extended real IDBFS/tab tests.
- `tests/storage_fixture.cjs`, `tests/glide3_persistence.cjs`,
  `tests/glide3_persistent_launcher.cjs` (new),
  `tests/glide3_temporary_launcher.cjs`, `tests/test_modern_glide3.py`: controlled
  controller/launcher cases and existing temporary-profile regressions.
- This document and the existing preview-document cross-reference.

The compiled native/C++ source fingerprints remain unchanged relative to
010101Z. Native file/config hooks, renderer, THRASH, clocks and sampling policies
were reused rather than replaced.
