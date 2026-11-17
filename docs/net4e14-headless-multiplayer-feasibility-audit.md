# NET-4E14 — Browserless native multiplayer automation feasibility

## Decision

**LIMITED GO.** Reuse the existing process-per-VM Node/WASM harness for native
sessions, transport, readiness and bounded synchronization components. Do not
build another VM, protocol simulator or synthetic race loop.

**The current harness cannot reproduce a complete race, repeated native
Pause/Continue, or the reported NET-4E11/12/13 failures end to end.** Its known
blocking prerequisite is original graphics/frontend/world initialization, not
another missing ACK. Extending its command list to call Quit or a barrier with
prepared racing globals would not close that gap.

A small terminal supervisor is worthwhile now for the coverage already proved,
with explicit `NOT_REPRODUCIBLE` gates for world-dependent scenarios. A promise
of immediate terminal-only reproduction of those three failures is **NO-GO**
until the original initialization and input consumer actually run. The size of
that extension is not yet established; the code does not justify calling it a
small change.

Audit base: `port-web`, HEAD `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`, with all
preexisting pending NET-4 work retained. This task changes this document only.

## Evidence and limits of this audit

Inspected the NET-4A/B/D component sources, fixture generators, CMake targets,
Node controllers, NET-4E2A bootstrap, NET-4E10 Ready setup, original translated
code, VM/critical-section implementation and NET-4E11 report. Rechecked stored
results rather than rerunning a large matrix:

| Retained evidence | Checked result | What it establishes |
| --- | --- | --- |
| `local/net4d1-review-v1/n{2,3,4,8}-final/result.json` and its runner | Four passing session tests; Start reached but barriers not reached | Native Create/Join/Leave/Rejoin; explicit preflight rejection before frontend preparation |
| NET-4D1B/4D2B reports and executable sources | Original catalog/menu bootstrap; complete two-call `49abd0` with the audited candidates | Real Ready/player publication and readiness, not a race |
| `local/net4d5b-review-v1/matrix.json`, `confirmed-client-first-matrix.json` | 48 + 24 entries, all exit 0, N=2/3/4/8 | Six independent Loading components in different arrival orders |
| `local/net4e2a-review-v1/final-matrix.json` and per-N results | Four setup passes; all exit 2, `nativeRuntime8Reached=false` | Missing world/input preparation is explicitly detected, not bypassed |
| `local/net4e10-review-v1/network/results.json` | 33 entries, all exit 0 | Retained network/readiness/component regression gate with atomic setup |
| [NET-4E11](net4e11-post-continue-freeze-audit.md) | Five completed native cycles, 27/27 scopes per machine in real Safari | A later world/TCP-consumer failure, not an incomplete last Continue barrier |

These are historical executions whose evidence was inspected here, **not new
runtime tests**. No game/harness, browser, build or GPU probe was executed in
this audit. The Ready matrix is not a race-coverage matrix.

Read-only PE verification additionally matched and decoded 5,898 instruction
records across 36 translated function bodies, including menu/quit, coordination,
teardown, receiver and input paths, against
the pinned Modern executable. PE SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Temporary analysis stays outside the repository under `/tmp/net4e14-native/`.

No NET-4E12 or NET-4E13 report or identified scenario log was found in the
inspected project evidence; none was attached to this task. In particular,
NET-4E11's proposed future diagnostic named NET-4E12 is not evidence about the
new client-leaves scenario. The two recent symptoms and the earlier N=2
continuation are accepted as **user observations**, without invented PCs,
message contents, lock owners or equivalence to earlier exit bugs.

## 1. Existing reusable components

| Component / source anchors | Actual contract and coverage |
| --- | --- |
| [NET-4A transport runner](../scripts/run-net4a-transport.cjs), `tests/net4a_transport.cpp`, `experiments/net1/{guest.cpp,stream.h}` | Independent WASM adapters, real WebSockets, per-stream send/recv/peek/select, credit, close and rejoin. Its opaque test payloads are **not native EA messages**. Killing a child tests transport loss, not the native Quit action. |
| [NET-4D1 runner](../scripts/run-net4d1-start.cjs), [control thread](../tests/net4d1_start.cpp):50–118 | One OS process/module/linear memory per VM; native receiver threads and FIFO execution lock. Original Create `49e5f0`, Join `49e9d0/49ea70/49e800`, poll and Leave `4a65e0`. Tests remaining-session continuity while one CLIENT leaves/rejoins. |
| [Native frontend preparation](../experiments/net4d1b/frontend.h):5–21; `scripts/prepare-net4d1b-fixture.py` | Original CRT prefix, INI/path/language initialization, authentic car catalog and text/menu parsing. Finds the real `racenow` widget; control op9 calls original `461270` with Enter on that widget. Ready/player records are produced by original code. |
| `scripts/run-net4d2b-race.cjs`, `scripts/run-net4d3-race.cjs` and corresponding targets | Complete original `49abd0`: `(60,1)` at `49acb1`, then `(30,1)` at `49acc0`, with actual requests/replies/callbacks. A/B/C select explicit admission candidates. The executable name `race` does not mean a world is simulated. |
| [Loading runner](../scripts/run-net4d5b-loading.cjs):270–337; `scripts/prepare-net4d4a-fixture.py`, `prepare-net4d5a-fixture.py` | Source `15+i`, redistribution `23+i`, done31, scene13, configuration3/4 and input5/6 components. Whole original configuration copy checks 11 chunks/2192 bytes; input setup checks initial rings/credit. Some components are byte-verified caller fragments; omitted UI/outer branches remain explicit. They are not contiguous Loading. |
| [NET-4E2A generator](../scripts/prepare-net4e2a-fixture.py), runner `run-net4e2a-bootstrap.cjs`, observer | Original TCP-menu callback, Start and input5/6; exact native worker-creation prefix and whole-continuation attempts. Positive Runtime8 acceptance stays closed. |
| `scripts/run-net2h-paired.cjs`, [paired component](../tests/net2h_paired.cpp):492–574; NET-3A fixture | Original barrier/framing/callback implementations in two VMs, but declared established-session state, empty reset lists and some input/coordination fixture values are written by the test. Useful isolated ABI/admission regressions; **not legitimate race bootstrap or Quit UI reproduction** under this task's stricter criterion. |
| `experiments/net1/websocket_init.h`, `scripts/run-net4e10-matrix.py` | Atomic main-runtime socket creation/handle/callback installation; real Ready-to-WASM evidence. Reuse this implementation, not an older archive silently missing the correction. |
| [Earlier full-entry headless probe](headless-bootstrap-experiment.md), `experiments/headless/` | Runs actual entry `4f7fa0` but deliberately stops at display-dependent `GetDesktopWindow`, exit 78; zero scene/world/integration coverage. Complementary dependency probe, not a second working race engine. |

### Identity, bytes and isolation

The command thread is the test entry `600000`, not the integrated application's
`4f7fa0`. Each VM owns its application, TLS, heap, native threads, session and
transport. The controller's role/name/address arguments are frontend inputs;
native Create/Join publishes `hostRole`, local machine `7a2278`, count `7a2276`
and player-to-machine mapping `7a227a`. Relay IDs, process order, player slots and
machine IDs must remain distinct; joining again can reuse/reassign native slots.

Original send/framing `4a60e0 → provider → 4f7030` traverses the existing
adapter/relay. Native receiver `4df730/4f6640 → 4a6440` dispatches the original
callback, including type4 `4a6c40`, before native consume/reply/ACK clearing.
Controllers observe and correlate bytes/hashes and peer slots; they do not
write requests or ACKs. Each component must prove publication **and** consumption
once per phase invocation and source peer, not just count a six-byte record.

`experiments/net4d1/relay.cjs` expands only capacity/address guards of the byte
relay in memory for tests N=4/8, on an ephemeral loopback port. Production
capacity remains 2/3; these runs do not validate eight Safari endpoints or alter
live port 8004. Session VMs copy immutable resources to private MEMFS using
`experiments/net4d1b/resources.cjs`: car assets, menus, text and INI; no IDBFS,
user config/save import or writable host mount. That stager **does not provide
the complete track/resource package** needed for a world.

Bootstrap is selective, not the complete frontend: explicit invocation of native
startup siblings, a retained CRT prefix and parsed-widget Enter bypass desktop
navigation. The allocator/free boundary is a named MemMap adapter; unsupported
dependencies abort. No ready/membership blob is fabricated in NET-4D1B. These
facts make readiness useful but limit UI/config/graphics equivalence.

## 2. Exact boundary before racing

The most advanced **continuous** attempt is documented in
[NET-4E2A](net4e2a-native-runtime8-bootstrap.md):

```text
real Create/Join/menu Ready → whole 49abd0 returns
→ whole 49acd0 → 49bab0 → Loading UI 444be0
```

The first fixture explicitly stops at `444be0`. A second includes its real UI
implementation and reaches:

```text
444be0 → 444a80 → 443a90 → 452020 → 4da4a0 → 431900
→ original indirect CALL 431a20, slot [9ef96c] = 0
→ unbound _THRASH_setstate@8
```

This is not a failed network barrier. Adding selected functions or a nonzero
dummy pointer would not initialize a driver. The authentic export descriptor
at `4f8450` points to `_THRASH_setstate@8` and slot `9ef96c`.

The real integrated path in
[game_preview.cpp](../experiments/modern-glide3/game_preview.cpp):80–160 binds
`drivers/nglide/voodoo2a.dll` to `modern_glide3_thrash.dll`, attaches the DLL,
initializes SDL video/audio/input, verifies a WebGL provider, hooks TLS/graphics
retirement and enters the full game. The network fixture does none of that;
it initializes SDL events only. Link options mentioning WebGL do not create a
graphics context. No terminal Node graphics provider capable of running this
integrated path is demonstrated in the inspected harnesses. A future offscreen
provider would need real contracts and separate acceptance; a no-op renderer
would change both dependencies and contention relevant to NET-4E11.

The remaining native chain is substantial and must not be replaced by counter
increments:

* `49acd0/49bab0`: actual car resource synchronization, configuration and UI.
* `4a36f3 → 474ca0`: real racing-slot/type setup. `6fd514` racing players is not
  the number of network endpoints.
* `4a36f8 → 4a33f0 → 4c62a0`: resources/world initialization; periodic callback
  registration `42dcb0 → 48ee30(42dc60)` occurs in original order.
* Worker `41d7e4`, woken by the original periodic path, samples controls through
  `48f550 → 48fa10 → 4c60c0`. EA input6 reaches `4c61e0` and native input rings.
* `4a37e3 → 4c4e40`: real consumer `4c67a0` and world update `4c48d0`, rendering,
  pause/action polling and subsequent cleanup.

NET-4E2A's four stored N cases have zero racing slots/world updates/input samples,
producer4, consumer0 and previous pause cursor32. Original cooldown requires
consumer **greater than 64** initially, plus target coordination and arrival;
it is not a threshold to set manually. Its real worker exists but its world
periodic callback is absent. Calling `4c67a0` with zero slots would increment a
cursor without consuming any player's input. That is explicitly not a solution.

The full-entry headless probe's historical ~4.5 GB RSS per process is also a
capacity warning, not the cost of the smaller NET-4D fixtures. Eight full game
instances cannot be promised from their 256 MiB initial WASM memory alone.

## 3. Passive instrumentation for NET-4E11

The report's potential inverse lock order is concrete native code, **not a
demonstrated live deadlock**:

```text
HOST coordination 4c55a0:
  Enter CS referenced by [7d36d8] at 4c564a
  → broadcast 4c566d → TCP framed send may need CS [564480] at 4f709a

TCP receiver 4f6640:
  Enter CS referenced by [564480] at 4f6665
  → EA callback at 4f6746 → dispatch6 → 4c61e0
  → Enter CS referenced by [7d36d8] at 4c624b
```

`src/lib/winapi/kernel32.cpp:211–219` releases VM before ordinary CS acquisition
and readmits it afterward. Timers can therefore progress while ordinary locks
are stuck. FIFO is separate. `src/lib/mutex.cpp:42–50` provides a nonblocking
VM snapshot, but an ordinary SDL mutex stays held through its critical section:
`tryAdmissionSnapshot` can return busy, and `waitingCount` would block. Existing
atomic host-owner storage alone does not publish a coherent owner/depth/age
tuple; its private/non-atomic companion fields must not be read unsafely.

Minimal future diagnostic, disabled by default:

| Observation | Safe collection proposal | Limit / risk |
| --- | --- | --- |
| Attempt, acquired owner/depth and leave for the two CS objects | Fixed per-thread in-flight slots and bounded event ring at existing Enter/Leave boundaries; record VM instance, native/host thread, storage address and object generation, explicit translated callsite, local sequence/time | Resolve object while guest VM is held; do not retain an unowned guest pointer through unlock. Current lock owner is unknown until a reliable acquisition witness exists. |
| Wait start/end | Before VM release, before SDL lock, after lock acquisition, before/after VM readmission and Leave; distinguish waiting for CS from waiting for VM | No mutex inspection that waits on the suspected lock. Publish atomic mirrors or versioned samples; inconsistent sample is unknown, not an invented owner. Handle recursion, delete/reuse and thread exit. |
| Last native location | Typed existing/generated checkpoints for `4c55a0`, `4c566d`, `4a60e0`, selected send, receiver/callback | A last checkpoint is not a live PC. Include sample age and unmatched entry/return; do not infer x86 return addresses. |
| Cross-layer reception | Existing WebSocket DATA observer → `Transport::receive` → per-stream queue/readChecks → recv/peek/consumed → callback entry/publication/return | `rxBytes` is adapter arrival, not guest consumption. Peek does not consume. Compare direction/stream generation and totals; do not identify a packet by length alone. |
| World/render/input progress | Existing timer/world/callback boundaries already owning VM publish low-frequency coherent clocks, producer/consumer/availability, coordination and active membership; existing presentation/draw counters and aggregate keyboard-delivery stages | No new timer or VM acquisition for the observer. Presentation requests are not certified unique visible frames; music is not world progress. |

Do not `fprintf`, serialize JSON, allocate or acquire another contended mutex
inside these hot/locked paths. Export cached copies, with bounded try-once
sampling, drops/overwrite counts and in-flight slots independent of ring turnover.
Use only local monotonic intervals; correlate machines through native phase/peer
and bytes, not uncalibrated timestamps. Measure disabled/enabled overhead later.
Even atomics/timestamps can perturb interleaving: observability is passive in
semantics, not a guarantee of identical scheduling or reproduction probability.

This would distinguish a live two-owner cycle from another wait or exhausted
input credit. It can be unit/component-tested from terminal, but collecting the
specific real-race failure still needs a world-capable executor or a real Safari
session. Terminal transport counters alone cannot establish its lock graph.

## 4. NET-4E13: Quit Race → Race Results is a distinct native route

**Do not equate Race Results with the already tested early-quit action4.** The
real resource `fedata/menus/quitto.mnu` has distinct `PSE_QUITTOPOST` and
`PSE_QUITTOMAIN` buttons. Rechecked native anchors:

| Native anchor | Established meaning |
| --- | --- |
| `4b6930`, `.28.cpp:43665` in `build/glide3-graphics-defaults-profile-v1` | Looks up those real widgets; `4b69ba` binds POST to `4b6890`, `4b69df` binds MAIN to `4b68d0`; enabled/hidden branches remain native. |
| `4b6890` / `4b68d0` | Select text from original mode, then pass dialog result12 /11 to `4b6810`. That helper creates the real confirmation dialog; callback `4b67b0` returns the stored result on its original accepted branch. These functions must have their real live UI context. |
| `44bac0`, `44bcf6..44bd39` | Dialog/UI result12 maps to native action3; result11 maps to action4. Raw numeric values are not packet IDs. |
| `4c4be0`, `.30.cpp:26610` in `build/net4e8-host1-profile-v2` | Calls UI `44bac0` at `4c4c07`, coordinator `4c5720` at `4c4c0c`; action3 branch at `4c4cee` and action4 at `4c4c9f` change different original exit/replay flags. |
| `4c5720`, `.30.cpp:29652`; original jump table `4c5704` | HOST action3 selects `4c5924 → 4c594c: sub_4a6a10(20,11)`. HOST action4 selects `4c58e4 → 4c590c: (20,32)`. CLIENT published request11/32 follows its native response branch. |
| `4c64e0 → 4c650c → 4c5560`, CALL `4c556e(120,7)` | Common later input teardown/Finish7, not the UI selection itself. Results preparation/display and any later Summary33 must be observed separately. |

The stable admission table `experiments/net1/barrier_admission.h` includes scoped
32 and7 but not `4c594c`/11; its general predicate also requires N=2. This is a
**static coverage gap**, not proof that the new N=2 symptom is barrier11 or that
adding an admission would fix it. No new E13 log establishes its final wait.

The NET-3A component uses whole `4c5720(action4)` plus `4c5560`, but its setup
declares session/racing globals and empty reset lists. It does not execute POST,
its confirmation, an initialized world, action3 or results rendering. Passing
that test cannot validate E13.

A legitimate future trigger would use externally supplied normal key/button
input through the existing SDL/Win32/native action/menu path, or a specifically
audited original widget callback on the real parsed, enabled **live** menu and
modal dialog. The existing racenow callback technique is precedent for a
frontend component, not permission to call `4c5720(3)` outside a world. Presently
there is no runner that prepares the full pause/results UI and drives this path.

Reproduction acceptance needs native world progress before input; observed
POST and accepted confirmation; actual action3/coordinator and barrier/callback
sequence by role; teardown/results progress or a preserved concrete wait with
bytes, VM/CS owners and timers. A timeout at unbound THRASH is
`NOT_REPRODUCIBLE`, not this freeze. Component-level barrier11 investigation
could be separately scoped, but must never be labelled an E13 reproduction.

## 5. NET-4E12: CLIENT leaves while the others continue

Lobby leave, local race Quit, HOST ending everyone's race, and externally killing
a WebSocket endpoint are four different scenarios.

Verified original Client-Server paths in `4c5720`:

* A local CLIENT action3/4/5 sends original **tag8/subtype3**, twelve-byte native
  payload at `4c5a90..4c5aa7`, then the topology/exit branches at `4c5aac..c9`
  set the original local exit/cancellation words. This is not its own broadcast
  of type4 barrier32 or a fabricated socket close.
* HOST callback table `55ecbc[8]` resolves to `4c5b00`. Its subtype3 branch
  maps the actual source connection through `4a6650` and publishes11 in that
  machine's cell at `4c5bd1`; on CLIENT it publishes request11 instead.
* HOST poll `4c57db..4c5833` checks the indexed11, and Client-Server topology
  calls `49ecf0(machine)` at `4c57fd`, then clears that cell under the original
  critical section. Do not treat this unsolicited departure notice as a
  duplicated barrier11 ACK or force the HOST's own action3.
* `49ecf0`, `.26.cpp:824`, uses machine→connection table `7a21f0`, updates gate
  `7a22ca+2*m` to2 when appropriate and broadcasts original tag14 at `49ed92`.
  `49edb0` copies the sixteen original gate bytes on recipients. This is not
  proof that a physical socket has already closed or the machine count compacted.
* Separate connection-loss callback `4a6470` marks the session dirty; HOST in
  state3 maps the source and invokes `49ecf0`, whereas other branches set native
  cancellation/exit. Full session Leave `4a65e0` calls provider teardown
  `4f5280` and native session cleanup. Neither is interchangeable with POST.

Native count/mapping, peer gate, connection-live field, racing-player slot and
input-ring participation are different contracts. The actual remaining world
still needs `4c60c0/4c61e0`, ring storage `4c6530/4c66a0`, availability
`4c6ae0`, consumer `4c67a0` and real entities to progress after removal.
Current N>2 experimental admissions cover audited Loading, Runtime8 and
Continue. They do not prove race-exit/removal recovery or authorize changed
membership; their strict identity/connection guards deliberately reject some
changed rosters. That risk must be observed, not fixed by weakening guards.

Without a world, existing tests can verify exact byte routing, independent
socket close/error/credit and lobby leave/rejoin. A separately justified native
removal component could test original notice/gate publication, but it would not
prove that two remaining racers continue. E12 acceptance needs native CLIENT
Quit delivery, source-machine identity, HOST callback/gate progression and
fresh world/input/timer/presentation deltas on **both remaining machines**.
The departing CLIENT's later Finish7/results wait is a separate outcome.

The reported successful N=2 continuation is useful Safari evidence, but is not
automatic N=3 equivalence. No new raw E12 trace here proves whether its first
failure is pre-barrier coordination, removal processing, input credit, teardown
admission or ordinary-CS contention. No departure or race state was synthesized
to fill that gap.

## 6. Scenario feasibility matrix

Complexity below is relative engineering risk from the dependencies above,
not a time estimate. “Now” means reuse terminal components, not broaden native
admissions or claim UI coverage.

| Scenario | Demonstrated today / missing | Dependencies and complexity | Automate now? / final Safari acceptance |
| --- | --- | --- | --- |
| Create/Join/Leave/Rejoin N=2/3/4/8 | Native machine sessions and remaining lobby continuity via NET-4D1. Full UI/player-ready lifecycle not covered by that test | Existing process/controller/native APIs; test relay overlay for4/8. **Low** for reuse | **Yes**, existing tests. Safari still validates actual menu identity/options/rejoin; N4/8 browser capacity is separate. |
| Start / Loading N=2/3/4/8 | Whole Ready/Start plus six independent Loading components pass; no contiguous world Loading | Real frontend available; full assets/driver/UI/scene missing. **Low** component reuse, **high/unknown** whole-path extension | **Yes** for current components only. Safari verifies continuous Loading and actual entry to race; N3 already observed by user. |
| Repeated Pause/Continue N=2 and3 | Real Safari N2 baseline and five N3 cycles; isolated paired protocol tests exist, but N-VM E2A cannot naturally reach Runtime8 | World, worker, periodic inputs, valid rings, cooldown, pause UI and real rendering. **High/unknown** end to end | **No** end-to-end claim now; retain components. Safari still required for menu/input/movement and repeated cycles. |
| NET-4E11 post-Continue freeze | Real Safari world/render stop with HOST consumption stall; exact lock graph unproved | Above plus passive ordinary-CS/send/callback wait witnesses. **Medium** observer scope, **high/unknown** world execution | Diagnose components/observer, not a current headless reproduction. Safari or a future real world executor must capture it. |
| NET-4E13 early Race Results | User N2 symptom; static POST→action3→11 differs from tested action4→32; no matching trace here | Live world, enabled POST/confirmation, exact action/role, Finish7 and results. **High/unknown** | **Not yet**; a barrier-only control has narrower scope. Safari results/display and actual wait remain pending. |
| CLIENT leaves race N=2 | Earlier user-validated HOST continuation; terminal lobby leave is not a racing test | Native subtype3/removal, input/world continuity and teardown. **High/unknown** for integrated runner | Keep as baseline Safari acceptance; no current whole terminal scenario. |
| CLIENT leaves race N=3 | User reports HOST and remaining CLIENT stuck; mechanism not captured here | Correct source identity/gates, both remaining input streams/worlds, changed-membership guards. **High/unknown** | Do not substitute process kill. Future native removal component can narrow it; Safari both-survivor continuation still needed. |
| Complete race / finish | Prior Safari two-player lifecycle validated, three-player completion not established by this audit | Continuous world/controls/physics/assets/rendering and results paths. **High/unknown** | **No** new full headless claim. A stopped or directly invoked finish helper is not arrival at the finish line. |

## 7. Minimum runner design, not implemented

Extend the **existing controller family**, with a thin CLI selecting manifests
and native capabilities; do not fork another game simulator. Desired scenario
names such as `early_race_results` and `client_leaves_race` may be reserved, but
must currently return `NOT_REPRODUCIBLE` with the specific dependency gate.

Reusable without new game logic:

1. Existing Node child/module setup, isolated MEMFS, native control queue,
   ephemeral byte relay and native identity mapping.
2. Exact binary/fixture/core/policy/resource hashes; explicit candidate/baseline
   selection, including atomic Ready provenance. Refuse mismatches rather than
   silently selecting an old executable.
3. Real frame/peer correlation, callbacks/ACK deltas, nonblocking cached
   transport/VM/admission snapshots and full retained per-run artifacts.
4. Existing host-monotonic orchestration/watchdogs and owned-process teardown.
   They bound the test, not guest time or native success. Do not send new guest
   commands to a thread already inside a blocked command.

New **test infrastructure**, requiring a separate implementation task:

* Stable result schema and summary: scenario, N, capabilities/coverage, identities,
  exact hashes, last completed native stage, in-flight call/wait age, per-machine
  world/timer/presentation/transport deltas, exit codes and trace completeness.
* A capability gate distinguishing source fragments, whole functions, continuous
  bootstrap, actual world, native input/UI and rendering. A command named
  `race` or `pass:true` in an expected-rejection test cannot satisfy world coverage.
* Record transitions into per-process files outside hot paths. Existing wire
  bounds (for example 2048 events in the Loading controller) and ring overwrite
  must be explicit; overflowing a required causal capture invalidates its
  completeness. Keep current waits independently of event-ring turnover.
* Local monotonic timestamps plus controller receipt times and native sequence/
  peer correspondence. No claim of globally ordered guest instructions.
* Optional passive two-CS instrumentation described above, separately reviewed;
  this is not already provided by the runner.

New **game-execution capability**, not a small CLI change: original driver/API
table and graphics provider, remaining assets and continuous frontend/scene/
world initialization, then normal input delivery through the original menu and
control pipeline. SDL `Window::processMessage` handles keyboard→Win32 messages;
race controls have their own worker/native action path. Injecting SDL key events
without a valid window/state does not prove either route, and DirectInput
`GetDeviceState` is not automatically a replacement keyboard path. Do not add
logical display/THRASH success doubles or direct control-sample/cursor writes.

Status contract:

| Status | Required interpretation |
| --- | --- |
| `PASS` | All assertions for the explicitly named coverage completed natively. An expected-stall control may pass only under that separate label, never as successful race/Continue. |
| `FAIL` | A scenario invariant, byte/ACK uniqueness, ABI or native result assertion was violated; retain evidence and stop. |
| `TIMEOUT` | Correct scenario prerequisites established, then execution/no-progress limit reached. Include live versus stale snapshots; process kill is test termination, not native return. |
| `NOT_REPRODUCIBLE` | Required native preparation/executor absent, e.g. unbound THRASH before world. Include last authentic stage and known dependency. |
| `INFRASTRUCTURE_ERROR` | Missing/mismatched binary/assets, Ready/bootstrap failure, relay/process failure or unexpected harness exception prevents the intended test. Never recast it as an EA failure. |

Existing 10ms lobby polling, waits and snapshot retries are orchestration with
their own documented scope. Do not add sleeps/retries to make a native phase
pass, advance clocks, or rerun a failed case into success. Arrival-order variants
can be reproducible controls; concurrent native execution and host timing are
not deterministic or a physics/replay determinism guarantee.

## 8. Recommended first increment and preservation

**First implementation task: a thin scenario/coverage adapter over the current
NET-4D/E10 runners**, with pinned manifests, the five statuses above, cached
progress capture and concise machine-readable summaries. Acceptance: existing
session/readiness/component cases retain identical native results and original
bytes/ACK accounting; absent-world scenarios fail closed as
`NOT_REPRODUCIBLE`; known bootstrap failures remain visible infrastructure
errors. No production policy change and no new VM or GUI automation.

Do not promise that this first task fixes or reproduces E11/12/13. Before
authorizing their full terminal execution, scope a separate real-driver/world
dependency experiment starting at E2A's exact `431a20` boundary and the earlier
full-entry display boundary. Stop at each unsupported real contract; if it
requires a new headless graphics/runtime architecture, return for review.
Passive lock instrumentation remains the narrow way to resolve E11's missing
evidence, whether later collected by such an executor or Safari.

This audit implements none of these proposals. No functional source, admission,
transport, clock, physics, input, renderer, save or preexisting file is changed.
No browser, preview, cleanup, staging, commit or push. Final preservation checks
confirm all 1,007 preexisting nonignored files unchanged, all 114 protected
artifact hashes matching and all eight foreign files matching their recorded
hashes; additional NET-4D3/4D4B artifact checks also pass. The only new nonignored
file is this report. Relative references and `git diff --check` pass.
