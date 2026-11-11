# NET-2G: native synchronization from Start to the first world update

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, `port-web`.
This is a static audit and test design. No admission policy, executable,
generated translation, preview or browser session changes in this increment.
The NET-2E preview and the NET-2F controlled result remain the execution evidence.
Passing Synchronizing in both Safari instances is **not** established.

## Result and evidence boundary

The audited translation contains **26 direct callsites in 12 functions** for
`sub_4a6a10`, the common EA barrier routine. For two machines, the successful
initial-load path has this order when all listed load guards are taken:

```text
Start/readiness
  -> 1 -> 1
  -> 15 -> 16       first per-machine car-resource loop
  -> 23 -> 24       second per-machine car-resource loop
  -> 31            resource-loop completion
  -> [13]          scene preparation
  -> [3 -> 4]      native race-configuration transfer
  -> [5 -> 6]      input-ring initialization
  -> main loop / native input delivery / first completed world update
```

This is **12 barrier invocations per endpoint, 11 distinct identifiers** on
that guarded path, not 12 separate barrier implementations. Square brackets
mean native conditions, detailed below; cancellation, peer removal and load
failure can terminate or redirect the sequence. The sequence is not an assertion
that all twelve have executed in Safari. Only both phase-1 calls and checkpoint
15 have completed there; checkpoint 16 is the current demonstrated stop.

The whole direct-call inventory can use 20 distinct identifiers for two
machines, including runtime control, lobby reset, teardown and results. Those
branches must not be appended to the successful startup sequence. In particular,
**7 is a teardown barrier**, and **8 is runtime coordination**, not an extra
initial-load resource barrier. Phase 12 is a cancellation indication emitted
inside the barrier implementation, not a normal callsite in this inventory.

### Sources and independent checks

The local Modern executable is
`local/resource-audit-egqtxajs/patch-files/nfs3.exe`, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Source evidence is the existing, unmodified
`build/modern-glide3-game-generation-1080-v1/nfs3hp.*.cpp` translation.
Native addresses below are stable evidence anchors; generated line numbers
refer to this generation only.

Offline checks compared **5,906 unique instruction byte sequences** in the
reviewed function extracts with their PE-backed bytes: zero mismatches.
All 26 barrier CALL displacements resolve to `0x4a6a10`. The 19-entry callback
table at `0x55ecbc` was independently read from the PE. No literal VA pointer to
`0x49bab0` or `0x4a6a10` was found in the PE sections; their identified callers
are direct. This is not a proof excluding every possible computed target.
Ignored evidence: `local/net2g-review-v1/{static-checks,callers,callbacks}.json`
and the native instruction extracts. No disassembly or build was regenerated.

## Native caller chain and successful startup

`sub_49bab0` has one direct caller, `sub_49acd0` at `0x49acdb`.
`sub_49acd0` and `sub_49abd0` each have one direct caller in `sub_441040`
(`0x441635` and `0x4415fb`). The latter is the multiplayer menu callback reached
through `sub_44a4f0`; native Start/readiness uses `sub_461270`, `sub_49ab60`
and `sub_49a520`. This is a readiness gate, not permission to manufacture ready
flags. `sub_49abd0` requires at least two machines, valid machine/player mappings
and ready records; client entry requires the host's native request 1.

After resource setup, `sub_441040` returns menu action **6** at `0x44163a`.
The main dispatcher `sub_4a3db0` maps actions 6/7 to `0x4a3ee8` and calls
`sub_4a3690` at `0x4a3ef4`. Its path is scene preparation, `sub_4a33f0`,
`sub_4c63f0` and `sub_4c4e40`; load-error and replay/other-mode branches are
separate. `sub_4c4e40` calls the actual world step `sub_4c48d0`.

For **every barrier row** below the request is original EA **message type 4**
with the row's 16-bit identifier. Host sends the request to connected peers;
client dispatches it to `sub_4a6c40`, consumes the matching request inside
`sub_4a6a10`, and sends the original type-4 reply. Host dispatches the reply
through `sub_4a6c40`, consumes the matching per-peer ACK and proceeds.
Thus each row requires receiver VM admission at **both ends**, not just on
the machine whose resource is being exchanged. Sideband messages are listed
separately and must not be confused with the barrier identifier.

| Order / ID | Native caller, callsite and timeout argument | Work and condition | Evidence of execution / VM risk |
| --- | --- | --- | --- |
| 1: **1**, twice | `49abd0`: `49acb1` (60), `49acc0` (30); `.25.cpp:6129` | Ready/start publication, then two separate calls with the same ID. Native gates are cleared before entry. | Both calls completed at both endpoints in NET-2E. NET-2C admits both pending roles for 1. |
| 2: **15,16** | `49bab0`: host `49bb07`, client `49bb83` (60); `.25.cpp:10640` | Loop `15 + ECX`, ECX=0,1. Client may send its locally selected nonstandard car via metadata tag 15 and chunk tag 16 before its matching barrier. The barrier itself is always called for each machine in this loop. | 15 completed; client request 16 is queued but not consumed. Host ACK16/reply16 not yet demonstrated. Both pending PCs can require admission. |
| 3: **23,24** | `49bab0`: host `49bc3b`, client `49bc5c` (60) | Loop `23 + ECX`, ECX=0,1. Host may redistribute car data using metadata tag 17 and chunk tag 18; client participates in each barrier. | Statically established successor of the first loop; not reached in captured Safari evidence. Same pending-wait dependency. |
| 4: **31** | `49acd0`: `49acea` (30); `.25.cpp:6493` | After both resource loops, before converting session player/car records into race configuration and resetting readiness records. | Not captured after 16; same pending-wait dependency. |
| 5: **13**, conditional | `474ca0`: `474cae` (60); `.21.cpp:4606` | `4a3690` calls scene setup at `4a36f3` when `[6fd3a0] != 2` and `[55d000] != 1`. Barrier precedes local scene/resource setup. | Native guard, not presumed true for every game mode. Same barrier dependency when taken. |
| 6: **3,4**, conditional pair | `4c5e80`: `4c5f05` (90), `4c5f9e` (30); `.30.cpp:31794` | `4a33f0 -> 477f60` calls it if `4a33d0()==0`, connection mode `[6fd3b0]` is neither 0 nor 1, and `[6fd3a0]==0`. Between barriers host sends EA tag 5 chunks containing native configuration bytes. | No post-16 Safari evidence. Same barrier dependency plus correct bulk-copy processing/order. |
| 7: **5,6**, conditional pair | `4c63f0`: `4c6429` (90), `4c64c8` (60); `.30.cpp:33498` | Reached from `4a3690` when `[7d3698]` requests world entry; network ring branch requires `[6fd3a0] <= 1`. Initializes rings, sets native input credit, then opens input production. | No post-16 Safari evidence. Same barrier dependency, followed by a different input-readiness mechanism. |

Timeouts above are **EAX arguments**, not measured seconds. The implementation
uses `(EAX << 7) + [0x79c1a4]`; a zero shifted duration disables the deadline.
No clock scale is changed or synthesized by this audit.

### Resource transfer and configuration are not extra type-4 barriers

`sub_49b800` prepares car metadata; `sub_49b9b0` sends finite chunks.
Metadata handlers `49b3e0`/`49b470` check known car resources, then use
`49b540` for native file/memory preparation when required. Chunk handlers
`49b500`/`49b520` call `49b5f0`, which advances the original received-byte count
and completes loading when the expected count is met. File/open/format failures
are distinct from a VM-starved receiver. Their presence in code does not prove
custom-car transfer occurred in this session.

The second resource loop is mandatory even when no custom data is sent. It
does **not** mean every client must upload and download a car. Machine index
ECX in these loops differs from waiting-peer index ESI in the barrier routine.
For two machines their overlapping values must not be treated as one variable.

`sub_4c5e80` prepares the native destination base `0x6fd39c`, clears cursor
`0x7d36d0`, synchronizes at 3, then host sends **0x890 = 2,192 bytes** in chunks
of up to 208 payload bytes, tagged 5. `sub_4c6080` copies `EBX-1` bytes from
payload+1 at the original base+cursor and advances the cursor. Barrier 4 follows;
client then restores selected local car fields from its native backup. Ordered
TCP delivery and execution of those callbacks matter: ACK4 alone is not proof
that every configuration byte was copied correctly. No separate cursor busy-wait
is present in this function.

## The shared barrier, publication and exit contract

`sub_4a6a10` is in `.27.cpp`; its original prologue saves EBX, ECX, ESI, EDI
and EBP, and stores the expected identifier at `[EBP-4]`. In original x86 the
caller return address is at `[EBP+0x14]`. **NET-2H qualification:** translated
direct CALL reserves the slot but does not generally store its return PC;
that guest slot cannot reliably identify the translated caller. An audited
host-side caller scope plus the expected argument is required instead. See
[the paired harness](net2h-paired-native-barriers.md).

* Host request send: `0x4a6a74 -> sub_4a60e0`. Four-byte payload is tag 4,
  one unspecified padding byte, and a little-endian 16-bit identifier.
  Existing TCP framing adds the two-byte length prefix. Padding is not a new
  protocol field and must not be normalized for tests.
* Host pending loop: **`0x4a6ab0`**, comparing `[0x7a22ba + 2*ESI]` with the
  saved expected value. It polls `sub_4e7630(0)`, native cancel, live connection,
  peer gates and native deadline. A match takes the original consume/clear
  path, including `0x4a6b60`, then advances to the next remote peer.
* Client pending loop: **`0x4a6b87`**, comparing request word `0x7a229c` with
  the saved expected value. Match branches to `0x4a6bf7`, rechecks under the
  original critical section, clears the request at `0x4a6c12`, leaves the
  critical section and sends the original reply at **`0x4a6c33`**.
* `sub_4a6440` dispatches by payload byte through the PE table. Handler
  **`sub_4a6c40`** maps host connection to peer (`4a6650`) and writes its ACK
  at `0x4a6c84`; on client it writes the request at `0x4a6cc7`. Phase **12**
  instead takes the native cancellation path. Publication uses original
  critical sections and needs the receiver to own the VM.
* All normal and exceptional paths converge on native return `0x4a6c38`.
  This routine does **not** return a Boolean success contract. No-session,
  cancellation, peer closure/removal and deadline exits must be distinguished
  from a matching ACK. `sub_4a6440` also returns 1 when cancellation prevents
  dispatch: that return alone does not prove a callback executed.
* Host deadline handling sends the native phase-12 notification and removes
  the peer; client timeout/closed-connection paths set original cancellation
  flags. Successful matching ACK/request values are cleared natively, so
  observing zero after return is not proof of a lost packet.

`sub_4e7630` is a native scheduled-callback pump. It compares native clock
`0x79c1a0`, walks up to sixteen callback slots, calls due entries, then returns.
Calling it with zero is **not** a release of the host VM mutex or an OS yield.
With a retained VM, receiver and timer contenders can both stop progressing;
FIFO only selects the next owner after release. This explains the common risk
at the two pending PCs without asserting every later barrier already deadlocks.

## Full callsite inventory outside initial loading

The table, together with the startup rows, accounts for all 26 direct sites.
Each ID still uses the same type-4 request/reply and `4a6c40` publication rule.
These branches have native conditions and must be tested separately before
extending a startup-only admission policy to them.

| IDs / caller | Exact callsites | Placement / exit condition |
| --- | --- | --- |
| **7**, `4c5560` | `4c556e`, EAX=120 | `4a3690 -> 4a35d0 -> 4c4830 -> 4c64e0 -> 4c5560`: teardown after the world loop, with load-error/mode guards. After barrier it disables input handling and destroys native input critical section `7d36d8`. Not a pre-world barrier. |
| **8**, `4c55a0` | `4c56c7`, 30 | Runtime input-cursor coordination via `4c4de0`, EA tag 8 and `4c5b00`. Requires the pending flag and agreed target cursor to be reached. After barrier it flushes a native queue and polls another callback at `4c56dd`; see below. |
| **9 -> 1**, `4c5720` | `4c588d`, `4c58af`; both 20 | Native control action 1; includes `42d800` between barriers. Client request-9 counterpart also uses `4c59f0`, `4c5a0c`. The second ID is **1**, not an unidentified argument or ID2: EDX=1 survives `42d800` through preserved EDX in its callees `436d40` and `42d940`. |
| **10**, `4c5720` | `4c58cc`, 20 | Native control action 2, then queue flush. |
| **11**, `4c5720` | `4c594c` and `4c5991`, 20 | Control actions 3 and 5; action 5 also enters native cancellation. |
| **32**, `4c5720` | `4c590c`, 20 | Native control action 4. The runtime control dispatcher is reached through `4c4be0`; these action numbers are not claimed as verified UI option names. |
| **33**, `44e4c0` / `441040` | host `44e4f4`, client `4415d1`; 40 | Lobby reset/backout branch. Client takes it on pending request33 and returns menu action11. Does not belong to successful Start. |
| **34 -> 35**, `4c7ea0` | `4c7ed7`, `4c7f77`; 90 | Results exchange reached through `455410` after race, guarded by native mode/session fields. EA tag12 carries result rows between the two barriers. Not startup. |

For a freshly initialized network world, `4c45f0` resets `7d3684` to zero;
`4c4de0` returns before runtime coordination while that counter is below 32,
and also below 320 when `[6fd3a0] <= 1`. This is additional native evidence
that barrier8 is not the next mandatory initial-load barrier after6.

Together the two-machine identifiers are
`1,3,4,5,6,7,8,9,10,11,13,15,16,23,24,31,32,33,34,35`.
For more machines the resource loops expand through `15+i` and `23+i`;
this audit does not validate that topology or increase the existing limits.

## Other waits and the first effective world update

| Mechanism | Evidence / exit | Relationship to VM admission |
| --- | --- | --- |
| Lobby ready/dirty records | `49abd0` mapping/ready checks; `441040` retries from the menu until native Start preconditions hold. | Polling a menu is not automatically the tight type-4 barrier. Preserve original callbacks/ready protocol. NET-1 join admission remains a distinct policy. |
| Native resource preparation | `49b540`, `49b5f0`, `49b800`, `49b9b0`; native files, sizes and completion flags. | Receivers need VM, but missing/invalid resources, file failures or transport backpressure are different causes. A phase-ID rule cannot repair them. |
| Local load/progress loop | `4a33f0`, loop `4a3514..4a3529`, checks `55e88c` and return of `495230(100.0f)` before `4c62a0`. | `495230` pumps callbacks and draws progress. Its completion depends on live local state/graphics; not an extra EA ACK. No currently captured deadlock is assigned to it. |
| Input-ring production and network delivery | `48f550 -> 48fa10 -> 4c60c0` produces native input/tag6; `4c61e0` receives it, gated by `560100`. `4c6530`/`4c66a0` update per-player ring/cursors. | Receiver/timer opportunities remain necessary after the last load barrier; static dependency does not prove a new observed deadlock. |
| Ring capacity / credit | `4c6ae0` tests producer/consumer lead and returns, rather than busy-waiting. `4c6530` updates `560104` using native topology-specific rules, including a minimum of player cursors on one route. `4c67a0` consumes the 128-slot ring, clears ready bits and advances `7d5714`. | Flow control, not type-4 ACKs. Do not force credit, drop inputs or change tick cadence. Future stall must distinguish no incoming controls, rejected/full slots and inability to dispatch. |
| Main loop | `4c4e40` derives a target from `2*[560104]`, uses native clocks/control paths, then calls `4c67a0` and `4c48d0` conditionally. | First scene presentation or leaving barrier6 is not proof of effective simulation. Acceptance should require a completed native world step and its `7d3684` advance at both endpoints, with original inputs/callbacks. This is not proof countdown/HUD time has started or a multiplayer race works. |
| Runtime control callback wait | `4c55a0`: loop `4c56dd..4c56ed` calls `4f0100`, pumps `4e7630(0)` until callback returns zero. `4f0100` calls registered pointer `5651d0`, or returns zero when absent. | Different PC and predicate. The pointer is installed via `4f00f0` (callers `52bac0`, `52bd20`). Its live value/reachability in this session is not established. Do not extend barrier admission to it. |
| Cancel / peer removal / cleanup | `4a6a10`, `4a65e0`, `49ecf0`, `4c5560`; common returns can be exceptional. | Test preservation explicitly. Timeout requires the existing native clock to progress; a stopped clock is not justification to accelerate it. |

`4c63f0` pre-fills four slots, initializes eight potential-player rings, sets
native credit `560104=3`, and finishes barrier6 before clearing `560108`.
`4c5520` created the native input critical section and enabled `560100` earlier
from `4c62a0`. `4c5c00`, also called during setup, draws native network status;
it is not another barrier. The prefilled slots allow startup buffering but do
not establish ongoing lockstep correctness or input delivery.

### EA callback inventory relevant to these successors

The PE table has these exact handlers. IDs in this table are **message tags**,
not the barrier numbers in the preceding tables.

| Tag | Handler | Responsibility established by code |
| --- | --- | --- |
| 0 / 1 | `4a6df0` / `4a68d0` | Connection/session negotiation already used by NET-1. |
| 2 / 3 | `49b2b0` / `49b310` | Session options and participant records/readiness used by NET-2A. |
| 4 | `4a6c40` | Barrier request/ACK publication or phase12 cancellation. |
| 5 | `4c6080` | Ordered configuration-byte copy described above. |
| 6 | `4c61e0` | Native input delivery to rings; gated by initialized input subsystem. |
| 7 | `4c4190` | Copies 20 bytes into `7d3650`, sets word `7a22a2`. Auxiliary native state, not proof of a new startup barrier. |
| 8 | `4c5b00` | Native control/cursor coordination, including the runtime path to barrier8. |
| 9 | `43dab0` | Updates three participant configuration DWORDs (`6fd550/554/558`, indexed by payload player). |
| 10 | `42d710` | May forward to other peers, then submits payload to native queue `42da30` and sets `7a22a8`. Not a phase10 ACK. |
| 11 | `4c7d30` | Native per-player timing/control history and conditional forwarding; not a load-barrier wait. |
| 12 | `4c7f90` | Copies native result row and host may rebroadcast it. Not phase12 cancellation, which travels under tag4. |
| 13 | `4c7e80` | Writes participant object status `+2c4=3`; not phase13. |
| 14 | `49edb0` | Disconnect/session removal path. |
| 15 / 16 | `49b3e0` / `49b500` | Client-origin resource metadata / chunks. |
| 17 / 18 | `49b470` / `49b520` | Host-distributed resource metadata / chunks. |

No static analysis can establish the exact live pointer values, loaded car
branch, frontend completion time, cancellations or future frame/input cadence
for both machines. Those are explicit runtime acceptance boundaries, not
unreachable code or permission to fill in successful outcomes.

## Proposed common policy — not implemented

The appropriate unit is the **native pending barrier contract**, not a new
exception for each number. A future NET-only, opt-in startup policy can share
one predicate/retirement helper for `0x4a6ab0` and `0x4a6b87`, limited to the
audited startup callers and their exact arguments:

* caller return `49acb6` / `49acc5`: phase1;
* `49bb0c` / `49bb88`: `15+i`, with valid two-machine loop index;
* `49bc40` / `49bc61`: `23+i`, with valid loop index;
* `49acef`: 31; `474cb3`: 13;
* `4c5f0a` / `4c5fa3`: 3 / 4;
* `4c642e` / `4c64cd`: 5 / 6.

Caller identification requires a generated host-side callsite scope and a
mapped, valid native frame/saved expected value, not a guessed global phase or
an unmaterialized stack return PC (as established in NET-2H). Resource-loop
index checks must use the caller ECX saved at `[EBP+0x0c]`, with
the appropriate `15+i` or `23+i` relation. Live ECX inside the barrier is not
the caller's preserved loop index. All frame reads require range checks.
Additional guards
remain native TCP kind2, EA session3, compatible host/client role and PC, no
cancellation, live mapped connection, genuinely pending native request/ACK,
valid peer index and no native exclusion gate. No runtime teardown/control or
arbitrary caller is implicitly admitted by sharing the same numeric identifier.

Only when the current thread demonstrably owns the VM, depth is exactly **1**,
and actual contenders are queued should it use existing `handoffQueuedVm`.
`WinApplication::unlockContext` (`src/lib/winapp.cpp:359`) runs the registered
graphics-retirement hook before unlocking; `lockContext` reacquires through
existing FIFO admission. `experiments/net1/guest.cpp:28` already encapsulates
that boundary. There must be no guest-memory reference retained across it.
After reacquisition the original instruction rereads native state; callbacks
may legitimately have changed ACK, cancellation or connection state. Do not
restore those shared values from a snapshot.

Preserve all CPU registers/flags/IP/SP, stack bytes, recursion and cancellation
semantics across the helper itself. Do not release inside native publication
critical sections, partially unlock recursive ownership, make a mutex
preemptive, sleep, accelerate deadlines or write protocol state. Preserve the
existing NET-1 join boundary and FIFO pause fix. Do not broaden production
NET-2C/2E behavior before the end-to-end test below justifies replacement.

For **16**, the first missing operation is client consumption/publication of
the already delivered request. The full original matching path must then
clear it and send the reply; host must admit its receiver to publish ACK16 and
consume it. The shared policy would cover **both roles** under that native
contract. The second host-side dependency is structurally present; its actual
reply arrival/blocked consumption has not yet occurred in the Safari capture.
This policy is a concrete way to test later audited load barriers together,
not a claim those barriers or Synchronizing are already fixed.
Static shared code establishes the candidate scope; it does not authorize
enabling every row without the corresponding paired native-execution test.

## Concrete two-machine Node/WASM test design

The existing NET-2F test extracts bounded polls plus original callbacks. Its
20/20 result proves request16 publication, **not** the client clear/send path
or host ACK16. Repeating that test with a new number would not close this gap.
The next useful experiment is a paired **whole-barrier** harness, then the
native resource caller sequence. No new harness is implemented in this audit.

1. Run two independent Node/WASM instances/processes, with separate native
   address spaces, TLS/VM ownership and temporary MEMFS. Do not instantiate two
   games in one guest address map: fixed module addresses and NET-1 transport
   globals would collide. Use the existing transport codec/queues, with an
   isolated test transport boundary carrying **opaque native-produced bytes**
   between processes. A controlled bridge is a transport test double, not a
   real WebSocket/Safari test; run the real relay separately at the integration
   layer when the existing available Node capabilities permit it.
2. Execute complete original `4a6a10`, original `4a60e0` send, framing,
   select/recv, `4a6440 -> 4a6c40`, native consume/clear and reply paths at both
   endpoints. Extract/generate from the pinned image, never edit translated
   C++ manually. Stop explicitly on unavailable UI/API dependencies. Initialize
   valid connection/TLS/stack fixtures as declared test preconditions; do not
   claim this unit setup executed Start or negotiated a lobby.
3. Use explicit receiver-queued/transport-arrival semaphores to reproduce the
   current NET-2E negative control at16. Then test the proposed common handoff
   in the harness only. Require client original request publication, clear,
   reply send, host recv, original ACK16 publication, ACK clearing and return
   at both endpoints. Parent orchestration must not inject ACKs or write native
   ready/request/clock fields to advance the case. Bound execution and fail
   diagnostically instead of using unbounded wall-time sleeps.
4. Execute original `49abd0 -> 49acd0 -> 49bab0` against both endpoints, first
   with known installed cars, then a separately identified native-transfer
   fixture. Validate native readiness, both phase1 invocations, 15/16,
   23/24 and31 in order. Check transferred bytes and original resource completion
   callbacks in the transfer case; absence of transfer for installed resources
   is valid. A UI callback boundary test must remain separate from a Start-to-
   race execution claim until its actual frontend dependencies are supplied.
5. Cover guarded 13, configuration3/4 and input5/6 using the actual functions
   and their native callees, checking tag5 byte count/destination and original
   input-ring initialization. Feed controls only through original native
   producer/send/receive callbacks, not synthetic phase messages or forced
   credit. Record both endpoints' first completed `4c48d0` and native world
   counter advance if the necessary runtime dependencies are executable.
6. Use separate fault cases: no contender, wrong role/PC/caller/ID, depth0/2,
   satisfied ACK, excluded peer, cancellation during handoff, closure, fragmented
   and coalesced frames. Check CPU/stack around the helper and legitimate
   callback changes separately. Test deadline semantics in an isolated timer
   fixture; never advance a game clock to manufacture paired success. Preserve
   graphics retirement before release and no overlapping ownership.
7. Acceptance is ordered native send -> arrival -> recv -> callback store ->
   matching consumption -> original reply -> peer ACK -> both returns, for
   every taken barrier, plus correctly processed sideband data. Count roles,
   connections and invocation ordinal as well as IDs, because ID1 repeats.
   A common return or a screen update is insufficient. Retain NET-1/2A/2C/2E
   regression controls; failures outside audited waits remain explicit stops.

A fully automatic real-game Node bootstrap is **not already available**:
the existing read-only headless investigation stops at the desktop/display
contract before native world creation (`docs/headless-bootstrap-experiment.md`).
Its resource reads did not parse a scene or execute physics. Therefore the
paired protocol harness can first establish the entire native barrier/reply
sequence and guarded component tests, but full Start-to-world completion may
require frontend/graphics dependencies beyond this increment. No successful
stub may substitute for them. A subsequent real two-Safari validation remains
necessary; it is deliberately not requested or run by NET-2G.

## Verification and preservation

NET-2G runs only PE/static consistency and integrity checks. Existing Node/WASM
and Safari results are cited with their original scopes; no new full-sequence
execution, regression battery, game build, GPU run or preview is claimed.
All production source fingerprints, 59 protected artifact hashes and eight
unrelated file hashes are checked against their existing baselines. Only this
report and the NET-1 report's follow-up link are added/updated. No cleanup,
commit, push, stored-data access or runtime policy change is performed.

**Recommended next increment:** implement the paired whole-barrier test first,
including the complete native16 reply/ACK round trip, and use it to evaluate
the single caller-scoped startup admission policy above. Keep every unrelated
wait outside that policy. Do not issue another per-number production fix based
only on request-publication tests.
