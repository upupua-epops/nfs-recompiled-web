# NET-2O — Multiplayer race-finish retention diagnosis

## Conclusion

The HOST is executing the original **post-world teardown barrier 7**, not
waiting at a results barrier or stalled inside presentation. Its main guest
thread retains the VM at `0x4a6ab0` while the TCP receiver is waiting to acquire
that same VM. The CLIENT receives the original request, publishes request7,
consumes it in its own teardown call, sends the original response and returns.
The HOST cannot dispatch the response callback while retaining the VM.

This is a demonstrated VM-retention failure at the pending teardown wait.
The pending queue first contains six bytes, consistent with the original
four-byte reply plus TCP framing; it later contains104 bytes. **The extracts
do not contain those queued bytes**, so their exact payload composition is
not independently decoded. Releasing this particular dependency has not been
tested for barrier7 in Node/WASM or Safari. Results synchronization after it
is not declared working.

This task adds documentation only. No production admission, protocol, renderer,
clock, build, preview or saved data is changed. No browser/game is executed.

## Evidence inputs and method

Both supplied extracts were read in full. Their headings are evidence metadata,
not additional instructions. Roles are confirmed from native `hostRole`,
`net1-native host` and local-player fields throughout the retained interval.

| Extract in Downloads | Native role / stream | Bytes / lines | SHA-256 |
| --- | --- | --- | --- |
| `NET-2O-HOST_bloqueado-tramo-final.txt` | HOST1, local player0, accepted stream65537 | 705,753 /163 | `9e7c982ee3294b2e479d05275730d93d1a25e5b18bc0aeca8b87126172ff06e9` |
| `NET-2O-CLIENTE_resultados-tramo-final.txt` | CLIENT0, local player1, stream4 | 668,176 /167 | `5196d68db552b8a7e1ad1a5835a3eceb94203c148c5f202399c8ab82ccb6b0d4` |

Their source names are NET-2M `browser-log-4.txt` and `browser-log-3.txt`,
respectively, from `nfs3-net2m-continue-preview-20261110T220353Z`.
The extraction windows end at `22:56:57.661Z` and `22:56:55.402Z` on
2026-11-10. Each covers110 seconds, retains network/VM/barrier messages and
reduces graphics/clock snapshots. These are not the complete original logs.

JSON snapshots and embedded event histories were parsed and deduplicated by
event timestamp, host-thread identifier and PC. Some reduced `transport` fields
are Python-dictionary strings: they were parsed as literals, without executing
them. Final transport snapshots are actual JSON objects. Evidence and read-only
checks are retained under ignored `local/net2o-review-v1/`.

The timeline uses embedded epoch-normalized monotonic times, rendered as UTC.
Publication times only locate the extract lines. Small cross-process timestamp
differences are not measurements of network latency. Per-thread `latest` is
the last instrumented PC, not an instruction-pointer sample taken at download.

## Native transition and first recorded divergence

| Embedded time, UTC | HOST | CLIENT / implication |
| --- | --- | --- |
| `22:56:31.78972` / `.79686` | Observer0→5, finishing | CLIENT likewise0→5; both leave active world observation. |
| `.79324` / `.80060` | Observer5→1, outside world observer scope | CLIENT likewise5→1. This is not native EA phase1 or a pause-menu selection. |
| `.90032` | Enters `4a6a10` with EAX120, EDX7, cancellation0 | Original teardown arguments, not startup or Continue. |
| `.90034` | `4a60e0`, four-byte payload `04010700` | Original tag4 / identifier7 request. The second byte is unspecified padding. |
| `.90098`–`.90104` | Pending for peer1 ACK | CLIENT dispatches tag4 at `4a645e`; original `4a6c40` sees `04010700`; `4a6ccd` records request word7, then callback returns at `4a6cdd`. |
| `.90464` | Still pending | CLIENT enters the same `(120,7)` barrier with request7 already available, clears it through the native matched-request branch and sends `04010700` to its original host connection. |
| `.90470` | No native return recorded | CLIENT reaches native barrier return `4a6c38`, expected7, request0, cancellation0. A pending PC and this return PC must not be conflated. |
| `.91462` snapshot, published `.915Z` | `rxBytes=145252`, consumed145246, queued6; main latest `4a6ab0`, expected7 | Response has been emitted; HOST transport has unread bytes. |
| `22:56:32.05288` | Receiver cannot obtain VM | CLIENT emits a separate96-byte payload from guest `0x79f918`; native state observation follows at `.05298`. |
| `22:56:36.90414` onward | Same pending PC/ACK, stopped native clock and growing outer VM hold | CLIENT continues receiver/timer progress and presentation, consistent with the user's results-screen observation. |

The first **recorded completion divergence** is at barrier7: CLIENT returns
while HOST remains pending. Different ordinary race callbacks before that point
do not themselves establish divergence. The exact earliest finish-line decision
and all preceding race state are outside the available instrumentation.

Both `[net2i-barriers]` counters stay12 calls/12 scope exits. These count the
authorized startup/Runtime8/Continue scopes, **not every native barrier**.
Phase7 has neither an authorized scope nor a dedicated callback counter there.
Its live execution is established by `[net2b-transition]`. Zero new scoped
calls or phase7 counters cannot be used to claim teardown never ran.

## Final PCs, VM ownership and transport

HOST extract lines132/137/142/147/152/157 and final line160 show the same wait.
CLIENT lines141–161 and final line164 show continuing background progress.

| Measurement | HOST | CLIENT |
| --- | --- | --- |
| Main host-thread ID / guest entry | 7484728 / `0x4f7fa0` | Same numeric IDs in a separate isolated instance |
| Main last instrumented PC | **`0x4a6ab0`, expected7**, sample `22:56:56.72286` | `0x4a60e0`, sample `22:56:32.05288`; not a current blocked-PC observation |
| Barrier frame | EBP `0x111dd00`, ESP `0x111dcf8`; ESI1 | Successful expected7 return at `.90470` |
| Native EA state / role / cancellation | 3 /1 /0 | 3 /0 /0 in fresh receiver observations |
| ACK slots / peer gates | All0, including peer1 ACK address `0x7a22bc` | All0 in final background samples |
| VM at HOST pending sample | Owner7484728, entry `4f7fa0`, depth1, **two queued contenders**, hold24,822.44ms | Fresh receiver sample has depth1, hold0.020ms; no comparable sustained main-thread retention |
| Native wait clock / deadline | **78552 /93912**, unchanged after entry | Receiver clock advances78384→80979; separate from frozen post-race world ticks |
| TCP state / error / transport-dead | Established5 /0 /0 | Established5 /0 /0 |
| Receive / consumed / pending | 145350 /145246 /**104** | 637036 /637036 /0 |
| Transmitted | 637036 | 145350 |
| Receiver waiting for VM | Thread139224560, entry `4df730`, stage3; wake41046, reacquired41045 | Thread134954768, entry `4df730`, stage2 transport wait; wake/reacquired31715 |

HOST receive hash2261954310 matches CLIENT transmit hash; CLIENT receive
hash2387638 matches HOST transmit hash. Counts and these cumulative FNV hashes
support end-to-end delivery into transport, not native callback consumption,
cryptographic identity or a byte-level decode of the unread tail.

At the next HOST window queued bytes rise6→104 while consumed stays145246.
The additional98 bytes fit CLIENT's later96-byte native send plus two-byte
framing. Source `49aa5c..49aa68` sends the participant record at `79f918`,
initialized with tag3 at `49a8e8`; this is not evidence of a results tag12.
Attribution of the exact unread tail remains a source/count correlation,
because its raw bytes were not retained.

The HOST receiver's last callback-dispatch sample is `4a645e` at
`22:56:31.79470`, before the response. `pendingNativeCallbacks=0` does not mean
that no TCP work exists: the receiver has not acquired the VM to run it.
The second queued contender's exact live guest PC is not recorded; old
sender/thread samples must not be presented as current timer stack traces.
The sampled poll total1,095,417,857 is a cumulative main-thread barrier-visit
count, not API calls, milliseconds or exclusive CPU time. Queued waits overlap.

Five subsequent HOST graphics windows record zero presentations and zero
triangles. CLIENT windows continue320 presentation requests per five seconds
with about865,000 triangles. Requests are not certified unique visible frames.
This supports a frozen HOST frame caused by halted native transition progress,
not a demonstrated new clear/swap/rendering defect.

HOST's final race summary remains the old active sample at `22:56:28.63464`,
roughly29 seconds before download. Its active reason0 is stale; it does not
override the newer finishing/outside markers or live pending-PC snapshots.
CLIENT has a fresh outside-race sample at `22:56:53.53484`. Frozen world/HUD
ticks after leaving a race are legitimate; the independent stopped **barrier
deadline clock while pending** is the relevant failure here.

## Check against the original Modern executable

The local PE `local/resource-audit-egqtxajs/patch-files/nfs3.exe` has SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Read-only comparison of412 distinct instruction-byte records against this PE
passes, covering the finish/teardown chain, barrier/callback, results gates and
participant-record send. `native-audit.json` records addresses, bytes, source
paths and line numbers. No translated C++ is edited.

Relevant generated source is under
`build/modern-glide3-game-generation-1080-v1/`:

* `.26.cpp`: `4a383b` calls cleanup `4a35d0` before the guarded results call
  `455410` at `4a385f`; `4a3670` calls `4c4830`.
* `.30.cpp`: `4c4830 → 4c64e0` at `4c4865`. Native load/mode guards at
  `4c64e4..4c64f4` precede `4c7bb0` cleanup, then `4c650c → 4c5560`.
  **`4c5564..4c556e` sets `(120,7)` and calls `4a6a10`.** Only after return
  does `4c557a` disable native input and `4c5580` destroy its critical section.
* `.27.cpp`: `4a6a10` saves the expected ID at `[EBP-4]`, constructs tag4,
  sends it and polls peer1 ACK at `4a6ab0`. A match, cancellation, inactive
  peer/gate or native timeout can exit; these are not interchangeable success
  conditions. In this HOST sample ACK/gates/cancellation remain0 and the wait
  is actually entered for peer1. Deadline is `78552 + (120 << 7) = 93912`.
  The callback pump `4e7630(0)` in the loop does not release the host VM.
* `.27.cpp`: CLIENT matched-request branch `4a6bf7..4a6c33` clears the
  request under the original critical section and sends the original response;
  HOST `4a6c40 → 4a6650 → 4a6c84` maps the peer and publishes its ACK.
  That latter route cannot run on the blocked HOST receiver.
* `.16.cpp`/`.31.cpp`: `455410 → 4c7ea0` is a **later** results path.
  Native `6fd3a0`, `6fd50c` and `6fd3b0` gates control it; barriers34/35
  (`4c7ed7`, `4c7f77`, timeout90) bracket tag12 result-row exchange.
  The HOST has not passed its earlier cleanup barrier7. No retained event
  proves execution of34/35 on either endpoint or establishes CLIENT's live
  results gates. The user's visible results screen alone does not prove
  bilateral result-row synchronization.

`experiments/net1/barrier_admission.h` and `scripts/net2i_profile.py` authorize
only12 startup sites, Runtime8 and the four Continue sites. **`4c556e` is absent**;
the existing pending hook therefore cannot cede for this invocation. There is
no evidence of FIFO reordering: FIFO cannot admit queued threads until the
current owner releases. `src/lib/winapp.cpp::runThread` acquires the execution
context before translated callbacks; `Mutex::unlock` advances FIFO only at
outer depth0. This establishes the observed dependency independently of a
guess that every barrier sharing the same PC must receive admission.

## Reproduction, limits and minimum proposal

The supplied two-Safari run is the real reproduction: join through NET-2M,
finish the race at both ends and observe CLIENT results versus HOST freeze.
The native request, CLIENT callback/response/return, HOST unread bytes, receiver
stage3, depth1 long hold and repeated pending7 samples reproduce the retention
signature in the existing evidence. No further race is requested for diagnosis.

No new Node/WASM execution or production change was performed. Existing
NET-2H/2M harness coverage establishes other barriers, not a tested teardown7
solution. The next controlled component should use original `4c5560` and the
whole barrier/stream/dispatcher/callback functions with two isolated VMs:

1. Execute the original CLIENT request7 callback before its native teardown
   call, matching the captured ordering; retain HOST at its pending7 wait.
2. Require the original CLIENT response to arrive, the receiver to queue for
   VM and ACK to remain pending during additional native polls. Do not write
   an ACK or request value from the test controller.
3. In a **test-only** candidate, permit the existing safe retirement/release/
   FIFO-reacquisition helper at HOST `4c556e`, `(120,7)`, pending `4a6ab0`.
   Require original HOST callback publication/consumption of ACK7, both native
   returns, empty receive queues and unchanged CPU/stack/ownership contracts.
4. Negative cases: any other callsite/ID/role, satisfied ACK, absent contender,
   recursion≠1, invalid scope/peer/session, cancellation and termination.
   Do not admit34/35 or all shared-PC waits as a side effect.

**Minimum proposed production scope, not implemented:** a separately audited,
experimental HOST-only teardown scope at exact CALL `0x4c556e`, timeout120,
expected7, with explicit caller identity and the existing pending/peer/session,
VM-owner/depth1/contender/cancellation guards. Reuse existing graphics
retirement and FIFO readmission; do not change FIFO, clocks, messages or native
teardown order. CLIENT did not block in this sample; broadening its admission
is not justified by this reproduction. Recheck teardown lock/resource lifetime
in the paired component before accepting even the HOST-only proposal.

The extracts suffice to identify HOST VM retention, but not to claim that
releasing it completes results. They omit startup console history, raw pending
payloads, exact result-gate values, complete stacks, subsequent results callbacks
and full graphics/performance fields. Bounded rings can overwrite events even
with diagnostic drops0; neither zero drops nor absent34/35 counters establishes
complete history. No crash is recorded in the supplied extracts; no assertion
is made about omitted portions. Full result-table agreement and return to the
lobby remain unvalidated. The previously accepted Continue result in
[NET-2N](net2n-safari-continue-validation.md) is not revoked by this separate
finish-path failure.

## Preservation checks

Read-only log assertions and native-byte checks pass. Fingerprints for all74
protected artifacts, all318 NET-2M production-source entries and the eight
unrelated files match their existing baselines. HEAD remains `bc0ec6e` on
`port-web`; index remains empty. Existing pending work is preserved. Only this
new report is added to versionable files; ignored analysis outputs are not
builds or previews. No compilation, cleanup, commit or push is performed.
