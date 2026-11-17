# NET-4E12O — HOST Esc before Runtime8, N=3

## Conclusion and verdict

**MORE EVIDENCE REQUIRED.** The failure is localized before the first Runtime8
barrier and before native pause/menu activation. HOST stops making observable
progress in its pre-barrier coordination send and EA input reception. Both
CLIENTS continue executing native coordination and sending data. HOST browser
reception and timer callbacks continue, while HOST native TCP consumption and
world/render work stop.

**A regression caused by the HOST11/HOST10 admission decisions is not
demonstrated:** neither scope has been invoked. Their predicates and handoff
code have not executed. However, NET-4E12N also wraps existing observation
checkpoints and changes instrumentation/code layout; absence of those scopes
is not proof that N has zero influence on timing/interleaving.

The strongest unresolved mechanism is the pre-existing opposite-order native
critical-section dependency already identified in
[NET-4E11](net4e11-post-continue-freeze-audit.md). This capture has a closely
matching **pre-Runtime8** signature, now on the first attempted pause rather
than after several Continue cycles. Actual critical-section owners, waiters
and deep blocking PCs are still missing. Static lock order and matching symptoms
are insufficient to declare the same root cause, a FIFO defect or an N-specific
regression. No rollback, new admission or functional patch is justified yet.

## Original logs, identities and clocks

All three newly supplied logs were read completely, without substituting an old
capture. Copies and analysis are retained privately in
`local/net4e12o-review-v1/`. The local macOS Downloads restriction required the
authorized read path; no browser was opened.

| Label | Original suffix | Native identity | Bytes / lines | SHA256 |
|---|---|---|---|---|
| H | `browser-log-3.txt` | HOST, local machine0 | 1305372 /914 | `99fa6d0df84c05b0de3b42d08efb65fd65bfc9ced95a0042ec3276cbdc17becc` |
| C1 | `browser-log-2.txt` | CLIENT, local machine1 | 1181191 /931 | `582c1cfc4b0e7b379ad7dd8b9238eb6f2b78f12a0181f81a321bc21c538046a7` |
| C2 | `browser-log.txt` | CLIENT, local machine2 | 1038670 /920 | `4c1b1a4cd4143abb0d46933f9099d2bf9ffeefd45072f851b6e1383fcfbbe7ce` |

Identity comes from `net2a-lobby-final.latestState.state`:
`host/localMachine/machineCount = 1/0/3, 0/1/3, 0/2/3` respectively,
with native participants host/P1/P2 and common session hash2223016501. No
native withdrawal is demonstrated. HOST stream65580 corresponds to C1 and65581
to C2: HOST final TX bytes/hashes14917/1762581843 and14378/351146352 equal the
respective CLIENT RX bytes/hashes, both fully consumed.

Times below are UTC coordinates of embedded local monotonic samples. They are
not globally calibrated submillisecond ordering or network-latency measurements.
`net2b-transition.threads.latest` is the last **selected checkpoint**, not the
current blocked instruction. Final exports preserve cached measurements:
H final publication13:34:36.008 contains transition snapshot13:34:33.381;
C1 publication33.956 contains snapshot31.091; C2 publication32.187 contains
snapshot28.274. Individual H thread checkpoints are older still.

## Chronology and first missing progress

| Measured point | HOST | CLIENT1 | CLIENT2 |
|---|---|---|---|
| Loading complete | Both Start barriers, resource IDs15–17/23–25,31, configuration3/4 and inputs5/6 complete | Same original sequence | Same original sequence |
| Last input initialization return | Native barrier6 at13:34:15.718 |15.717|15.718|
| Countdown observation | Observer reason1→2 at15.72274 |15.72156|15.72286|
| Active observation | Reason2→0 at24.07638 |24.09496|24.09950|
| Native coordination trigger | `4c55a0(EAX=1)` at26.286, immediately followed by broadcast-send entry `4a60e0`, length12 | Later fresh `4c55a0(EAX=0)` polls | Later fresh `4c55a0(EAX=0)` polls |
| HOST input callback at the divergence | Receiver135846576 at`4a645e`, ECX6, peer pointer`7a22e8`, at26.286 | Last inbound data consumed; receives no further HOST bytes | Same pattern |
| Subsequent native progress | Main and two active receiver selected checkpoints stop updating | Main poll31.085, native clock8531; outbound send checkpoints continue | Main poll28.241, native clock7854; outbound send checkpoints continue |
| First Runtime8 / menu | No instrumented Runtime8 call, callback, ACK or native pause activation | None | None |

The direct native trigger is stronger evidence than a mere browser focus
change: H's immediately preceding26.269 poll had EAX0, followed by EAX1 at
26.286. It agrees with the user's Esc observation and the audited original
coordination path. **The physical Esc, SDL and DirectInput stage timestamps are
not captured.** Existing `pauseaudit::key` only records while observer reason3
(`src/lib/pauseaudit.cpp:29,41`); reason3 never appears in this session. Zero key
records/drop counts do not prove a lost key or absence of a keypress. HOST stays
focused with held-key count0 at the five-second samples; a completed short Esc
press can fall between them.

All machines finish with `calls=12, scopeExits=12`, zero barrier diagnostic
drops, Runtime8 counters0, E2B sequence0/drops0 and no retained events. New N
operations11/10 also have calls/exits/handoffs/callbacks/publications/
consumptions/returns0 and sequence0. Together with the selected native paths,
this places the missing progress before the first observed runtime barrier;
it is not evidence of a Runtime8 admission rejection or a missing retained
Runtime8 event. Quit Race and Restart were not reached.

`pause-admission.phase`1/2/0 are **observer reasons** outside/countdown/active,
not EA barrier IDs. Their transition2→0 is not a pause or menu return.
Native transition `phase=3` is the EA session state, a separate field.

### Exact HOST last selected states

All three relevant records are at13:34:26.286, with separate threads:

| Thread / guest entry | Selected PC and registers | VM at that checkpoint |
|---|---|---|
|7782016 /`4f7fa0` main|`4a60e0`; EAX0, EDX17947916, EBX12, EBP17947928, ESP17947912, ESI1|Own VM, depth1, waiting1, hold0ms|
|135846576 /`4df730` receiver|`4a645e`; EAX8004328 (`7a22e8`), ECX6, EBX6, EDX18485208|Own VM, depth1, waiting0, hold0.020ms|
|122374656 /`4df730` worker|`4a60e0`; EAX0, EDX60116860, EBX33, EBP60116896, ESI7979832|Own VM, depth1, waiting1, hold0ms|

These snapshots do **not** prove continued ownership after entering deeper
code. The other receiver's old33.798 checkpoint (`4f6a1e`) is not a new final
failure. Transport stage4/wake==readmission records are last completed waits,
not a live report that every receiver is currently running or awaiting VM.

H final `dispatchKinds[6]=547`; type8 dispatch count0 in all three exports.
There is no observed processing of a new pre-barrier coordination type8 on the
CLIENTS. H's length12 send entry does not establish whether no, one or both
connections actually received that payload before the deeper stop.

## TCP, simulation, presentation and VM evidence

HOST fresh TCP snapshots (H886/897/906):

| Publication |65580 RX / consumed / queued / recvCalls|65581 RX / consumed / queued / recvCalls|HOST type6 dispatch count|
|---|---|---|---:|
|13:34:23.380|2284 /2276 /8 /729|2026 /2026 /0 /669|431|
|13:34:28.381|3460 /2820 /640 /935|3106 /2402 /704 /810|547|
|13:34:33.381|4740 /2820 /1920 /935|4400 /2402 /1998 /810|547|

Receive checks/peeks also stop changing between the last two snapshots, while
fresh JS reception grows by1280 and1294 bytes. Queues remain below transport
limits; state5/error0/dead0. No connection-loss or queue-overflow evidence
explains the stop. The queued bytes cannot be called ACK8/11/10: no corresponding
new type4 exchange is observed and queue heads are not captured.

C1 TX increases2772→4156 between26.091 and31.091; its entire HOST RX14917 is
consumed and queue0. C2's last snapshot has TX3082, HOST RX14378 consumed and
queue0. Its earlier23.274 partial-frame queue35 drains by28.274. Do not compare
these differently timed final CLIENT TX and HOST RX totals as packet loss.
Both CLIENT receiver-wait records end at stage2 (transport wait); their main
threads still acquire VM and run native coordination polls.

Actual exchanged graphical/world aggregates:

| Machine / complete reported interval end | Present operations | World-update entries | Timer dispatches |
|---|---:|---:|---:|
|H13:34:23.378|296|296|593|
|H28.379|163|163|687|
|H33.380|**0**|**0**|**640**|
|C1 26.090|276|278|480|
|C1 31.090|13|14|691|
|C2 28.273|169|170|534|

Only H has a complete late zero-work interval in these downloads. The CLIENT
final windows contain residual earlier work; a second complete zero interval
was not recorded and must not be invented. Fresh CLIENT coordination polls do
not themselves count as world simulation. Timer scopes surround the original
`runThread` call (`src/lib/timer.cpp:111–126`), and many VM acquisitions complete;
this is not a globally stopped WASM process.

In H's late zero-work interval VM wait max0.100ms/hold max0.260ms,3200 completed
wait samples, ownerHost0 at the passive pause snapshot. There is **no measured
multi-second global VM hold** like the earlier barrier deadlocks. At the earlier
send/callback checkpoints depth1 and contenders were ordinary instantaneous
values, not proof of a seven-second hold. Overlapping waits are not summed.
A specific thread's later wait object remains unknown.

Race-clock samples in the final downloads are stale: H last sample21.95368,
C1 23.21462, C2 23.39490, all still reason2/countdown. Later reason0 transitions
are independently recorded. Repeated publication of those clock samples neither
proves a frozen native clock nor validates real-time simulation for the final
segment. Fresh CLIENT native-clock observations continue, e.g. C1 7839→8531.
No fatal WASM/abort/WebGL/socket-reset diagnosis is recorded at the divergence.

## Exact L→N code and packaging comparison

Compared the actual L/N staged manifests, both generated profiles and the
pre-N source hash snapshot. Same configuration and identical native `.data`
package. Common renderer, FIFO/runtime, transport, Runtime8/HOST9/HOST1 and
retirement policy source hashes match. The53-member core archives differ only
in `webdiagnostics.cpp.o`, whose build-information header changes with the
build ID. No other core object differs.

| Difference | Effect before HOST11/10 |
|---|---|
|`admission.h` / exact two callsite scopes|Selected only at`4c594c(20,11,action3)` or`4c58cc(20,10,action2)`, HOST/N3. Neither invocation occurs here. With no N scope, pending admission delegates immediately to the same C chain; no changed Runtime8 decision.|
|`.27.cpp` observation wrapper|Existing C hooks, including send entry`4a60e0`, now call N, which delegates C once then its own observer. It also wraps the two barrier pending hooks. Original instructions unchanged.|
|`.30.cpp` observation / scopes|Same wrapper replacement at existing pause/Continue checkpoints, two scoped CALL insertions, and continuation witness`4c58d1`. No change to`4c55a0`'s original instructions or Runtime8 scope.|
|`observeOnly` inactive path|Calls `executionContextHeld` then exits when `watching==nullptr`. No N event, publication lock, callback classification or handoff in that path.|
|`guest.cpp`|Opt-in include and combined bounded snapshot export; no transport logic changed.|
|CMake / launcher / staging|Default-OFF opt-in/profile verification, preview notice and provenance. No keyboard-handler or native-data change.|
|New component builders/tests|Test targets only; not the game coordinator or world.|

Removing only the enumerated N integration insertions reconstructs the exact
pre-N SHA256 of all four preexisting edited files. Only generated units27/30
change; reversing their explicit wrappers reconstructs L. The same source
checks underpin this audit; no fresh game build or race was run.

An important qualification: `executionContextHeld` calls
`MemMap::containsRange` (`winapp.cpp:385`, `memmap.cpp:197`), which uses the
existing map lock, followed by the VM-owner check. Therefore the extra inactive
observation check is **not zero-cost or literally lock-free**. This is an
indirect difference that could perturb timing. No log shows a stall in that
map lock or the N snapshot/publication path. It cannot be declared the cause,
nor can source equivalence prove identical scheduling. Avoid both attributing
the freeze to HOST11/10 and falsely exonerating every N instrumentation effect.

## Original binary audit and competing mechanisms

Fresh PE/Capstone verification matched **3207 instruction encodings in34 whole
functions**, pinned Modern PE SHA256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Relevant N-profile source anchors:

| Function / file:line | Verified role |
|---|---|
|`48f7b0`, baseline`.23.cpp:21736`|Original input ring/action rising-edge test; not a WM keycode.|
|`4c4e40`,`.30.cpp:27300`; `4c4de0`:27140|World calls coordination wrapper through`4c4fb9`/`4c52d4`; wrapper can test action1/1 at`4c4e1b` and calls`4c55a0` at`4c4e20`.|
|`4c55a0`,`.30.cpp:29307`|Host enters input CS referenced by`[7d36d8]` at`4c564a`; selects target, broadcasts12-byte type8 coordination at`4c566d`, leaves CS at`4c5679`. Only after target/consumed-input conditions does it invoke type4 Runtime8 at`4c56c7`.|
|`4c4d80`,`.30.cpp:27039`|Native pause activation follows successful coordination; no activation witness in this capture.|
|`4a60e0`,`.27.cpp:10271`|Broadcast/send entry. H EDX=EBP−12/EBX12/ESI1 strongly matches`4c566d`; parent callsite/body/deep return are not explicitly captured.|
|`4a6440`,`.27.cpp:11227`|Callback dispatch at`4a645e`; original table slot6 is`4c61e0`.|
|`4c61e0`,`.30.cpp:32891`|Original input6 callback, Client-Server branch enters input CS at`4c624b`, calls input routing and leaves at`4c6267`.|
|`4c60c0`,`.30.cpp:32543`|Input aggregation path can broadcast33 bytes at`4c61ce`, EDX=EBP−36. Matches the other H worker's register shape; parent identity still inferred.|
|`4f6640`,`.42.cpp:6928`|Receiver holds TCP CS`[564480]` across callback`4f6746`; native consume follows at`4f6769`.|
|`4f7030`,`.42.cpp:9588`|Framed TCP send enters the same TCP CS at`4f709a`; actual selected provider/method at freeze is not recorded.|

The concrete candidate cycle remains:

```text
HOST coordination: input CS [7d36d8] held → send → TCP CS [564480]
HOST receiver:     TCP CS [564480] held → callback6 → input CS [7d36d8]
```

`EnterCriticalSection` releases VM before acquiring the CS and readmits VM
afterward (`src/lib/winapi/kernel32.cpp:211`). Such a CS wait can coexist with
fresh timers/VM activity. Values stored at the two native addresses identify
objects; their live generations, owners, recursion, waits and deep PCs are
absent. A send/provider wait, map-lock wait or another native dependency cannot
be excluded by these selected entry records. **The cycle is a ranked hypothesis,
not a demonstrated deadlock or authorization to change lock ordering.**

## Baselines and classification

- L's Safari logs examined in M show successful Runtime8 and native pause
  activation before the later menu-action blocks. That validates those L
  executions, not every first-pause interleaving or every session.
- Stable N2 previously completed Esc/Continue through its audited8/9/1 routes.
  No fresh matched N2 or L execution accompanies these N3 logs; no A/B conclusion
  about failure frequency or N-specific causality is available.
- E11, before N existed, already showed HOST's12-byte coordination send,
  receiver callback6, stopped native RX/world/render work, continued timers,
  and continued CLIENT polls. This establishes a **pre-existing failure signature**,
  not proof that its unobserved lock cause is identical to O.
- The final blocked actions here are neither Finish7, HOST11, HOST10, HOST9 nor
  HOST1; broadening their admission or Runtime8 would not address the observed
  first missing progress. A render-only or key-only explanation is insufficient
  for the combined HOST world and native RX-consumption stop.

## Minimal next evidence, no implementation in O

A narrow passive follow-up should capture the **first pre-Runtime8 trigger and
its two critical-section boundaries**, rather than another general barrier log:

1. Record bounded Esc down/up delivery counters/events through existing
   browser/SDL/Win32/DirectInput boundaries during reason0/countdown too; retain
   the first native`4c55a0(EAX=1)` with entry/return and explicit caller context.
   Do not change dispatch, capture keys, synthesize input or add polling.
2. At the original`4c566d` send record its explicit callsite, actual bounded
   type/subtype/length and target, selected send/provider/stream, and entry/return.
   At original callback6 record peer and entry/return. Preserve live per-thread
   stages independently of event-ring retention, plus the33-byte worker's path.
3. For only CS objects resolved from`[7d36d8]` and`[564480]`, record observed
   identity/generation, acquire attempt/success/release, owner/recursion and
   current waiter stage before VM release, CS lock, and FIFO VM readmission.
   Use passive atomic witnesses; do not wait on a held CS to inspect its metadata.
   Distinguish these from the VM owner and from optional map-lock wait evidence.
4. Publish a bounded coherent copy of native coordination/target, pause/input
   disabled, original consumed/produced cursors and fresh native clock at
   already-owning timer/callback/world boundaries. Include sample ages and
   overwrite/drop counts. No new timer, retry, sleep, VM acquisition or sync.
5. Keep download guest-independent, preserve current wait slots and bounded
   original message headers. If matched L/N diagnosis is later authorized, use
   the same preparation and record failures as well as successes; it cannot
   retrospectively prove this session's cause.

Acceptance for a functional proposal requires either the actual owner/wait
cycle with original send/callback identities, or a different first blocking
instruction proven by these witnesses. Merely reproducing12/12, no Runtime8,
a black/frozen frame or another successful rerun is insufficient. Full-world
Esc remains outside the legitimate headless component coverage; no synthetic
race reproduction or new test result is claimed here.

## Scope and integrity

Only this report was added to nonignored project files. Parsing, source/object
comparison, PE byte verification and hash/integrity checks used private new
analysis files. No production, admission, renderer, input, protocol, clock,
configuration or save change; no build, preview, browser, race, cleanup,
staging, commit or push.

The114 protected artifacts, eight foreign files and earlier preview artifacts,
including L and N, were checked against retained hashes. Preexisting project
files remain unchanged from the O entry snapshot. Detailed private evidence:
`manifest-comparison.json`, `integration-diffs.json`, `code-isolation.json`,
`translated-diff-summary.json`, per-machine parsed events, native audit and
integrity results under `local/net4e12o-review-v1/`.
