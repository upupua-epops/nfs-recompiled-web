# Manual Safari log analysis after the functional checkpoint

Historical base-port record. Modern is now the sole active target; use
[the active Modern guide](modern-active-development.md) for current build,
preparation, serving and validation instructions.

Analysis date: 2026-10-24. This document was prepared **after** checkpoint commit
`8bfe6a5f631b4168421d4d2953e63af21cdd0197` and intentionally remains uncommitted.
No engine, launcher, asset or persistence behavior was changed in this phase.

## Evidence and scope

The supplied file was available at
`/Users/gago/Downloads/nfs3-perf-20261024T205132Z-browser-log.txt`. A separate copy
and read-only audit outputs are under ignored
`local/manual-log-audit-xsnc1exz/`. The input has 390,770 bytes and SHA-256
`4e64259ea5f3482c2a9acb64e30eea605a89f434cddb1c6fb99d3e193bbab3f9`.
The external file and its copy are evidence, not project instructions; neither
is added to Git.

The log spans 21:07:18.738Z to 21:13:05.187Z. It identifies Safari 26.2,
cross-origin isolation, and build `nfs3-perf-20261024T205132Z` consistently in the
page, server/header, WASM and game worker. It contains exactly **40 failed-open
messages**, covering 37 distinct paths. The source consumers below were traced
statically through translated C++; the log itself does not record their C++
call stacks, open dispositions or errno values.

The user's report establishes the manually completed race. This log does not
independently establish finish/results, the selected car, race mode or lap count.
A request under `trk000` is not evidence of validation of every configuration
using that directory. See [manual-validation.md](manual-validation.md).

## Resource and path checks

- Compared all **965 original assets / 478,334,241 bytes** in the staging
  manifest against both `local/web-data-paths` and the unpatched original CD
  extraction, using SHA-256: no mismatches. The runtime package check also
  verified these assets in MEMFS before the checkpoint commit.
- Inventoried the original extraction case-insensitively. None of the seven
  failed filename forms below exists as a loose original file, including the
  two requested menu variants. A case-only rename cannot supply them.
- Read the directories of all 16 `GAMEDATA/CARMODEL/<car>/CAR.VIV` archives without
  extracting or modifying them. Validated BIGF/BIG4 directory bounds and member
  ranges. Every archive contains `fedata.eng` and `car.fce`; none contains
  `car.fec`. English, German, French, Italian, Spanish, Swedish and British
  metadata variants are present. Thus English metadata is available in its
  original container; no loose metadata file needs to be fabricated.
- `src/lib/sdl-backend/file.cpp` maps relative paths to the install root and
  drive paths to the CD root, normalizes separators/case and resolves existing
  components case-insensitively. Both roots are `/game` for this port. Its
  low-level failed-open message does not distinguish an existence probe from
  a required read, and retains the `ERROR` label for both.
- `scripts/prepare-web-data.py` reconstructs 27 `install.win` slots, beginning
  with `english`, `local`. Verified the staged entries: game data slot 2, tracks
  3, cars 5, PC audio 8, text 16 **and** 17, save 18, statistics 19, config 20,
  movies 25, record history 26. The translated path table begins at `0x7a2634`
  with 128-byte slots. The failed game/track/car/config paths match those roots;
  there is no evidence here of the earlier missing-text-slot problem recurring.
  Menu loading instead uses the literal relative root `.\FeData\Menus`.
- Original `FEDATA/CONFIG/PLATCFG.DAT`, text and statistics data remain present.
  `config.dat` is a separate runtime configuration file, not a misspelling of
  `platcfg.dat`. No Modern Patch data was used for this analysis.

## Classification of the 40 messages

| Failed path under `/game` | Count | Classification | Consumer and missing-file behavior |
| --- | ---: | --- | --- |
| `gamedata/carmodel/<car>/fedata.eng` | 16 | Optional loose override with original archive fallback | `sub_439d90`, `nfs3hp.9.cpp`: tries loose `fedata.<language>` in `rb`; on failure at `0x439eda`, builds `car.VIV`, opens it with `sub_43b830` and resolves the metadata member with `sub_43b9d0`. Missing archive/member can reject that car; English members exist in all 16 originals. |
| `gamedata/carmodel/<car>/car.fec` | 16 | Optional runtime car sidecar; a writer exists | `sub_43b680` constructs `<car>/car.FEC`; `sub_43b740`, `nfs3hp.10.cpp`, opens `rb`. A null handle branches directly to return at `0x43b7d8`, leaving the metadata already loaded by `sub_439d90`. `sub_43b7f0` / `sub_43b4f0` can write it. This is **not** the geometry member `car.fce`. |
| `fedata/config/config.dat` | 1 | Generated configuration, absent on a fresh install/session | `sub_472980`, `nfs3hp.18.cpp`, probes through `sub_4e0e60`; absence enters `sub_4723f0` defaults. `sub_472820` writes the `0x20f0`-byte configuration through `sub_4eeae0`. Invalid size/content also has an explicit defaults path. |
| `gamedata/temp.mus` | 1 | Generated music scratch file; optional existence/cleanup probe | `sub_40fed0` / `sub_40ff20` / `sub_410030`, `nfs3hp.2.cpp`, build this name and probe it. Cleanup skips deletion if absent. Other paths create/reserve it or copy source music into it. The log does not identify which of these probe callers emitted this one message. |
| `gamedata/tracks/trk000/start.dat` | 2 | Optional start-position override with computed fallback | `sub_42bb80`, `nfs3hp.6.cpp`, formats `%sTRK%03x\start.dat` and probes it. If absent, the branch at `0x42bc1e` computes 12 position triples through `sub_42ba00`; if present, it parses 12 triples into the same position array at `0x5ef9b8`. |
| `fedata/menus/ps2p1c1r.mnu` | 2 | Dangling reference in original menu data; preload tolerates absence | Referenced by original `PSHUD.MNU:487` and `PSHUD1P.MNU:463` in `nextmenu`. `sub_449510`, `nfs3hp.12.cpp`, recursively registers `nextmenu` dependencies and opens `%s.mnu`; a failed open skips parsing that dependency at `0x449685` and proceeds at `0x449859`. |
| `fedata/menus/ps2p1r1c.mnu` | 2 | Same original-data reference issue; applicability remains open | Original `PSHUD.MNU:507` and `PSHUD1P.MNU:483` contain the reference. Same nonfatal preload path. No alternative-filename lookup is performed at that branch. |

The car directories are `amd7`, `corv`, `cout`, `diab`, `elni`, `f355`, `fm50`,
`jxjr`, `jxk8`, `knoc`, `lcop`, `merc`, `peln`, `scig`, `sl60`, `vcop`.

### Optional does not mean every later operation is validated

`sub_4e0e60` (`nfs3hp.32.cpp`) implements a nonfatal existence probe: it saves the
translated fatal-report flag at `0x56440c`, disables it, attempts a read open,
closes any handle, restores the flag and returns presence/absence. The SDL file
bridge nevertheless logs a failed low-level open as `ERROR`. This explains why
some messages appear despite an explicit game fallback; it is not permission
to suppress all file errors or change return values.

The FEC reader and writer use a version word (`1`) and two 8-byte fields from
car metadata offsets `0x32c` and `0x378`. The writer opens `wb`. A missing sidecar
does not automatically trigger that writer in `sub_43b740`; it simply returns.
Availability of a writer is static evidence of a generated sidecar, not proof
that this run saved one or that all related UI paths work.

The music code selects a track prefix and appends `rock.mus` or `tech.mus` under
the PC audio root, then writes `temp.mus` under game data. The CD includes the
prefixed sources such as `HOMEROCK.MUS`, `HOMETECH.MUS`, `ALPIROCK.MUS` and
`ALPITECH.MUS`; it need not contain an unprefixed `rock.mus`. `sub_40ff20` has
a scratch reservation of `0xf00000` bytes; `sub_410030` copies in `0x80000`-byte
chunks. No successful scratch write is asserted from the failed-open line alone.

For menus, the original CD and staging both contain `PS2P1C2R.MNU`,
`PS2P1R2C.MNU`, `PS2P2C.MNU`, `PS2P2R.MNU`. Original `PSHUD2P.MNU` references the
`...2r` / `...2c` forms, while the HUD/HUD1P files themselves contain the absent
`...1r` / `...1c` forms inside button definitions with `codelink=HideMe5` and
`HideMe6`. The translated `sub_44d7a0` and `sub_44dad0` also use the existing
`...2r` / `...2c` literals. Both the input PE string bytes and translated DGROUP
agree on those literals. This rules out a demonstrated port-time spelling or
case conversion error for these references. It does **not** prove that the
missing definitions can never be activated; their relevance in untested UI
configurations remains open. Do not rename/copy the neighboring menu files or
implement another mode to hide this discrepancy.

No group is currently demonstrated to be a required original resource omitted
by the web package. There are 36 failed opens with identified optional/generated
paths and 4 from tolerated original menu references whose wider applicability
is unresolved. This conclusion is limited to the observed paths and static
control flow, not a guarantee that all filesystem failures are benign.

## Performance phases are manual annotations

There are **71** performance snapshots: one `startup`, then **70 `intro`**.
All report a visible tab; 69 have nonzero Glide vertices. This is enough to show
that the word `intro` cannot safely classify their workload. It is not enough
to reconstruct exact menu/race/finish times retrospectively.

`web/performance.js` initializes `phase = 'startup'`. Start in `web/shell.html`
calls `perf.mark('intro')`; the phase stays unchanged until the operator presses
**Mark phase** or an inspection helper calls `window.nfsPerformance.mark(...)`.
The supplied log contains only that initial `[phase] intro` marker. There is no
automatic game-state detector in the current telemetry.

Software/Glide frame counters, vertices, reads and waits can provide a cheap
**render/workload hint**, but both menus and races can use Glide. They cannot
prove a logical race state, completed lap or correct simulation speed. Marking
`race` manually labels an observation; it must not be advertised as an engine
state transition. A future automatic state field would require verified engine
entry/exit events and a separate provenance field. A single atomic state update
at those events would suffice; per-frame stack tracing or polling game memory
is unnecessary. Such hooks are not implemented or validated here.

## Build identity and coherence

The existing mechanism comprises:

1. CMake supplies the ID to the HTML, the exported C++ runtime string and
   `web-build-id.txt`; the page displays and logs it.
2. `scripts/write-web-build-info.py` records sizes and SHA-256 for HTML, JS,
   WASM and data after a successful build. `scripts/serve-web.py` verifies all
   four at server startup, uses port **8001**, and serves no-store/COOP/COEP
   headers plus `X-NFS-Build-ID`.
3. The page checks the manifest ID and response header before loading JS.
   JS, worker, WASM and data URLs carry the build query parameter. Once the
   runtime is ready it compares the WASM-exported ID with the page ID.
4. `scripts/check-web-build.cjs` checks the actual MEMFS asset hashes and path
   slots. `scripts/check-web-launcher.cjs` checks rejection of stale metadata
   and a mismatched runtime in a simulated DOM, not a real Safari session.

Rehashed the four current performance artifacts after this analysis: all still
match the existing manifest for **nfs3-perf-20261024T205132Z**. No performance
artifact was rebuilt or edited during phase 2.

Also checked the existing HTTP server on 8001: the served HTML, manifest and
build header agree on that ID, with no-store, same-origin COOP and require-corp
COEP. The listening Python process (PID 19955 at inspection) has this repository
as its working directory. It was not restarted. This HTTP check did not invoke
game main or run a new browser race.

The limits matter: browser JavaScript does not independently hash every
downloaded JS/data response; query parameters are identifiers, not content
verification. Server checks happen at startup, not on each request, so mutating
its directory while it runs is outside that coherence check. Restart the
verified project server after a rebuild. These are verification boundaries,
not evidence of a stale artifact in this manual test. The log shows no identity
mismatch. The one-time RACE-to-selection return remains unexplained; reloading
also resets volatile game state, so its disappearance cannot establish caching
as the cause.

## Saves remain temporary

The preload initializes MEMFS. The launcher creates save/speeds/statistics
directories; it does not mount IDBFS or call `syncfs`. No IndexedDB persistence
path is implemented. Runtime configuration, FEC sidecars, saves, records and
scratch files can exist only for the current runtime session. Reload recreates
the package's baseline and loses runtime changes. Having original baseline
records in the bundle is not persistence of new results. Successful writes to
MEMFS in a Node check do not validate every game save path or durability.

Persistence is a separate future task and was not implemented here. Do not
inspect a new page's filesystem and infer that an absent config file was never
written in the previous session.

## Recommended next small correction and manual test

Correct **phase provenance in the launcher telemetry** first: keep automatic
startup distinct, label running gameplay as `unmarked` until an explicit manual
marker, and record marker source/time separately from any inferred renderer
hint. Retain the existing five-second aggregation and raw error log. This fixes
a demonstrated diagnostic defect without modifying engine timing, physics,
resource fallback behavior or threading. It is a proposal, not part of this
analysis change. Defer changing file-error severity until a targeted diagnostic
can distinguish the expected probe/fallback from an actual failed required read.

For a manual test now, use the existing build and marker mechanism:

1. Open **http://127.0.0.1:8001/nfs3hp.html** in visible Safari 26.2 and confirm
   `nfs3-perf-20261024T205132Z` in the page and log. Record car, course, mode,
   laps, assists and relevant settings explicitly; the original completion
   statement did not supply those details.
2. Start, enable audio if needed, and mark `menu` once the menu is actually
   visible. Select the recorded setup manually. Mark `race` only after the
   race is running; the button returns focus to the canvas.
3. If finer boundaries are needed, use the existing console API:
   `window.nfsPerformance.mark('loading')`,
   `window.nfsPerformance.mark('paused')`, or
   `window.nfsPerformance.mark('results')`. These are operator observations.
   Note any time spent with Web Inspector focused when comparing performance.
4. Drive the race manually and reach results. If checking simulation speed,
   compare the running race clock against wall time over an uninterrupted
   60-second driving interval, excluding loading/pauses. Assess audio, visuals
   and control response, then press **Download log** before reloading.
5. If RACE returns to selection again, download immediately, record the input
   sequence/last screen and retain the session before trying a reload. Do not
   claim a cause from the repeat alone. Repeated races and any different
   configuration require their own manual validation.

The proposed launcher correction would additionally need a targeted check that
unmarked samples never claim `intro`, that explicit menu/race/results markers
carry manual provenance, and that build checks and complete error logs remain
intact. The complete-race acceptance test remains manual.
