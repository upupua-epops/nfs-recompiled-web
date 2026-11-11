# NET-2R — Bilateral admission at the original teardown7 call

## Scope and causal gate

Baseline: `101ad037e8183742f90aa9567d770be90c3a7e45`, `port-web`.
The diagnosis in [NET-2R](net2r-hot-pursuit-exit-diagnosis.md) remains intact.
This increment adds CLIENT admission only for the same original
`0x4c556e → sub_4a6a10(120,7)` call already admitted on HOST by NET-2P.
It adds no arrest-specific condition or new barrier/callsite.

Before modifying production policy, a fresh Node/WASM harness was compiled
against the unchanged HOST-only policy (its fingerprint is retained locally).
It reproduced the reversed ordering **20/20** times:

1. Separate HOST/CLIENT processes establish their original TCP connection and
   real receiver threads through the existing adapter and ephemeral relay.
2. An explicit controller event starts CLIENT's whole native `sub_4c5560`
   first. At its first original `4a6b87` pending observation, CLIENT announces
   entry; only then is HOST allowed to enter its native call and send7.
3. CLIENT retains the VM at depth1. Its queue receives exactly6 original
   framed bytes; request7 and callback count remain0. A receiver contends for
   that VM. These preconditions persist for at least512 additional native
   polls, and the **actual old production admission predicate rejects CLIENT**.
4. The controller records the expected blocked state and terminates the test
   processes. There is no fabricated ACK, timeout, successful return, cleanup
   or artificial recovery attributed to this baseline case.

Thus the old-policy result is a bounded reproduction of the causal retention,
not a test that waited120 real seconds. Its only wire payload is the original
HOST request7. No CLIENT response or completed barrier is claimed.

## Native audit and minimal implementation

The pinned Modern executable SHA-256 is
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The prior3,325-instruction audit and the fixture generator's direct PE-byte
checks establish the original caller/prologue, EAX120, EDX7, HOST wait
`4a6ab0`, CLIENT wait`4a6b87`, callback/publication, response and epilogues.
The full teardown includes native input disable and deletion/free-list cleanup
of its real input critical resource. No generated C++ or PE is edited manually.

The existing Finish rule changes its role from HOST-only to either native
role. CLIENT is no longer rejected on constructing this exact Finish scope.
The common admission predicate's guard body is **byte-identical to the
checkpoint** before its post-handoff accounting; a regression checks this.
In particular, CLIENT still requires:

* Explicit authenticated call scope for`4c556e`, kind Finish, timeout120 and ID7;
  same application, CPU object, host thread, FS and native frame. No x86
  return-address lookup is introduced.
* Native two-machine TCP session, matching role and PC`4a6b87`, live original
  connection, request7 genuinely pending, and no cancellation/termination.
* Actual VM ownership, recursive depth exactly1 and real queued contenders.
* The existing safe graphics retirement, outer release and FIFO readmission.
  Complete CPU state and280 active frame bytes are compared around handoffs.

HOST retains its existing pending-ACK, live-peer, gate and role/PC guards.
All other rules are unchanged. No new authorization is granted to34/35,
different timeout/ID/site, a satisfied request, recursion2 or absent contender.
Runtime8 and Continue retain their own original constraints.

Only the opt-in NET profile constructs these scopes and calls admission.
Glide2, the renderer, transport/relay, physics, simulation, clocks, timeouts,
native states/messages and persistence code are unchanged.

## Diagnostic outcome precision

The new profile emits schema**5**, policy
`audited-startup-runtime8-continue-bilateral-finish7-v5`.

* `ACK-consumed` now requires passage through the original matched-ACK clearing
  instruction at`4a6b60`, followed by`4a6b67` on the same CPU/frame. The marker
  is thread-local and reset at native barrier entry and after consumption.
* `4a6b67` reached without that clearing path is **`peer-wait-exit`**; it is not
  success evidence. Native timeout branches`4a6b13`/`4a6bd5`, peer-inactive
  branch`4a6af9` and cancellation/closed branches are separately identified.
* `waitOutcomes` counts actual matched ACKs and observed timeout/inactive/cancel
  branches. `native-return` remains only a return, not a success assertion.
* `hostFinish7` retains HOST meaning; `clientFinish7` provides separate CLIENT
  calls, scope exits, returns and handoffs. Per-site totals can include both.

Native instruction order, return values and stores are unchanged. Histories
remain bounded to128 events; only the first64 milestone events print directly.
There are no new per-poll, per-frame or per-draw logs. Older generated fixtures
without the new checkpoints still test their original protocol/ABI contracts;
their missing diagnostic coverage is not interpreted as a failed ACK. The new
NET-2R fixture and game profile include all outcome checkpoints.

A separate Node/WASM unit executes the original ACK compare/clear tail, native
expired-deadline branch that constructs identifier12, and inactive-peer branch.
It proves that timeout/inactive exits do not increment the ACK counter. These
use declared synthetic frame/ACK/deadline preconditions in a separate process:
they are not live clock changes, paired successful callbacks or a full native
120-second timeout/disconnect integration test. The paired acceptance below
uses no guest-clock advancement and no synthetic request/ACK stores.

## Results and regressions

Final repeated evidence is retained under ignored
`local/net2r-implementation-v1/`. Tests use isolated component state, separate
guest stacks/TLS/VMs and an ephemeral localhost relay. They never mount browser
databases, use the user's saves or replace the relay on8002.

| Check | Result / actual coverage |
| --- | --- |
| Old HOST-only policy, inverse order |20/20 causal retained states; queue6, request0, callback0, depth1, actual contender and rejected CLIENT admission. No completion claimed. |
| New production policy, inverse order |20/20 pairs: original CLIENT callback/request consumption/response, HOST ACK publication/clear, both original returns and input-critical cleanup. Both retained-six-byte stages observed before their controlled test opportunities. |
| New production policy, NET-2P order |20/20 pairs: request processed before CLIENT entry; CLIENT needs zero **paired** handoffs. Independent cancellation/guard units are counted separately. |
| Final NET-2R positive totals |40 pairs,80 native completions,80 original callbacks; one request/reply per pair,6 TX/RX/consumed bytes per endpoint, empty final queues. ACK-consumed=1 on HOST/0 on CLIENT per pair, zero timeout/inactive branches, clock unchanged. |
| TCP delivery/order |Full framed bytes arriving at each endpoint exactly equal the opposite endpoint's outgoing sequence, including native padding; no normalization, loss, duplicate or reordering in these tests. |
| Guard/ABI/ownership tests |Wrong site/kind/arguments/role/CPU/thread/FS/frame, request/ACK satisfied, invalid session/peer, recursion, no contender, termination/cancellation and graphics retirement checks pass. CLIENT inverse runs exercise the full negative guard sweep; preloaded-request runs may bypass pending entirely. |
| NET-2H and NET-2I fresh paired regressions |Each20 retained +20 twelve-invocation sequences;520 original completions/callbacks each. |
| NET-2J and NET-2K fresh paired regressions |Each20 retained +20 Runtime8 sequences;80 completions/callbacks each. |
| NET-2L and NET-2M fresh paired regressions |Each20 retained +20 Continue sequences;160 completions/callbacks each. NET-2N/O are documentary Safari references, not executable harnesses. |
| Total positive paired set |280 pairs /1,600 native completions and1,600 callbacks, including NET-2R's80. The20 expected old-policy stops are additional. |
| Python native/profile/evidence checks |48 pass, including exact unchanged safety guards, pinned/reversible generation, old failure and both new entry orders. |
| Fresh complete Modern compile/link |Pass in `build/web-net2r-v1`; SDK pthread/growing-memory and large-resource-bundle warnings remain. No stable build is rebuilt in place. |
|15 fresh Node/WASM probes |NET-1 guest/address/connect, lobby/transition, FIFO, pause input, guest threads/TLS/graphics ownership, memory/ranges, config writer, Glide2 video, Fog, textures and Modern API pass. |
| Relay, storage and launchers |Existing relay, persistent-controller, persistent/temporary/graphics launcher, Fog preference, log download and graphics-settings byte-roundtrip tests pass. Storage tests use isolated doubles, not user databases or real game-save restoration. |
| Existing Safari GPU probes |Full HD probe contracts, normal THRASH initialization/pattern, historical fixture and video modes pass: RGB565, ARGB1555(29), ARGB4444(42), lines(19), five Fog levels(52), opaque sky, quads, depth/alpha, LFB/finish and640/720/1080 transitions. |
| GPU comparison |29 historical THRASH sample RGBA values exactly match the pre-NET-2R run. This is sample equality, not full race-frame or Windows parity. |

The component retirement callback is observable rather than a live game WebGL
lease; separate thread/ownership and actual GPU probes cover their respective
contracts. Component success is not proof of Hot Pursuit results/lobby in
Safari, every race branch, or all connection-loss handling.

## Reproduction commands and final preview

The fixture is generated reproducibly with
`scripts/prepare-net2p-finish-fixture.py --production --outcomes`, using the pinned
binary and `build/modern-glide3-game-generation-1080-v1`. The final output is
`build/net2r-finish-fixture-v2`. Configure `experiments/net2h` with
`NET2P_FINISH=ON`, `NET2R_FINISH=ON`, `NET2I_PRODUCTION_ADMISSION=ON`, phase7 and
the existing core archive. The outcome-unit generator is
`scripts/generate-net2r-outcomes.py`.

`scripts/run-net2h-paired.cjs BUILD/net2h_paired.js FIXTURE NEW_LOCAL_OUTPUT 20
--inverse` runs both orders. The retained old-policy binary in
`build/net2r-old-policy-v1` was run with `--inverse --expect-client-blocked`
against the historical NET-2P fixture before production changed. It is not
rebuilt/relabelled as old after modifying the header. Final positive output is
`candidate-pairs-v3/`; initial control output is`old-policy-pairs-v2/`.

The game overlay is freshly generated in
`build/net2r-client-finish7-profile-v1`; its manifest states HOST/CLIENT and
outcome schema5. It retains18 static scopes and the same two pending PCs.

Build: **`nfs3-net2r-client-finish7-preview-20261111T033925Z`**.

HOST:
<http://127.0.0.1:8001/glide3-game-preview/nfs3-net2r-client-finish7-preview-20261111T033925Z/nfs3hp.html?netRole=host>

CLIENT:
<http://127.0.0.1:8001/glide3-game-preview/nfs3-net2r-client-finish7-preview-20261111T033925Z/nfs3hp.html?netRole=client>

Both participants must use this exact build. It is temporary MEMFS, with no
IDBFS restoration or writes. It derives from the existing NET-2P resource/game
profile, not the separate, still-pending GFX-DEFAULTS-1 overlay. The main URL,
previous previews and real storage remain untouched.

One focused manual session: reproduce the original Hot Pursuit case (HOST
finishes, CLIENT reaches its native arrest limit), then check both leave
Loading and return to the lobby. Download the **complete log from each end**
after return, or while still blocked if it recurs. Identify the files as HOST
and CLIENT, independently of automatic filename suffixes. No diagnostic markers,
console commands or automatic races are needed. Acceptance requires CLIENT
request7 callback/response, HOST ACK7 and both continuations without timeout12;
scope-exit counters alone are insufficient. Normal-race and reversed-role
manual cases remain separate regression acceptance, subject to original game
session/vehicle restrictions.

## Exact NET-2R source inventory and preservation

Modified existing files:

* `experiments/net1/barrier_admission.h`: one Finish role extension, separate
  role/outcome diagnostics; existing safety predicate/helper preserved.
* `experiments/net2h/CMakeLists.txt`: opt-in reversed-order and outcome units.
* `scripts/net2i_profile.py`: exact passive native outcome anchors.
* `scripts/prepare-net1-address-profile.py`: accurate bilateral profile metadata.
* `scripts/prepare-net2p-finish-fixture.py`: optional outcome anchors/manifest.
* `scripts/run-net2h-paired.cjs`: deterministic entry order, expected old stop,
  both-order acceptance and exact transport-byte comparison.
* `tests/net2h_paired.cpp`: controlled inverse order and existing negative guards.
* `tests/test_net2p_profile.py`: current exact rule assertion; historical
  HOST-only artifacts/results remain unchanged.

New files: `scripts/generate-net2r-outcomes.py`, `tests/net2r_outcomes.cpp`,
`tests/test_net2r_profile.py`, and this report.

Read-only fingerprints preserve the79 protected artifacts, the additional five
GFX-DEFAULTS-1 preview artifacts, eight unrelated files and all preexisting
sources outside the eight declared NET-2R edits. In particular, the pending
root CMakeLists.txt/defaults helper/generators/tests/docs and GFX preview are
unchanged. Git remains on`port-web` at`101ad037...`, with existing pending work
retained. No cleanup, commit, push or persistent-data access is performed.
