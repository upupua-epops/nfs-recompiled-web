# NET-2F: client VM retention at resource checkpoint 16

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, `port-web`.
Both original user logs belong to
`nfs3-net2e-host-ack15-preview-20261109T231037Z`:

* `browser-log-4.txt`: HOST, native role 1, stream 65544.
* `browser-log.txt`: CLIENT, native role 0, stream 4.

The user observes both Safari instances frozen on Synchronizing. This increment
analyzes the full files and adds a bounded native test; **no production admission
for 16 is implemented**, no game build is generated and no browser is run.

## Correlated sequence and NET-2E's native exit from 15

Times are UTC on 2026-11-09, using native observations' measurement timestamps
and individual transport events rather than the later JSON publication time.

| Time | Native/transport evidence |
|---|---|
| 23:22:55.524–.562 | Both endpoints complete the two original phase-1 calls, then enter `sub_49bab0`. Existing phase-1 handoffs total host 65 / client 23; recursive skips zero. |
| .777–.778 | Host enters `sub_4a6a10(60,15)` with ECX=0, sends type-4 payload `04fb0f00`; client receives it and original `sub_4a6c40` publishes request 15 at `0x4a6ccd`. |
| .787–.788 | Client's phase-15 wait consumes the matching native request, clears it and sends its original reply. Native return `0x4a6c38` reports expected 15; the next barrier entry has EDX=16 and ECX=1. |
| .788 | Host receives/consumes the reply. Its original handler reaches `0x4a6c8b` with ACK slot 1 = 15. `0x4a6c38` then reports expected 15 and ACK slot 1 = 0; the following `sub_4a6a10` entry has EDX=16 and ECX=1. |
| .788–.789 | Host native `0x4a60e0` sends `04fb1000`; the six-byte TX event has hash 4192296604. Client transport records the same six-byte RX/hash. |
| Thereafter | Client stays at pending PC `0x4a6b87`, expected 16, request zero. Host stays at pending PC `0x4a6ab0`, expected 16, ACKs zero. No original publication or return for 16 is captured. |

The host records 11 NET-2E handoffs, no recursive skips. This alone would not
prove progress: the **original callback publication, native phase-15 return,
ACK clearing and next loop index** demonstrate the intended transition.

The zero ACK after return is the original `0x4a6b60` store, not evidence of a
lost ACK. The client's zero request follows original `0x4a6c12`. Cancellation
and gates are zero in both sequences. The host counter advances from 5184 at
entry 15 to 5185 at entry 16; the new deadline is 12865 = 5185 + 7680.
This is consistent with native frame/loop restoration and deadline calculation.
There is no evidence of a NET-2E state-corruption or forced-success path here;
this does not prove arbitrary native memory or every later protocol state.

## Exact meaning and responsibilities of checkpoint 16

Pinned Modern executable SHA-256 remains
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The verified generation is the existing `modern-glide3-game-generation-1080-v1`.

* `nfs3hp.25.cpp`, `sub_49bab0`: the first car-resource synchronization loop
  iterates machine index **ECX** and calls `(60, 15 + ECX)`. Host callsite is
  `0x49bb04..0x49bb07`; client is `0x49bb80..0x49bb83`.
* Both logged entries for 16 show ECX=1 and EDX=16. Thus 16 corresponds to
  **machine index 1** in that first loop, the client in this two-machine session.
  It is not packet type 16, player ID 16 or EA global state 16. EA state remains 3.
* On the client, machine-to-player mapping and optional local car-resource
  preparation precede that call (`0x49bb39..0x49bb76`). This capture reaches the
  call; it does not establish which optional resource branches were taken or
  validate custom-car transfer. There is no evidence of a file-load wait here.
* `nfs3hp.27.cpp`, `sub_4a6a10`: the host constructs **type 4**, phase word 16,
  and sends it via `sub_4a60e0` at `0x4a6a74`. The host then iterates remote peers
  **ESI**, starting at 1. ECX's resource index and ESI's waiting-peer index are
  different concepts even though both are 1 in the observed two-machine case.
* The client must receive this request. Original `sub_4a6c40` writes 16 to
  word `0x7a229c` at `0x4a6cc7`; the pending compare at `0x4a6b87..0x4a6b94`
  then branches to `0x4a6bf7`.
* The original client completion path clears the matching request, leaves its
  critical section and sends the type-4 reply with identifier 16 to the host
  connection at `0x4a6c33`. It does not send that reply simply upon barrier entry.
* Host `sub_4a6c40` would resolve that connection to a remote machine using
  `sub_4a6650` and publish ACK 16 at `0x7a22ba + 2*peer`, instruction `0x4a6c84`.
  Only then can the host equal-phase path clear the ACK and complete its wait.

The car-transfer chunk tag 0x10 is unrelated to this frame: the observed packet
begins with **0x04**, with 0x0010 in the phase field. No new transfer protocol,
resource replacement or change to the order of the native loops is justified.

## End-to-end status of request and reply 16

| Stage | Observed result |
|---|---|
| Host constructs request 16 | Yes: native `0x4a60e0`, `type4Raw=04fb1000`. |
| Host sends it | Yes: six-byte transport TX, hash 4192296604. |
| Client transport receives it | Yes: corresponding six-byte RX event. Total RX 907 equals host TX 907, cumulative hash 3784453098 on both. |
| Client native select/recv processes it | No further progress: consumed remains **901**, queue **6**; recvCalls 42, peeks 28, readChecks 610 remain unchanged. |
| Client original callback publishes 16 | Not reached: last completed callback published **15**; request remains zero. |
| Client original completion/reply 16 | Not reached: no phase-16 return/send; TX remains **312**, identical to the count immediately after its phase-15 reply. |
| Host receives/consumes reply 16 | No such reply observed. Host RX=consumed=312, queue zero; cumulative hash 2554602884 matches client TX. |
| Host callback publishes ACK 16 | Not reached; the needed client reply has not been produced. |

The reconstructed frame `00 04 04 fb 10 00` uses the original two-byte length
prefix and the captured native payload. Its FNV-1a hash is 4192296604, matching
sender and receiver events. This combines payload/length/hash observations; the
log is not a separate full raw queue dump or an independent relay packet trace.
Endpoint counts/hashes prove transport delivery of this request without needing
to blame or modify the relay. Both streams report error zero and `dead=0`.
No assertion, abort or fatal WASM exception is recorded in either complete log.

## Current VM ownership and causal dependency

| Last sampled state | Host | Client |
|---|---:|---:|
| Main guest entry | `0x4f7fa0` | `0x4f7fa0` |
| Main local host-thread ID | 7498392 | 7498392 |
| Repeated native pending PC / expected identifier | `0x4a6ab0` / 16 | `0x4a6b87` / 16 |
| Recursive depth / queued contenders | 1 / 2 | 1 / 2 |
| Current outer hold in last native sample | 26,417.72 ms | 24,102.38 ms |
| Native clock / deadline | 5185 / 12865 | 4841 / 12521 |
| Connected-stream pending bytes | 0 | **6** |
| Receiver local thread ID / guest entry | 135604336 / `0x4df730` | 134951616 / `0x4df730` |
| Transport-wait witness stage / wakes / readmissions | 4 / 954 / 954 | **3 / 427 / 426** |

Identical numeric thread IDs across documents do not identify a shared thread
or mutex. Hold and wait intervals overlap and are not additive CPU durations.
Final Download log uses cached data: last native samples are approximately
23:23:22.207 host and 23:23:19.890 client, before their downloads. Holds are not
extrapolated past those samples.

**Demonstrated local cycle on the client:** its main thread retains the VM
waiting for request word 16; its original receiver has the request in transport
but cannot reacquire the VM to perform guest select/recv and EA dispatch. Stage 3
means the transport wake has completed and VM acquisition is pending. FIFO
orders contenders after release but cannot preempt this owner.

The host depends on the client's as-yet-unproduced reply. Its witness stage 4
records its last successful transport readmission; it is **not** evidence of an
active stage-3 wait or proof of its receiver's current instruction. Its latest
callback checkpoint is older than the repeated main-thread samples. Two queued
contenders alone do not identify every waiting thread.

Both main threads retain their VMs, but the first concrete missing processing
step is **client consumption of the host's request 16**. The host may encounter
another readmission problem after a reply is produced; these logs do not show
that reply arriving. Do not report a dropped/unconsumed host ACK 16 as an already
observed fact.

Repeated five-second observations keep both native counters and deadlines
unchanged while monotonic observation time/hold duration advances. This is not
a normally progressing timeout. It does not justify speeding up clocks, changing
deadlines, ACKs, physical simulation or the FIFO mutex itself.

## Controlled native reproduction

Only `tests/net2b_transition.cpp` changes in test code. The existing pinned
fixture and NET-2E runtime/profile are reused without modification.

The additional client-16 case replays the captured request and its framing,
queues a real FIFO receiver using an explicit semaphore, then executes 500
original NET-2E-profile client polls. Both existing policies remain inactive;
CPU and main-stack bytes remain unchanged around those policy calls. The six
bytes stay queued, recvCalls remains zero and native request remains zero.

A **test-only control release**, not a production hook or new policy, admits
actual adapter select/recv and the original `sub_4a6440` -> `sub_4a6c40` callback.
RX=consumed becomes 6, queue zero, and the genuine post-store checkpoint at
`0x4a6ccd` reports native request **16**. The next extracted original poll takes
Ready. No test writes request 16 to manufacture success.

Twenty of twenty repetitions pass, with zero observation drops/invalid reads.
Existing phase-1, phase-15, cancellation, CPU/stack, ownership/recursion and
NET-2E profile-only tests are retained and pass. This proves the blocked client
consumer and publication dependency, **not** execution of its full reply path,
production of a real client reply 16, host ACK 16 or complete synchronization.
There is no synthetic packet injection into a real game or Safari session.

NET-1 guest/address/join/connect, NET-2A observer, current-core FIFO, pause and
Glide3 ownership/thread tests also pass, as do the 14 generation/ABI checks,
launcher, isolated persistence and log-download tests. Runtime/graphics source
is unchanged; no new GPU or game run is claimed for this diagnostic increment.

## Minimum proposed correction — not implemented

The first justified new handoff is **client-only**, at `0x4a6b87`, expected phase
exactly **16**, with request 16 still pending. Require current VM ownership,
recursive depth one, actual queued contenders, native TCP kind 2 / EA state 3,
client role, no cancellation, mapped phase frame and active native connection.
Reuse the existing retirement-before-unlock and FIFO readmission primitive; let
the next original instruction reread the request and preserve the entire native
clear/reply sequence. Do not extend phase-1 or host-15 policy predicates, or add
a general barrier yield.

Acceptance must establish client original publication/return/reply 16 and trace
that reply into the host. Because the host also retains its VM at 16, another
host-side admission boundary is a concrete **risk**, not an ACK-delivery failure
already demonstrated by these logs. If the reply reaches the host but cannot
be consumed, a separate bounded host-16 reproduction can establish that next
condition. A client-only fix must not be advertised as resolving Synchronizing.

No new generic manual reproduction, diagnostic markers, instrumentation or
preview is needed to establish the current cause. The existing NET-2E preview
remains unchanged. Actual progress beyond Synchronizing remains unvalidated.

Evidence is under ignored `local/net2f-review-v1/`: original files, full parsed
records, deduplicated chronology, endpoint states, repeated native controls and
integrity checks. No cleanup, commit or push; all prior pending work is retained.


Integrity verification: all 59 protected artifacts (the original 49 plus
five NET-2C and five NET-2E artifacts), all 317 NET-2E production-source
fingerprints and the eight unrelated file hashes match. The checkpoint remains
`bc0ec6e56afc4756eaa4cdd797607aed69c79cab` on `port-web`; the index is empty.
Only this report, NET-1/NET-2E documentation and the native reproduction test
change in NET-2F. Existing previews, MEMFS policy, graphics, saved data and
all production synchronization policies are unchanged.
