# NET-2I: experimental audited startup-barrier admission

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, branch `port-web`.
This increment implements the proposal from
[NET-2G](net2g-synchronization-map.md) and
[NET-2H](net2h-paired-native-barriers.md). It changes only the opt-in NET
profile. Real two-Safari progress beyond Synchronizing is **pending**.

## Scope and caller authentication

The common policy covers exactly 12 native CALL sites, representing 12
invocations / 11 identifiers when both per-machine loops and all conditional
startup branches are taken in a two-machine session:

| Native CALL | EAX timeout argument | Expected EDX | Native role |
| --- | --- | --- | --- |
| `49acb1` | 60 | 1 | Either |
| `49acc0` | 30 | 1 | Either |
| `49bb07` / `49bb83` | 60 | 15 + ECX, ECX in 0..1 | Host / client |
| `49bc3b` / `49bc5c` | 60 | 23 + ECX, ECX in 0..1 | Host / client |
| `49acea` | 30 | 31 | Either |
| `474cae` | 60 | 13 | Either |
| `4c5f05` / `4c5f9e` | 90 / 30 | 3 / 4 | Either |
| `4c6429` / `4c64c8` | 90 / 60 | 5 / 6 | Either |

`scripts/net2i_profile.py` inserts a host C++ `net1::BarrierCallScope` immediately
around each independently pinned translated CALL. The original instruction
comments, register/stack operations, call and termination check remain intact.
The source generation is reproducible; no generated C++ was manually edited.
The generator rejects repeated patching and stacking the old phase1/host15
policies with the common pending hook.

The scope records the application, exact CPU object, host thread, FS, expected
identifier/index, timeout and frame identity. Translated CALL reserves four
bytes and the native prologue saves another twenty, so the expected EBP is
**pre-CALL ESP minus 24**. Matching the frame prevents an unscoped nested call
on the same CPU from inheriting an outer authorization. Invalid inner scopes
mask the outer one; RAII restores it on every C++ return, including termination.
No native return-PC slot is read, fabricated or written.

`experiments/net1/barrier_admission.h` admits only at host `0x4a6ab0` or client
`0x4a6b87`, and only with all of the following:

* Matching scope/application/CPU/host thread/FS/frame and authorized role/PC.
* Original saved expected argument matches; saved ECX matches for indexed calls.
* Two-machine TCP session: kind2, EA state3, machine count2, native cancel0;
  translated termination is also false.
* Host peer index1, gate0, unsatisfied per-peer ACK and a mapped active peer;
  or an unsatisfied client request and mapped active connection.
* Actual current VM ownership, recursion depth **exactly1**, and real FIFO
  contenders reported by the existing nonblocking metadata snapshot.

The depth/contention checks and the actual release/readmission reuse
`handoffQueuedVm` in `guest.cpp`. `unlockContext` calls the existing execution
release hook while ownership is held, retires the graphics lease, then releases
the VM; `lockContext` readmits through the unchanged recursive FIFO mutex.
A busy metadata publication simply causes no intervention on that visit.
There is no sleep, new timer, synthetic message, ACK/state write, clock change,
new transport behavior or global same-PC scheduler rule.

Native callbacks may legitimately change shared request/ACK/cancel state during
a handoff. The helper does not undo those changes. CPU and stack are not used
as scratch storage. A return/scope exit alone is **not** a successful barrier:
match/publication/consumption must be distinguished from native cancellation,
connection loss or timeout.

Existing join admission remains enabled. The old phase1/host15 helpers and
NET-2C/NET-2E artifacts remain available, but their hooks are absent from this
new profile. Single-player and non-NET profiles create no call scopes and do
not invoke the policy.

## Node/WASM acceptance

Final production-policy evidence: ignored
`local/net2i-paired-final-v4/results.json` and its per-role logs. The existing
NET-2H policy is rerun separately in
`local/net2i-net2h-regression-v2/results.json`.

Each variant passes **20/20 retention16 pairs** and **20/20 complete sequence
pairs**. Each variant completes **520 native barriers and 520 original EA
callbacks** in 80 independent endpoint processes. The order is:
`1,1,15,16,23,24,31,13,3,4,5,6`.

The production variant calls the actual `net1::barrierAdmission`, through
scopes emitted by the same generator helper as the game profile. It does not
substitute the old test predicate. The runner first holds admission disabled
until the client has six original bytes queued, zero consumption, depth1 and a
queued receiver for at least 512 witnessed pending iterations. It then admits
the client only, demonstrates the corresponding original six-byte reply stuck
at the host, and finally admits the host. Original callback publication,
request/ACK consumption and native returns are checked at both ends. Full
sequences verify 72 transmitted/received/consumed bytes per role, no pending
bytes, native callee-saved registers, ESP, balanced critical sections and cleanup.

Every successful policy handoff compares the **whole CPU object and 280 frame
bytes** exactly before/after, requires graphics-release-hook ordering and
restored VM ownership. Native callback counts in the new diagnostic agree with
the independent original-dispatch observer.

Negative controls cover wrong PC/site/timeout/identifier/index/role, a copied
CPU object, different frame or FS, foreign host thread with an otherwise valid
scope, depth2, no contenders, machine count3, wrong transport/session, satisfied
ACK/request, cancellation/termination, invalid peer pointer, gate, inactive
connection and invalid host peer index. Nested invalid scopes restore the
outer scope; the scope is absent after the original fragment returns. The
receiver thread cannot inherit the sender's scope. A separate real contender
publishes cancellation during admission; cancellation survives unchanged,
with CPU/frame equality. A whole native early-cancellation call returns without
traffic or an invented ACK.

Other checks pass:

* 14 NET-1 profile checks, four NET-2I reversible-scope/guard checks and five
  pinned whole-function/image checks for each harness fixture.
* Recompiled Node/WASM NET-1 guest/address/connect, NET-2A lobby, historical
  bounded NET-2B/C/E/F fixture, Glide3 ownership/threads, FIFO, pause input,
  range validation, video, configuration and Fog tests.
* Real loopback WebSocket relay regression; temporary and persistent launchers,
  persistence controller and reliable log-download tests with isolated doubles.
* Compilation and link of the experimental full game profile.

### Harness versus the real game — acceptance boundary

These are complete native barrier/framing/send/receive/callback functions and
original CALL fragments in two separate WASM processes, actual guest receiver
threads/TLS, real critical sections and the unchanged virtual TCP relay.
However, the fixture supplies an explicitly established EA session. It does
**not** run Start/readiness, complete resource-loading callers, car chunks,
configuration sideband transfer or input-ring/world initialization. Conditional
branches are component coverage, not evidence that a game mode took them.

The test allocator uses MemMap at explicitly named heap boundaries; it is not
the full CRT heap. No native timer thread runs: its native clock stays at zero,
and completion comes from original messages, not deadline advancement. The
release hook is an ordering witness, not a real GPU context. No new GPU image
comparison, browser session, race, audio or Windows parity validation is claimed.
The existing renderer, shaders, FIFO, timing and save infrastructure are
unchanged; GPU/race integration still requires the manual preview test below.

If the game stops in a loader, sideband operation, a different EA session state,
an unaudited wait or a later runtime barrier, record that difference and stop.
Do not broaden this policy merely because a PC or identifier happens to match.

## Bounded evidence and log download

The common-policy snapshot publishes call/scope-exit/handoff counters, per-site
handoffs and exact original type4-callback counts by audited identifier. A
128-event ring records call, pending, handoff, original callback, publication,
consumption and return milestones. At most the first64 events print directly;
only the first two handoffs per scope are retained as individual events, while
totals remain exact. These are event records, not logs for each pending poll.
Repeated identifier1 is disambiguated by callsite and sequence/order.

The existing transition diagnostics still expose native expected value, PC,
clock, role, cancellation, ACK/gate words, VM ownership/depth/contenders and
transport bytes. New milestone hooks are passive and confined to the
experimental generated profile. A scope exit must not be read as protocol
success; the original publication/consumption evidence remains necessary.

`nfs_net2i_barrier_snapshot` uses only host diagnostic state, a nonblocking
publication lock and thread-local output storage, with no guest/VM acquisition.
The launcher collects it every five seconds, caching the last non-busy snapshot.
Download appends that cached evidence and its age; it never calls guest/WASM
from the download click. Counters are live atomic observations, not a stop-the-
world transaction across all guest state. Existing bounded history and error
fallbacks remain intact.

## Artifacts and manual acceptance

Build: `nfs3-net2i-common-barrier-preview-20261110T043042Z`.
New build directory: `build/web-net2i-v1`.
New profile: `build/net2i-common-barrier-profile-v3`.
Harness fixture/build: `build/net2i-paired-fixture-v3`,
`build/net2i-paired-wasm-v1` with `NET2I_PRODUCTION_ADMISSION=ON`.
All use existing tools/dependencies. The served preview has its own manifest,
five artifacts and source/dependency fingerprints. Temporary MEMFS only;
no IndexedDB mounts/restores/writes, no imported user saves.

Host:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2i-common-barrier-preview-20261110T043042Z/nfs3hp.html?netRole=host`

Client:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2i-common-barrier-preview-20261110T043042Z/nfs3hp.html?netRole=client`

Close previous NET sessions so relay roles are free. With both Safari instances,
use the existing TCP/IP host/client flow (`10.0.0.1`), reach the original lobby,
prepare both players and attempt Start **once**. Observe whether each endpoint
leaves Synchronizing and reaches a race/start screen. No complete race, driving,
markers or console work is required. At entry, or the first unchanged wait
(after roughly ten seconds), Download log from **both** endpoints before reload.
Report the last screen on each, and retain files as:

* `nfs3-net2i-common-barrier-preview-20261110T043042Z-host-browser-log.txt`
* `nfs3-net2i-common-barrier-preview-20261110T043042Z-client-browser-log.txt`

The browser initially suggests the same build-based filename for both; rename
copies to identify roles. Needed evidence is original request/reply/ACK16 and
subsequent audited barriers, actual native return/consumption, the first loader
or wait after them, and first world/race progress if reached. Do not infer race
functionality from the Node barrier count or from a non-frozen screen alone.

The 59 previously protected artifacts and eight unrelated files retain their
hashes. The pinned NET-1 checkpoint/index are unchanged. No cleanup, commit or
push is performed. GPU, single-player, clocks, physics and save sources retain
their reference fingerprints.

## Files in this increment

* `experiments/net1/barrier_admission.h`: new scoped policy and passive evidence.
* `experiments/net1/guest.h`, `guest.cpp`: policy include, existing handoff helper
  reuse and the nonblocking host-only snapshot export.
* `scripts/net2i_profile.py`, `prepare-net1-address-profile.py`: exact callsite
  scopes, two pending hooks, passive milestones and mutually exclusive profile.
* `scripts/prepare-net2h-paired-fixture.py`, `experiments/net2h/CMakeLists.txt`,
  `tests/net2h_paired.cpp`: optional actual-production-policy harness, retaining
  the original default experiment and all native protocol functions.
* `tests/test_net2i_profile.py`: pinned, reversible profile checks.
* `cmake/Web.cmake`, `experiments/modern-glide3/game_preview.html`,
  `tests/glide3_temporary_launcher.cjs`: NET-2I notice, periodic cached evidence
  and no-WASM-on-download regression.
* This report and links/status in the NET-1 and NET-2H reports.

Earlier pending NET-2A..H work is retained. No renderer, runtime mutex,
protocol, physics, save or general scheduling implementation is changed here.
