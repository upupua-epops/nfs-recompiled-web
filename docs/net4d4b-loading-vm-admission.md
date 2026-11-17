# NET-4D4B — Experimental VM admission for Loading15/16

## Result and acceptance boundary

**Original resource barriers15 and16 complete for N=2,3,4,8, in both tested
arrival orders.** Every remote machine's original response is published and
consumed exactly once per phase. The same header is integrated into a separate,
default-OFF NET-4 preview. No new admission covers17 or later phases.

For N>2, the unchanged source loop subsequently stops at barrier17: HOST at
`4a6ab0`, CLIENTS at `4a6b87`. This is recorded, not corrected. Neither complete
Loading nor an N-machine race is validated. The Node component omits the Loading
UI and later redistribution, as established in
[NET-4D4A](net4d4a-loading-barriers-audit.md).

**No actual three-Safari lobby/Loading test was performed in this task.** Safari
was used only for separately identified synthetic GPU regression probes. The
new game preview has compilation, package and HTTP verification; its actual
startup and native Loading progress await the user's manual test.

## Native contract and exact scope

Read first: NET-4D4A, [NET-4D3](net4d3-safari-n-vm-integration.md) and
[NET-4D2B](net4d2b-client-vm-admission-harness.md). The original Modern PE hash
remains `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The independent comparison of1,121 instructions in17 functions is repeated;
the fixture retains its50,707 original-instruction checks. No native CALL,
packet, ACK, clock or return instruction is changed.

| Role | Explicit CALL | Original EAX / EDX / ECX | Exact pending PC |
| --- | --- | --- | --- |
| HOST | `49bb07` in `49bab0` | 60 / `15+i` / i, **i=0 or1 only** | `4a6ab0` |
| CLIENT | `49bb83` in `49bab0` | 60 / `15+i` / i, **i=0 or1 only** | `4a6b87` |

Source index i and HOST waiting-peer index m=ESI are independent. N may be2..8;
HOST must wait for all actual remote peers m=1..N−1 at each authorized source.
The broader15+i loop from the audit is **not** authorized here beyond i1.

The added `net4d4b::Scope` owns an unchanged stable scope and masks invalid nested
contexts. It captures the actual application, CPU object, thread, FS, native
frame, role, arguments, source index and session identity. Admission requires:

* The exact CALL/role/timeout/phase/index pair, same context and unchanged native
  frame; `[EBP-4]` equals the captured phase and `[EBP+12]` the captured index.
  No x86 return address is read or fabricated.
* Original TCP2, established session3, Client-Server1, cancellation clear;
  bounded real machine count and unchanged native player/machine mapping.
* HOST local0, actual waiting peer in1..N−1, distinct aligned/bounded native
  connection records, correct native connection table, live field and clear
  gate. The corresponding peer ACK must still differ from the expected phase.
* CLIENT local1..N−1 and its original live HOST connection at `7a22e8`. The native
  request must still differ from the expected phase. Callback entry/publication
  may be absent or in flight; no requirement fabricates or anticipates it.
* Held VM owned by the bound original main context, recursion depth exactly1,
  actual contenders, no terminating CPU, nested scope or handoff reentry.

The actual release still uses `net1::barriers::detail::handoff`: original graphics
retirement and FIFO release/readmission. Architecture and seven native stack
DWORDs are checked across live handoffs, allowing only the legitimate runtime
termination flag difference without restoring/overwriting it.

Outside the new source scopes, admission delegates to the unchanged NET-4D3
policy. **N=2 delegates to the stable two-machine policy even inside them.**
NET-4D3's two readiness scopes, identity binding, first/second-leg guards and
callbacks are unmodified. No relay, transport, physics, simulation, graphics,
pause, persistent format or saved data is changed.

## Harness first: observed results

The separate generator reuses NET-4D4A's genuine native frontend bootstrap,
Create/Join, parsed Ready widget, whole Start preflight, native source loop and
original send/framing/receive/callback/barrier functions. It never constructs
ready flags, participants, requests or ACKs. Real catalog predicates remain.
Each VM has private MEMFS; the test relay uses an owned ephemeral port.

Two arrival orders are exercised:

1. HOST enters first; CLIENT component entry waits for the real original
   callback15, reproducing Safari's previously observed ordering.
2. All components enter together, so a CLIENT can own VM before request15.

| N | Orders passing | Original15/16 calls, returns and scope exits per VM | HOST ACK publish/consume per phase | Next observed component state |
| --- | ---: | --- | --- | --- |
| 2 | 2/2 | 1 each | Peer1:1/1 | Source component returns on both VMs |
| 3 | 2/2 | 1 each | Peers1–2:1/1 each | HOST17 / CLIENTS17 |
| 4 | 2/2 | 1 each | Peers1–3:1/1 each | HOST17 / CLIENTS17 |
| 8 | 2/2 | 1 each | Peers1–7:1/1 each | HOST17 / CLIENTS17 |

Each CLIENT has exactly one original callback, request publication, consume,
response and return per phase. No timeout, inactive-peer or cancellation exit
is accepted as success. Readiness remains2 calls/2 exits, closed=true. N2 has
zero new-policy grants. The matrix was first run with the accepted D3 core,
then repeated in full against the newly compiled preview core: **16 scenarios
pass**, plus the initial N3 development run. The final matrix is the acceptance
evidence. Higher phases remain blocked, rather than replaced by test returns.

Every eligible N>2 actor runs11 negative guard projections and five actual
policy calls: copied CPU, wrong PC/role, invalid nested scope, actual recursive
ownership and handoff reentry. They produce no grant. This is16 checks per actor,
480 across the final matrix. Projections separately exercise changed membership,
connection, arguments/order, cancellation/session, owner, satisfied ACK/request
and absence of contenders; these are not claimed as fabricated native network
scenarios. Native execution also records real no-contender rejections, recursive
rejections, and HOST already-satisfied ACK rejections without a handoff. Compile
controls reject wrong role/timeout, phase17/index2 and redistribution CALL23.

The full native `49bab0` UI dependency is **not** solved: the separate whole
Loading attempt in D4A stops at explicit UI boundary `444be0`, before15. The
component is not registered as a replacement native function. Original conditional
metadata/chunk transfer, custom cars,23+i,31, track loading and racing remain
outside this component's validated coverage.

## Integration and bounded diagnostics

New files:

| Files | Purpose |
| --- | --- |
| `experiments/net4d4b/admission.h` | Shared harness/browser15/16 policy, cumulative atomic counters and bounded passive witnesses. |
| `experiments/net4d4b/CMakeLists.txt`, `tests/net4d4b_loading.cpp` | Separate Node/WASM target and caller controls. |
| `scripts/prepare-net4d4b-fixture.py`, `scripts/run-net4d4b-loading.cjs` | Isolated original-function fixture and N-VM tests. |
| `scripts/prepare-net4d4b-profile.py`, `tests/test_net4d4b_profile.py` | Reproducible browser overlay, isolation and exact reverse-overlay tests. |
| This report | Scope, evidence, caveats and manual acceptance steps. |

Only four pre-existing files change in this increment:

* `CMakeLists.txt`: default-OFF `NFS_NET4D4B_LOADING`, requiring the existing
  isolated D3 profile; verifies its derived overlay and adds a private target flag.
* `cmake/Web.cmake`: explicit15/16/MEMFS instructions for this preview only.
* `experiments/net1/guest.cpp`: conditional new-header inclusion, combined snapshot
  and profile notice. Existing transport and stable behavior remain unchanged.
* `scripts/stage-glide3-game-preview.py`: new profile/policy provenance and scope.

Only generated translation parts25/27 are adapted in a new ignored directory.
Removing the new scopes/hook wrappers exactly restores the prior D3 source.
No generated C++ is edited by hand. The original D3 header/adapter and stable
profile are byte-identical to the start of this task.

`[net2i-barriers]` now adds `net4d4b`: enabled state, **cumulative**15/16 calls,
returns/exits, per-peer HOST ACK publication/consumption, CLIENT callback/
publication/consume/reply counters, role grants, guard rejections and at most96
recent events. Counters are atomic; history publication/snapshot uses try-lock
and counts lost event records separately. No per-draw or unbounded trace is added.
Counters are not an atomic guest-memory snapshot or a per-session reset. Existing
native-transition diagnostics identify the next actual waiting PC/phase;17 is
not mislabeled as another15/16 failure.

## Regressions and qualifications

* Full Release game build/link succeeds. Existing SDK pthread/memory-growth and
 458MiB package advisories remain; no diagnostic is suppressed.
* All12 existing D3 A/B/C readiness scenarios pass. The D2B A/B/C matrix covers
  all12 scenarios, with the qualification below. Nine NET-2/NET-3A lifecycle
  profiles pass their paired regressions.
* Thirteen freshly compiled CPU/WASM probes pass: VM/FIFO, pause input, Glide3
  threads/ownership, Winsock, roles, lobby, texture, Fog, video, config, memory
  protection/ranges and Modern APIs. Four new Python checks and six D3 profile
  checks pass, including native overlay reversibility and default-OFF isolation.
* Eleven JS suites pass: relays/roles, N relay profile, temporary/persistent
  launcher doubles, complete log download, graphics launcher, Fog and preference
  preservation. No real browser database is opened by storage tests.
* Seven **real Safari synthetic GPU** modes pass with the newly built core:
  contracts, driver, fixture, pattern, video modes, serialized state and Draw
  sampling contract. Captured sample records include RGB565,29 ARGB1555,
  42 ARGB4444,19 line,67 Fog and five native-quad records. All69 driver-sample
  and29 ARGB1555 records available in the retained D3 console log match exactly.
  That older console log lacks the other sample sets: their fresh checks pass
  their expected-value contracts, but no full-frame or missing-reference exact
  comparison is claimed. These probes are not a multiplayer game/Loading test.

**Retained regression incident:** the initial unchanged D2B N3/A binary returned
0 from a CLIENT Join, before Start or any new policy code. Thus the initial
campaign is32/33 passes, not an all-green first run. The identical binary and
unaltered assertions pass three isolated rechecks, including the expected old
barrier stall. No root cause of that transient Join failure is established;
no timeout, protocol or scheduling change is made to hide it. All requested
scenarios have passing observations, but this baseline incident remains recorded
in `local/net4d4b-review-v1/native-regressions.json` and `release-checks.json`.

## Preview, package verification and one manual test

Build: **`nfs3-net4d4b-loading-preview-20261113T223932Z`**.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4d4b-loading-preview-20261113T223932Z/nfs3hp.html>

One new game-preview directory, temporary MEMFS only, no IDBFS mount, import,
restore or save migration. Package source is the validated
`local/web-data-glide3-five-fog-v1`. Extracted bytes from the actual `.data`
package match all three original nglide resources, including
`/game/drivers/nglide/voodoo2a.dll`,69120 bytes, SHA-256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
All five served artifacts return HTTP200 with matching sizes and isolation
headers. No successful real game `bindLibraryPath` execution is inferred from
these static package checks.

Relay remains `ws://127.0.0.1:8004/net1`; the existing three-endpoint listener is
observed without restart or modification. Native HOST address is `10.0.0.1`.
The synthetic GPU probe occupies its own separate context-probe URL, not the
functional game or a replacement multiplayer preview.

1. Open the **same game URL** in three independent Safari instances, without
   `netRole`. Start each game. HOST creates the original TCP/IP Client-Server
   game; two CLIENTS join at `10.0.0.1`.
2. Check the three original lobby participants, prepare the CLIENTS and attempt
   Start once on HOST. Observe the resulting screen/wait without repeated retries.
3. Download all three logs there, labeled **NET-4D4B-HOST**, **CLIENT1**, **CLIENT2**.
   Required evidence is15/16 native returns, original per-peer ACK counts, intact
   readiness completion and first subsequent native PC/phase/VM/transport state.

Loading may remain visible at17: the harness already exposes that next
unauthorized phase. Do not interpret the same screen alone as absence of15/16
progress, and do not treat completed15/16 as complete Loading or an N-race pass.
No further race interaction is needed for this increment's acceptance.

## Reproduction and preservation

Generate with `prepare-net4d4b-fixture.py` using the same `--game/--binary/--output`
arguments as D4A. Configure `experiments/net4d4b` with `NET4D4B_FIXTURE` and
`NET4D4B_CORE`. Run `run-net4d4b-loading.cjs` with JS, fixture, original asset
root, a new ignored output directory, N, `C 1 component request-first` or
`C 1 component simultaneous`. Final local fixture is `build/net4d4b-fixture-v1`;
harness v2 links `build/web-net4d4b-v1/libnfs_core.a`.

Browser overlay derives from `build/net4d3-readiness-profile-v6` into
`build/net4d4b-loading-profile-v1`. Full build is `build/web-net4d4b-v1`; all
integration flags are explicit in its cache. Its genuine Ninja compilation
commands were exported for staging provenance; no check was bypassed when the
optional CMake compilation database was initially absent.

All114 protected artifacts, both prior D3 previews and eight unrelated files
retain their hashes. Of883 pre-existing nonignored files only the four explicitly
listed integration files change. The checkpoint, builds, prior harnesses,
reference assets and user saves remain intact. No cleanup, commit or push.
