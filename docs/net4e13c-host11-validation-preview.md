# NET-4E13C — Historical bootstrap failures and HOST11 validation gate

## Decision

**The two retained bootstrap failures are independent of HOST11. No regression
attributable to HOST11 was found in the applicable comparison. However, their
exact event-loss cause remains unproved, so no preview is published.** This
follows the explicit stop condition for failures still unexplained. Successful
repetitions do not replace the original failures or satisfy that causal gate.

HOST11, all other admissions, runners and production sources are unchanged.
No browser was opened, no match was automated, and no commit/push was made.
Race Results remains unvalidated in Safari and **NOT_REPRODUCIBLE** headlessly.

References: [NET-4E13B](net4e13b-host11-race-results-fix.md),
[Ready root-cause audit](net4e9-ready-root-cause-audit.md),
[atomic initialization](net4e10-ready-atomic-init.md). New private evidence:
`local/net4e13c-review-v1/`; original evidence remains in
`local/net4e13b-review-v1/`.

## 1. Exact retained failures

Both use Node24.19.0 and the unchanged NET-4E15 hash-pinned profiles. The outer
adapter reports INFRASTRUCTURE_ERROR/exit4; each original runner exits1 after
its existing 20-second native-bootstrap watchdog. No HOST11 call is involved.

| Field | Sessions failure | Loading failure |
|---|---|---|
| Runner | `scripts/run-net4d1-start.cjs` | `scripts/run-net4d5b-loading.cjs` |
| Executable | `build/net4d1-harness-v1/net4d1_start.js` | `build/net4d5b-harness-v2/net4d5b_loading.js` |
| WASM SHA256 | `bedb616daef738065e6d22c371bf259144cd996879e670c7e77b52583e8b042a` | `09558e6509ccb704ef2e651832aa7648fa892d41fca073feea0d4e641caa3047` |
| Fixture | `build/net4d1-start-fixture-v1` | `build/net4d5b-fixture-v2` |
| Scenario | N3 sessions; first client bootstrap | N3 source component; first client bootstrap |
| Failed child label/PID | N4D1C1 /95041 | N4D5B1 /96132 |
| Real Ready observed by parent | 360.024ms | 1031.141333ms |
| Final child close | 20205.371959ms, SIGTERM | 20536.338833ms, SIGTERM |
| Missing condition | `NET4D1-READY` completion marker | Same marker, before source/Start |
| Native diagnostic | `relay startup timeout; no Winsock success` | Same diagnostic |

Times above are receipt times on each original parent observer's monotonic
clock, not a common timebase or cross-process latency measurement. HOST
bootstrap succeeded in both captures. The failed labels identify harness
endpoints, not proven assigned native EA machine IDs.

The native preparation invokes `sub_49f150` provider registration after the
original clock setup; the Loading fixture also performs its documented original
frontend bootstrap. `NET4D1-READY` is printed only after that preparation returns.
The adapter's WSAStartup waits for the relay transport's `ready` flag (or returns
failure on dead/deadline), before the session/race actions. This is relay Ready
opcode8, **not** EA Runtime8 or the lobby's user Ready button.

The native fixture contains WSAStartup import thunk `0x533eb0`, IAT `0x5346e4`,
virtual stdcall adapter `0x400a9b`, and provider CALL `0x4f5bb0` in `sub_4f5ba0`.
It also contains the separate capability-probe CALL `0x49f83b`. The old failures
have no wrapper-entry PC/active-frame witness: the exact active x86 callsite at
the missed publication cannot be claimed from these captures. The known failing
boundary is **relay Ready observation → native bootstrap confirmation**, before
Create/Join/Start synchronization; it is not `0x4c594c` or barrier11.

## 2. Independence and actual initialization code

Read-only WASM disassembly of both failed binaries verifies the same startup
sequence of separate main-runtime calls:

`websocket_new → set_onopen → set_onmessage → set_onclose → set_onerror`.

Their compiled modules contain neither the `net4e13b` namespace nor HOST11's
banner/code; the fixture/compile sources do not include the new scope. The
hashes still match the binaries recorded in the failures. Both also lack the
atomic-init banner. This is stronger than merely comparing build dates.

The compared current component binaries are:

- Before HOST11: `build/net4e10-components-v1/net4e8_loading.wasm`,
  SHA256 `9e092c6a565a71070084c699438cfb4a7473a5810a3e3044bbd8a74537699e59`.
- With HOST11: `build/net4e13b-components-v1/net4e13b_loading.wasm`,
  SHA256 `efeaab3cd19cbb8e389863fadd96d483a6b9f717d0788d712c363ab5a758a5c5`.

Both contain the existing NET-4E10 atomic initialization; only the latter has
HOST11. Current `socketinit::initialize` creates/publishes/installs all handlers
in one synchronous main-runtime operation. This correction predates HOST11 and
has not been changed here.

The old initialization has the demonstrated event-order vulnerability from
NET-4E9. It is a plausible explanation for these two old failures, but they lack
the failed handler-install/SDK/native-entry timeline needed to assign that exact
cause retrospectively. In particular, JS seeing Ready does not prove C++ entered
its callback, accepted it or published transport.ready.

Evidence: `binary-identities.json`, `native-startup-order.json`, extracted old
startup bodies, original NET-4E15 manifests and retained raw lifecycle logs.

## 3. Bounded reproduction and observer limitation

No runner or PASS predicate was edited. The already-existing passive preload
`experiments/net4d5b/ready_trace.cjs` records real socket creation, property
installation and Ready dispatch. It does not send, replay or invoke messages.

The first two observed NET-4E15 invocations produced **INFRASTRUCTURE_ERROR**
again, but for a different, identified reason: that preload's existing SIGTERM
handler flushes its evidence and calls `process.exit(143)`. NET-4E15 rejects the
child lifecycle exit143 instead of normal supervisor SIGTERM. In both runs the
original inner runner exited0 and its result.json was pass=true, with all three
native bootstrap markers. These are retained as diagnostic infrastructure
failures, **not reclassified as adapter PASS** and not presented as reproduction
of the old Ready failure. See `old-capture-results.json` and the two complete
`old-*-N3-trial1` directories.

To inspect the native contract without changing NET-4E15's lifecycle validation,
a separately declared campaign ran each original runner directly, three trials
per profile, N3, with the same binary, fixture, arguments and existing watchdogs.
It would stop a profile at its first native failure. No sleeps, synchronization
retries or timeouts were added.

| Directed original runner | Runs | Native result | Ready observations |
|---|---:|---|---:|
| Historical sessions N3 | 3 | 3 PASS | 30, all with installed message function |
| Historical source Loading N3 | 3 | 3 PASS | 27, all with installed message function |

All 18 endpoint processes completed native bootstrap. There is **no failed
bootstrap capture in this campaign**; it does not resolve the original cause.
The observer itself adds setter/event bookkeeping and can perturb a race's
scheduling, so no failure probability or absence of a race is inferred.
All successes, failures and raw traces remain separate. See `direct-plan.json`,
`direct-results.json`, per-run stdout/stderr/results and `trace-analysis.json`.

## 4. Current before/after comparison and applicable checks

Four interleaved runs, **before → after → after → before**, use the same N3,
modeC, source15/16/17 component, client-first arrival, fixture, assets, Node and
original assertions. The small existing runner wrappers differ only in the
expected executable basename; no behavioral or PASS changes were made.

All four pass. Each VM has four instrumented calls/four scope exits, completes
15/16/17, and each link has two original requests/two replies and no queued
bytes at the readiness checkpoint. These normalized native counts/link outcomes
match exactly. All new HOST11 counters, including grants, remain zero for N3.
No performance conclusion is drawn from this comparison. It exercises bootstrap
and existing components, **not** the action3 world path or results UI.
See `AB-results.json`, `AB-semantic-comparison.json`, original result.json files
and full stdout/stderr.

Additional current checks:

- HOST11 Node/WASM guard executable: **2,194 assertions pass**.
- Exact reversible scope/native-byte/profile suite: **5 tests pass**.
- NET-4E15 adapter contract suite: **15 tests pass**.
- `early_race_results`, N2: **NOT_REPRODUCIBLE/exit3**, zero VM execution.
- Prior NET-4E13B 39 regression commands, 24 current N2/3/4/8 components and
  seven GPU probe results remain usable evidence for unchanged source/binaries.
  No GPU/browser tests were rerun under this task's prohibition.

The unchanged sessions CMake target was also rebuilt into a fresh ignored
`build/net4e13c-sessions-current-v1` with the original core and fixture. This is
compile-only preparation; no execution result is claimed for it and it does not
replace either historical failure.

## 5. Publication gate and exact remaining evidence

**Preview URL: none.** Independence from HOST11 is established, but the explicit
requirement to explain retained failures is not met. No stable or experimental
preview was staged, overwritten or launched. The local HOST11 game build and
its opt-in automatic roles, MEMFS and relay8004 configuration remain unchanged;
this is not a claim of verified preview startup or Race Results acceptance.

The missing evidence is a **failed bootstrap**, correlated by socket generation
and process, containing all of:

1. Message-handler installation relative to actual Ready dispatch.
2. SDK message entry and the real WASM callback invocation or its absence.
3. Native current-socket/decode/role-control decisions and ready/revision
   publication, or the exact rejection/dead/cancellation branch.
4. The harness's missing native-ready marker and owned termination.

If Ready precedes installation, that proves the known legacy window for that
capture. If installation precedes Ready, callback/guard/publication records must
locate the different failure; no resend or fabricated success is warranted.
Existing NET-4E6B boundary observers are the basis for a further bounded terminal
capture, with their termination semantics accounted for explicitly. Another
passing run or generic user race would not fill this gap. This task stops here
without another campaign, policy change or preview.

A later authorized preview still needs two real Safari participants to execute
Quit Race → Race Results immediately after Start and demonstrate original ACK11
consumption, native return/continuation and both expected transitions. No claim
that NET-4E13 is corrected is made here.

## Preservation

Only this report is added outside ignored validation directories. All 1,023
preexisting nonignored files, including HOST11, other admissions, runners,
renderer, protocol, clocks, FIFO and persistence, retain their starting hashes.
All 114 protected artifacts and eight unrelated files match, as do the additional
NET-4D3/4D4B preview checks. No saves or browser databases were accessed. Original
NET-4E13B executable hashes/results are preserved. `git diff --check` passes;
branch port-web and checkpoint 2aebc321 remain unchanged. No cleanup, commit or
push.
