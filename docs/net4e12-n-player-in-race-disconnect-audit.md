# NET-4E12 — CLIENT departure during a three-player race

## Conclusion and scope

**HOST stalls in the thirteenth Continue9 after a native CLIENT departure.
Its existing N>2 HOST9 `connection` guard refuses VM admission; the survivor's
original six-byte response is queued and cannot reach its EA callback. The
survivor has returned from9 and waits for HOST's unpublished1.**

The supplied logs narrow the reported symptom: departure occurs **while all
three are already in native pause**, not during active world advancement. HOST
and the surviving CLIENT keep presenting the pause menu after the socket closes.
The demonstrated deadlock begins when HOST subsequently selects Continue.
This is not evidence of an immediate generic disconnect freeze, another blocked
Runtime8, or the post-world two-critical-section hypothesis from NET-4E11.

Only audit/documentation and read-only analysis were performed. No policy,
protocol, source, preview, ACK, callback, clock, input or renderer was modified.
The whole scenario remains **NOT_REPRODUCIBLE** in the existing headless harness.

## 1. Original inputs and native identities

All three complete supplied files were available and copied byte-for-byte into
ignored `local/net4e12-review-v1/`; none was substituted with an earlier capture.
`H`, `D` and `S` references below mean HOST, departing CLIENT and survivor. Line
numbers refer to their respective original files.

| Label | File suffix | Last retained in-race identity | Bytes / lines | SHA256 |
|---|---|---|---|---|
| H | browser-log-9.txt | HOST machine0, N3 | 7376218 /1322 | `65db8099a06289ce7d62a8f71a3b2c9ac4b81028e5bf753e1ec3e28c5df09d8d` |
| D | browser-log-8.txt | CLIENT machine1, N3 | 6174644 /1295 | `1d72d47b0e7c7a7318ff18fa295cfcca925643bfb685a5b2b1c547d44197cd99` |
| S | browser-log-7.txt | CLIENT machine2, N3 | 5749578 /1256 | `5ef8018228510ecd226857577cf53251cdeaca6d23b324c134dc2f6b24d31ced` |

Full prefix: `nfs3-net4e10-ready-atomic-preview-20261115T022620Z-`.
Identity comes from the final retained native phase8/9/1 records, slot map
`[0,1,2,-1,-1,-1,-1,-1]` and connection correspondence, not WSAStartup defaults
or filename numbering. After leaving, D has a fresh receiver snapshot with
session.phase0/hostRole1 and neutral relay role0. Those reset/default fields
**do not make it a new HOST**. Its last main-thread barrier snapshot is older,
from the cancelled teardown, and must not replace the fresh post-exit state.

Current H stream65553 is D stream4; H65554 is S4. For the surviving link, final
H TX37873/hash2538950326 equals S RX/consumed37873 and matching hash; S TX6798/
hash2335981276 equals H RX6798. Earlier paired counters identify the departing
link (H TX38351 equals D RX38351). Historical sockets from earlier frontend
activity are not treated as extra participants.

## 2. Time/counter interpretation and retention

UTC labels provide a common approximate chronology. Embedded event times retain
original local measurement timestamps; publication can be seconds later. No
cross-browser submillisecond latency or globally ordered guest instructions are
inferred. A thread's `latest.pc` is its last selected checkpoint, not a live
instruction pointer while blocked inside a runtime lock.

Console caps are not operation caps. Combining console and snapshot rings by
layer/sequence recovers complete sequences without inconsistent duplicates:

| Layer | H | D | S |
|---|---:|---:|---:|
| E2B | 1–594 | 1–374 | 1–383 |
| E4 | 1–444 | 1–241 | 1–252 |
| E6 | 1–120 | 1–187 | 1–193 |
| E8 | 1–128 | no HOST scope | no HOST scope |

The relevant enter/return/publication records are available; conclusions do not
rely on a missing console event after a print cap. Key rings are independently
bounded; only actually retained key transitions are used. Cumulative counters
and interval work metrics are not summed together. VM waits overlap across
threads; completed zero wait/hold counts do not exclude an unfinished hold.

## 3. Correlated chronology

| UTC | H machine0 | D machine1 | S machine2 |
|---|---|---|---|
| 02:53:06.189–06.191 | Twelfth Continue finishes; original world/resume flags clear | Same | Same |
| 02:53:08.170–08.173 | Thirteenth Runtime8 completes with both original peer ACK8; native pause activates at08.173420 | Pause08.170580 | Pause08.172400 |
| 02:53:13.629–13.634 | Still paused | Enter key traverses stages10–15, then native action4 send at13.634540 | Still paused |
| 02:53:13.643880 | Receiver dispatches original EA type8 from machine1 connection `0x7a22e8` | Native departure underway | — |
| 02:53:13.645320 | Broadcast18-byte EA notification; gate1 is2, peer1's control word is11 | — | — |
| 02:53:13.651–13.654 | Original shutdown2 diagnostic, closes stream65553, later receives peer Close envelope | Receives Close on4 at13.653; removes4 during teardown | Dispatches EA type14 at13.651100; gate1 becomes2 |
| 02:53:13.699–13.955 | Pause menu still running | Native video closes/reopens640×480, cancelled Finish7 returns13.820880, relay role becomes neutral0 at13.955 | Pause menu still running |
| 02:53:15–20 | Positive presentations, timers progress; departed stream absent | Menu rendering/timers progress; no connection4 | Positive pause presentations; consumes notification and has empty TCP queue |
| 02:53:23.459–23.473 | Enter key reaches dispatch; HOST9 call `4c588d(20,9)` at23.473260 | Already outside session | — |
| 02:53:23.473–23.479 | Waits peer2 at`4a6ab0`; immediately logs **connection** rejection | — | Publishes/consumes9, original reply call23.478720, returns`4c59f5`23.478940; enters CLIENT1`4c5a0c`23.479000 |
| 02:53:25–30 | Receiver waiting to readmit VM; queue6; main clock14617 and HOST9 no return | Continues menu presentation | CLIENT1 pending/request0; no HOST phase1 received |

Sources: H1274/1286/1306 and final1319–1320; D1226/1230/1236/1269 and final1292–
1293; S1220/1229/1249 and final1253–1254. Many exact event timestamps above are
embedded in those later snapshot lines rather than the line's publication time.

## 4. Native routes verified against the executable

The original executable SHA256 is
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
PE/Capstone checks verified **43 whole functions /3542 instruction encodings**.
Eight relevant policy/runtime source files hash-match the observed NET-4E10
preview manifest, including HOST9, HOST1, CLIENT1, stream/relay and transition
observers. This audit does not accidentally diagnose a later HOST11 binary.

| Boundary | Verified native contract / current source |
|---|---|
| Local action | `sub_4c5720`, `nfs3hp.30.cpp:29652` in the NET-4E8 profile. ESI preserves its original EAX action. CLIENT actions3/4/5 use`4c5a90..4c5aa7` to send a12-byte **type8/control3** request to HOST. In Client-Server they set local cancellation at`4c5ac9` and return their original action. |
| Departure witness | D main`4a60e0` at13.634540 has ESI4, EAX0, EBX12, EDX=EBP−12 and ESP=EBP−28. This matches the original`4c5aa7` call/frame and identifies native **action4**. The Enter key arrives immediately beforehand. The exact displayed menu label/click is not separately logged. |
| HOST control callback | Dispatcher`4a6440/4a645e` table`55ecbc`: type8 →`4c5b00`. Control3 branch`4c5bb3..4c5bd1` maps connection to machine and stores11 in its word at`7a22ba+2*machine`. |
| HOST departure handling | `4c57ec..4c5809` sees peer1 word11 and calls`49ecf0(1)` for Client-Server, instead of ending the whole race. `49ecf0` invokes native close and sets gate1=2 at`49ed44`, sets native dirty2296 and broadcasts18-byte type14 at`49ed92`. It does not compact the machine-count/slot table. |
| Survivor notification | Dispatcher type14 →`49edb0`; copies the original16-byte gate vector from message+2 into`7a22ca`. S's actual type14 dispatch and subsequent gate1=2 demonstrate propagation. |
| Native Close | `49f550 →4f5040` routes provider closure. TCP helper`4f71a0` calls shutdown2 at`4f71be`, ignores its return, then closes at`4f71d1` and retires its TCP object. The TCP object's+0x24 is distinct from the EA table's+0x24; they must not be conflated. |
| HOST9 | `4c588d →4a6a10(20,9)`, actual peer2 wait`4a6ab0`. Native loop`4a6a79..4a6aa3` iterates the native machine count but skips a disconnected or nonzero-gated peer; it clears that skipped peer's word and proceeds. H reaches peer2, not a wait for departed peer1. |
| CLIENT9/1 | S replies through original`4a6c33`, returns`4c59f5`, resets through the original path, then`4c5a0c(20,1)` waits`4a6b87`. HOST must first complete9 to execute`4c58af(20,1)`. |
| ACK9 | Native type4 callback`4a6c40` publishes ACK by connection at`4a6c8b`; HOST consumes it at`4a6b60/4a6b67`. That new exchange has not reached the HOST callback. |

Generated references are under `build/net4e8-host1-profile-v2/`: .26.cpp:824
(`49ecf0`), :1055 (`49edb0`); .27.cpp:12999 (`4a6a10`), :13606 (`4a6c40`);
.30.cpp:30837 (`4c5b00`), :26610 (`4c4be0`); .42.cpp:9993 (`4f71a0`). They were
read, not edited. The complete checked assembly is retained privately.

**Three distinct meanings must stay separate:** local action4 is not relay op4;
EA type8/control3 is not local Race Results action3; peer1's native control
word11 here is not an ACK from a HOST`(20,11)` barrier. No HOST11, HOST32 or HOST
Finish7 call occurs in this tail. D's one Finish7 call returns immediately with
native cancellation1; its return does not prove a request7/reply7 exchange.

## 5. Socket semantics and successful propagation

`experiments/net1/guest.cpp:477` implements only shutdown how1. How2 is the
request to disable both directions; the adapter logs it and returns real
WSAEOPNOTSUPP10045, without fabricating a successful shutdown. That limitation
is real, but the original caller continues to closesocket regardless. H's close
completes, D observes it, and S receives the independent EA gate notification.
It is not the demonstrated cause of the later survivor ACK9/VM deadlock.

`stream.h:15` defines transport **Close=7**, distinct from Fin6, Reset13 and EA
barrier7. `Transport::close` removes the local stream/resource and emits Close.
The relay forwards it only to the linked peer, removes that link and marks the
reverse link closed; it invents no EA participant notification. A received Close
sets peerFin/writeFin and wakes waiters. Recv drains buffered bytes and then
returns0; native code remains responsible for the session transition.

The `[net1-event] op=7` lines are **inbound message-callback observations**, not
send records. H's13.654 Close can be the peer's reciprocal close after its own
native closesocket; it must not be treated as proof that the CLIENT initiated a
WebSocket close. All final transport.dead flags are0. D's socket4 disappears,
while its listener3 remains and the endpoint becomes neutral. A local race
exit, native session teardown and complete WebSocket endpoint departure are
therefore different operations in these logs.

## 6. Demonstrated failure in the two survivors

### HOST

The first explicit admission divergence is H E4 sequence444, time23.473540,
`event=connection`, PC`4a6ab0`, phase9, depth1, real contenders2. The exact
source is `experiments/net4e4/admission.h:32–33`: HOST9 requires
`liveConnections+1 == nativeMachineCount` **and every original peer entry live**.
It does not account for a native-gated inactive participant. Earlier context,
caller, role, session and unchanged-membership guards passed, since the first
failed guard is index6/connection.

The original native barrier explicitly tolerates inactive/gated slots, whereas
this admission predicate requires the original full set of connections. H still
has count3 and the original slot/pointer map; machine1 is native-gated out and
its transport is closed. Machine2 is valid and still needs its original callback.
Raw EA `connection+36` values/live-count subresults are not separately dumped:
**the exact failing conjunct inside connection is not a measured field**. The
rejection at the connection guard is explicit, and its all-peers-live assumption
is the identified incompatible contract; no measured live-count value is invented.

| H snapshot | HOST9 calls/exits | Handoffs | Connection rejects | Survivor queued/consumed |
|---|---:|---:|---:|---:|
|02:53:20.843|12/12|679|0|0 /6792|
|02:53:25.843|13/12|679|1042863|6 /6792|
|02:53:30.844|13/12|679|3208185|6 /6792|

The original peer2 reply is identified by S's one new phase9 reply/return,
its TX increment of6, matching H RX/hash, no consumption increment, and no new
HOST ACK9 publication. The queue's raw six bytes were not dumped; no padding
byte or exact unseen hex packet is invented. H ACK9 published/consumed vectors
stay`[0,12,12,...]` from the twelve earlier complete cycles.

H's receiver witness is stage3, transportWake4714 versus vmReacquired4713.
The current wait is in the runtime's VM readmission, not at its older selected
native PC`4f6a1e`. Main owns VM at depth1, waits peer2, with five contenders.
Its actual sampled uninterrupted hold grows2250.28→7249.84ms; clock14617,
deadline17177 and ACK9=0 remain unchanged. The final summary at32.534 repeats
the earlier sample, so it is not extrapolated into a longer measured hold.
No FIFO readmission can help while the owner never releases VM.

### Surviving CLIENT machine2

S completes CLIENT9, with original callback/publication/consumption/reply/return,
then enters CLIENT1. Its request word remains0. Its receiver is stage2 waiting
for transport, queue0, RX/consumed37873; HOST has sent only its final6-byte
request9, not a phase1 request. CLIENT1 itself shows real release/readmission
opportunities and no demonstrated connection-guard rejection.

Thus S's phase1 wait is the downstream protocol dependency on H's incomplete9,
not evidence for a new CLIENT1 admission or packet loss. Its last selected poll
at25.251 is later republished at29.045; that does not prove its clock or VM froze
for the intervening3.8 seconds. No whole fresh post-wait graphical window is
available for S before Download.

### Departing CLIENT machine1

D's native main action4, cancellation1 and Finish7 scope all return. It closes/
reopens its UI context and then presents303/321/320 menu operations in the three
windows ending18.669/23.669/28.669, with640 timer completions each and world0.
The stale `4a6c38(expected7)` selected checkpoint is **not a blocked Finish7**:
its calls/exits/returns are1/1/1 and the native cancellation branch was taken.

Final totals are H50/49, D50/50 and S51/50 calls/exits, consistent with different
native paths. They are not a count-only diagnosis. All three completed thirteen
Runtime8 operations; only twelve complete shared Continue9/1 cycles precede the
one interrupted by D's departure.

## 7. World, input and presentation evidence

The last active-world intervals end H10.837 (116 world entries), D08.669 (172),
S10.302 (116); their last actual native pause activations are08.173/08.170/08.172.
World0 during the subsequent paused menu is expected, not itself a defect.

After close, H still presents781/618 in windows ending15.837/20.837; S696/834
ending15.302/20.302. Both remain in pause. H's window ending25.837 includes410
presentations before the later wait; it cannot be called a wholly frozen window.
Its entire next window ending30.838 has world0/presents0/GL0 and completed
TimerCallback0, matching sustained VM ownership. D continues rendering the menu;
S's last window ending25.302 is mixed with its transition into CLIENT1.
These are measured submission/presentation operations, not unique visible frames.

D's Enter traverses retained browser/SDL/VM/dispatch stages10–15 at13.629–13.633;
H's Continue Enter does so at23.459–23.464. The matching native calls follow.
There is no evidence that these particular actions were lost in input delivery.
Long VM wait/hold times overlap; they are not summed. Music is not used as a
progress witness. No graphical error, missing contract or full transport window
is needed to explain the observed stop.

## 8. N2 comparison and hypothesis assessment

The user's prior N2 observation that HOST can continue after CLIENT leaves is
consistent with the original native inactive-peer handling. No matching N2
Safari log for this exact pause/departure ordering was supplied, so a controlled
N2/N3 timing comparison is not claimed.

The stable N2 admission checks only its current pending live peer and delegates
outside that context (`net1/barrier_admission.h:153`, E4:40). With no surviving
remote participant, native9/1 can skip the inactive peer and return without
waiting for another ACK. In N3 the survivor still has to execute a callback,
but the N>2 all-live guard refuses the necessary opportunity. Lowering count3
to2 or erasing a slot would change original IDs/state and is not justified.

| Hypothesis | Evidence / disposition |
|---|---|
| HOST VM retention prevents original callback | Demonstrated: actual pending9/peer2, explicit connection denial, zero new handoffs, stage3, queue6, clock/ACK flat and sustained owner. |
| Waiting for the departed machine's ACK | Contradicted here: H waits ESI2; peer1 has been skipped natively. |
| Survivor's response was lost | Contradicted by matching TX/RX totals/hashes and queued6. |
| Close/participant notification not propagated | Contradicted for this event by D Close/stream removal and S type14/gate1=2. |
| Native machineCount3 is stale and must become2 | Not established; original barriers deliberately retain indices and skip inactive gates. Presence and active status are separate contracts. |
| Surviving CLIENT1 has the primary VM problem | Not shown; it is waiting on HOST's unpublished1, with working readmission and no pending inbound request. |
| shutdown2 is the freeze's cause | Unsupported as the explanation: real error exists, but native close and original notification proceed before the later HOST9 rejection. |
| FIFO bug or E11 two-CS inversion | No supporting evidence for this stop: main repeatedly executes/rejects HOST9 admission and retains VM; it is not shown blocked acquiring an ordinary CS. A different downstream lock issue is not ruled out universally. |
| New rendering/input/physics failure | No evidence needed or found for the localized stop; menu rendering and confirmed key delivery continue until the barrier dependency. |

## 9. Minimal proposal, unimplemented

The justified candidate is **repairing the connection eligibility contract of the
existing HOST9 call**, not adding a disconnect barrier/callsite or applying
HOST11. Retain exact`4c588d(20,9)`, HOST, N>2, native pause/order, original
membership/provenance, pending current peer, mapped live current connection,
VM depth1/owner/contenders, graphical retirement and FIFO.

A reviewed replacement should validate native **active** peer connections while
allowing an original, explicitly inactive/gated slot whose retirement is proven,
without changing count, slot maps, gates, ACKs or messages. Missing/gated-but-live
ambiguous records, reused handles, changed membership and invalid pointers must
still fail closed. Do not simply delete connection checks or pretend an inactive
peer has ACKed. The observed guard's individual native flag values should be
captured before selecting exact replacement predicates.

HOST1 has a similar all-live check in source, but is **not reached** in the final
H cycle. A HOST9-only change cannot be promised to complete Continue: verify the
next native phase independently, audit the shared inactive-peer contract, and
return for authorization before changing another policy. No production fix is
implemented by this audit.

Required future validation: positive/negative active-slot predicates (wrong
role/caller/arguments, changed membership, closed current peer, reuse, recursive
VM ownership, no contenders); baseline N2 unchanged; current N3 departure of
either CLIENT during the observed paused flow; exactly one original survivor
ACK9 publication/consumption and real9 return; subsequent1 and world/input/
presentation progress in both survivors. Separately test departure during an
actually advancing world. N4/N8 are not accepted by extrapolating this N3 log.

## 10. Missing telemetry and headless limit

Primary rejection/VM dependence is established; no generic rerun is requested
for that conclusion. To safely refine the guard, a future **passive, bounded**
transition record should include the current peer and full native count/map,
each relevant EA record's address/+36 status/gate and socket identity, and the
individual connection-predicate outcomes. Capture entry/first rejection/retirement/
callback/publication/consume/return, with monotonic sequence and explicit drops.
Use the existing VM-owned observation and nonblocking publication mechanism;
do not acquire another CS or log each failed poll. Keep native TCP/EA objects
separate. A six-byte head/hash at the queued-stream boundary can directly verify
packet identity without dumping buffers. Actual CS owner/wait-edge telemetry is
only necessary if a later stop presents that different mechanism.

The only headless command executed was the supported capability gate:

```sh
python3 -B tests/net_scenarios.py --scenario client_leaves_race --players 3 \
  --output local/net4e12-review-v1/headless-capability
```

Result **NOT_REPRODUCIBLE/exit3**, components=[], barriers=[], zero VM execution.
No native departure was replaced with artificial TCP closure; no race or
causal release test is claimed. Parsing assertions over the recorded Safari
states pass; they are analysis consistency checks, not a game reproduction.

## 11. Preservation and final classification

Only this report is added outside ignored evidence directories. All 1,025
preexisting nonignored files, the 114 protected artifacts, eight unrelated files,
additional NET-4D3/4D4B previews and the current HOST11 preview artifacts retain
their hashes. No instrumentation, functional source, admissions, builds, saves
or previous previews were edited. No browser, build, preview, cleanup, commit
or push was performed. `git diff --check` passes; branch port-web remains at
checkpoint 2aebc321. Evidence includes `logs.json`, `complete-events.json`,
`windows.json`, `causal-checks.json`, both native audits and source-match hashes.

**CAUSE DEMONSTRATED** — for the observed post-departure Continue: HOST9's
connection admission rejection retains VM and prevents consumption/publication
of the surviving CLIENT's original ACK9; CLIENT waits the subsequently absent1.
Exact per-field liveness subresults and recovery after a future guard change
remain unvalidated. This does not establish every active-race disconnect path.
