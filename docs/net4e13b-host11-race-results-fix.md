# NET-4E13B — HOST ACK11 admission for Race Results

## Status

The limited experimental admission is implemented and compiles. **No preview is
published:** the required NET-4E15 regressions retain two bootstrap failures in
historical binaries. These failures do not exercise HOST11, but the publication
condition is not satisfied. No multiplayer Safari acceptance has been performed.
Race Results is **not yet declared fixed**.

Reference: [NET-4E13 audit](net4e13-early-race-results-audit.md). Existing work and
all earlier previews remain in place; no commit, push, cleanup or save access.

## Exact change

The reversible generator wraps only the original CALL at `0x4c594c`, in
`sub_4c5730`. It captures the actual call arguments and action register before
`sub_4a6a10` changes ESI to the peer index. It never reads an imagined x86 return
address. The pinned Modern executable SHA256 is
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Native encodings at the action3 CALL/continuation and distinct action4/action5
branches are checked against that executable.

All conditions must hold:

- Explicit scope for `0x4c594c`, timeout20, barrier11, captured action/ESI3.
- Native HOST, exactly two machines, unchanged native membership and peer map.
- Established TCP Client-Server session, no native cancellation or termination;
  native multiplayer/world and input-mode conditions from the audited branch.
- Same application, CPU object, FS, host thread and barrier frame, bound original
  main thread; no nested admission scope or handoff reentry.
- Wait PC exactly `0x4a6ab0`, frame's original phase11, peer/ESI1, one live
  connection in the mapped native table, gate0 and ACK not already11.
- Actual VM ownership by that thread/original entry, recursive depth exactly1,
  and real contenders observed through the existing admission snapshot.

No other action, caller, role, session size or barrier gains admission. In
particular `0x4c5991` action5/11, CLIENT11, action4/32, Finish7 and Continue are
not added to this policy. Outside this scope the existing NET-4E8 chain is
called unchanged. An invalid nested scope masks admission rather than borrowing
an outer caller's authority.

The only release operation is the existing
`net1::barriers::detail::handoff`: graphical retirement through `unlockContext`,
then FIFO `lockContext`. There is no new scheduler, sleep or synchronization
primitive. CPU and seven saved frame words are copied by value before release
and asserted unchanged after readmission. Legitimate runtime termination is not
undone, and frame reads are skipped after termination. Scope destructors restore
the previous scope on every C++ return, including native early returns.
No guest memory, ACK, message, timer, native return value or callback is written
by this extension.

## Bounded evidence

The existing barrier snapshot gains a separate `net4e13b`, schema1, containing
calls, scopeExits, handoffs, nativeReturns, continuations, callbacks, ackPublished,
ackConsumed and rejected-guard counters. `[NET-4E13B]` prints at most32 events;
a 64-event ring and exact cumulative counters remain downloadable. Recording
uses the existing publication mutex with try-lock and a dropped-event counter;
there are no per-draw or per-frame traces.

ACK observations apply only while the authorized HOST11 operation is active,
and match its original connection. Witness PCs are the original type4 callback
`4a6c40`, publication `4a6c8b`, compare/clear `4a6b60/4a6b67`, epilogue `4a6c38`
and caller continuation `4c5951`. A callback/publication is not itself counted
as a barrier return. Existing Finish7 and following-wait diagnostics remain.

## Validation and retained results

All detailed evidence is under ignored `local/net4e13b-review-v1/`. Commands,
stdout/stderr, original runner results, complete adapter child traces and exit
codes are retained; the Safari logs are not added to source control.

| Check | Result and scope |
|---|---|
| Fresh experimental game build | Configure and full compilation/link pass; `build/web-net4e13b-v1`, verified generated profile `build/net4e13b-host11-profile-v2`; opt-in `NFS_NET4E13B_HOST11=ON`, persistent storage OFF. Not staged or served as a preview. |
| HOST11 Node/WASM guards | **2,194 assertions pass**, with main explicitly invoked. Exact caller/timeout/phase/action/role/N, wrong action4/action5 sites, satisfied ACK/gates, each guard rejection and architectural cancellation comparison. Predicate tests, not a native race replay. |
| Profile/binary tests | **5 tests pass**: reversible overlay, original instruction bytes/order unchanged, verified manifest, old policy fingerprints unchanged, no guest writes. |
| Existing regression suites | **39 commands pass**: 11 profile/binary suites; 13 freshly built CPU/ABI/FIFO/pause/thread/network/config/memory/texture/fog/video/API tests; 11 JS relay/launcher/download/storage tests; four earlier admission guard programs. See `checks.json`. |
| NET-4E15 adapter unit tests | **15 pass**; classification, failures, capture and out-of-coverage behavior retained. |
| Recompiled Loading components | Six existing components × N=2,3,4,8, **24/24 pass**. No claim of contiguous Loading, Runtime8/Continue replay or Race Results. Earlier 24/24 run and final recompiled run are retained separately. |
| Safari GPU probes | **7/7 pass** using the existing pinned NET-4E10 regression preview: contracts, driver, fixture, pattern, video-modes, serialized-state and draw-sampling-contract. Existing exact RGBA/depth/alpha/state assertions pass. This checks the unchanged graphics baseline, not a release inside a live HOST11 scene. |
| Native resource guard tests | **3 pass**; no resource bundle or protected preview rewritten. |
| Whole Race Results headless gate | **NOT_REPRODUCIBLE**, exit3, no VM or components executed. The continuous original world/POST confirmation route is still unavailable. |

The first new component-runner attempt failed its expected-basename assertion
before any VM execution (`net4e13b_loading.js` versus `net4e8_loading.js`). The
new wrapper reuses the original component runner with only that basename
substitution. The failure is retained in `components.json`; successful executions
are separate. The guard executable initially inherited `INVOKE_RUN=0`; that
non-execution is not counted as a pass. Its own target now invokes main, with
the explicit 2,194-assertion result retained.

### NET-4E15 publication blocker

The adapter was executed with its existing hash-pinned profiles, not silently
retargeted to newer binaries:

| Scenario/profile | N | Result |
|---|---|---|
| sessions, historical NET-4D1 | 2 | PASS |
| sessions, same historical binary | 3 | INFRASTRUCTURE_ERROR; original `Native init timeout N4D1C1`, child runner exit1, adapter exit4 |
| readiness, NET-4E10 atomic-init rebuild | 2,3,4,8 | Four PASS |
| loading, historical NET-4D5B | 2,4,8 | Three PASS, six components each |
| loading, same historical binary | 3 | INFRASTRUCTURE_ERROR in initial source bootstrap, `Native bootstrap timeout N4D5B1`, child runner exit1, adapter exit4 |
| transport, existing three-endpoint profile | 3 | PASS, its three internal modes |
| early_race_results | 2 | NOT_REPRODUCIBLE, exit3 |

The sessions campaign stopped at its failed N3 case; N4/N8 sessions were not
run. Independent readiness/loading/transport checks were recorded separately.
Neither failed case was rerun or replaced by a passing result.

In both failures the passive JS wire witness saw real Ready (op8), but the first
client never produced the native bootstrap completion line. The successful
HOST did. Failed child PIDs were 95041 and 96132 respectively; lifecycle records
show their eventual supervisor termination. These binaries predate HOST11 and
the NET-4E10 atomic WebSocket initialization. This establishes that neither
failed test executes the new policy; it does **not** prove which historical
Ready issue caused these particular timeouts. See `bootstrap-failures.json`,
`adapter-results.json`, `adapter-independent-results.json`, and their full raw
child traces. No Ready resend, retry, fabricated confirmation or transport fix
was introduced to make these tests pass.

## Files and isolation

New files:

- `experiments/net4e13b/admission.h`, `observe.h`: exact rule and passive evidence.
- `experiments/net4e13b/CMakeLists.txt`, `tests/net4e13b_guards.cpp`,
  `tests/net4e13b_loading.cpp`: predicate checks and existing component reuse.
- `scripts/prepare-net4e13b-profile.py`, `tests/test_net4e13b_profile.py`:
  reversible scope generation, native branch/provenance and preservation checks.
- `scripts/run-net4e13b-loading.cjs`: existing runner's expected binary adapter.
- This report.

Only four preexisting files change in this increment: `CMakeLists.txt` (default
OFF option/verification/definition), `cmake/Web.cmake` (experimental notice),
`experiments/net1/guest.cpp` (opt-in include/snapshot/banner), and
`scripts/stage-glide3-game-preview.py` (opt-in provenance checks). Earlier pending
changes in those files are preserved. No original EA or generated C++ is edited
manually. The baseline admission headers, renderer, relay, physics, clocks,
input, persistent storage code and unrelated files are unchanged.

Fingerprint checks: all 114 protected artifacts, eight foreign files, additional
NET-4D3/4D4B previews and the five NET-4E10 game-preview artifacts match. Of 1,014
preexisting nonignored files only the four integration files above changed.
Reversing only this increment's integration blocks reconstructs all four
preexisting file hashes exactly (`integration-reversal.json` and
`integration-diff.patch`). `git diff --check` passes. No stable URL/build or browser database was changed.

## Preview and pending Safari acceptance

**No preview URL:** publication is blocked by the two retained regression
failures, as required. The local executable is not an accepted playable build.
The next prerequisite is to characterize or deliberately update the historical
adapter baseline in a separately reviewed test-infrastructure task; successful
recompiled components do not erase these failures.

After that gate is satisfied, use a new temporary MEMFS preview in two Safari
instances, automatic Create/Join roles and the existing experimental relay8004:
start a race and immediately choose HOST Quit Race → Race Results. Download
both full logs before reloading. Require one original ACK11 callback/publication,
consumption, native epilogue and caller continuation, then both native expected
result transitions. Exercise the other participant's original permitted UI path
and separately action4/back-to-menu. Any later Finish7/results34/35 wait is a new
diagnostic boundary, not permission to add admission. No such Safari result is
claimed here, and no new manual reproduction is requested before publication.
