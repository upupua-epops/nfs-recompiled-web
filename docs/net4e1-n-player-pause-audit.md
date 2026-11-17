# NET-4E1 — Native Client-Server pause audit, N=2..8

## Conclusion and evidence boundary

**Updated after the ZIP follow-up:** HOST and native machine2 are demonstrated
stalled in Runtime8 with continuously retained main VMs; native machine1
completes Runtime8 and enters pause. The exact-two admission restriction is now
causally relevant. There is sufficient evidence for a Runtime8-only,
harness-first NET-4E2, but no new policy, complete Continue validation or successful
N-machine harness reproduction is claimed. See the ZIP section below.

References: [NET-4D5B](net4d5b-loading-vm-admission.md),
[NET-4D5B-C](net4d5b-final-readiness-preview.md),
[NET-2J](net2j-escape-runtime-diagnosis.md),
[NET-2K](net2k-runtime8-admission.md),
[NET-2L](net2l-continue-diagnosis.md),
[NET-2M](net2m-continue-admission.md),
[NET-2N](net2n-safari-continue-validation.md), and
[NET-2S](net2s-host-race-summary-barrier33.md).

## ZIP follow-up — causal evidence now available

This section supersedes the initial extract-only uncertainty and fragment request
retained below. **There is now sufficient evidence for a harness-first NET-4E2
focused on Runtime8 admission for N>2.** It is not evidence to modify Continue,
EA messages, FIFO, rendering, or other runtime barriers. No implementation,
new harness run, Safari run or preview is made in this follow-up.

### Provenance and parsing

The attached ZIP is read successfully:388964 bytes, SHA-256
`7a0ad6004e416a6fecef603fb302cf4ff42196df9f5299c7ce02279fee49cb9c`.
Only its two explicitly named members are read into an ignored review directory:

| Member | Bytes | SHA-256 |
| --- | ---: | --- |
|`NET-4E1-originales-tramos-finales.txt`|3445695|`ce0b0f189e16173b2f44a3ea8e3545a7d7cba63e8d3dad80eb6cb6b40bfa3164`|
|`NET-4E1-snapshots-participantes.txt`|5074|`5042b10c4b6ee64395f90d54fd42b2465cc3c5ce54d78b4fd74f579bdca66444`|

All319 original numbered lines in the requested ranges are parsed, including
full periodic JSON. The12 `*-final` lines contain a complete JSON object followed
by plain `fresh=false cachedForMs=...` annotations; these suffixes are retained,
not treated as malformed or omitted JSON. Each final transition/barrier object
is byte-equivalent as a parsed value to that instance's latest periodic object.
It is cached evidence, not a native read at the download click.

### Identities and successful Loading

The standalone participants file has a full HOST native-state snapshot at
H815, but its two CLIENT snapshots are only pending UI-row submissions. They
cannot identify the CLIENTS independently. The periodic barrier snapshots also
include **native readiness-bound `net4d3` membership**, which resolves the mapping:

| File label | Native machine / role before teardown | Native slots | HOST TCP stream mapping |
| --- | --- | --- | --- |
|HOST, log3|0 / HOST1|`[0,1,2,-1,-1,-1,-1,-1]`|Both links|
|CLIENT_A, log without suffix|2 / HOST0|Same|HOST65544 ↔ CLIENT socket4|
|CLIENT_B, log2|1 / HOST0|Same|HOST65543 ↔ CLIENT socket4|

Both mappings are independently corroborated by directional byte totals and
32-bit rolling hashes. This is stronger than filenames or relay role2; the
checksums are not raw packet dumps or a cryptographic byte-identity proof.
B's later native host flag1/session0 is a reset/teardown observation, not evidence
that it became the session HOST. Readiness-bound membership also must not be
presented as a fresh roster after that exit.

All three have one original return for each grouped Loading ID
`15,16,17,23,24,25,31,13,3,4,5,6`. HOST has exactly one ACK publication/consumption
from each peer1/2 for each. Together with the two readiness invocations this is
14 startup barriers per endpoint,28 matched HOST ACK consumptions, and no
recorded timeout/inactive/cancel branch in those completed waits. Last grouped
completion is6; original world-step milestone`4c48d0` and progressing pre-Esc
world timing are present. The freeze is **after successful startup**, not a
remaining Loading barrier. Legacy scope counts omit the new indexed i2 calls;
the new grouped counters supply that evidence.

### Native timeline after Escape

Use embedded native observation timestamps for ordering within an endpoint.
UTC below is their readable correspondence; small cross-instance gaps are not
claimed as calibrated network latencies. H/A/B line numbers refer to ZIP originals.

| Native time / record | Observed original execution |
| --- | --- |
|01:16:02.71294, HOST H931 retained events|`4c55a0` entered with EAX1; later entries have EAX0 while coordination progresses. This is the native trigger matching the user's HOST Escape report, not a physical SDL event timestamp.|
|02.71300, HOST H931 history|Original12-byte tag8 coordination broadcast; subsequent input cursors advance. The control payload is inferred from the native branch, not dumped here.|
|02.80002, HOST H931/H933|Authenticated caller`4c56c7` enters`4a6a10`, EAX30/EDX8/ECX853, and broadcasts type4 payload`04000800`. No Runtime8 callback/ACK/return later executes at HOST.|
|02.81610–.81614, CLIENT_B B947/B949|Original`4a6c40` callback enters and publishes request8 at`4a6ccd` **before its main thread enters the barrier**.|
|02.81682, CLIENT_A A946/A948|Original`4a6c40` callback enters with raw type4 payload`04000800`, but does **not** reach request publication. Main`4c55a0` then runs, and enters the barrier at02.81684 with request229c still0.|
|02.81724–.81738, CLIENT_B B947/B949|Main enters `(30,8)` with request8 already present, consumes it, executes original reply at`4a6c33`, reaches return`4a6c38` and exits the Runtime8 scope once. All Runtime8 handoff counts remain0.|
|02.81738–.81746, B949 history|Original post8 steps`4c56cc`, `4c56dd`, `4c56ef` execute, then`4c4dc4` witnesses `nativePause=1`, target/pending cleared and consumed input cursor853. B has actually passed the extra post8 callback-pump wait and entered native pause.|
|From H931 / A946 onward|HOST and A repeatedly sample pending8 with growing continuous main VM holds, frozen native clocks and queued contenders. B continues presenting pause frames.|

This is an observed order-dependent divergence: B's callback publishes before
barrier entry; A's starts but remains unfinished when the main thread enters.
It is incorrect to describe A as never having entered its EA callback.

### Exact wait/ownership evidence

| Endpoint / latest native sample | Pending PC / peer | Native128Hz clock / deadline | VM owner / depth / contenders | Current hold |
| --- | --- | --- | --- | ---: |
|HOST H986,01:16:33.20414|`4a6ab0`, expected8, **ESI1**|10782 /14622|main7563840, entry`4f7fa0`,1 /3|30403.90ms|
|A A982,01:16:26.48940|`4a6b87`, expected8|9855 /13695|main7563840, entry`4f7fa0`,1 /3|23672.58ms|

Different instances reuse the numerical thread ID; their mutexes remain separate.
Both deadlines equal clock +`30<<7`. HOST clock10782 stays fixed across H931–986;
A clock9855 stays fixed across A946–982. Holds grow from410.28ms to30403.90ms
(HOST) and3628.06ms to23672.58ms (A), with no phase8 native return. Requests,
ACK slots and gates remain zero; native session3 and cancellation0 persist.
No timeout/removal/cancel escape is observed in these waits. The native timer
also needs VM, explaining why the original deadline cannot resolve the stall.
Hold/wait durations across threads/instances are not summed.

HOST receiver thread139287232, original entry`4df730`, has transport stage3:
wakes3726/readmissions3725. It has woken and is waiting to reacquire VM; main
holds it. A's receiver131495936 has a last transport marker at stage4 with equal
wake/readmission counts. That marker predates its **in-flight callback** and is
not proof it can currently execute. Its exact OS instruction/native critical
section ownership is not sampled; do not invent a stage3 marker for A.

The code explains the in-flight case. CLIENT publication at`4a6cc7` follows
`EnterCriticalSection` at`4a6cbd`. HOST callback has the analogous entry at
`4a6c5b`. `src/lib/winapi/kernel32.cpp:211–219` **unconditionally releases VM,
locks the original critical section, then readmits VM**. Thus even a callback
that has already entered can require another VM admission before publishing.
The logs locate A between callback entry and publication; they do not distinguish
its exact critical-section lock instruction from the subsequent VM reacquisition.
Either needs progress that the continuously retained main VM prevents.

The stable helper rejects these scopes at machine-count3 (and supports only
HOST peer ESI1). NET-4D5B delegates runtime calls unchanged; no grouped rule can
intervene. Runtime8 records exactly one call/zero handoffs/zero returns at HOST
and A. FIFO has no opportunity to serve queued receivers while ownership is
never released: this is **VM retention at the authenticated Runtime8 wait**, not
a demonstrated FIFO ordering bug or a rendering failure.

### Bytes, ACKs and the asymmetric successful CLIENT

* A socket4: RX33221, consumed33215, **queued6**, hash1182073210. Its HOST link
 65544 has TX33221 with the same hash. A TX5970/hash2938589198 equals HOST RX5970/
 consumed5970. Raw callback payload`04000800`, not length6 alone, identifies the
 request being processed.
* Original native receive`4f6640` (`nfs3hp.42.cpp:6923`) peeks header/full frame at
 `4f667a/4f66fb`, calls the real callback at`4f6746`, then consumes at`4f6769`.
 Its111 instruction encodings were independently rechecked/decoded in this
 follow-up. A frame may therefore remain queued **while its original callback
 is already running**. This is not evidence of a second request or a failed recv.
* B consumes/replies8 and returns once; the native post-call confirms its reply
 function returned. Its established socket4 prefix matches HOST65543 in both
 directions. At B986/H967: B RX33627/hash3243263479 equals HOST TX; B TX7010/
 hash447516952 equals HOST RX. HOST has consumed only6828, leaving182 bytes.
 The first stalled HOST sample already has14 queued; later it grows to196.
 Original reply8 and subsequent B traffic follow that mapped stream, but no raw
 queue dump identifies each unread frame or its offset. **Do not label the14,
 182 or196 bytes as a single ACK8**, or assert the ACK is the first unread frame.
* HOST is still waiting peer1 (B), with zero Runtime8 callback/ACK publication/
 consumption. It has not advanced its native loop to peer2 (A). A has not
 consumed/published request8 or sent its reply; B's reply cannot substitute for A.

The packet/consumer boundary is now constrained: both requests reach the CLIENT
transport; B completes publication/consumption/reply; A stalls before publication;
HOST has unconsumed data on B's link and a receiver waiting for VM. There is no
observed Ready failure, closed/error socket or transport-wide outage at the
initial stall. A raw HOST packet capture would refine individual queued frame
composition, **but is not needed to identify the VM admission defect**.

### Continue, rendering and later exit

All captured inherited Continue9/1 call/exit/return counters remain **zero on all
three endpoints**. There is no evidence of an entered Continue barrier, nor a
reason to diagnose this freeze as the NET-2L/M resume problem. This does not
prove whether a user attempted a Continue input that never reached that code.

HOST's full graphics windows from H936 and A's from A951 have zero presents,
draws and GL work. B continues native menu work (for example590 and737 present
requests in B952/B961 windows). Presents are not asserted to be unique visible
frames. HOST/A race-clock samples stay at pre-stall observation times
01:16:02.34814 /02.01248; repeated reason0 is stale. B samples advance monotonically
with reason3 and world ticks1705 fixed, consistent with legitimate pause rather
than a third VM stall. The failure precedes absent graphics work, so no new clear,
shader, menu ownership or GPU fix is justified.

B later has cancellation1 and enters Finish7 at01:16:25.26664 (`4c556e`), returning
immediately at.26666. The original barrier's entry check`4a6a39` jumps to return
when cancelled. No type4 callback7 is recorded; **this is not a matched-ACK7
handshake**. It is followed by native teardown, neutral role0 and a later session0/
reset host flag1, plus the HOST close indication on the mapped link. Which UI
option/input initiated that exit is not established. It occurs long after the
Runtime8 stall and is neither Continue validation nor its initial cause.

### Updated N=2/3/4/8 evidence matrix

| N | Current evidence | Runtime8 / Continue conclusion |
| --- | --- | --- |
|2|Previously validated NET-2K/M/N Safari baseline; unchanged|Retain exact behavior. No new two-player run in this follow-up.|
|3|Three identified Safari instances, successful startup; HOST and machine2 pending8; machine1 returns8 once|Runtime8 VM retention demonstrated. Continue9/1 never entered in these captures.|
|4|Original native peer loop and exact-two adapter guard audited; no Safari evidence|Same support gap, not a demonstrated four-machine pause failure. Previous prepared harness remains at mode0.|
|8|Same static evidence; no Safari evidence; live preview transport is still limited to3 endpoints|No eight-browser validation or blanket networking-capacity claim. Prepared harness likewise does not reach8.|

### NET-4E2 scope now supported

The previous fragment request is fulfilled; no new generic Safari reproduction
is needed to establish the current wait. The evidence is sufficient to develop
and verify an **experimental Runtime8-only N-machine candidate**, preserving N2:

1. Only original caller`4c56c7 → (30,8)`, explicit authenticated scope and original
   cursor853 semantics (do not hard-code853; validate the actual live target).
2. Extend eligible N bounds/peer mapping under real roster/session checks;
   HOST peer1..N−1 is independent of ECX input cursor. Retain pending request/
   ACK/gates, original coordination fields and consumed-input prerequisites,
   VM identity/owner/depth1/contenders, cancellation, graphics retirement and FIFO.
3. Harness-first proof must include **callback entered but not yet published**,
   plus request-before-entry, wait-before-request and delayed HOST reply-consumer
   cases. Require one original publication/consumption/reply/return per peer,
   no duplicates/timeouts, registers/stack preserved, and all exclusion controls.
4. The old NET-4E1 N-VM frontend attempt still stops at mode0; this ZIP does not
   make it a successful runtime reproduction. Do not fabricate a mode, cursor,
   ACK or callback to bypass that limitation. Resolve genuine native preparation
   or clearly separate guard-unit and native transport-component coverage before
   integrating/publishing a candidate.
5. Do not add Continue9/1, callback-pump`4c56dd`, exit7/32/33, or other waits to
   this candidate by analogy. N-machine Continue remains a separate known
   scope limitation and acceptance gate after pause entry works.

There is causal Safari evidence for the **defect and exact proposed scope**;
there is not yet proof that a new policy completes all pause/Continue behavior.
No correction is implemented or claimed in this audit.

### Checks and preservation for the follow-up

Offline checks validate all three native identities, both directional stream
mappings, repeated pending8 PCs/clocks/VM holds, cached final equivalence,
exactly one successful B Runtime8 consumption/return, zero HOST/A returns, and
zero Continue entries. Member JSON and line numbering are preserved in ignored
`local/net4e1-zip-review-v1`; no attached raw log or participant dump is published
in the repository. The old native audit/tests and failed-mode harness results
remain preserved as historical evidence with their original limits.

The retained four audit checks pass after correcting one verifier invocation.
Its misspelled bytecode-disable environment variable regenerated three tracked
Python cache files; the preservation assertion detected them. Their Git HEAD
bytes were first verified equal to the recorded starting hashes, then restored
individually. The failed run is retained, and the corrected run and final
preservation checks pass. No source version, Git index or existing user change
was replaced.

Only this documentation file is updated. All pre-existing production, test,
policy and diagnostic sources except this report retain their starting hashes;
114 protected artifacts, eight foreign files and the five served NET-4D5B
artifacts are checked unchanged. No new code/build, Safari test, preview,
cleanup, commit or push.

## Initial extract-only audit (historical)

The following preserves the initial evidence boundary and partial harness result.
Identity/causal uncertainties resolved by the ZIP are superseded by the section
above; the old fragment request is fulfilled and is not a new request.

## Supplied evidence and identities

The complete attached `NET-4E1-pausa-N3-extractos.txt` is readable:53017 bytes,
303 lines, SHA-256
`16608cd4f854647cd6d85be0497a9d3465b75232cd75b1d0587832287ae0b4d5`.
The source explicitly says this is a lossy extraction. Directory enumeration of
Downloads was denied by macOS; no unattached original log is claimed as read.
The attachment itself, not its preamble's interpretation, is the evidence used.

| Label used here | Original filename | Direct role evidence | Identity limit |
| --- | --- | --- | --- |
|HOST|`browser-log-3.txt`|requested1/confirmed1, native host1/localPlayer0|HOST is demonstrated|
|CLIENT_A|`browser-log.txt`|requested2/confirmed2, native host0/localPlayer2|No demonstrated native local-machine index or mapping to the visible CLIENT1/2|
|CLIENT_B|`browser-log-2.txt`|requested2/confirmed2, native host0/localPlayer1|Same limit; phase3 is consistent with the reported visible menu, not an identification of that physical window|

Client addresses differ: A receives relay address`83886090` (10.0.0.5), B
`67108874` (10.0.0.4). This distinguishes transport endpoints in these captures;
it does not name native machines or turn player slots into machine indices.
Native `machinesWord=0x30000` records three machines. The user's report that all
three completed Loading and entered the race is accepted as manual evidence;
these extracts alone do not contain every later Loading return.

### What survives the crop

All three individual `[net2i-barrier]` histories contain **exactly sequence1..64**.
The last CLIENT_A/B events are request-consumed5; HOST's last is call13.
`experiments/net1/barrier_admission.h:66–70` intentionally prints only the first
64 individual events. Later counters and the bounded recent ring are exported
in `[net2i-barriers]`, which is **absent from the attachment**. No phase8 event,
expectedBarrier, pending PC, ACK array, native deadline/clock, VM depth/contender/
hold sample, transport queue or callback-wait record is supplied.

Consequently, the last printed Loading call is not a demonstrated pending call,
and missing8 events do not demonstrate that8 never executed. `net4d5b.phases[8]`
would not provide a Runtime8 call/return count either: that group authorizes only
Loading. Use the inherited `runtime8` counters and native transition witnesses.

## Compared chronology

Times below are the extract's publication timestamps. A periodic cached
observation is not the exact native transition time or a cross-browser latency.

| UTC / original lines | Observation | What it establishes |
| --- | --- | --- |
|01:15:28–34; three histories|Readiness and early Loading events|History hits its print cap before runtime pause; later completion remains the user's manual observation|
|01:15:43.388 H885 /46.636 A900 /48.224 B912|Observer phase2→0|Those samples become eligible for active-race timing; no pause yet sampled|
|01:15:58.224 B935 →01:16:03.225 B946|CLIENT_B phase0→3, sequence2→4|Native pause flags were observed by its race observer during that interval; the intermediate events are omitted|
|01:16:03–23 B946..985|B remains3, sequence4→353, retained ring capped96, diagnosticDrops0|Diagnostic activity continues; it does not by itself prove draws, input delivery, Continue or a fresh VM hold|
|Through01:16:26.638 A981 /01:16:33.392 H985|A/H repeatedly publish phase0, last phase sequence2|Could be stale eligibility after an execution stall; not proof either instance is still simulating|
|01:16:25.268 H971|Relay event opcode7 on65543|A transport-close indication; stream-to-client mapping and origin are not supplied|
|01:16:25.356 B1014|B requests/confirms neutral role0, serial2|A later transport-role change is observed; which native/UI action caused it is unknown|
|01:16:28.228 B1020|B phase1|Observer is outside its tracked race loop; not native barrier1 or proof of Continue|
|Downloads A01:16:30.927, B32.675, H35.051|Cached summaries, no on-demand guest entry|These are not live native snapshots at click time|

Observer phase meanings come from `experiments/modern-glide3/race_clock.h:6–7`
and `race_clock_observer.h:183–186`:0 eligible active race,1 outside tracked
loop,2 before go,3 paused (`7d36a0 || 7d36a8`),4 hidden. These numbers are not EA
barrier IDs. Phase3 alone does not prove which menu is visible.

`ownerHost=7563840`, `ownerEntry=5210016` (`4f7fa0`) names the last recorded
main-thread owner **within each separate VM**. Equal numerical IDs across
instances do not identify a shared mutex. `src/lib/pauseaudit.cpp:owner` stores
last acquisition metadata; the extract gives no depth, current continuous hold
or queued contenders. `cachedForMs` is explicitly time since first JavaScript
observation, not publication age. Neither field demonstrates a25–32 second VM
hold. DiagnosticDrops0 applies to attempted records, not events disabled while
the observer is outside pause.

The later close/neutral-role transition must be retained as separate evidence.
It follows B's first pause sample but cannot be attributed to a user Quit,
Continue, relay error or the first freeze from these fields alone.

## Native reconstruction against the original Modern executable

Pinned PE SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
This audit independently matches **1141 instruction encodings across15 focused
functions** to PE bytes and decodes them with the installed Capstone5.0.7.
CALL displacements and original callback/action tables are checked separately.
No generated production C++ is edited.

Source line anchors refer to
`build/modern-glide3-game-generation-1080-v1/nfs3hp.*.cpp`.

### Escape, common input target and pause entry

1. SDL/Win32 Escape handling remains unchanged (`src/lib/window.cpp`,
   `src/lib/winapi/user32.cpp`). Native `48f7b0` tests rising-edge action bit1 in
   the original input ring, not WM keycode27. The attachment has no event-level
   SDL→native Escape trace; the user's report identifies the initiating action.
2. `4c4de0`, `.30.cpp:27126`, gates world state/countdown and calls `48f7b0(1,1)`
   at`4c4e1b` when applicable, then `4c55a0` at`4c4e20`.
3. `4c55a0`, `.30.cpp:29287`, first rejects main mode`6fd3b0` equal0/1 or
   submode`6fd3a0>1`. A new coordination request requires input trigger, no
   existing`7d36c0/7d36c8`, and consumed cursor`4c69a0()>7d36cc+32`.
   Do not bypass this minimum-input-progress condition in a harness.
4. The original12-byte **EA tag8/subtype0** coordinates the target. A triggering
   CLIENT sends it to HOST at`4c5637`; a triggering HOST chooses the target and
   broadcasts at`4c566d`. Original callback table`55ecbc[8]` points to
   `4c5b00`, `.30.cpp:30781`: HOST subtype0 selects/rebroadcasts a target at
   `4c5b3d..53` if none exists; CLIENT stores the received target at`4c5b67`.
   Both set coordination pending`7d36c0=1` through original instructions.
5. `4c6970`, `.30.cpp:35201`, derives the target from original producer
   cursor`7d5718+2` in its eligible role/mode branch; CLIENT/nonzero local player
   in Client-Server has a distinct return0 branch. `4c69a0` reads consumed
   cursor`7d5714`. These are input cursors, not participant indices or clocks.
6. Once the target exists and consumed input has reached it, `4c56a9..c7` sets
   EDX8/EAX30, copies ECX target into`7d36cc`, sets`560108=1`, clears`7d36c4`,
   and executes **`4c56c7 → 4a6a10(30,8)`**. There is one shared Runtime8 CALL.
7. After8 returns, original `42d800` runs and coordination fields are cleared.
   The additional loop`4c56dd..ed` calls `4f0100` until it returns0, pumping
   `4e7630(0)`. `4f0100` dispatches pointer`5651d0` if nonzero. This is a
   **different wait** from barrier8 and cannot inherit a proposed barrier grant.
8. A nonzero coordination result returns to`4c4de0`, which calls `4c4d80`
   (`.30.cpp:27027`); its original`4c4dbe` store sets local pause flag`7d36a0=1`.
   Paused-loop `4c4be0`, `.30.cpp:26603`, calls the local UI routine`44bac0`
   at`4c4c07`, then native multiplayer action coordination`4c5720` at`4c4c0c`.

This path has common HOST coordination and per-machine pause/UI progression;
it does not establish a special rule giving only one CLIENT menu ownership.
The native source itself has no two-machine limit on the common barrier loop.
There is no basis to fix menu ownership or rendering from this crop.

### Barrier transport, participant indexing and callbacks

Whole native`4a6a10` is at `.27.cpp:12980`. HOST broadcasts original type4 with
identifier8, then waits peer ESI=1..N−1. N comes from signed upper16 bits of
`[7a2274]`; the mapping is`7a21f0[peer]`. Live connections, per-peer gates
`7a22ca[peer]`, ACK slots`7a22ba[peer]`, native removal/cancel/deadline branches
remain authoritative. HOST pending PC is`4a6ab0`; CLIENT pending PC`4a6b87`.
The timeout uses original128Hz units,30<<7, not world64Hz ticks.

EA table`55ecbc[4]` routes type4 to`4a6c40`, `.27.cpp:13560`. HOST resolves the
real incoming connection via`4a6650`, publishes its own peer's ACK at`4a6c84`,
and the original waiter consumes at`4a6b60/67`. CLIENT publishes request at
`4a6cc7`, consumes at`4a6c12/19`, replies at`4a6c33`, and reaches native void
return`4a6c38`. Native framing adds a two-byte length to the four-byte type4
payload. The attachment contains no raw queued Runtime8 payload or per-link
byte/hash totals; six bytes cannot be identified as request/ACK8 here.

The receiver must own its process's VM to run those callbacks. `4e7630(0)`
does not itself release VM; this dependency was proved in NET-2J/K. Its presence
in native code does not prove the same wait is the last instruction here.

Keep three namespaces separate: relay Ready opcode8, EA control tag8/subtype,
and **EA type4 with barrier identifier8**. Observer phase3 is separate again.

### Continue and other native menu branches

`4c5720`, `.30.cpp:29628`, has the same main-mode/submode guards. HOST arbitrates
native UI actions and scans ACK/status slots using **`6fd514`**, the native
racing-player slot count; this must not be silently replaced with machine N.
CLIENT notifies HOST using tag8/subtype1 for Continue; `4c5b7e` sets HOST's
`7d36c4`. Other subtypes2/3 handle separate action requests/status, including
native11 values. Not every write of9/11 is a call to the barrier function.

| Continue role/order | Exact original CALL | Arguments |
| --- | --- | --- |
|HOST first|`4c588d`|20,9|
|CLIENT first|`4c59f0`|20,9|
|HOST second|`4c58af`|20,1|
|CLIENT second|`4c5a0c`|20,1|

After original9, native helpers clear the relevant coordination state and run
before1. Return value1 is handled by `4c4be0:4c4c11..37`: original setup/restoration,
`560108=0`, `7d36a0=0`, then further input/UI routines. Clearing the pause flag
alone is not proof of a resumed world/update stream.

Original action jump table`4c5704` also selects10,11 and32 branches (including
shared CLIENT entries). They are not Continue and are not included in a proposed
Runtime8 fix. NET-2S's later Race Summary barrier33 is a different callsite and
lifecycle stage; no such state is shown here. The crop does not establish that
Continue, Quit, an exit branch, or the later callback-pump wait executed.

## Implementation comparison and N matrix

`experiments/net1/barrier_admission.h:149–183` checks authenticated scope/frame,
Runtime8 cursor/pending prerequisites, TCP session3, **machine count exactly2**,
no cancellation, appropriate pending PC/role, and on HOST **ESI exactly1** with
its original mapping/live ACK/gate conditions. It uses the existing safe
retirement/FIFO helper only after these checks.

NET-4D5B `admission.h:75–80` delegates when there is no grouped Loading scope;
its ten-site lookup excludes`4c56c7` and all four Continue sites. D4B/D3 similarly
delegate such calls to the stable policy. Therefore N3/4/8 get **no new Runtime8
or Continue handoff**. That is deliberate scope containment, not a newly changed
FIFO or EA protocol. Existing N2 behavior is unchanged.

| N | Native Runtime8 HOST ACK peers | Effective Runtime8 admission | Existing/manual baseline | Current native harness attempt |
| --- | --- | --- | --- | --- |
|2|1|Stable scoped policy eligible when all original guards hold|NET-2K/M/N and user validation cover the documented two-player pause/Continue path|Both orders: input5/6 return; mode0 early return; Runtime8 not reached|
|3|1,2|Rejected by exact-two guard|User reports race entry, HOST Esc freezes two instances, one CLIENT menu; exact waits absent|Same boundary in both orders|
|4|1,2,3|Same rejection|No Safari pause evidence supplied|Same boundary in both orders|
|8|1..7|Same rejection|No Safari pause evidence supplied; live browser relay still supports three endpoints|Same boundary in both orders|

A CLIENT whose original request8 callback ran **before** it enters the barrier
can consume/reply without needing a pending-loop handoff. A HOST/CLIENT needing
its receiver **after** entering the loop can starve it. This is an order-dependent
mechanism consistent with asymmetric menu progress, but the extract does not
identify whether it happened, the blocked peer, or a pending ACK8. Callback
ordering, post8 wait, later resume/exit or other execution dependencies remain
unexcluded for these endpoints.

## New diagnostic harness: measured limit, not a reproduced deadlock

New test-only generator extends the existing genuine frontend dependency fixture
with whole original `4c55a0/4c5b00/4c6970/4c69a0` and dependency closure:948
functions/953 registered entries. Existing real Create/Join/readiness and original
`4c63c0→4c63f0` initialize the input system, including real barriers5/6. The test
then invokes whole `4c55a0` with trigger argument1. This tests the routine's
contract without claiming a physical Escape; it writes no mode or protocol state.
The actual Runtime8 wrapper is retained at its byte-verified CALL if reached.
Every pending hook still delegates to the **unchanged** NET-4D5B/stable policy.

Eight independent N2/3/4/8/order cases complete the diagnostic assertions. Orders
are HOST-first with an actual input5 callback before CLIENT entry, and simultaneous
entry. They are controls of input initialization arrival order, **not tested
arrival orders at Runtime8**, which was never reached.

Every endpoint records main mode0, submode0, pending0, target0, consumed0,
producer4, paused0. `4c55b1/b3` returns through `4c56f8` on mode0. EAX1 is the
unchanged trigger argument at that early return, **not demonstrated success of
pause or a barrier**. Every Runtime8 call/return/callback/reply counter is0.
Input5/6 callbacks and peer ACK publications/consumptions are each exactly1;
zero duplicate input ACKs are observed. Zero Runtime8 ACKs do not establish
unique successful Runtime8 exchange. No race, UI, common input target or Native8
execution is validated by these eight cases.

To reach the real pause path, a future harness needs the original frontend/world
mode selection and real input production/consumption beyond the native32-cursor
cooldown, then common-target progression. NET-4D5A already documents the whole
Loading UI boundary at`444be0`. We do not replace it, write`6fd3b0`, move the
input cursor, supply fabricated action packets, or reuse a two-peer fixture's
manually arranged state as proof of an N-machine race. Reproduction stops here.

## Original fragment request — fulfilled by the ZIP

Provide the following **unabridged original line ranges**, including complete
single-line JSON values, not only selected fields:

* HOST `browser-log-3.txt`: **L885 through EOF**.
* CLIENT_A `browser-log.txt`: **L900 through EOF**.
* CLIENT_B `browser-log-2.txt`: **L912 through EOF**.

These cover the last active-race observations before the first sampled pause
through download (approximately01:15:43–01:16:35 UTC). They must retain:

1. `[net2i-barriers]`: full `runtime8` calls/returns/callback/publication/consumption,
   wait outcomes, Continue9/1 counts, recent original events and nested scopes.
2. `[net2b-transition]`: all threads' latest PC/registers/expected barrier,
   native clock/deadline, ACK/gate arrays, owner/depth/contenders/hold, dispatcher
   tags and transport stream/wait-stage/byte/queue/hash data.
3. `[pause-admission]` full events/owner statistics, `[race-clock]`,
   `[glide3-summary]`, `[draw-cost]`, `[preview-performance]`, and all network,
   close/error/role messages. These distinguish stale summaries, VM waits,
   input delivery and actual absence of presentations.
4. One complete lobby/native membership snapshot from each log, preferably the
   last before Start: `machineCount`, `localMachine`, slots/mapping/role, to name
   the CLIENTS and map HOST links. Native `localPlayer` and relay role2 are not
   substitutes for that identity.

No new markers, console actions, instrumentation build or repeated race is
required to inspect these existing records. The initial Escape may still lack
an event trace because key auditing is enabled only after observer phase3; an
original native coordination entry can establish downstream progress without
inventing physical-event timing.

## Conditional NET-4E2 proposal

First determine each endpoint's **actual last dependency** from those records.
If authenticated Runtime8 waits and a queued original request/reply plus a
blocked receiver establish VM starvation, the minimum candidate is a separate
experimental N-machine Runtime8 rule for **only `4c56c7`, `(30,8)`**, retaining
stable N2 delegation. Require explicit caller scope, same CPU/FS/thread/frame,
real TCP/Client-Server/established session and immutable bounded membership,
no cancellation/termination, original pending and cursor prerequisites,
HOST peer1..N−1 validated through the actual connection map (not ECX target),
appropriate CLIENT HOST record, actual pending ACK/request/gate, true VM owner,
depth exactly1, real contenders, no reentry, and existing graphics retirement/
FIFO readmission. Do not enlarge all Loading/runtime rules by number or PC.

Acceptance would require a genuinely prepared N-VM Runtime8 reproduction,
request-before-wait and wait-before-request orders, per-peer original callback,
ACK publication/consumption and return exactly once, register/stack and negative
controls, then separate menu and Continue validation. The four audited Continue
sites expose another N2-only limitation; their N-machine conversion needs its
own demonstrated entry/context and phase9→1 outcomes. Do not add10/11/32/33 or
hand off at`4c56dd` by analogy. If the full logs identify another wait, investigate
that wait instead. **The initial crop alone did not justify production implementation. The ZIP now
establishes the Runtime8 defect; a candidate still requires the harness-first
checks and exact scope described above.**

## Tests, files and preservation

New files only: `scripts/prepare-net4e1-fixture.py`,
`scripts/run-net4e1-pause.cjs`, `experiments/net4e1/CMakeLists.txt`,
`tests/net4e1_loading.cpp`, `tests/test_net4e1_audit.py`, and this report.
The new controller reuses the existing component harness; its `pass` means
assertions on actual outcomes, never a claim that a pause menu worked.

`build/net4e1-fixture-v2` and `build/net4e1-harness-v2` compile/link with
warnings-as-errors (existing SDK pthread/memory-growth advisory only). All8
component attempts and4 Python audit checks pass: original bytes/CALLs/tables,
first64-event loss boundary, explicit non-reproduction and whole pre-existing
source integrity. One earlier N2 attempt is retained separately; it already
showed zero Runtime8 calls and its observer lacked mode fields. v2 adds only
those passive fields. No old artifact is overwritten or removed.

Reproduction uses the existing approved Python/Emscripten installation:

```sh
source ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
export PYTHONDONTWRITEBYTECODE=1
local/modern-tools-py313/bin/python scripts/prepare-net4e1-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4e1-fixture-NEW
emcmake cmake -S experiments/net4e1 -B build/net4e1-harness-NEW -G Ninja \
  -DNET4E1_CORE="$PWD/build/web-net4d5b-v1/libnfs_core.a" \
  -DNET4E1_FIXTURE="$PWD/build/net4e1-fixture-NEW"
cmake --build build/net4e1-harness-NEW -j 2
node scripts/run-net4e1-pause.cjs \
  build/net4e1-harness-NEW/net4e1_loading.js build/net4e1-fixture-NEW \
  local/web-data-glide3-five-fog-v1 local/net4e1-attempt-NEW \
  3 C 1 runtime request-first
```

Ignored review outputs: `local/net4e1-review-v1/{extract,native-audit,matrix}.json`,
native state snapshots, test results, integrity, and NET-4D5B artifact hashes.
All912 pre-existing nonignored files,114 protected artifacts,8 foreign files,
and the5 served NET-4D5B artifacts retain their hashes. Production, all admission
headers, stable N2, relay, protocol EA, clocks, physics, graphics and saves are
unchanged. No Safari, preview, cleanup, commit or push.
