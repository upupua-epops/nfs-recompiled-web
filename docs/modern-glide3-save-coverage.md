# Native save coverage: Glide2 versus Glide3

## Scope and user validation

The user now confirms persistence of the player name, Graphics settings and
Audio settings in Glide3. This is accepted as manual UI/reload evidence for
those settings; it does not establish native progress-save, record, ghost or
replay restoration. The follow-up did not enumerate every setting or supply a
new build identifier/log, so no broader configuration or restart-retention claim
is added.

This increment is investigation and documentation only. No game, browser,
native save routine or test executable was run; no IndexedDB database was
opened, imported, reset or modified. Existing technical evidence was inspected.
No build, source-code change, commit or push was made.

## Comparison established from the delivered artifacts

Compared implementations:

- Glide2 principal: `nfs3-modern-texture-clamp-20261029T025113Z`, database
  `/nfs3-user`.
- Glide3 persistent preview: `nfs3-glide3-persistent-preview-20261102T021746Z`,
  database `/nfs3-glide3-user`.
- Glide3 temporary reference 010101Z remains MEMFS-only; it is not a persistence
  comparison target.

The allowlist and native-byte validators embedded in the two delivered HTML
files are **identical**. Both use schema 2 and native compatibility
`nfs3-modern-240a083a-config20f0`, the same File close/delete bridge and game
paths under `/game`. Their different database roots do not change native file
formats or cause files to be shared/imported.

Read-only comparison of the Glide2 game-source generation
`build/modern-fog-menu-v2/disassembly_modern` and the Glide3 derivative
`build/modern-glide3-game-generation-v18` finds these 17 routines unchanged:

```text
446550 4465e0 4466a0 446780 446800 4468c0 446990 446a10
44f510 44f5f0 4dc940 4dca50 4777d0 477a90 477b50 4bd1e0 4bd2e0
```

Paths and consumers were cross-checked against the local Modern executable:
1,698,304 bytes, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
No address hints were applied to a different binary.

The real differences are isolation and storage safeguards, not extra save types:
Glide3 enables the informational save watchdog, explicit uncertain-operation
state, unload warning and the selected-database transaction-abort guard described
in [Glide3 persistence](modern-glide3-persistence.md). The already-served Glide2
build is untouched and does not retroactively gain that guard.

## File coverage and evidence

Paths below are relative to `/game`. **Covered** means a valid, successfully
closed native file is eligible for the existing snapshot/commit/restore bridge.
It does not assert that the file exists in the user's database: that database
was not inspected.

| Mechanism | Real native output/consumer | Storage coverage in both routes | What remains unvalidated |
| --- | --- | --- | --- |
| Settings and player data | `fedata/config/config.dat`; native 8,432-byte configuration block | Covered; native writer and explicit name/Audio/Graphics confirmation points | User now confirms these Glide3 flows; not every other editor or restart scenario |
| Knockout progress | `fedata/save/<name>.kot`; writer `0x446550`, loader `0x4465e0` | Covered; exact 0x20f0 length and first DWORD checked | Genuine save, reload, listing and resumption of the same Knockout progress |
| Tournament progress | `fedata/save/<name>.trn`; writer `0x4468c0`, loader `0x446800` | Covered with the same native size/header rule | Genuine save/reload and correct Tournament progress, independently of Knockout |
| Record table | `fedata/stats/records.dat`; reader `0x44f510`, writer `0x44f5f0`; 0x4197c bytes, marker 0x10 | Covered; an unchanged packaged baseline is deliberately not queued | A genuinely changed qualifying record, confirmed commit and visible restoration after reload |
| Per-player car specifications | `fedata/stats/carspecs/player1.spc`, `player2.spc`; reader `0x4dc940`, writer `0x4dca50`; 0x960 bytes each | Covered; real Glide3 startup closes and commits were observed in isolated test storage | A meaningful changed specification surviving reload/use by the game; startup file creation alone does not prove that |
| Named ghost | `fedata/save/<name>.gst`; `0x446780` copies the real working `ghost.gst`; load dispatch `0x4466a0` calls reader `0x477b50` | Covered as opaque native bytes with size/hash checks | Native generation, Save Ghost, reload/list/load and actual use of that saved ghost |
| Named replay | `fedata/save/<name>.rp3`; `0x446a10` copies working `replay.rp3`; loader `0x446990` recreates the working replay | Covered as opaque native bytes with size/hash checks | Native Save Replay, reload/list/load and meaningful playback after reload |
| Working recording files | Root `ghost.gst`, `replay.rp3` | Deliberately excluded; session-only in both routes | Automatic preservation of an unnamed/Last Replay is not implemented or promised |
| Bundled PRH histories | `fedata/stats/prh/player1.hst`, `sam.hst` in the prepared resources | Excluded from the whitelist in both routes | A current Modern writer/reader and meaningful update lifecycle are not established; do not treat resource presence as proof |

SPCs are raw car-specification blocks, not the player-name database or proof of
all career statistics. The launcher's category text `player statistics` also
includes SPCs; an SPC-only saved acknowledgment is not a new lap record or
progress save.

The unchanged limits are 1–32 normalized ASCII basename characters
(`[a-z0-9 _-]`), 16 MiB/file, and 32 MiB/128 manifest entries including deletion
markers. Oversize or unsupported-name failures are not silently accepted.
No real recording in the reviewed evidence demonstrates that these limits need
raising. No blanket persistence of `/game`, `/fedata` or all statistics is needed.

## Native production and restoration paths

### Progress saves

Both progress writers copy the native block at `0x6fbb40`, prepare native data
through `0x478010`, and write the complete 0x20f0-byte payload through the file
helper at `0x4eeae0`. The preparer checks the first DWORD and translates selected
resource identifiers in later fields; it does not replace the length/header
with a new Glide3 format. The loaders use `0x478090` and restore native state.
Native progress files embed configuration, rather than a port-defined progress
serializer. Do not strip or rewrite their bytes to manufacture compatibility.

The common load dispatch `0x446c50` distinguishes extensions explicitly:
`rp3 -> 0x446990`, `trn -> 0x446800`, `kot -> 0x4465e0`,
`gst -> 0x4466a0`. In particular, `0x4466a0` is the ghost load path, not the
Knockout loader; both it and replay loading can call the normal config writer.

### Record table and specifications

The record writer is reached from native paths including `0x450950`,
`0x455410` and `0x4cef00`. This establishes consumers, not proof that every race
changes a record. A validation needs a visibly changed value that qualifies for
the table. The storage controller suppresses byte-identical packaged record/SPC
rewrites only when no user override exists. Consequently, absence of a baseline
records file from a snapshot is not itself a save failure.

### Ghosts and replays

The native ghost producer `0x477a90` supplies the literal `ghost.gst` to
`0x4777d0`; the latter computes a size of `0x20f4 + 18*N` using the counter at
`0x67b140`, subject to native state gates. The counter's time unit and all
eligibility rules are not inferred here. No always-on ghost recording is claimed.

Replay production uses `0x4bd1e0` and working `replay.rp3`; `0x4bd2e0` reads that
working recording. Named Save Replay/Save Ghost copy genuine working files;
they do not ask the browser controller to synthesize a replay or ghost.
Loading a named replay recreates `replay.rp3` from it, so excluding the working
file does not by itself prevent named-replay restoration. Ghost loading reads
the selected saved payload through its native loader.

The prepared `postgame.mnu` exposes `savereplay`, `Save_Ghost`, `Save_Tourny`,
`Save_KO` and `viewreplay`. `loadsave.mnu` exposes SHOW_REPLAYS, SHOW_GHOSTS,
SHOW_KNOCKOUTS, SHOW_TOURNAMENTS, loadnow and DELETE_FILE. Resource labels are not
proof that every action is enabled in every mode; use only the native choices
actually available. A native menu success/return is not an IndexedDB commit.

### PRH boundary

The prepared data contains the two PRH `.hst` files above. This focused PE scan
found no literal `prh`, `.hst` or NUL-terminated `hst`, and the earlier audit did
not establish a current Modern writer/reader. That negative string result does
not prove unreachability: paths/extensions could be constructed indirectly.
There is insufficient evidence to call PRH necessary user data, to invent its
format, or to add it to persistence now. The same uncertainty exists in Glide2.

## Existing evidence versus remaining tests

Existing tests support the storage machinery, with these boundaries:

- `tests/web_storage.cpp` performs real File/pthread writes using synthetic
  config/SPC payloads and reads restored configuration. It is not a native
  Knockout, Tournament, ghost or replay producer.
- `scripts/check-safari-storage.py` includes a synthetic named `test.kot` while
  testing recovery. `scripts/check-video-settings-storage.cjs` preserves a
  synthetic `probe.kot` through schema migration. This is byte/transaction
  coverage, not a native progress-save/resume result.
- No dedicated genuine TRN/GST/RP3 generation-and-reload test was found in the
  reviewed tests. The generic allowlist/size/hash bridge is implemented, but
  that is not executable validation of those native formats or playback paths.
- The recorded Glide3 startup in
  `local/storage-glide3-integration-v1/final-startup-result.json` confirms the two
  actual SPC closes/commits in a test namespace. It does not validate changed
  record values, car setup restoration or a named save.
- The 18 earlier isolated Safari reports validate storage/error/locking
  infrastructure, including request-error atomicity. They do not cover game UI
  save/load semantics. No such tests were rerun in this diagnosis.

Before claiming each mechanism restored, require the complete chain:

```text
game creates/updates genuine file
-> valid close captured
-> IndexedDB commit confirmed (path, size, hash)
-> same profile reload restores matching payload
-> game's own load/display/playback consumer shows the expected result
```

A file listed after reload proves enumeration, not successful resumption or
playback. A matching hash proves unchanged bytes, not semantic correctness.
Overwrite/delete roundtrips remain additional coverage, especially native menu
delete plus the existing tombstone restoration path. Closing/restarting normal
Safari is a separate durability check; ordinary reload is not that claim.

## Necessary next actions only

1. **No implementation or new build is justified by this review.** Start with one
   genuine Knockout or Tournament save from a native available Save action,
   using a simple new ASCII name; confirm the named-file commit, reload the
   existing persistent preview, and load/resume that progress. Test the other
   progress mode separately before claiming both.
2. Verify one genuinely changed record value and its native restoration. Treat
   optional car-specification changes separately from record-table statistics.
3. When their native Save actions are available, save a named replay and ghost,
   confirm their commits, reload, and test actual playback/ghost use. Both can
   reuse the same legitimate recorded session if the game permits it. Do not
   preserve working files just to make Last Replay survive implicitly.
4. Only if a path fails, use the existing close/commit/restore logs to locate the
   first failed stage. An unchanged record, missing working recording, disabled
   native Save action, validation rejection and failed transaction are distinct
   diagnoses. Add a narrowly targeted test/correction for the demonstrated cause.
   Do not widen limits/whitelists or alter the game speculatively.

PRH, automatic unnamed recordings and export/import are not prerequisites for
these named-save tests and should not expand this task. Neither route currently
has evidence of complete save-mode coverage; Glide3 is not shown to have lost a
validated Glide2 save mechanism.
