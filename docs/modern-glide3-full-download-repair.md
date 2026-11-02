# Full visibility: reliable diagnostic export before performance changes

## User follow-up: export succeeds after Safari restart

The user reports that restarting Safari restored downloads with the **unchanged
nfs3-glide3-game-preview-20261101T033833Z**. The actual downloaded file is now
available and read in full:549,490 bytes /659 lines, UTF-8, SHA-256
`07b1b78d8991498bb51572ceb5c061a204af60a8a7f2addb1272092ed806677d`.
All structured records parse:35 backend,35 runtime-performance,35 launcher-cost,
34 periodic race-clock, one final race-clock and one download-metadata record.
The final record is complete; no truncated JSON or snapshot/publication error
is observed. The user's real-file confirmation supersedes the earlier pending
manual-export acceptance below for this particular run. It is not an exhaustive
Safari/browser/file-size guarantee.

Download metadata reports35 retained diagnostic windows, no summary error and
a last-coherent-periodic summary first observed2882.5ms before the click.
`fresh=false` remains intentional; this is not an on-demand final guest read.
The log contains no recorded preview abort, browser error or missing Glide
contract. No completed race or audible-quality claim is inferred from it.

**Revert decision:** all300 source fingerprints still match the staged033833Z
manifest. The later Blob/data/HTTP comparisons created only ignored probe files
under `build/` and `local/`. No subsequent launcher, runtime, export transport or
server implementation change was made; there is nothing from that investigation
to roll back. No HTTP export endpoint or alternative transport was integrated.
The existing033833Z exception fallback, bounded history and coherent nonwaiting
snapshot fixes address independently demonstrated defects and are retained.

The successful same-build retest supports a Safari-session-specific failure.
It does not identify an exact internal WebKit defect, cache cause or registry
state. Small47-byte Blob controls remained fetchable without revocation, so
neither increasing the revocation delay nor a log-size reduction was justified.
The automated probes did not establish actual saved files; those results remain
limitations, not retroactively successful download tests. A historical WebKit
[revocation bug](https://bugs.webkit.org/show_bug.cgi?id=211234) documents a similar
error string in a different version/platform; it does not establish this cause.

The Full run now has a usable performance record:1280×720, High Car/Rear View/
Horizon/Effects, View Distance Full and backend Fog Original. Its last periodic
configuration total is112.6276399 valid real seconds versus81.265625 game
seconds, ratio0.7215424658, with5201 world updates/presentation requests and31
native deadline resets. This is a measured simulation deficit for this sample,
not just fewer presentations. It does not yet isolate the limiting native or
bridge operation; overlapping cost scopes must not be summed. No renderer,
physics, timer, quality or pacing change is applied in this download review.
No additional Medium/Full or download reproduction is requested.


## Manual observation and scope

The user tested **nfs3-glide3-game-preview-20261101T030658Z** in Safari:
View Distance Full removes the abrupt side-geometry changes in the tested scene,
but the game feels slow. Download log failed, so **no Full race timing/cost log
is available**. This is a scoped observation, not a demonstrated geometry cause,
all-track/culling validation or a measurement of how far simulation falls behind.
Do not repeat Medium/Full comparison. Side-geometry investigation is suspended
unless it reproduces again with Full. High detail and Full remain independent.

The015835Z Medium episode remains the documented transient delay/deadline reset;
it cannot diagnose this new Full workload. Transparency/cables/shadows/halos,
CRT, Credits→More, residual sign and brown-rock issues remain separate.

## Demonstrated export defects versus unknown session trigger

The old launcher was reproduced with controlled doubles, without running NFS:

- An exception from `_nfs_glide3_race_completed`/the final-summary path escapes
  the click handler before any Blob/file is created. The periodic collector's
  catch does not cover this separate path. This is a demonstrated failure.
- A pending worker publication postpones download through25ms callbacks, up to
  1500ms, then calls more summary exports and collection. Thus file activation
  can happen after the original click. This is a demonstrated control-flow
  dependency; it is **not proof** Safari rejected that particular user's file.
- One periodic source failure stops all diagnostic sources, unnecessarily losing
  subsequent usable timing/backend records. Controlled source-failure tests
  demonstrate this. It is independent of the game's graphics contracts.

The actual030658Z session has no exported exception or diagnostic trace, so its
specific trigger (summary exception, activation, serialization or other browser
failure) cannot be named conclusively. No size/VM-mutex explanation is invented.

The prior C++ race getter also allocated `std::string` storage on the browser
thread and used a bespoke relaxed-byte publication reader. Reusing the existing
release/acquire `DiagnosticSnapshot` makes coherence explicit in the C++ memory
model. This is contract hardening, not evidence that a mixed snapshot or heap
lock caused the user's failure. No VM-mutex deadlock was reproduced.

## Export implementation

`Download log` now builds its file **synchronously within the click**, entirely
from already retained JavaScript evidence. It does not call WASM, request a new
guest publication, poll a completion counter, acquire a VM/graphics mutex or
refresh/reset performance counters. Guest activity or failed WASM cannot prevent
this path from reaching the available-log fallback.

The most recent successfully collected coherent race summary is appended as
`[race-clock-final]`, explicitly **fresh=false**, source `last-coherent-periodic`.
`[log-download]` identifies missing/cached/error summary state and `cachedForMs`.
That number is time since first JS observation, **not exact guest-publication
age**; unchanged publications do not reset it. Worker and UI collection each use
approximately5s intervals, so normally the snapshot may precede the click by
up to two publication intervals; a stalled/failed collector can make it older.
The ordinary per-window records remain the basis for analysis. No stale value
is claimed to be an on-demand final read or certified real-time measurement.

Each periodic source has its own failure boundary. A thrown source is recorded
once and disabled; unaffected sources continue. Abort/exit still stop unsafe
runtime queries. Busy/empty/rejected race publications preserve the previous JS
summary and explicitly mark status; they can recover on a later valid read.
Errors and original game-fatal behavior are retained.

A separate ring keeps120 five-second diagnostic windows (roughly10 minutes),
including clocks, effective configuration, native LOD/block counters, GL work,
VM waits, proxies and source errors. Existing10000-line/512-bootstrap/
256-milestone rings are retained. Download merges/deduplicates them, with stable
timestamp order and the complete recent ring's command order for ties. Nothing
is cleared on download. The bounded history naturally retires its oldest window,
not the whole session's evidence. There are no new per-frame/per-primitive logs.

Blob parts avoid joining/concatenating a second giant log string. Optional
capture serialization errors are included without discarding raw logs. The
anchor is attached for activation and the object URL is retired after60s,
instead of1s. UI says **Download requested**, never falsely claiming the browser
saved a file. The helper preserves available logs even with a missing summary.

The browser race getter now reads a fixed16384-byte publication into an inactive
fixed buffer. A busy/changing writer returns the previous complete copy without
waiting, retrying/spinning, formatting, heap allocation or a guest lock. An
oversized diagnostic publication preserves the old copy and reports an error
rather than aborting the game. This does not suppress engine assertions or fatal
unsupported-contract diagnostics. Producer formatting remains on the guest's
existing publication boundary. The existing native request API remains for
technical probes; downloads no longer depend on it.

## Full performance: evidence needed, no speculative optimization

No Full race record exists to distinguish fewer publication calls, slower
simulation, or temporary debt/recovery. No renderer/quality/timer/frequency/
physics/debt-discard change is justified from the user's subjective slowdown.
Full's verified native view ranges select more/nearer block LODs than Medium,
so more translated game and submitted geometry is expected, but its measured
cost and limiting stage are still unknown.

Existing automatic5s clocks distinguish valid world/HUD progress against an
independent monotonic clock, updates and presentation requests; load/countdown/
pause/visibility/restart/configuration changes remain separated. Presentation
calls are not certified unique visible images. Effective1280×720, driver/build,
High options and View Distance Full must be confirmed by the next log.

One necessary aggregate timing scope is added to the pinned **native translated
`sub_41cdc0` block pipeline**. It measures the entire invocation's elapsed wall
interval during active racing, with count/total/max as `nativeBlockPipeline`.
That scope includes list/distance/LOD decisions, reservations, transformation
and transitive calls; it is **inclusive, not exclusive CPU or GPU time**. There
is no per-block clock query, GPU readback, new lock, log or phase marker. Removing
adapter observations/scope restores the original generated instructions exactly.
No new per-piece geometry investigation is added.

Interpret the scope with selected/reserved LODs, requested geometry, source/
state/batch changes, actual GL C entries/draws/transfers, upload bytes, context
leases, VM hold/wait, graphics gate, proxy and required synchronization counters.
The native and backend scopes can overlap: do not add them or subtract all
backend time from the native scope to invent an exclusive attribution. GL entry
counts are not all synchronous proxies. GPU execution time is not measured.
The next log will determine whether a specific bridge cost can be removed
without changing order, state, resources, synchronization or visual output.

## Build and isolation

**nfs3-glide3-game-preview-20261101T033833Z**

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261101T033833Z/nfs3hp.html>

Release O3/g2, assertions/pthreads/SIMD retained; Debug is separate. Generation-v14
is separate; the translated DLL/generation-v7 and derived resources are reused
unchanged. Temporary MEMFS only: no real save restore/write/migration/IndexedDB.
Main/030658Z and other protected artifacts remain intact. The preview retains
`alpha=false`, batching/delta state/context ownership, real720p targets,
proportional fullscreen, texture limits and required synchronization. No commits,
push, installation, new formats/mips/effects or reduction in fidelity.

Changed files in this increment:

- `experiments/modern-glide3/log_download.js` (new), `game_preview.html`;
  `cmake/Web.cmake`, `scripts/stage-glide3-game-preview.py` embed/fingerprint it.
- `experiments/modern-glide3/race_snapshot.h` (new), `race_clock_observer.h`,
  `race_clock_bridge.h`, `diagnostics.h`, `scripts/prepare-glide3-game-preview.py`:
  coherent bounded reader, safe publication failure and inclusive native timing.
- `tests/glide3_log_download.cjs`, `tests/glide3_log_snapshot.cpp` (new),
  `tests/glide3_temporary_launcher.cjs`, `tests/test_modern_glide3.py`.
- This report and scoped status updates in the incident review,
  `modern-active-development.md` and `manual-validation.md`.

## Technical validation and limits

100 Python/native tests pass. Controlled C++ interleaving stops a writer inside
publication and verifies1000 immediate reads retain the old complete text;
then a16000-byte publication, oversized rejection and recovery pass. No arbitrary
sleep is used to establish that interleaving. The existing shared snapshot uses
lock-free atomics. Launcher/Node tests cover active inaccessible guest state,
>6MB Unicode records, bounded120-window retention, summary/capture failures,
missing summary, no on-click guest access or polling, user-activation timing,
stable original error order and retained evidence after export. Existing
storage/fullscreen contracts remain separate from browser acceptance.

An isolated Safari26.2 probe (no game) exercises normal,8049522-byte and failed-
summary Blob exports while a controlled Worker remains explicitly blocked.
All three handlers run under trusted user activation; source serialization and
anchor activation complete in approximately1.96ms /25.78ms /0.78ms. These are
**synthetic download timings, not game or GPU performance**. Blob hashes are
recorded. Automation did not establish a saved file in the checked Downloads
locations; therefore OS file completion and actual Full-race export remain
manual acceptance, not a claimed end-to-end automated pass. The exact reason
for that automation limitation is not established.

Final checks completed:

- Generation, C++ Release compilation and WASM link succeed independently. The
  original instructions remain unchanged by the reproducible preview adapter.
- Final100-case Python/native suite passes; focused launcher/download tests pass
  after the final source changes. Real SDL guest-thread/TLS/VM retirement and
  eight isolated ABI/module/lifecycle/capability checks pass.
- Eleven isolated Safari GPU scenarios pass (including the intentional deferred
  error's required explicit stop). These retain format/alpha/depth/fog/line/LFB,
 640→720→640, texture/resource lifetime, context/handoff, state and batching
  regressions. Full-target RGBA batching/delta-state A/B expectations are retained.
- The real integrated preview starts, skips only the authorized introduction and
  reaches the automatic menu without recorded abort/snapshot errors. Three menu
  windows complete. A fresh technical observer request returns reason1 and zero
  valid race seconds; no navigation/options/race input occurs. This is not Full
  race performance or end-to-end race-download validation.
- HTTP serves matching hashes for all five preview artifacts and four functional
  artifacts, with isolation headers on port8001. Main and030658Z artifacts are
  unchanged. All300 preview source fingerprints match, including the new JS and
  compiled snapshot header. The final isolated probe links the new core build.
- `git diff --check` passes. All changes remain uncommitted; no push.

## Original manual Full run request (now fulfilled by the supplied log)

1. Open this exact preview and select1280×720, High Car/Rear View/Horizon/Effects,
   **View Distance Full**, Fog Original. No Medium comparison or setting marker.
2. Start and drive45–60s after GO without pausing or changing tabs; click
   **Download log while still racing**. No stopwatch/console/complete race needed.
3. Return the downloaded `nfs3-glide3-game-preview-20261101T033833Z-browser-log.txt`.
   The log identifies available/missing final summary automatically. If no file
   appears, report the text next to Download log; do not repeat the whole race
   merely to produce another generic observation.

This run should establish simulation/real ratio, transient debt and Full's costs.
It does not validate visual parity, audio quality or every physical trajectory.
