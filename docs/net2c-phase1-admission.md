# NET-2C: phase-1 VM admission

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, `port-web`.
Preserve NET-1, the uncommitted NET-2A/2B work and all protected artifacts.
This increment fixes only the two demonstrated pending phase-1 barrier PCs.
It does not validate multiplayer racing or replace the original EA protocol.

## Real Safari evidence before the correction

Both supplied logs belong to `nfs3-net2b-transition-preview-20261104T143511Z`.
Roles are determined by native/transport observations, not the filename suffix:
`browser-log.txt` is **client**; `browser-log-2.txt` is **host**.
No assertion, WASM trap or fatal exception is recorded. Export remains responsive.

| Final sampled state | Host | Client |
|---|---:|---:|
| Pending native PC | `0x4a6ab0` | `0x4a6b87` |
| Expected barrier | 1 | 1 |
| Native counter `0x79c1a4` / deadline | 7827 / 15507 | 7639 / 11479 |
| Barrier checkpoint visits at publication | 1,262,993,409 | 1,010,892,801 |
| VM entry / recursive depth / queued threads | `0x4f7fa0` / 1 / 3 | `0x4f7fa0` / 1 / 3 |
| Current outer VM hold at sample | 24,016.66 ms | 18,814.10 ms |
| Connected virtual stream | 65542 | 4 |
| Received / consumed / still queued bytes | 300 / 196 / 104 | 791 / 791 / 0 |
| Receiver stage / wakes / completed VM reacquisitions | 3 / 1661 / 1660 | 3 / 1092 / 1091 |

The visit counts are approximately **1,263 million and 1,011 million**, not an
additional factor of 1,000, and are not packets, frames or completed callbacks.
Hold/wait durations overlap between threads; they are not exclusive CPU time.
Identical numeric thread IDs across documents do not identify one global thread.

Host TX 791 matches client RX 791, including hash 1354654617; client TX 300
matches host RX 300, including hash 2038019524. Both transports report no error
or death. Thus these bytes reached both transports. The host's 104 queued bytes
have not reached its native consumer. Queue length alone does not decode their
contents: it is compatible with a 98-byte player record plus a six-byte phase
frame, but the full outstanding payload is not exported in this observation.

The client already executed the original type-4 handler at 23:13:40.9639 UTC,
with captured payload `04f90100`: type 4, nonsemantic padding, phase word 1.
Its publication checkpoint `0x4a6ccd` shows request `0x7a229c=1`.
The first `sub_4a6a10(60,1)` then reaches native return `0x4a6c38`;
`0x49acc0` starts **the second** `(30,1)` call, which stalls at `0x4a6b87`.
The host remains in its first `(60,1)` call, with no type-4 dispatch observed.
The client is therefore not stuck waiting for its very first phase-1 message.

## Original executable and the dependency cycle

Pinned executable: `nfs3.exe`, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Its verified translation is `nfs3hp.27.cpp`; the callback table at `0x55eccc`
contains `0x4a6c40`. The fixture checks that PE entry and generation fingerprints.

* `sub_49abd0`, `0x49acb1` and `0x49acc0`, calls the barrier twice with phase 1.
* `sub_4a6a10` builds and sends the original type-4 request/reply. `[EBP-4]`
  contains the expected phase. EDI holds the native deadline; it is not a host
  timestamp and is never rewritten by this adaptation.
* At host `0x4a6ab0` (`8d1436`), ESI is the remote machine index. The next
  instructions extract the word `0x7a22ba + 2*ESI`, compare with the expected
  phase, and branch to `0x4a6b3f` when equal. Native gates at
  `0x7a22ca + 2*ESI`, connection activity, cancellation and deadlines still apply.
* At client `0x4a6b87` (`a19a227a00`), the high word of the dword at `0x7a229a`
  is `0x7a229c`. Equality takes the original branch to `0x4a6bf7`.
* Pending iterations call `sub_4e7630(0)` and check the original cancellation,
  connection and deadline conditions. These observed paths retain VM ownership.
* The receiver entry `0x4df730`, body `sub_4f68c0`, must reacquire the VM before
  guest select/recv and original EA `sub_4a6440` dispatch can run.
* Original `sub_4a6c40` resolves connection to machine using `sub_4a6650` on
  host and writes its ACK at `0x4a6c84`. Client writes the phase request at
  `0x4a6cc7`. The original critical-section APIs also require VM readmission.

This is a demonstrated dependency cycle: the barrier owner waits for native
publication while preventing the queued native receiver from running. FIFO
admission is fair **after release**, not preemptive. Timer workers also wait,
explaining the immobile native counters without establishing a clock defect.
Changing clocks, deadlines, ACKs or protocol messages would conceal that cycle.

## Minimal NET-1-only correction

`prepare-net1-address-profile.py --phase1-admission` inserts exactly two calls,
before the pinned instructions above, in a **new derived profile**. Removing
those calls recovers every original instruction. No generated C++ is edited.
The option is off by default; it is separate from NET-1's existing join handoff.

`net1::phase1Admission` requires all of:

* One of those two PCs, current VM ownership, native TCP transport kind 2,
  EA session state 3, expected barrier 1, no native cancellation, matching role.
* A still-pending native word. Host additionally requires an in-range remote
  machine, open gate and mapped active connection; client requires its active
  connection. Invalid frame/connection ranges do not release ownership.
* A successful nonblocking VM metadata snapshot, actual queued contenders and
  recursive depth exactly one.

It then calls the **existing** `unlockContext` / `lockContext`. Unlock invokes
existing graphical retirement while still owning the VM; lock uses the unchanged
FIFO. No guest pointer/reference spans the boundary. CPU, registers, flags, stack,
TLS, ACKs, cancellation and native deadlines are not written by the helper.
The following original instruction rereads native state after reacquisition.
There are no sleeps, timer waits, forced successes or synthetic production data.

Nested depth is left unchanged and counted, rather than partially released.
The observed failing paths have depth one. A future recursive caller would remain
an explicit diagnostic limitation, not silently acquire different semantics.
Metadata contention skips this opportunity and the native loop continues.

The existing transition export adds host/client handoff counts and recursive
skips; only the first four handoffs per role print a line. The existing 64-event
recent ring and sampled wait PCs continue. First 32 phase-1 publications, returns
and subsequent loading milestones are also retained, with an omitted count, so
later events cannot erase all evidence of barrier completion. Exports read copied
host data with try-locks; Download log uses the existing JS cache and makes no
VM request. These are bounded observations, not a complete instruction trace.

## Controlled tests and their limits

The extended `prepare-net2b-transition-fixture.py` extracts both original pending
paths plus the admitted versions, original EA dispatch/callback and connection
lookup. Outgoing fixture branches become bounded Ready/Pending/Cancelled/
PeerClosed/Deadline outcomes; this does **not** replace production control flow.

Twenty of twenty repeated Node/WASM runs pass. Each uses explicit FIFO queue
semaphores, actual adapter select/recv,
six controlled test bytes, original EA dispatch/type-4 code, and real Win32
critical-section APIs. These bytes exist only in the isolated test transport.

* Before: 500 original polls on **each role** keep the receiver blocked and its
  native phase word zero.
* After: the production handoff admits that receiver; native code publishes the
  host ACK / client request and the extracted native poll takes Ready. The client
  phase-1 test is repeated with a new controlled stream.
* An original client type-4 phase-12 cancellation takes the native Cancelled exit;
  no cancellation is suppressed.
* Wrong PC, transport, role, EA phase, expected phase, native cancellation,
  completed phase, inactive connection, host gate/index, invalid frame/connection,
  recursive depth and no-contender cases do not release ownership or change CPU.
* The complete CPU object is byte-identical around the helper. A release-hook
  assertion verifies retirement is invoked **before** ownership is relinquished.

These tests establish callback publication and native branch decisions, not
execution of every instruction of the entire barrier, loading or a real race.
The original client first-barrier return is demonstrated by the **before** Safari
log; completion of both barriers in both corrected Safari instances is pending.
An early repetition exposed a test-only assumption that a nonblocking metadata
snapshot must succeed immediately after the queue semaphore fires. That signal
is posted while metadata is still locked. The harness now synchronizes with the
existing short metadata section, and retries the nonblocking helper opportunity;
production behavior still skips busy metadata. Failed evidence is retained.

Regressions: 12 profile/generation checks; 50 Glide3 CPU checks; NET-1 guest,
address ABI/join, connect; NET-2A native lobby observer; current-core thread,
FIFO and pause tests; native stream and real ephemeral WebSocket relay;
temporary/persistent launcher, isolated persistence doubles and download tests.
The latter use no real browser database. Build/link succeeds with the existing
SDK warnings about pthread memory growth and the large unchanged data bundle.

Existing isolated GPU artifacts were rerun in Safari (`contracts`, `driver`,
`pattern`, `fixture` of `nfs-glide3-graphics-validation-20261102-v2`). Normal THRASH
initialization, RGB565, ARGB1555 (29 samples), ARGB4444 (42), lines (19), five fog
levels (52), depth, raster contracts, LFB, opaque presentation and cleanup pass.
These are existing GPU probes, not a new NET-2C game transition or image test of
multiplayer. The shared FIFO/graphics ownership regression is rebuilt separately.
No browser game or race was launched automatically in this increment.

## Isolated preview and next manual check

Build: `nfs3-net2c-phase1-preview-20261109T223942Z`.
Temporary MEMFS only; no user IDBFS mount/restore/write. Main URL, saved data,
NET-1 checkpoint, NET-2A/2B and stable Glide2/3 previews remain untouched.

Host:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2c-phase1-preview-20261109T223942Z/nfs3hp.html?netRole=host`

Client: same path with `?netRole=client`. Existing relay remains on port 8002.

One manual two-Safari reproduction: release the previous experimental host/client
sessions, open these two URLs, reach the original TCP/IP lobby at `10.0.0.1`,
prepare both participants and attempt Start once. At the next screen, or after
about ten seconds without progress, download both logs. Report the last screen
on each endpoint. Do not drive or complete a multiplayer race for this check;
no markers or console are required.

Acceptance requires original type-4 post-publication, native ACK/request changes,
both phase-1 returns per role and the subsequent native phase/PC. An unfrozen
screen alone is insufficient. If another barrier/subsystem blocks, record its
PC/state and stop; this correction does not authorize new speculative handoffs.

Evidence and failed/successful technical logs are retained under ignored
`local/net2c-review-v1/`. No cleanup, commit or push. The eight unrelated files
remain byte-identical. Protected artifact integrity and source correspondence
are verified separately from functional multiplayer validation.
After staging, HTTP checks match HTML, JS, WASM and manifest bytes, data/symbol
lengths and COOP/COEP headers. All 317 manifest source fingerprints match;
49 prior protected artifact hashes and the eight unrelated file hashes match.
The original FIFO lock/unlock/admission, NET-1 join handoff and import-install
bodies also match the published checkpoint. No game/saved-state code changed.


## Subsequent manual result: phase 1 completed, Synchronizing blocked

The user supplied both 223942Z Safari logs. They now demonstrate two original
phase-1 publications/returns on each endpoint and entry to `sub_49bab0`; this
supersedes the earlier pending phase-1 acceptance above. The user reports both
instances stopped at Synchronizing. Native roles identify `browser-log-2.txt`
as host (64 handoffs, six pending RX bytes, barrier 15) and `browser-log.txt`
as client (39 handoffs, RX fully consumed, already waiting for 16). Recursive
skips are zero. See [NET-2D synchronization diagnosis](net2d-synchronizing-diagnosis.md)
for exact chronology, callback/transport evidence and controlled reproductions.
No phase-15 admission change or complete multiplayer transition is validated.
