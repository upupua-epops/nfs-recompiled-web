# NET-4E5 — Continue phase1 audit for three native machines

## Conclusion

**The first demonstrated phase1 failure is CLIENT VM retention before receiving
the original request callback.** HOST completes9, broadcasts original request1
and waits for ACK1. Each CLIENT has already completed9 and entered1; its TCP
queue contains the new six-byte request, its request word remains0, and its
receiver cannot reacquire the VM retained at `4a6b87`. No phase1 callback enters
on either CLIENT. Transport delivery succeeds; publication, consumption and
reply do not occur.

HOST also retains its VM at `4a6ab0`, waiting for machine1. **No phase1 reply
has yet been emitted, received or queued there.** Its current absence of ACK1
is explained by the upstream CLIENT failure. A subsequent HOST ACK-admission
dependency is supported by the native code and stable N=2 evidence, but a queued
HOST ACK1 blocked by VM retention is not demonstrated in these N=3 logs.

The minimum directly evidenced experimental candidate is **CLIENT1 only**:
`4c5a0c → sub_4a6a10(20,1)`, CLIENT pending PC `4a6b87`, with explicit Continue
context and the guards below. HOST1 `4c58af → (20,1)` is a separate candidate
to test after real CLIENT replies become available, not an automatic extension.
No production changes, admissions, harness changes or preview are made here.

References: [NET-4E4](net4e4-host9-continue-admission.md),
[NET-4E3](net4e3-n-player-continue-audit.md),
[NET-2M](net2m-continue-admission.md),
[NET-2N](net2n-safari-continue-validation.md).

## Inputs and evidence limits

The request mentions four captures but exposes three attachment paths. All
three were read completely and copied unchanged to an ignored review directory.
Reading the exact expected `browser-log-4.txt` path was denied by macOS with
`Operation not permitted`. Its existence/content cannot be verified here, and
**this report does not claim to have examined it**. The user identifies it as
a second capture of the same HOST, not a fourth participant or second session.
The three accessible captures suffice to establish the first failure.

Build: `nfs3-net4e4-host9-preview-20261114T204832Z`. H/C1/C2 below refer to
one-based lines in these complete files:

| Label / suffix | Verified native identity | Bytes / lines | SHA-256 |
| --- | --- | --- | --- |
| H / `browser-log-3.txt` | HOST, machine0, count3 |1658340 /982|`f011ade3f05070daca10b22ef22a6db7842b626b83f17947b664b63f9a7406a9`|
| C1 / `browser-log-2.txt` | CLIENT, machine1, count3 |1476856 /971|`1ce2d29b24cf81c1edb6def042e56c849d7e4209ed17f101649f133dd26258d2`|
| C2 / `browser-log.txt` | CLIENT, machine2, count3 |1350031 /957|`9aabfd1c15bbf094506fd3246912a8b244d6e07a2ced68e775af400b0bbeeba7`|

Identity is established by `machine`/`host` events and native readiness-bound
membership: slots `[0,1,2,-1,-1,-1,-1,-1]`. HOST peer records1/2 are
`7a22e8`/`7a2354`. HOST streams65547/65548 map respectively to C1/C2 socket4,
confirmed independently by both directional byte totals and rolling hashes.
Native record addresses, virtual socket IDs and numerical host-thread IDs are
distinct namespaces; identical thread IDs across Safari instances share no VM.

NET-4E4 event sequences H1–27, C1 1–12 and C2 1–12 are complete, gap-free and
equal their latest aggregate `recent` histories. E4, E2B, inherited barriers and
transition diagnostics report zero drops; transition invalid counts are0.
There is **one native pause activation per machine**. E2B and E4 both observe
the same original store; adding the two channels would incorrectly double it.
This is one observed pause/Continue attempt, not several cycles.

Final transition/barrier JSON equals each endpoint's last periodic JSON.
Trailing `fresh=false cachedForMs=...` annotations are parsed separately.
These are coherent cached snapshots, not fresh guest reads at Download.
Embedded event/sample timestamps order each endpoint; cross-instance gaps are
not calibrated network latency. General milestone ring omissions do not imply
loss of the complete E4 transition sequence.

## Runtime8 and HOST9 are no longer the pending barriers

Runtime8 calls/exits/epilogues are1/1/1 on each machine. HOST publishes/consumes
one original ACK8 from each peer. E2B handoffs are HOST64, C1 0, C2 0; both
CLIENT request8 publications preceded their waits in this attempt. Native pause
activation is observed at `20:58:23.97146` H911, `.96652` C1 918 and `.96988`
C2 903, with consumed input cursor403. The cursor is not an elapsed-time value.

HOST9 has89 E4 handoffs, two original callbacks, ACK9 publications/consumptions
`[0,1,1,0,0,0,0,0]`, one native epilogue, one scope exit and the actual following
PC `4c5892`. HOST legacy `sites[].handoffs` remains0 because the new layer
counts in `net4e4`; that is not failed admission. Both CLIENT9 calls consume,
reply and return once. No exceptional native exit is recorded.

The HOST9 epilogue records `peer=3`: ESI has advanced to the native count after
processing peers1 and2. That is the original loop's termination value, **not
machine3 or a fourth participant**. Its observer's fallback connection value
must not be interpreted as another valid peer mapping.

## Original HOST1/CLIENT1 contract

The local Modern PE remains1698304 bytes, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Fresh static verification matches **1030 instruction-byte records in12 whole
functions** against that PE. Relevant spans were independently disassembled
with the installed Capstone; nothing was regenerated or modified.

| Role / original CALL and following PC | Arguments | Eligibility and original sequence |
| --- | --- | --- |
| HOST `4c58af → 4c58b4` | EAX20, EDX1 | HOST action1 in `4c5720`; follows returned `(20,9)` at `4c588d`, clears `56010c` and `7d36c4`, calls `42d800`, sets EAX20 and calls1. |
| CLIENT `4c5a0c → 4c5a11` | EAX20, EDX1 | CLIENT request9 branch `4c59dc`; follows returned `(20,9)` at `4c59f0`, clears `56010c`, calls `42d800`, sets EAX20 and calls1. |

The original `mov edx,1` is at `4c5894`/`4c59f7` **before** the reset.
`42d800` calls original `436d40` and `42d940`, whose register-preserving
paths preserve EDX. Actual call events also verify EAX20/EDX1 at both sites.
ECX is0 here, not a machine index or Runtime8 target. These are register-based
native arguments, not an assumed stdcall signature.

`4a6a10` saves the phase in `[EBP-4]`, preserves EBX/ECX/ESI/EDI/EBP and balances
its original stack; EAX/EDX remain volatile. The translated CALL reserves its
original stack slot but does not manufacture an x86 return PC. Caller context
must be explicit. A generic barrier EAX value is not a universal success BOOL:
the original HOST epilogue may leave the machine count in EAX.

HOST `4a6a74` calls `4a60e0` with EAX0 to broadcast the four-byte type4 body to
the original live peers, then sequentially waits at `4a6ab0` using actual
ESI1..N−1. The record is `[7a21f0+4*ESI]`; record+36 must remain live. A zero
gate `[7a22ca+2*ESI]` requires the phase in `[7a22ba+2*ESI]`. The original
critical-section-protected clear at `4a6b60` consumes the matching ACK before
ESI advances. Timeout/inactive/cancel branches remain native.

CLIENT `4a6b87` waits for `[7a229c]==[EBP-4]`. Original `4a6c12` clears the
request, `4a6c33` replies to the HOST record `7a22e8`, and `4a6c38` reaches the
epilogue. The type4 callback `4a6c40` publishes CLIENT request1 at `4a6cc7`;
at HOST it maps the source record via `4a6650` and publishes that peer's ACK1
at `4a6c84`. These original stores, not network arrival alone, satisfy the waits.

`EnterCriticalSection`, `src/lib/winapi/kernel32.cpp:211–219`, releases VM,
locks the original critical section, then readmits VM. A callback may therefore
need another VM admission even after entry. Here **no phase1 callback enters
at either CLIENT**, so the stop is before publication, not a demonstrated
critical-section-internal lock failure.

The native receive routine `4f6640` peeks the frame, invokes the callback at
`4f6746`, then consumes raw bytes at `4f6769`. Thus a queued frame alone cannot
locate an in-flight callback; the complete transition sequence and zero
phase1 callback count locate this case. No receive behavior is replaced.

Only after phase1 returns does the original action1 path return1 at
`4c58b4`/`4c5a11`. `4c4be0` subsequently clears `560108`/`7d36a0` at
`4c4c2b/31`. Neither phase1 return nor pause-clear milestone occurs here.
`pause-admission.phase=3` is the observer's pause exclusion reason, not EA phase3.

Inspection references in `build/net4e4-host9-profile-v2`: `.30.cpp:29650`
(`4c5720`) and26608 (`4c4be0`); `.27.cpp:12997` (`4a6a10`),13604 (`4a6c40`),
10266 (`4a60e0`),11195/11221 (`4a6410`/`4a6440`),11871 (`4a6650`);
`.42.cpp:6928` (`4f6640`). Unchanged base
`build/glide3-graphics-defaults-profile-v1` supplies `.7.cpp:12311/12728`
(`42d800`/`42d940`) and `.8.cpp:25867` (`436d40`).

## Chronology into phase1

All UTC times below are2026-11-14 embedded measurements. H/C1/C2 denote original
file lines as above; published aggregate times can be later.

| Step | Evidence |
| --- | --- |
| CLIENT phase9 completed | C1 927–936: call at `20:58:25.99026`, original consume/reply/epilogue, actual `4c59f5` return `.99202`. C2 921–930: analogous `.99078`→`.99248`. |
| CLIENTS enter1 | C1 938–939: `4c5a0c` `.99242`, first wait `4a6b87` `.99262`, request0. C2 932–933: call `.99286`, wait `.99304`, request0. Both have pause1/inputDisabled1 and original coordination already cleared. |
| HOST original ACK9 from each peer | H933–939: peer1 callback `.99228`, publication `.99274`, consumption `.99336`. H945–951: peer2 callback `.99460`, publication `.99484`, consumption `.99532`. |
| HOST9 actual return | H953–956: original epilogue `.99558`, scope exit `.99568`, following PC `4c5892` `.99590`. |
| HOST enters1 and sends request1 | H958: `4c58af` `.99624`, EAX20/EDX1. H965 retained native events: `4a6a10` and original `4a60e0` at `.99636`, raw body `04000100`. H959: first wait at `4a6ab0` `.99662`, ESI1. |
| Subsequent stop | H965/974, C1 945/954/963 and C2 940/949 repeatedly observe pending1, growing continuous VM holds, fixed native clocks and no phase1 publication/reply/return. |

Every endpoint records phase1 calls1/exits0/nativeReturns0. E4's post-pause
phase1 callback/request/consumption/reply/epilogue counters are all0. Global
phase1 callback totals H4/C1 2/C2 2 are **startup history**, not Continue1
progress. The complete post-pause records separate these contexts.

### Transport and identification of the six bytes

| Link, last coherent transport | HOST TX = CLIENT RX | CLIENT consumed / queued | CLIENT TX = HOST RX / consumed | HOST queued |
| --- | --- | --- | --- | --- |
|H65547 ↔ C1:4|17889|17883 /6|3384 /3384|0|
|H65548 ↔ C2:4|17385|17379 /6|2766 /2766|0|

All connected streams are state5/error0; `dead=0`. The directional hashes also
match: H→C1 `1676007401`, C1→H `71347234`, H→C2 `945733645`, C2→H `949460073`.
CLIENT recv/peek/consumed counts remain fixed in later windows while those
six bytes stay queued. No further CLIENT transmit bytes appear after reply9.

The exact native request1 raw body is captured at HOST `4a60e0`, not inferred
from length6 alone. Original framing gives `000404000100`. From pre-Continue
H917 to H974, each HOST TX increases12: original request9
`000404dc0900` followed by request1 `000404000100`. Applying the actual FNV-1a
update (`experiments/net1/stream.h:42`) to those two frames reproduces both
final H/CLIENT directional hashes exactly:

| Direction | Before hash | After predicted = observed |
| --- | ---: | ---: |
|H→C1|1646503053|1676007401|
|H→C2|1269313161|945733645|

Each CLIENT's consumed total is precisely that pre-Continue HOST TX total+6,
leaving the final request1 frame queued. HOST RX increases only6 per connection,
matching the original CLIENT reply9 (C1 padding is`dc`, C2 padding is`00`) and
its final receive hash. Both replies9 have already been consumed at HOST.
Native padding is neither normalized nor interpreted as an extra protocol field.

These independent native-body, framing, length, prefix-consumption and hash
observations identify the pending frames as request1 with high confidence.
The unread raw queue itself is not dumped, and a32-bit rolling hash is not
cryptographic proof. There is no basis for labeling HOST's empty queues as
pending ACK1 or treating absent CLIENT callbacks as lost relay delivery.

### VM, FIFO and clocks at the last native samples

| Sample | HOST0 | CLIENT1 | CLIENT2 |
| --- | --- | --- | --- |
|Original line / UTC|H974 / `20:58:35.69036`|C1 963 / `20:58:37.74904`|C2 949 / `20:58:34.68524`|
|Pending PC / expected|`4a6ab0` /1, ESI1|`4a6b87` /1|`4a6b87` /1|
|Main VM owner / entry|7610632 /`4f7fa0`|7610632 /`4f7fa0`|7610632 /`4f7fa0`|
|Depth / contenders|1 /3|1 /3|1 /2|
|Uninterrupted current hold|9693.64 ms|11756.18 ms|8692.02 ms|
|Native128-Hz clock / deadline|9106 /11665|8501 /11060|8109 /10668|
|Current request / ACK arrays|request0, ACKs0|request0|request0|
|Receiver thread, entry`4df730`|139333400|131408088|131460624|
|Transport wake / VM readmission, stage|2593 /2592,3|1707 /1706,3|1148 /1147,3|

Stage3 means transport woke and is waiting for VM acquisition. On HOST it
does **not** prove an unread message: the queues are empty. The HOST receive
thread's last native callback sample still shows peer2's ACK9 before main
consumed it; that older sample is not current ACK1 or stale-ACK corruption.
Other contenders are not individually identified by a complete live roster.

Repeated samples show growing holds: H4695.76→9693.64 ms,
C1 1732.00→6724.88→11756.18 ms, C2 3688.92→8692.02 ms. These durations overlap
and must not be summed as exclusive work or GPU time. All final native clocks
stay fixed across these windows. They can advance one tick after barrier entry
before the final continuous hold starts; deadlines still use the original
entry clock+`20<<7`, not the final clock+2560. Native cancel remains0, EA session3,
and timeout/inactive/cancel outcome counts are0. A frozen wait clock does not
justify changing its scale, adding sleeps or forcing expiration.

FIFO has no opportunity to serve the queued receiver while the outer owner
retains VM. No unlock/relock overtaking or FIFO defect is demonstrated.
The current last full graphics windows contain zero presents/clears/finishes;
earlier windows straddle pause/Continue. They are presentation requests, not
unique visible frames. Native resumption has not occurred; this is not evidence
of a new WebGL-only failure or a new pause activation.

## Comparison with the stable N=2 path

The same two native phase1 sites already have typed Continue scopes in
`experiments/net1/barrier_admission.h:30–31`. Its admission requires count2;
HOST additionally assumes peerESI1. Stable N=2 behavior must remain untouched.
NET-4D5B authorizes only its ten Loading sites. NET-4E2B authorizes only
Runtime8; NET-4E4 authorizes only HOST9. All delegate these N=3 phase1 waits to
the unchanged count2 check. Neither startup1 nor a shared wait PC grants
Continue1 permission.

[NET-2N](net2n-safari-continue-validation.md) documents two actual two-Safari
Continue cycles with original phase1 callback/publication/consumption/reply,
both returns, native pause clears and renewed world/HUD/presentation. Reported
handoffs were CLIENT1=12 and HOST1=31 across that session. They are
contention-dependent counts, not timing targets or evidence about this N=3 run.
NET-2L/2M also retains a paired component demonstrating the queued CLIENT1
request and original ACK path with admission. That is historical N=2 evidence,
not a fresh N=3 reproduction or an automatic authorization for new callsites.

## Minimal proposal, separated by role

| Candidate | Evidence and proposed scope |
| --- | --- |
|**CLIENT1**|Directly justified: exact CALL `4c5a0c`, EAX20/EDX1, native CLIENT, pending PC`4a6b87`, request word not1, original HOST record live, paused session, authenticated original9 return/reset chain, current machine membership, VM ownership/depth1 and real contenders. No other callsite, phase or HOST branch. Each real request1 must publish/consume and reply through original instructions.|
|**HOST1**|Exact CALL`4c58af`, `(20,1)`, HOST and actual peerESI are audited; retained VM is observed. But HOST has received no reply1. Treat it as a separate downstream candidate: before claiming its ACK reception is blocked, demonstrate original CLIENT1 reply/send return, delivery to its mapped HOST queue, pending ACK slot, and receiver queued for VM. Do not infer that event from request arrival at CLIENT.|

The minimum next experiment is **CLIENT1 admission only**, with HOST1 left as
an observation boundary. An isolated legitimate native component may evaluate
HOST1 separately before any later production decision, avoiding a blind
extension. If it demonstrates the queued-reply dependency, a later tightly
scoped HOST1 rule is justified by that added causal evidence. The shared
release/FIFO mechanism is reusable; the two authorization decisions remain
separate. No CLIENT9, HOST9 or Runtime8 widening is proposed.

The precise missing HOST1 evidence is the original CLIENT1
`4a6cc7 → 4a6c12 → 4a6c33 → 4c5a11` progression and corresponding HOST RX/queue
growth, with no HOST `4a6c84` ACK1 publication while its authenticated phase1
wait owns VM. Existing E4 callbacks, transitions and transport snapshots already
provide those observation points. No generic recapture of this unchanged
build, extra per-draw logging or new screenshot is needed for the present cause.

### Guard and negative-test contract

For a separately authorized CLIENT1 experiment, require an explicit generated
scope at`4c5a0c` tied to the exact app/CPU/FS/main thread/native frame and original
EAX20/EDX1; bind the preceding original CLIENT9 return and reset ordering to
that invocation, not a global phase number. No fabricated x86 return address,
token replacing native execution, or borrowed readiness epoch.

Require the native CLIENT role at`4a6b87`, valid frozen machine/slot identity,
live HOST connection, TCP provider2/session3/Client-Server1, cancellation0,
no translated termination, the original multiplayer mode branch, native pause
and input-disable state. Require `[EBP-4]==1` and request not1. Runtime8's input
target/pending fields must **not** be required: they have cleared naturally.
VM owner/main entry must match, recursive depth must be exactly1 and real
contenders must exist. Metadata failure refuses admission. Reuse unchanged
graphics retirement, controlled outer release and FIFO readmission; verify CPU
and stack, preserving legitimate callback memory and cancellation changes.

Controls must reject HOST role at CLIENT1, CLIENT role at HOST1, wrong CALL/
following-PC/timeout/phase, startup1 or Runtime8 context, missing original9/reset
predecessor, nested/reentrant/stale scope, foreign CPU/FS/thread/frame, changed
membership, invalid/missing connection, satisfied request/ACK, invalid HOST peer
or gate, no owner, depth0/2, no contenders, metadata busy, termination and native
cancellation before/during handoff. N=2 delegates exactly as before. Never
restore all guest memory, synthesize ACKs or suppress native cancel branches.

### Validation plan

1. Use reachable native components for N=2,3,4,8 and both arrival orders,
   including a callback entering then needing critical-section VM readmission.
   Model-only guard tests must be labeled as such. If the known graphical
   bootstrap prevents a legitimate paused native harness context, report that
   limit; do not manufacture pause flags, input cursors, messages or ACKs.
2. First prove unchanged-policy retention, then CLIENT1-only progress through
   original request publication/consumption, reply and return. Observe HOST1
   without granting it admission. Require one original exchange per peer per
   invocation, no duplicate/lost frames, and unchanged CPU/stack/graphics/FIFO.
3. If HOST1 then has real queued ACK1 replies and cannot publish them, preserve
   those facts for a separate scoped authorization/test. A CLIENT1 return alone
   is not Continue completion, and the current empty HOST queues cannot stand
   in for this test.
4. Before any future preview, run relevant NET-2H–2M/N=2 Continue, NET-4D5B,
   Runtime8 and HOST9 regressions; ABI, memory/resources, FIFO/threads/pause,
   byte-only relay/lobby, launcher/isolated persistence/Download and existing
   GPU image/state/depth/alpha/Fog/LFB/presentation checks.
5. A separately authorized temporary preview's three-Safari test is one
   race→HOST Esc→confirm pause on all three→Continue→download all three complete
   logs before reload, including any blocked instance. Success requires actual
   per-peer1 exchanges/returns, original pause clear and fresh world/clock/
   presentation progress at every endpoint. No race is run by the agent here.

## Audit work and preservation

Local evidence in `local/net4e5-review-v1/`: immutable copies of the three
available logs, manifests, line-numbered parsed records, semantic checks,
native disassembly/verification and four directional frame/hash correlations.
The complete E4 traces, per-peer ACK9 uniqueness, single pause per machine,
cached-final equality, zero diagnostic drops and phase1 nonprogress were checked
programmatically. This audit ran no new Node/WASM harness, build, GPU or Safari
test and claims no new functional acceptance beyond the supplied session.

Only this report is added outside ignored review files. Production, scopes,
callbacks, protocol EA, FIFO, registers/stack semantics, physics, clocks, saves
and prior previews remain unchanged. Final fingerprint verification finds all
954 pre-existing nonignored files unchanged, zero mismatches among114 protected
artifacts and eight unrelated files, and matching sizes/SHA-256 for the10
additional served E2B/E4 artifacts. `git diff --check` passes. Branch remains
`port-web`, HEAD `2aebc32`. No preview, cleanup, staging, commit or push.
