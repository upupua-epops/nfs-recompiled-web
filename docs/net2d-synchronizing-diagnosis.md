# NET-2D: native synchronization after phase 1

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, `port-web`.
Analysis of both original user logs from
`nfs3-net2c-phase1-preview-20261109T223942Z`. The user reports both Safari
instances displaying **Synchronizing**. No game/browser run was automated here.
No production behavior, admission policy, protocol or graphical code is changed.

## Endpoint identification and corrections to the initial summary

Roles below come from the established connection, native `hostRole` and final
VM/transport snapshots, not filename order or the initial pre-join role.

| Evidence | Host: `browser-log-2.txt` | Client: `browser-log.txt` |
|---|---:|---:|
| Actual phase-1 VM handoffs | 64 | 39 |
| Recursive skips / observation drops / invalid observations | 0 / 0 / 0 | 0 / 0 / 0 |
| Connected stream | 65543 | 4 |
| TX / RX / consumed / queued bytes | 901 / 312 / 306 / **6** | 312 / 901 / 901 / **0** |
| Pending native PC | `0x4a6ab0` | `0x4a6b87` |
| Expected barrier at that frame | **15** | **16** |
| Native counter `0x79c1a4` / deadline | 12226 / 19906 | 12566 / 20246 |
| VM owner host-thread ID / guest entry | 7494736 / `0x4f7fa0` | 7499008 / `0x4f7fa0` |
| Recursive depth / queued contenders | 1 / 2 | 1 / 2 |
| Last sampled current hold | 36,263.16 ms | 32,473.88 ms |
| Receiver host-thread ID / guest entry | 135602536 / `0x4df730` | 131401688 / `0x4df730` |
| Receiver stage / wakes / completed readmissions | 3 / 2658 / 2657 | 3 / 2236 / 2235 |

The initial user summary inverted these endpoint byte/handoff counts. In
particular, the six pending bytes are on the **host**, not the client. The client
is already waiting for **16**, not 15. Thread IDs are local to each document.
The current hold durations overlap other threads' waits and must not be summed.
These are repeated sampled wait PCs, not complete instruction-level stacks.

Host TX/client RX agree at 901 bytes, hash 3911411033; client TX/host RX agree
at 312 bytes, hash 2554602884. Both transports have `dead=0`, stream `error=0`.
Neither log records an assertion, fatal WASM exception or abort. This proves
transport delivery of these bytes, not completion of native processing.

## Correlated native chronology

UTC times below derive from the events' own measurement timestamps, not the
later five-second JSON publication or cached final-download timestamp. Millisecond
rounding can make a send and its callback appear to share a timestamp.

| UTC, 2026-11-09 | Host | Client |
|---|---|---|
| 22:51:52.534–.539 | `0x49acb1` calls `sub_4a6a10(60,1)` and sends native type 4, phase 1. | Original `sub_4a6c40` receives `04f90100`; `0x4a6ccd` records request word 1. |
| .567–.572 | Receiver dispatches the client's original reply. `0x4a6c8b` records ACK slot 1 = 1. First barrier returns at `0x4a6c38`. | First phase-1 call clears the matching request, sends its original reply and returns at `0x4a6c38`; enters `(30,1)` at `0x49acc0`. |
| .572–.574 | Second `(30,1)` sends phase 1; callback publishes ACK slot 1 = 1 again; second return and `0x49acc5` follow. | Callback republishes request 1; native code clears/replies, returns a second time and reaches `0x49acc5`. |
| .573–.574 | Both enter `sub_49acd0` and then `sub_49bab0`. | Same native preparation path. |
| .789–.790 | Enters `sub_4a6a10(60,15)`; original send payload `04fb0f00`, six framed bytes, hash 1134783067. | Transport receives that frame. Original type-4 callback publishes request **15** at `0x4a6ccd`. |
| .797 | Still waiting for peer ACK 15. | Enters its own `(60,15)`, finds request 15, clears it, sends original reply `04fb0f00`, returns at `0x4a6c38` with expected barrier 15, then calls `(60,16)`. |
| .798 | Six-byte reply reaches stream 65543, hash 1134783067. RX becomes 312, consumed remains 306. No subsequent type-4 callback for 15 is observed. | TX is now 312. No subsequent incoming barrier-16 request is observed. |
| Until final samples | Repeated host pending PC, expected 15, counter 12226, ACKs/gates zero; hold grows beyond 36 seconds. | Repeated client pending PC, expected 16, counter 12566, request zero; hold grows beyond 32 seconds. |

### Why phase 1 is now demonstrated

Both endpoints have two matching request/ACK publication sequences and two
phase-1 returns, then `0x49acc5`, `sub_49acd0` and `sub_49bab0`. Cancellation is
zero and all gates remain zero. The original equal-phase branches are the
conditions explaining these returns; there is no timeout, disconnected-peer or
cancel indication in these sequences. In particular, **zero final ACK words do
not mean that the earlier ACKs never existed**: the native host clears a consumed
matching ACK at `0x4a6b60`; the client clears its request at `0x4a6c12` before
replying. These writes remain original instructions.

## What barrier 15 actually means

Pinned Modern executable SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Verified translation: `nfs3hp.25.cpp`, `sub_49bab0`, and `nfs3hp.27.cpp`,
`sub_4a6a10`, `sub_4a6c40`, `sub_4a6650`, `sub_4a6690`.

* `sub_49acd0` calls `sub_49bab0` at `0x49acdb`, **before** its later global
  barrier 31 at `0x49acea`.
* `sub_49bab0` iterates machine indices ECX from zero to the native machine
  count at word `0x7a2276`. Host `0x49bb04..0x49bb07` and client
  `0x49bb80..0x49bb83` call `sub_4a6a10(60, ECX + 15)`.
* Thus **15 is the checkpoint for machine index 0**, and 16 for index 1, in the
  first per-machine resource synchronization loop. It is not an EA session state
  or packet type 15; the EA session state remains 3 and the packet type is 4.
* The surrounding optional car-resource path resolves machine-to-player mapping
  with `sub_4a6690`, car identity with `sub_439520` / `sub_439990`, and descriptor
  flags through `sub_439530`. Local tests of flags 0x40 and 0x01 decide whether
  resource preparation/transmission is attempted. Their higher-level names are
  not inferred solely from the bits.
* `sub_49b800` prepares resource metadata and paths. PE strings at `0x53c59c`
  and `0x53c5a8` are `\carp.txt` and `car.VIV`. `sub_49b9b0` sends chunks of
  at most 0xd0 bytes. These paths use metadata/chunk tags 0x0f/0x10 and later
  0x11/0x12, **distinct from type-4 barrier identifiers**.
* A second resource loop uses `ECX + 23` at `0x49bc3b` / `0x49bc5c`, followed
  eventually by barrier 31. None of these later checkpoints is established as
  reached by this capture. Optional resources having code does not prove that
  this particular session transferred custom cars or that such transfers work.

The host is waiting in the first loop's index-0 barrier. The client finished
that checkpoint and moved to index 1. Nothing here requires changing vehicle
resources, simulation, participant count or the original synchronization order.

## The six-byte reply and first missing processing stage

The original client send at .797 contains type-4 payload `04fb0f00`. Reconstructing
its original two-byte length prefix gives `00 04 04 fb 0f 00`; FNV-1a is 1134783067,
matching the client's `net1-tx-bytes` and host's `net1-rx-queue` event at .798.
This identification combines native payload, sender/receiver events, byte counts
and hashes; the diagnostics do not contain an independent full raw queue dump.

| Stage | Demonstrated status |
|---|---|
| Host request 15 generated/sent | Native `0x4a60e0`, four-byte payload; successful six-byte transport send. |
| Request delivered/consumed on client | RX reaches 901 and consumed reaches 901; original type-4 callback publishes 15. |
| Client reply 15 generated/sent | Native send before barrier-15 return, six-byte TX witness. |
| Reply delivered to host transport | Six-byte RX event plus final RX 312, queue 6, matching cumulative hashes. |
| Host `select` / `recv` for that reply | No native consumer progress after the queue event: consumed stays 306, recvCalls 15 / peeks 10 / checks 960. |
| Host original EA type-4 processing for 15 | Not executed in the observation; receiver is waiting for VM readmission. No ACK 15 publication observed. |
| Host request 16 | Not produced in the captured native sequence; host has not completed 15. |

This is **not a transport loss or a demonstrated dropped ACK**. The reply has
reached the host transport but not its original consumer. The client's empty
queue is expected at this point: it needs a request the host has not produced.

## Demonstrated retention mechanism and remaining limits

Host main guest entry `0x4f7fa0` repeatedly owns the VM at `0x4a6ab0`, expected
15, depth one, with two queued contenders. Receiver entry `0x4df730` is in stage 3
(transport wake complete, VM readmission pending). Original `sub_4a6c40` would
resolve that connection with `sub_4a6650` and publish word 15 to ACK slot 1 at
`0x4a6c84`. The owner cannot see that publication until it lets the receiver run.
NET-2C intentionally accepts only expected barrier **1**, so its handoff remains
inactive here. This is established from the new sequence and reproduction,
rather than assumed from the earlier phase-1 failure.

The client also holds its VM at `0x4a6b87`, expected 16, with a stage-3 receiver.
At present its stream has no bytes pending; that wait depends on the host's
incomplete checkpoint. A future arriving request 16 could encounter the same
admission problem, but the current logs do **not** demonstrate consumption or
publication of 16. Do not declare a complete synchronization repair from a
host-only phase-15 control experiment.

Repeated snapshots keep the host native counter at 12226 and client at 12566,
with unchanged future deadlines, while host monotonic observation time and outer
hold durations advance. Timer progress stops under retained VM ownership. The
receiver is one confirmed contender; the second queued thread is not individually
identified by these snapshots. There is no basis for accelerating a clock or
claiming a normal timed wait will expire in these observed conditions.

## Reproduction, regressions and preservation

Only `tests/net2b_transition.cpp` changes in executable test code. It reuses the
verified extraction of original pending branches and original EA callback. No
runtime, generator/profile, shared mutex, launcher, renderer or protocol source
changes in NET-2D. No generated C++ is edited.

The test replays the logged phase-15 payload and original framing in the isolated
transport. Explicit queue semaphores establish a real FIFO contender; no arbitrary
sleep establishes the interleaving. Both original/admitted-by-NET-2C pending
polls remain Pending for 500 iterations, with six queued bytes, no callback and
zero native phase publication. NET-2C is verified not to intervene for phase 15.
A **test-only** control release admits real select/recv and the original
`sub_4a6440` dispatch to `sub_4a6c40`; host ACK/client request becomes 15 and the
next original poll takes Ready. No test writes the ACK/request to manufacture
that result. Both controls pass in 20/20 repeated Node/WASM runs, retaining all
NET-2C phase-1, cancellation, recursion, CPU and retirement checks.

The client phase-15 control tests the callback contract, not a claim that the
real client was stuck at 15: its real pending value is 16. These bounded extracted
polls do not execute the entire loading/transfer sequence or validate racing.

Pass: 12 profile/ABI generation checks; NET-1 guest/address/join/connect;
NET-2A lobby observer; FIFO, pause, current-core graphics ownership/threads;
real isolated WebSocket relay; temporary/persistent launcher, isolated storage
and log-download regressions. The existing native stream test also passes.
No real browser user databases or saved data are accessed by the test doubles.
No gameplay build is generated: current logs already identify the pending PCs,
expected identifiers, delivery boundary and retained ownership. Another passive
capture is unnecessary for this diagnosis.

The 49 previously protected artifacts **plus five NET-2C artifacts** are checked
against recorded sizes/SHA-256, as are 317 NET-2C source fingerprints and the eight
unrelated files. The NET-1 checkpoint, main URL and prior previews remain intact.
Build/link here is for the isolated test only. No cleanup, commit or push.
Evidence is retained under ignored `local/net2d-review-v1/`.

## Next minimum action: proposal, not implemented

Evaluate a separately opted-in **host-only** handoff at `0x4a6ab0` for expected
15 in the verified `sub_49bab0` index-0 resource synchronization call
`0x49bb07`. Require native TCP kind 2 / EA session state 3, correct host role, active mapped remote
connection, pending native ACK/gate, no cancellation, actual queued contenders
and recursive depth one. Preserve the existing graphical retirement and FIFO,
all original rereads, callback publication, clearing, replies and deadlines.
Keep the phase-1 policy and all other barrier callers unchanged.

Acceptance must capture host original type-4 publication of 15, consumed 312,
native barrier-15 return and subsequent request/state, not merely an unfrozen
screen. The client is already at 16: preserve evidence of that next boundary and
stop if the next request cannot be consumed. This proposal intentionally does
not authorize a generic handoff for every barrier or claim that a host-only
change finishes Synchronizing. Any client-16 change needs a specific contract/
reproduction review; later resource checkpoints remain out of scope.

No further generic manual reproduction or markers are needed for this diagnosis.
Both Safari instances progressing beyond Synchronizing remains **unvalidated**.


## Authorized follow-up: NET-2E

The subsequent authorized increment implements only the host ACK-15 handoff;
see [NET-2E host ACK 15 admission](net2e-host-ack15-admission.md). The proposal
above describes NET-2D's unchanged behavior. Barrier 16 remains unchanged, and
progress beyond Synchronizing still requires both real Safari instances.
