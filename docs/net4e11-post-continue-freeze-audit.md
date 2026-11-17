# NET-4E11 — Freeze after repeated three-player Continue

## Conclusion

**Five complete native pause/Continue cycles are demonstrated on all three
machines. The final failure is later than the last Continue return.** World
updates and graphical submission/presentation stop, while timer callbacks,
VM admission and browser-side TCP reception continue. The retained evidence
therefore does not support another blocked HOST1/CLIENT1 barrier or a global
VM starvation diagnosis.

The first localized divergence is on HOST: after returning to racing, its native
receiver stops consuming TCP near a type6 input callback, and its main thread's
last selected checkpoint is a 12-byte broadcast send. CLIENTS continue sending
but receive no additional HOST traffic, poll the native coordination path, and
stop advancing the world/rendering.

**The final blocking instruction and lock ownership are not captured.** Native
code exposes a concrete opposite-order critical-section dependency consistent
with these observations, but the snapshots do not prove that those two locks
are actually held/waited in the failed execution. No speculative patch or new
admission is justified. NET-4E12 should capture those specific wait/owner and
pre-Runtime8 coordination boundaries, not replay another generic HOST1 audit.

No game execution, new instrumentation, functional modification or preview was
performed. Music continuing is a user observation, not evidence that simulation
or graphical frames continued.

## Inputs and identities

All three supplied files were available, read completely and copied unchanged
to ignored `local/net4e11-review-v1/`. No earlier capture was substituted.
Native `machine/host/machines` fields and stable membership identify:

| Label | File suffix | Actual identity | Bytes / lines | SHA-256 |
| --- | --- | --- | --- | --- |
|H|`browser-log-6.txt`|HOST machine0, N3|7417709 /1372|`edd0d5acd80a4353444b499a3e4a8fb1fbb5d33663a6fe6404b6da22228c5ceb`|
|C1|`browser-log-5.txt`|CLIENT machine1, N3|5917451 /1365|`42dabb2b97ed30ad3b085dd344f792b537c9ceb0f9e82464e646889baa8c858a`|
|C2|`browser-log-4.txt`|CLIENT machine2, N3|5627191 /1342|`7107abc7c3f6f45884fd9a941ce7f63e413d5529d33bf40c26a6da47219df754`|

Build is `nfs3-net4e10-ready-atomic-preview-20261115T022620Z`; one race session
with membership `[0,1,2,-1,-1,-1,-1,-1]`. H/C1/C2 line references below refer to
the supplied original files. Host stream65551 maps to C1 stream4, and65552 to
C2 stream4: HOST TX totals/hashes34796/1643298069 and34243/2565027437 match those
CLIENT RX directions respectively. Do not equate differently timed final RX/TX
totals to packet loss. Runtime thread numbers recurring across browsers are
separate per-instance identities, not shared VM ownership.

All displayed times are UTC from the logs. Native event times are embedded local
monotonic measurements; common phase/cursor/ACK sequences match cycles across
instances. Millisecond cross-Safari differences are not measured network latency
or a calibrated global instruction order.

## Retention and counter semantics

The files include an earlier Download summary during the third pause (19/19
scopes), and a later summary after the freeze (27/27). These are publications
inside the same session, not 54 operations or two separate races.

Console limits are96 E2B/E4 events and64 E6/E8 events. E2B/E4 rings retain192;
E6/E8 retain128. Deduplicating each layer by its own sequence and combining
console with periodic/final snapshots recovers **complete sequences**:

| Layer | H | C1 | C2 |
| --- | ---: | ---: | ---: |
|Runtime8 / world E2B|1–240|1–149|1–147|
|Continue E4|1–178|1–100|1–100|
|Phase1 E6|1–50|1–75|1–77|
|HOST1 E8|1–52|No HOST scope|No HOST scope|

Repeated console/ring copies agree; dedicated drops0. Final H E2B alone loses
its first48 records, but earlier console/snapshots recover them. Thus reaching
the console cap does not establish a missing native return. The separate
pause-key ring is incomplete on H after turnover (201 distinct records recovered
of217); its zero diagnostic-drop counter does not imply zero ring overwrite.
It is not used to invent missing physical Esc/key timestamps.

Barrier/admission counters are cumulative; performance, GL and timer metrics
are exchanged interval aggregates. Transition thread snapshots represent the
**last selected checkpoint**, not live PCs. Race-clock publications can repeat
an old sample. `pause-admission.phase=3` means paused, whereas native
`transition.phase=3` is the EA session state; these are different fields.

## Common chronology and completed contracts

Initial native race Loading completes. There are 12 barrier calls/exits before
pause coordination, then five cycles × three calls (8,9,1), yielding27/27.
Each cycle agrees on its original consumed input cursor:

| Cycle / cursor | H native pause → world return | C1 native pause → world return | C2 native pause → world return |
| --- | --- | --- | --- |
|1 /359|02:46:05.319 →08.356|02:46:05.314 →08.351|02:46:05.318 →08.352|
|2 /406|02:46:10.000 →12.727|02:46:09.996 →12.722|02:46:09.997 →12.721|
|3 /482|02:46:15.375 →52.864|02:46:15.372 →52.862|02:46:15.374 →52.862|
|4 /519|02:46:54.205 →56.171|02:46:54.202 →56.168|02:46:54.204 →56.168|
|5 /582|02:46:58.371 →02:47:00.452|02:46:58.366 →02:47:00.447|02:46:58.370 →02:47:00.447|

These are native activation/return timestamps, not all physical Esc events.
The third long pause is followed by actual successful resumption; its stationary
race-clock values are not the final freeze. Controls recorded while paused
include H Esc through stages10–15 before cycle3 resumes, C1 Enter through those
stages before cycle4 resumes, and C2 Enter before cycle5 resumes. Do not assume
all five Continue actions were clicked on HOST.

Final cycle detail, recovered from E2B/E4/E6/E8:

| Step | H | C1 | C2 |
| --- | --- | --- | --- |
|Runtime8|Original8 consumed/returned, then pause58.371|Original request8/reply/return, pause58.366|Original request8/reply/return, pause58.370|
|Continue9 call|02:47:00.439, `4c588d`|00.443, `4c59f0`|00.440, `4c59f0`|
|Continue1 call|00.444, `4c58af`|00.445, `4c5a0c`|00.442, `4c5a0c`|
|Actual phase1 return|00.451, `4c58b4`|00.447, `4c5a11`|00.447, `4c5a11`|
|Flags cleared/world|00.452, `4c4c37/4c48d0`|00.447, same native paths|00.447, same native paths|

H1317, C1 1299 and C2 1276 retain the latest world marker. Each shows
pause0/inputDisabled0, target0/pendingCoordination0, consumed cursor582. Earlier
cycles also return via original flags/world paths; no state was forced.

Final cumulative facts:

- Runtime8 calls/exits/native returns5 in each instance. H receives/publishes/
  consumes five ACK8 from **each** peer; CLIENTS each consume/reply five times.
- HOST9 and CLIENT9 calls/exits/native returns5. H publishes/consumes ACK9
  `[0,5,5,0,0,0,0,0]`.
- HOST1 calls/exits/native returns5. H E6 ACK1 publication/consumption is also
  `[0,5,5,0,0,0,0,0]`; both CLIENT1 paths each have five callback/request/
  consume/reply/epilogue/return events. Per-cycle checks find exactly one ACK9
  and ACK1 publication/consumption per peer within that cycle's native scope.
- Timeout/inactive-peer/cancel exit counters0; general barrier drops0. Legacy
  `runtime8.handoffs=0` is not evidence of no handoff: the experimental E2B
  admission records H423/C1 6/C2 3. HOST9 records324, CLIENT1 records210/183,
  HOST1 records77. Normal no-contender/satisfied/metadata rejections are guard
  decisions, not protocol failures. Retained HOST1 release records have verified
  HOST9/reset provenance.

This supports the five observed cycles and their actual ACK/return contracts,
not universal pause acceptance for every N/configuration. There is no remaining
in-flight instrumented type4 barrier in these final totals; an earlier or later
**pre-barrier** coordination wait is still possible.

## Progress after the last Continue and the first divergence

Fresh graphical intervals demonstrate real work after02:47:00.452. For example,
H's interval ending02:47:08.067 has307 world-update entries/306 presentations;
C1's ending08.734 has307/303. C2's ending10.831 still contains270/268. These are
backend presentation requests/operations, not certified unique visible frames.
They exclude an immediate failure to leave the last Continue scope.

The last selected H main checkpoint is at **02:47:10.33178**, `4a60e0`, about
9.879 seconds after its last world-return marker. Registers are EAX0, EBX12,
EDX17947916, EBP17947928, ESP17947912, ESI1. At10.33282 receiver thread135790144
(entry`4df730`) reaches `4a645e`, ECX6, source connection`7a22e8` (C1).
Its selected snapshot and H main's selected snapshot then cease updating.
These are last **observed** entry/call checkpoints, not demonstrated final
blocking instructions or proof that they execute no deeper code.

H's actual TCP snapshots continue publishing:

| H publication / line | Stream65551 queued / consumed / recvCalls | Stream65552 queued / consumed / recvCalls |
| --- | --- | --- |
|02:47:08.068 /1327|0 /6914 /2475|0 /5440 /1956|
|02:47:13.068 /1337|784 /7442 /2675|928 /5872 /2118|
|02:47:18.068 /1346|2064 /7442 /2675|2208 /5872 /2118|
|02:47:23.068 /1355|3344 /7442 /2675|3488 /5872 /2118|
|02:47:28.069 /1364|4624 /7442 /2675|4768 /5872 /2118|

Native consumption/peeks stop while fresh browser reception grows on **both**
streams. The receive queues are below the64KiB adapter window, errors0/dead0;
this is not a measured queue-overflow/reset. The first stream's two-peek pattern
and selected callback6 are consistent with a frame in flight before consume,
but its exact queued head/body is not captured. These queues are not mislabeled
ACK1; the five ACK1 exchanges already completed.

C1 consumes HOST's34796 bytes by13.735 and C2 its34243 bytes by10.833; their
queues remain0 and these RX/consume totals stop increasing. Their own TX totals
continue growing. Their receiver witnesses end stage2 (transport wait), not
stage3 (woken but blocked on VM). H's last transport-wait witness is stage4 with
wake/readmission5134/5134; that describes completed transport waits, not current
ownership inside a later EA callback.

All three then have three complete zero-work windows:

| Machine | Fresh interval ends | World / presents / GL requests | Completed timer callbacks each window | VM-wait maximums |
| --- | --- | --- | --- | --- |
|H|02:47:18.067,23.067,28.067|0 /0 /0|640,640,640|0.060,0.060,0.080ms|
|C1|02:47:18.734,23.734,28.734|0 /0 /0|640,640,640|0.320,2.060,3.939ms|
|C2|02:47:15.832,20.832,25.832|0 /0 /0|640,640,640|0.780,5.860,7.880ms|

TimerCallback's scope completes after `runThread` returns
(`src/lib/timer.cpp:111–126`); these are not merely queued timer notifications.
Fresh `pause-admission` samples are phase0 with owner0 in the late snapshots.
There is no measured multi-second VM hold/long-wait signature like the earlier
barrier deadlocks. Wait/hold metrics overlap across threads and are not summed.

CLIENT main checkpoints remain fresh at `4c55a0(EAX0)`, with native128Hz clock
increments of640 between successive five-second snapshots: C1 18153→18793→
19433→20073, C2 15661→16301→16941→17581. This proves original native clock
progress in those CLIENT observations despite no world/render progress. H's
native clock18316 belongs to its stale10.332 snapshot and must **not** be called
a frozen live clock at28 seconds. Its timer completions show runtime progress;
a fresh H native-counter sample is absent.

Race-clock samples also become stale: latest H sample09.018/ticks1688,
C1 09.374/ticks1706, C2 09.461/ticks1710. Repeated publication at later wall times
is not a fresh active-race/tick observation. Independent exchanged world/render
counters, not these repeated samples or music, demonstrate the final stop.

H remains gameFocused=true; `heldKeyCount` changes0→1→0 after graphical work
stops (H1332/1341/1350). That is browser-side input evidence only. The existing
stages10–15 diagnostics cover selected keys **only during pause phase3**
(`src/lib/pauseaudit.cpp:41–44`); they cannot establish active-race SDL/DirectInput
consumption after this phase0 failure. CLIENT windows are unfocused then, but
lack of foreground keyboard input cannot explain the focused H world/receiver
stop by itself. No fatal WASM/abort/socket-reset diagnostic is recorded in the
late segment; absence of such a log does not identify the missing wait.

## Original binary audit and constrained hypotheses

Fresh PE/Capstone verification matches3102 instruction encodings in31 whole
functions against pinned Modern executable SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
References below use `build/net4e8-host1-profile-v2`:

| Native address / source | Verified meaning |
| --- | --- |
|`4c5720`, `.30.cpp:29652`|Original Continue HOST9/1 and CLIENT9/1 branches. Call/actual-return sites remain `4c588d/5892`, `4c58af/58b4`, `4c59f0/59f5`, `4c5a0c/5a11`.|
|`4a6a10`, `4a6c40`|Original type4 barrier/ACK routing; matching words consumed natively. No evidence of a new final wait at `4a6ab0/4a6b87`.|
|`4c4e40`, `.30.cpp:27297`|Original world loop gates pending work, processes pause coordination, consumes inputs at `4c52f1→4c67a0`, then calls world `4c48d0`. A fresh `4c55a0` entry is not itself a simulation step.|
|`4c55a0`, `.30.cpp:29304`|Coordination before Runtime8: HOST enters critical section referenced by`[7d36d8]` at`4c564a`, sets target/request, broadcasts a12-byte type8 control at`4c566d`, leaves at`4c5679`; later checks consumed cursor/target before type4 barrier8 at`4c56c7`.|
|`4a60e0`, `.27.cpp:10268`|Send/broadcast entry. HOST EAX0 iterates live connections, through `4f5310→512770` and provider dispatch. Entry does not identify the eventual blocked subcall.|
|`4a6440/4a645e`, `.27.cpp:11223`|Native message dispatch indexes table`55ecbc` with ECX. PE table slot6 is exactly`4c61e0`. Current callback is input6, not type4 ACK1.|
|`4c61e0`, `.30.cpp:32880`|For Client-Server mode1, input6 callback enters `[7d36d8]` at`4c624b`, routes through `4c66a0`, leaves at`4c6267`.|
|`4f6640`, `.42.cpp:6928`|TCP receiver enters CS referenced by`[564480]` at`4f6665`, peeks, invokes EA callback at`4f6746`, and consumes afterward at`4f6769`; release is later. Thus it can hold this CS while the callback tries another.|
|`4f7030`, `.42.cpp:9588`|TCP framed-send operation enters `[564480]` at`4f709a` and sends at`4f70d6`, leaving via its original branches. Provider record`566e8c` contains send pointer`4f7030` at+8, installed through`4f7380/4f5130`; original dispatch fallback`5123b0` calls provider+8. Dynamic selected-method state at freeze is not captured.|
|`EnterCriticalSection`, runtime `kernel32.cpp:211–219`|Releases VM, locks the native `win32::Mutex`, then readmits VM. A guest thread can be blocked on another CS while VM itself stays free for timers. FIFO VM ownership is a separate contract.|

PE imports independently identify`5344b8=EnterCriticalSection` and
`534588=LeaveCriticalSection`. Values **stored at**`7d36d8` and`564480` identify
runtime critical-section objects; they are not themselves hardcoded object
handles, and their ownership/current waiters are missing from these logs.

### Leading, unproven mechanism

A native opposite-order path exists:

```text
HOST coordination: hold input CS [7d36d8] → broadcast/send → need TCP CS [564480]
HOST receiver:     hold TCP CS [564480] → input6 callback → need input CS [7d36d8]
```

The retained H main registers (length12, broadcast0, local buffer at EBP−12,
ESI1) fit `4c566d`'s pre-Runtime8 coordination send. A further pause request
could therefore have stopped **before** a sixth type4 barrier8 scope was entered,
without contradicting27/27 completed scopes. This is a specific hypothesis,
not proof of a sixth Esc, payload type8, live lock cycle or selected send method:
no parent-callsite identity,12-byte body, deep wait PC or CS owner graph is saved.
Other waits below send/callback remain possible. Static lock order alone must
not be presented as a Windows/native or port root cause.

The symptoms fit a HOST receiver/world dependency followed by CLIENT input
starvation, but per-player ring credit/availability and current coordination
fields are also absent. A raw queue count cannot prove what each input ring
expects. A render-only/canvas problem is insufficient as the whole explanation
because actual world update and native receive consumption stop as well; no
render-state or timing change is justified.

## NET-4E12 — minimum passive diagnostic proposal, no patch

Capture the unresolved **native coordination / critical-section boundary** only:

1. Explicit translated callsite provenance and entry/return for`4c55a0`, its
   pre-barrier send`4c566d`, `4a60e0` and the selected provider send. For the
   first pending post-Continue operation, record real message tag/subtype/length,
   mapped peer/stream and result. Copy only the bounded original header while
   guest memory is valid; no x86-return-address inference, pointer retained
   across unlock, full packet dumps or fabricated message.
2. Per-thread current wait-stage slots at the audited CS operations: before
   release of VM, before native CS lock, lock acquired, before/after VM
   readmission, and leave. Record native CS storage address, observed object
   generation/identity, owner/recursion, attempted lock, caller context and
   monotonic begin/last-progress. Keep these slots independently of ring
   turnover. Read VM metadata nonblockingly. Ordinary CS metadata must not be
   inspected by waiting on its already-held SDL mutex; use passive atomic
   acquisition/leave witnesses for the two audited objects.
3. At existing timer/world/callback boundaries **already owning VM**, publish
   a low-frequency coherent diagnostic snapshot: native clock`79c1a4`, world/
   race ticks, pause/input-disable, coordination`7d36c0/c8/cc`, consumed input
   `7d5714`, per-player producer/availability positions, current callback peer/
   tag and send/receive stages. Use native index/field contracts already audited.
   No new timer, VM acquisition, cursor write or synchronization opportunity.
4. Preserve existing fresh per-window world/presentation/timer counters and
   TCP queued/consumed/recv/peek totals with measurement/sample age. Aggregate
   key-delivery counts during active race too; retain only bounded relevant
   Esc/Continue/control transitions through the existing browser→SDL→Win32/
   DirectInput stages. The current pause-only key filter is insufficient.
5. Download must use cached, bounded snapshots without waiting for guest VM or
   a stuck CS. Coalesce hot-loop repetitions; preserve current in-flight waits
   plus a small event ring/drop/overwrite counts. No per-draw logs or invasive
   per-range timing. Main/runtime/guest heartbeats must remain separate.

A useful next capture can then prove or refute an actual two-owner cycle
(H main owns input/waits TCP; receiver owns TCP/waits input), identify another
concrete wait, or show missing input/ring progress without lock retention.
All five existing barrier/admission policies stay unchanged. Do not move lock
boundaries, add yields/ACKs, clear coordination, force input or change timeouts
based on the present hypothesis. Only if separately authorized, a temporary
preview would repeat the same three-player pause/Continue exercise and retain
all three complete logs; no markers or generic menu/performance comparison.

## Preservation and reproducibility

New nonignored file: this report only. Private parsers, per-cycle ACK checks,
complete recovered events, window/transport tables and PE/Capstone verification
are under `local/net4e11-review-v1/`; no logs are published. Whole-file hashes
and byte-identical copies are recorded in`logs.json`. Read-only checks verify
identities, complete recovered layer sequences, five natural returns per
phase, exact per-cycle ACK9/1 and the zero-render/fresh-timer intervals.

No production/admission/input/graphics/protocol/relay/clock source or saved data
is modified. No compilation, runtime/harness execution, Safari, preview,
cleanup, staging, commit or push. Baseline N=2 and existing builds/previews/main
URL remain intact. This audit neither resolves the final freeze nor treats
bounded diagnostic retention as a missing native operation.

Final hash verification: all 1,006 preexisting audited source/document files
are unchanged; all 114 protected artifacts and eight foreign files match their
recorded hashes. An additional 34 preview/probe artifacts also match. The only
new nonignored file is this report. `git diff --check` passes; the preexisting
working-tree changes remain pending and untouched.
