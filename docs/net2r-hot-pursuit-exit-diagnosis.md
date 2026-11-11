# NET-2R — Hot Pursuit CLIENT teardown retention

## Conclusion and scope

The persistent failure is **CLIENT VM retention in the original teardown
barrier `(120,7)`**, at `0x4a6b87`. CLIENT enters before request7 is processed,
owns the VM at recursive depth1, and prevents its awakened TCP receiver from
reacquiring it. Request7 remains unpublished (`[7a229c]=0`), no identifier7
callback executes, and the native deadline clock cannot advance. The queue
contains6 bytes initially and340 later, with consumption fixed at495317.

HOST is different: NET-2P admission operates, its deadline clock advances,
and it eventually **times out**, sends the original tag4/identifier12 timeout
notification, marks the peer gate2 through `sub_49ecf0`, returns from teardown,
and resumes presentation. The user's observation that HOST returns to the
lobby is consistent with that native continuation. It is not evidence of a
successful ACK7 exchange in this session.

This is diagnosis only. No production, harness, admission guard, protocol,
renderer, timer, resource, save, existing documentation or preview is modified.
No Safari session, build, race or new Node/WASM fixture is run. The proposed
CLIENT admission remains subject to authorization and a reversed-order paired
reproduction; full Hot Pursuit exit is not declared fixed.

## Inputs, provenance and limitations

Baseline: `101ad037e8183742f90aa9567d770be90c3a7e45`, branch `port-web`.
Both extracts identify
`nfs3-net2p-finish7-preview-20261110T231852Z`, temporary MEMFS. Native
`hostRole` confirms the roles, independently of the filenames.

| Input | Role / established stream | Bytes | SHA-256 |
| --- | --- | --- | --- |
| `NET-2R-hot-pursuit-client-postrace-codex.txt` | CLIENT0 /4 | 1,902,326 | `c3495bb44171ab3725e22a971beca379c31646f9bcf814586a2c81d129a3f2c6` |
| `NET-2R-hot-pursuit-host-postrace-codex.txt` | HOST1 /65539 | 2,074,694 | `99fdced258f91f701085b6e05cfbf7a25c784f57d0faa64abe50c47dc7c012c9` |

Both supplied extracts were read completely. References below use their
**original `[source line N]` numbers**, not extract line numbers: C is original
`browser-log-6.txt`, H is `browser-log-7.txt`. The original files exist in
Downloads by metadata, but macOS denies reading their contents even after an
authorized elevated read attempt. This report therefore uses the supplied
extracts, not an invented reconstruction of the complete originals.

The extracts retain first35 context lines, selected earlier events and
nonperiodic events from00:53:30; periodic categories are sampled every30 seconds
and final snapshots are retained. Bounded histories can overwrite earlier
events. Event timestamps embedded in snapshots, rather than their later
publication time, establish transitions. Cross-instance times are not used to
measure network latency. `latest` means last instrumented PC, not a general
stack sample at download.

## Chronology, 2026-11-11 UTC

| Embedded time / published evidence | HOST | CLIENT / interpretation |
| --- | --- | --- |
| Before00:55:54; H5895 / C1934 | Normal coordination/rendering observations. | Native receiver consumes race traffic; main latest `4c55a0`. The user confirms HOST finishing and CLIENT's three arrests; their exact per-car decision times are not logged. |
| `00:55:54.24104` / `.24856`; H6484 / C2598 retained observer events | Observer0→5, then5→1 at `.24706`. | Observer0→5, then5→1 at `.25230`. These mean finishing/outside the world-observer scope, not EA barrier5/1 or a pause selection. |
| `00:55:54.35338`; C2000 embedded event | No request7 emission yet in the recorded HOST timeline. | Enters `4a6a10`, EAX120, EDX7, cancellation0, request0, native clock72930. |
| `00:55:54.37656`–`.38022`; H5974 / H5973 | Enters exact `4c556e`, sends four-byte payload **`04010700`** through `4a60e0`, and waits for peer1 ACK7. NET-2P handoffs begin. Clock339290, deadline354650. | By the first post-entry observation it is pending7 at `4a6b87`; its clock remains72930, deadline88290. |
| `00:56:01.568` publication; C2000 | Still waiting, but can release/reacquire VM. | Stream4 queued6, consumed495317; no identifier7 callback. Main depth1, two contenders, outer hold about7.2s. Receiver cannot publish request7. |
| `00:56:03.246` through`00:57:34.240`; H5973..H6122 | Clock340406→352056; depth1 holds are short, receiver progresses, queue0. ACK7 remains0. | C2059..C2167: same clock72930 and request0; queued6; VM hold grows37→97s. This is not a common frozen-clock failure at both endpoints. |
| `00:57:54.38076`; H6170 embedded event | Clock**354651 >354650**; emits **`04010c00`** to the peer. Then emits an18-byte native payload; peer gate becomes2. | Its receiver is still waiting for the VM. Identifier12 has not run its callback either. |
| `00:57:54.38254`–`.38258`; H6170/H6171 | Reaches `4a6b67`, native return`4a6c38`, then `4c5573`/`4c559d`. Cancellation0, input1→0. This follows the native timeout branch, **not ACK publication**. | No request7 consumption, response or return is recorded; wait continues. |
| `00:57:54.55966`–`.56022`; H6170 | Native payload sizes124,40,96,40 are emitted; the retained main PC is later`4a60e0`. H6154 observes native session-state activity; user sees lobby. | C2221: queued340, still consumed495317. Later traffic reaching transport does not grant callback execution. |
| `01:01:31`; H6481..6486 / C2595..2600 | Fresh receiver clock382306, queue0, presentation requests320 in the last graphics window. Cumulative scopes33/33, Finish7 returns3/3. | Pending7 at fresh sample`01:01:31.43568`, same clock72930, VM hold**337082ms**, three contenders, zero presentations/triangles in the last graphics window. Cumulative scopes24/24. |
| Downloads`01:01:37.670` / `01:01:39.542`; C2612..2616 / H6498..6502 | Final snapshots preserve continued HOST progress. | Final snapshots preserve the CLIENT retention. Cached race summaries do not override these fresher native/transport observations. |

The first demonstrated completion-path divergence is CLIENT entering a
pending7 wait **before its request callback**, while HOST later sends7 and
waits with working admission. This reverses the successful CLIENT-before-return
ordering in NET-2O/NET-2P. The exact first arrest/finish decision and the first
instant Loading appears are not instrumented and are not assigned timestamps.

## Native Hot Pursuit behavior

The original Modern executable is hash-pinned to
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Read-only comparison of **3,325 distinct instruction records in17 functions**
against the PE passes, including arrest completion, race-end selection,
teardown, callbacks, timeout and peer-gate update. Evidence and parsed logs
remain ignored under `local/net2r-review-v1/`; no generated C++ is hand-edited.

Sources below are in `build/modern-glide3-game-generation-1080-v1/`. NET-2P's
separate profile adds scopes/observations but preserves the native instructions.

* **Arrest representation:** `nfs3hp.0.cpp:4647`, `sub_401ff0`, increments the
  arrested car's dword`+0x2c8` at`402066..402075`. It compares this count with
  `[6fd4bc]` and sets state`[car+2c4]=4` at`40209e` when count>=threshold.
  Arrest association uses `+0x9a4`, set by `sub_401e40` and cleared here.
  HUD `sub_482b00`, `482bec..482c28`, reads the association/count and selects
  native text423, **ARRESTED**, for the terminal arrest condition. This is
  evidence for the meaning, rather than a guess from a comparison with3.
* **Threshold is configured:** `nfs3hp.21.cpp:3276`, `sub_474640`, multiplayer
  branch `47495f..474b10`, establishes the local-machine/player configuration
  and stores `[6fd4bc]=[6fd4b4]+1`. Retained native option observations show
  `[6fd4b4]=2` and race type`[6fd3b8]=3` on both ends (C2031/C2612,
  H6004/H6154). That configuration implies threshold3 on this initialization
  path. The actual per-car counter and derived threshold are not live fields
  in these logs: the third arrest is user-confirmed, not a captured store.
* **Race-end aggregation:** `nfs3hp.32.cpp:12501`, `sub_4ceae0`, dispatches
  race type3 through table`4ceacc` to`4ceb03`, which calls `sub_4ce960`
  (`.32.cpp:11998`). Its car-group tests accept terminal states3 and4 with
  native flag/time conditions; it also accounts for multiplayer peer gates.
  It does not end solely because a hardcoded global arrest counter equals3.
  Its success sets `[7d369c]=1` at`4ceb24` and preserves native state handling
  through `sub_4ce750`. We do not assign semantic identities to every car group
  or claim every conditional branch executed in this session.
* **Common exit:** `sub_4c48d0` calls that end aggregation; `sub_4c4e40`
  exits its world loop when`[7d369c]!=0`. Original cleanup `sub_4c4740`
  calls `sub_4c64e0` (`.30.cpp:33723`), which calls `sub_4c5560` at`4c650c`
  under its existing mode guards. `sub_4c5560` (`.30.cpp:29207`) sets EDX7,
  EAX120 and calls `sub_4a6a10` at **`4c556e`**, without a HOST-only branch.
  Only after return does it disable input and delete the input critical
  resource. An inventory of all26 direct barrier calls finds this as the
  unique immediate identifier7 invocation. CLIENT entry arguments and frame
  agree; no fabricated x86 return address is used to infer the caller.

Ordinary race traffic and native callbacks were progressing at both endpoints
before teardown. The logs do not contain a decoded transmission of the arrest
counter or the final per-car state. No claim is made that a particular GL ID,
packet length or unspecified byte transmits that state. The **exit coordination**
is concretely identified: native tag4 request7, CLIENT matched-request reply,
HOST ACK publication. It is the callback admission for this coordination that
fails; there is no evidence requiring a new arrest-specific packet or rule.

## Exact wait, callback and timeout contracts

`sub_4a6a10` (`.27.cpp:12980`) stores expected ID at`[EBP-4]` and computes
deadline`clock + (timeout << 7)`. The native128Hz clock makes120 correspond to
15360 ticks. CLIENT `4a6b87..4a6b94` compares request word`[7a229c]` with7.
On mismatch it calls original callback pump `sub_4e7630(0)`, then checks native
cancellation/connection and the deadline before looping. That pump is not a
VM unlock or an OS sleep. The receiver must independently acquire the same VM
to dispatch `4a6440 → 4a6c40`; only then can `4a6cc7` publish request7.
The matched CLIENT branch clears it under the original critical section and
sends the four-byte response at`4a6c33`. HOST maps that peer and publishes
ACK at`4a6c84` before consuming it in the native wait.

The decisive CLIENT dependency is:

`main pending7 owns VM → receiver stage3 awaits VM → request7 unpublished → main pending7`.

The timer also needs VM progress; CLIENT's72930 never reaches88290. FIFO
cannot admit a queued receiver until the owner releases. Neither a failed FIFO
ordering nor lost transport bytes is demonstrated.

HOST's native timeout at`4a6b08..4a6b33` sends identifier12, then calls
`sub_49ecf0` at`4a6b3a`. That routine (`.26.cpp:821`) sets the peer gate2 and
broadcasts native tag14 with the gate array. At return, `[7a22cc]=2` and
clock354651 confirm this path. Identifier12 inside **tag4** is a timeout
notification; it is not the separate **tag12** results-row protocol.
CLIENT callback `4a6c8d..4a6caa` would set native cancellation upon receiving
this notification, but cannot execute while CLIENT retains the VM.

### Important diagnostic qualification

`barrier_admission.h::checkpoint` labels every visit to **`4a6b67`**
`ACK-consumed`. Original code reaches that PC after timeout/inactive-peer
cleanup too; it only clears an ACK at`4a6b60` if the preceding comparison
matches. Thus this event name is not an ACK-success predicate. In this run:

* identifier7 callback counters are **zero on both ends**;
* HOST has no ACK7-published event, its slots remain0, and its exact timeout
  payload/deadline/gate changes are recorded;
* 33/33 and24/24 count valid scoped calls/exits, not successful exchanges of
  every native barrier. `hostFinish7` is intentionally zero on CLIENT because
  its scope is disabled there, even though CLIENT executes the native call;
* HOST3/3 returns are cumulative over its longer-loaded instance, not three
  verified ACK7 exchanges or necessarily three retries of this final race;
* admission-history drops are0 on both ends. Separately, HOST transition-audit
  drops=1; CLIENT transition drops=0. These are different counters.

No diagnostic label is changed in this documentation-only task. A later
instrumentation change should distinguish ACK match, timeout, peer-inactive
and cancellation at their original branches rather than calling all returns
success.

## Transport, VM and presentation evidence

C2599/H6485 snapshots (and final C2613/H6499) show:

| Field | CLIENT | HOST |
| --- | --- | --- |
| Main guest entry | `4f7fa0`, host thread7474296 | `4f7fa0`, host thread7499096 |
| Main PC / sample freshness | `4a6b87`, live`01:01:31.43568`, expected7 | Last instrumented`4a60e0` at`00:57:54.56022`; not a current blocked-PC claim |
| Main VM | Owner7474296, depth1, three contenders,337082ms outer hold | Short outer holds during pending7; final approximate owner0 |
| Receiver | Entry`4df730`, host131327472; stage3, wake38173 vs readmission38172 | Host164150576, stage2 transport wait, wake/readmission63815 |
| RX / consumed / queued | 495657 /495317 /**340** | 112846 /112846 /0 |
| TX | 112846 | 495657 |
| RX hash / opposite TX hash | 680668836 | 647102961 |
| Native wait clock |72930 fixed |339290→354651 during barrier, receiver382306 later |
| Transport | Established5, error0, dead0 | Established5, error0, dead0 |

Byte totals and cumulative FNV hashes match across opposite directions. This
supports delivery into transport, not callback completion or cryptographic
identity. Initially queued6 fits the captured four-byte request plus two-byte
native framing. Later334 bytes fit the observed four-byte timeout,18-byte gate
message and124/40/96/40-byte native sends, each with framing. Exact unread bytes
are not dumped; this is a source/size/hash correlation, not a raw-tail decode.

CLIENT's select/read/recv counters stop progressing while bytes remain queued;
its receiver is already awakened and blocked at VM readmission
(`guest.cpp::wait`, stage3 before`lockContext`). It cannot issue the next
native select/recv/callback. `pendingNativeCallbacks=0` does not mean no unread
network work. The additional contenders' precise live stacks are not captured.

C2595 records zero presents/swaps/triangles; H6481 records320 presentation
requests and487612 triangles in its last window. Requests are not certified
unique visible frames. Rendering stops downstream of CLIENT's native wait;
these data do not demonstrate a new WebGL, Loading-screen or texture defect.

## NET-2P coverage and proposed minimum follow-up

`experiments/net1/barrier_admission.h` authorizes
`{4c556e,120,7,HOST,Finish}` and explicitly invalidates the CLIENT Finish scope.
Therefore pending CLIENT7 cannot reuse an outer scope or obtain a handoff.
NET-2P correctly helps HOST retain receiver/timer progress; it does not cover
the reversed CLIENT ordering revealed here.

`tests/net2h_paired.cpp:517` deliberately unlocks CLIENT and waits for the
original request callback **before entering its native teardown function**.
That matched NET-2O, and proves its documented component, but does not exercise
NET-2R's missing-request-at-entry ordering. No prior20/20 result is relabeled
as a reproduction or fix of this new case.

**Proposal only:** first extend the isolated paired reproduction to enter
whole native CLIENT teardown before dispatching HOST request7. Require queue6,
request0, receiver stage3/real contention, depth1 and unchanged native clock
during further pending polls. Then test a CLIENT-only candidate at the already
audited **same callsite`4c556e`, `(120,7)`, PC`4a6b87`**, using the existing
retirement/release/FIFO helper and all explicit caller/CPU/thread/FS/frame,
role/session/peer/request-pending/cancellation/termination/ownership guards.

Acceptance must show the original CLIENT request publication, native reply,
HOST ACK7 callback/publication/consumption, both native returns and teardown
cleanup, with no timeout12 or forced state. Preserve the existing HOST rule.
Do not authorize all CLIENT waits, results34/35, other callsites or a condition
based on arrest count. No production change is authorized by this report.

## Regression and manual acceptance plan

1. Paired Node/WASM: both request-before-entry (NET-2P) and entry-before-request
   (NET-2R) orderings, separate VMs/receivers and original transport/callbacks.
   Check exact CPU/stack, cancellation, input critical lifetime and retirement
   before FIFO readmission. Use controlled thread events, not synthetic ACKs.
2. Negative admission cases: wrong site/arguments/ID/role/context, satisfied
   request, no contenders, recursion!=1, invalid peer/session, cancellation and
   termination. Exclude34/35 and unrelated waits. Re-run NET-2H/I/K/M/P and
   ABI/FIFO/thread/pause/relay/graphics/storage/download regressions if a
   production candidate is later approved.
3. Two-Safari normal race: both finish, original results and return to lobby.
4. Hot Pursuit: HOST finishes, CLIENT reaches the native three-arrest limit;
   require both to leave Loading and return to the lobby without peer timeout.
5. Reverse the roles (CLIENT finishes, HOST arrested) if the original session
   settings/vehicle roles permit it. Preserve the original game restrictions.
6. Require actual callback/ACK evidence and presentation/native continuation at
   both ends, not just scope counts or one responsive screen.

No generic new reproduction or preview is needed to locate the current
retention. Remaining unmeasured details are the per-car arrest stores, exact
race-end branch and raw queued payload. If later needed, capture only bounded
terminal-state/teardown-entry/exit-reason events and the first relevant framed
tag4 payload, not per-tick/draw logs. These details do not justify changing
arrest logic, clocks, relay or simulation.

## Preservation

The only repository change for NET-2R is this report. GFX-DEFAULTS-1 remains
pending and untouched. A read-only source fingerprint baseline checks805
existing tracked/pending files; all remain unchanged after writing this report.
All79 protected artifacts and the eight unrelated untracked files are checked
against their existing fingerprints. No cleanup, commit, push, browser use,
new build, preview or persistent-data access is performed.
