# NET-4E12H — Disconnect symmetry and successive departures, original N=3

## Conclusions and separate verdicts

The supplied session demonstrates **machine1 leaves first**, HOST9 and HOST1
complete with original ACKs, and HOST/machine2 resume world execution. A new
**Runtime8** then blocks HOST **before machine2's subsequent departure**. This
is not a new HOST9/HOST1 failure, nor a test of machine2 as the first departure.

| Scenario | Verdict and boundary |
|---|---|
| First departure: CLIENT machine1 during pause | **Demonstrated in this session:** native cleanup, actual HOST9/HOST1 handoffs, original ACK9/ACK1 publication and unique consumption, native returns, followed by advancing world/ticks/presentations on both survivors. Limited to the observed configuration and interval. |
| First departure: CLIENT machine2 | **Not exercised by these logs.** The two HOST predicates are mathematically symmetric for original remote indices1/2 and valid arena assignments. Native race/UI acceptance of this mirrored case still needs a fresh session where machine2 leaves first. |
| Second successive departure: machine2 after machine1 | **Departure is observed locally and by transport; HOST processing is not.** HOST was already blocked in its second Runtime8. It never demonstrates retirement/cleanup of machine2 or an active-HOST-only world. The logs cannot validate or reject the complete native three-to-two-to-one lifecycle. |
| Runtime8 following the first retirement | **VM/admission blockage demonstrated.** HOST's unchanged Runtime8 connection guard rejects while it holds VM waiting for machine2's original phase8 response. CLIENT2 completes that exchange locally and enters pause. This is a separate policy from HOST9/HOST1. No Runtime8 correction is authorized or implemented here. |

Only this report and ignored analysis evidence are new. No production, admission,
preview, browser, build, network process, save, commit, push or cleanup operation
was performed.

References: [NET-4E12F](net4e12f-host1-post-retirement-audit.md),
[NET-4E12G](net4e12g-host1-native-retirement-fix.md),
[Runtime8 audit](net4e1-n-player-pause-audit.md),
[Runtime8 integration](net4e2b-runtime8-safari-experiment.md).

## 1. Inputs, identity and temporal method

All three original files were read in full. Prefix:
`nfs3-net4e12g-host1-retirement-preview-20261115T225057Z-`.

| File | Native identity | Bytes / lines | SHA256 |
|---|---|---:|---|
| `browser-log-3.txt` | HOST machine0 | 2275553 / 1045 | `2d9932b37f9fc2b9f086f630e620aec32a72de5cb955ed031dd97db5200f4fbd` |
| `browser-log-2.txt` | First departing CLIENT machine1 | 1801923 / 1013 | `5e491b8a8bb40d84b067537bbd51151aa56986f8db646361812c532de88d1893` |
| `browser-log.txt` | Surviving, then departing CLIENT machine2 | 1991940 / 1087 | `5ed564414cdc367dbd44ec0dd47c700cb055b53e9cb1cbd28771e888404baabe` |

H/C1/C2 references below are lines in these originals. Identities come from the
native machine/role fields. A departed CLIENT's reset receiver later reporting
default `hostRole=1` is not a newly elected HOST. Equal numerical worker/thread
addresses across separate instances are not evidence of a shared VM.

Use embedded monotonic measurement timestamps and native message dependencies;
publication time can be later, and submillisecond cross-instance clock accuracy
is not assumed. All Runtime8/HOST9/CLIENT1/HOST1 event sequences in this session
were recovered without gaps from direct events plus snapshots: HOST Runtime8
sequence1–42, machine1 sequence1–10, machine2 sequence1–48. Their drop counters
are zero; immutable diagnostic overflow is also zero.

The generic keyboard audit is a96-event ring. Complete union coverage exists
for HOST and machine2; some machine1 events were overwritten between publications.
More importantly, `src/lib/pauseaudit.cpp:27,42–43` logs keys only while reason3
is already active. Absence of an Esc key while driving cannot prove that the
second coordination was automatic or that no user pressed Esc.

## 2. Chronology: first retirement and successful Continue

All times are 2026-11-15 UTC.

| Time / source | Demonstrated transition |
|---|---|
| 23:05:14.485–14.508 | First Runtime8 target372 completes. HOST publishes/consumes one original ACK8 from each remote; all three machines activate native pause. |
| 19.267–19.280 | HOST observes changed native lobby state, then close event on stream65566. CLIENT1 executes native departure/teardown, reaches cancelled Finish7 epilogue `4a6c38` and loses its racing stream4. It continues menu-side rendering. |
| 24.456540, H943 | HOST local Continue action1 enters `4c588d(20,9)`. |
| 24.458560, immutable record1, published H1005 | Actual HOST9 retirement-credit handoff. Original N3/map retained; machine1 gate1/status0, machine2 gate0/status1, arenaLive1. |
| 24.470600, C2-959 | Original CLIENT2 reply to9 at `4a6c33`; native CLIENT9 return follows at `4c59f5`. |
| 24.471880 / 24.472520, H955/H959 | HOST publishes and consumes ACK9 for original machine2 once. HOST9 returns at24.473200. |
| 24.473600–24.474460, H966 onward | Original reset/provenance allows HOST1 `4c58af(20,1)`; actual HOST1 retirement-credit handoff is recorded. |
| 24.476000–24.477000, C2-987–996 | CLIENT2 sends original phase1 response and returns at `4c5a11`. |
| 24.477140 / 24.477900, H978/H984 | Original HOST ACK1 publication and matching consumption, once for machine2. |
| 24.478760–24.479840, H991–997 | HOST1 returns at `4c58b4`, pause/input flags clear at `4c4c37`, HOST enters `4c48d0`. |
| 24.477460–24.477820, C2-997–1000 | CLIENT2 also clears pause/input flags and enters the world. Its local action ESI is0; it did not need a second Continue command. |

HOST9 final calls/exits/native returns=1/1/1, handoffs25, slot2 ACK9
publication/consumption=1/1. HOST1 calls/exits=1/1, handoffs7, slot2 ACK1
publication/consumption=1/1. These counters now prove original ACK1 processing,
closing the specific receive/publication uncertainty from E12F. Distinct
observer layers must not be summed as multiple responses.

This is more than one resume checkpoint: HOST's full interval ending32.265 has
303 presentations and303 world entries; CLIENT2's interval ending30.653 has
309 presentations and309 world entries. HOST race samples advance ticks899→1205;
CLIENT2 samples advance898→1204. Both keep running until the next coordination
around33.74. These observations support several seconds of resumed world
execution, not universal timing/control acceptance for all races or later cycles.

## 3. The second Runtime8 is earlier than the second departure

| Time / source | Evidence |
|---|---|
| 33.679380, retained HOST native event | Original type8 dispatcher runs on a12-byte message, followed by native send/broadcast. Its subtype/payload is not dumped by this diagnostic. |
| 33.739960, H1020 | HOST enters **new** `4c56c7 -> sub_4a6a10(30,8)`, target660, N3, slots `[0,1,2,-1,...]`, same original pointers, cancellation0, input-disabled1, pending coordination1, published cursor660, consumed input660. |
| 33.740180, retained HOST send checkpoint | Original barrier request payload **`04000800`** is observed at `4a60e0`. |
| 33.740360, H1021 | HOST Runtime8 rejects **connection** at `4a6ab0`, CPU ESI2. The trace's default `peer=0` is not the native wait index; CPU ESI and the native loop establish peer2. |
| 33.751780–33.752800, CLIENT2 native events | CLIENT2 receives the original `04000800` request, executes original callback, consumes phase8 and calls the original reply sender. Its outgoing payload is also captured as **`04000800`**. |
| 33.753040–33.753420, C2-1035–1037 | CLIENT2 reaches epilogue, exits its second Runtime8 and activates native pause. |
| 34.889–37.491, CLIENT2 keyboard audit | Original pause-menu navigation receives Down/Enter/Up events. No additional Continue9/1 call occurs. |
| 37.507000–37.512260, C2-1048 and native events | CLIENT2 sends a12-byte native control message (`send` reports14 framed bytes), then native phase goes3→0→1. |
| 37.628260–37.630 | CLIENT2 enters original Finish7 with cancellation1 and immediately reaches its cancelled epilogue. Socket4/host stream65567 close events follow. |

Within CLIENT2 alone, its native pause/reply precede its outgoing departure
control by about3.75 seconds. HOST's second Runtime8 had already failed before
that departure. The current recordings therefore do **not** support “machine2
as first departure breaks HOST9/HOST1” or “the second retirement first creates
the HOST freeze.” The observed new block is the next pause coordination with
one prior cleaned retirement.

There is no second HOST native pause activation: HOST never exits this Runtime8
to reach `4c4dc4`. Its last `pause-admission.phase=0` is not proof that the world
continues; it reflects that earlier native pause activation has not occurred.
CLIENT2 does have two native pause activations. The numeric trace phase3 for
session state and native barrier8 are different concepts.

### VM and transport at the blocked HOST

Final H1042 is published23:05:47.203, but the latest main sample is measured
**42.186240**, not at download time:

- PC `4a6ab0`, expected barrier8, current peer2, clock10373/deadline14213,
  cancellation0, gates `[0,1,0,...]`, ACK words all0.
- VM main owner7744424/native entry `4f7fa0`, depth1, **three contenders**,
  measured continuous hold **8445.92ms**.
- Receiver host135775344 is at stage3 (transport woke, acquiring VM),
  `transportWake=3166`, `vmReacquired=3165`.
- Second-call entry had one contender; the first rejection observation had
  **zero**. Zero contenders must still forbid any future handoff at that instant.
  Later positive contention does not retroactively change that snapshot.

The second call contributes no completed Runtime8 exchange. Final calls/exits
are2/1, whereas CLIENT2 has2/2. HOST's Runtime8 handoffs79 and two callbacks,
ACK8 publications/consumptions `[0,1,1,0,...]` belong to the **first** invocation.
They are not proof of receiving the second ACK8. The complete event sequence
contains no second HOST phase8 callback; connection rejections total806,803.

| HOST publication / line | Stream65567 RX | Consumed | Queued |
|---|---:|---:|---:|
| 23:05:32.267 / H1015 | 4308 | 4300 | 8 |
| 37.267 / H1027, before CLIENT2's departure control | **4752** | **4746** | **6** |
| 42.267 / H1037 | **4766** | **4746** | **20** |

At35.655 CLIENT2 TX4752/hash2088435978 exactly matches HOST RX4752 with that
hash; HOST TX26518/hash112938863 matches CLIENT2 RX/consumed26518. Together
with the captured original phase8 reply, the six-byte backlog identifies the
pending response route before the later departure. A direct HOST queue-head
payload dump is not present. The later20 bytes are consistent with that six-byte
response plus the14 framed departure-control bytes; do not call all20 “ACK8”
or claim the later raw control payload was captured.

HOST recvCalls1689 and consumed4746 stop while additional bytes and close events
arrive. Its timer clock remains10373, world/presentation windows fall to zero,
and the original timeout does not complete. Waiting times across threads are not
summed. This is sustained VM retention and an admission refusal, not demonstrated
FIFO unfairness, a new rendering failure, or evidence that CLIENT2 failed to reply.

## 4. Predicate symmetry and the separate Runtime8 policy

Verified current files match the observed preview manifest: HOST9/HOST1 policy,
HOST1 context, Runtime8 policy/observer, diagnostic observer, both retirement
helpers (eight source/hash checks).

`experiments/net4e12e/predicate.h` and `experiments/net4e12g/predicate.h` have
identical scalar logic after substituting their private namespace/comment.
For N3, `k` can be1 **or**2; `d = k==1 ? 2 : 1` means the unique *other*
original remote, not “always retire machine1.” Under interchange1↔2, current
and departed conditions interchange identically. Both require:

```text
HOST gate0; current k gate0/status!=0;
other d gate1/status0;
valid distinct fully mapped original pointers;
arenaLive + 1 HOST + 1 cleaned retired slot == 3.
```

The arena base is a range/alignment anchor, not a hardcoded machine1 identity.
Both collectors use `id.peers[j]`, not an assumed address computed from j.
Every original mapped record is checked; valid physical arena position does
not privilege a numeric CLIENT. HOST1's predecessor/reset/pause ordering also
uses the complete original identity, without requiring survivor2 specifically.
The previous G scalar A/B tests cover both index choices; they are not a
mirrored native Safari departure test. No new harness or synthetic native state
was constructed for this audit.

By contrast, `experiments/net4e2b/admission.h:26–35` still requires every
original remote to be live and `arenaLive+1==originalCount`. Neither HOST9 nor
HOST1's alternative is used there. Thus their symmetry cannot repair the next
Runtime8 after **either** first retirement. A session with two survivors from
original N3 still selects this N>2 policy; it does not become the stable original
N2 profile merely because only two players remain active.

The exact first rejection6, retained gate1 for machine1 and prior immutable
gate1/status0/arenaLive1 rows establish the relevant dependency. There is no
new contemporaneous arena/status row for the second Runtime8: treating its raw
arenaLive/status values as directly measured at33.740 would overstate the log.
Current peer2's native wait and ongoing inner-loop liveness check are consistent
with its still-live native record, even after a transport close later arrives.

## 5. Native behavior, cleanup and the three-to-one limit

PE SHA256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
This audit independently byte-compared/disassembled **22 whole functions /1278
instruction encodings** against the original PE, using read-only generated
NET-4E12G translations and baseline parts for unchanged functions.

| Native location | Verified meaning |
|---|---|
| `4c55a0`, `4c567f..4c56c7` | Original pause coordination waits for its published target/consumed-input condition, sets disabled/coordination fields and calls `(30,8)`. It precedes native menu activation. |
| `4a6a79..4a6aa1` | HOST iterates original machine count and skips any remote with status0 or a nonzero gate; skipped ACK word is cleared naturally. Indices are not compacted after a retirement. |
| `4a6ab0..4a6b3a` | Pending current peer's expected ACK, cancellation, liveness and original timeout govern return. A closed virtual stream is not directly a cleaned EA participant. |
| `4a6c40`, store `4a6c84` | Original HOST callback maps connection to machine index and publishes its phase word. CLIENT consumes request at `4a6c19`, replies at `4a6c33` and can enter menu before HOST consumes that response. |
| `4c5a63..4c5ad8` | Native CLIENT menu actions generate original type8 control and cancellation; no invented departure/Continue is required. |
| `4c5bb3..4c5bd1` | HOST original type8/subtype3 callback maps the connection and publishes control11 in its original peer word. This is a native control value, not barrier11 Race Results. |
| `4c57ec..4c5809`, call `4c57fd` | HOST pause-control consumer recognizes11 and invokes `49ecf0` for that original machine in Client-Server. |
| `49ecf0`, store `49ed44` | Native retirement marks the indexed gate0→2 and broadcasts original type14 with the gate vector. No special-case CLIENT index or last-remote automatic renumbering appears in this function. |
| `49ec70`, `49eca1`; `49ecb0` | Cleanup processes gate2, releases the original peer resource and stores gate1. It updates its native resource bookkeeping; neither an external socket close nor menu rendering substitutes for this path. |
| `49edb0` | CLIENT copies the native type14 gate vector. Its received gate2 for machine1 can coexist with HOST's later cleaned gate1. |
| `4a6470`, `4a65e0`, `4a6390` | Native loss/session-exit/reset paths handle cancellation and resource/session teardown. Reset is distinct from silently changing a racing original N3 to original N2 or single player. |

First retired machine1 is directly observed on HOST as gate1/status0, valid
pointer, inactive and cleaned. At the final HOST sample machine2 is still gate0;
there is **no** native gate2→gate1 cleanup observation for it, despite its own
cancelled departure and transport closure. CLIENT2's menu-side rendering and
reset listener are not permission to count it as a second cleaned HOST record.

If both remote records become genuinely inactive/cleaned by original processing,
the audited outer barrier loop skips both and has no remote ACK requirement.
It must not be forced to wait for an invented peer. The audited cleanup/barrier
functions do not automatically renumber machines or switch to single player
based on the live-stream count. This static contract does **not** prove the
complete last-player UX: HOST never processes the second retirement here, so
continuing alone, returning to lobby/results, or another original transition
cannot be declared validated from these logs.

There is also an ordering to preserve in a future test: type4 ACK publication
and type8 retirement control11 use the original peer word. The queued ACK8 and
later departure must be processed in original order, with natural timeout/loss/
cancellation behavior if it applies. This is a native code dependency, **not a
demonstrated second overwrite bug**: HOST has not run either new callback yet.
Do not repair it by fabricating ACK8, altering11 or forcing a barrier return.

## 6. Next minimal work and missing evidence

No further capture is needed to locate the present first blocking site:
HOST Runtime8 `4c56c7(30,8)`, wait `4a6ab0`, original peer2, target660,
connection rejection and real later contention. HOST9/HOST1 should remain intact.

Before approving an exact Runtime8 retirement-aware predicate, capture its own
guard operands at the **first connection rejection**, and at most one later
observation with real contenders: original identity/session/cancel, all mapped
peer pointers/statuses/gates, seven-record arena count, current peer/ACK8,
saved phase/target and published/previous/consumed cursors, VM owner/depth/waiters.
Existing H9/H1 rows from nine seconds earlier should not be relabelled current
Runtime8 measurements. A bounded native control11 publication and gate2/cleanup1
milestone would distinguish queued second departure from completed cleanup.
This is a passive instrumentation proposal only; none was added here.

Any future candidate must be authenticated **HOST Runtime8 only**, with its own
`(30,8)` target/order context, one verified cleaned noncurrent retirement, a
different valid live current peer with ACK8 pending, unchanged identity/cancel
checks, depth1 and real contenders. The HOST9/1 full predicates are not
interchangeable with Runtime8. Do not add two arena credits, generalize to
`machine!=0`, or infer native retirement from a closed connection. Reassess if
the current peer is itself becoming inactive; that is a different native path.

Separate evidence still required:

1. **Mirrored first departure:** fresh original N3 session, machine2 leaves
   first during pause, one active player issues Continue. Existing G diagnostics
   can record HOST9/HOST1 operands and ACKs. Stop/log before mixing in another
   pause or departure. Current logs cannot replace that mirror case.
2. **Next pause after one retirement:** preserve the already demonstrated
   Runtime8 scenario as its own regression, independently of a second quit.
   Scalar symmetry/guard tests and legitimate original callback components must
   precede any separately authorized implementation; NET-4E15 cannot execute
   this whole racing scenario.
3. **Successive last-CLIENT departure:** after that pause actually completes on
   HOST, capture original CLIENT departure, HOST callback/control11 processing,
   gate publication, cleanup/status and subsequent original world/session flow.
   The present HOST never reaches this point, so no new capture of the same
   frozen state alone will demonstrate a complete three-to-one transition.
4. **Departure while driving without a new pause:** not demonstrated here.
   Both observed local departures follow a native menu pause. Neither can be
   used to validate abrupt connection loss or a no-pause driving departure.

No new preview or generic reproduction is requested by this report. It separates
the missing mirror/last-participant acceptance cases from the existing causal
Runtime8 evidence and the precise passive operands needed for a future policy.

## 7. Checks and preservation

Offline assertions passed for log hashes/identities, complete relevant event
sequences, unique ACK9/ACK1 counts, successful first resumption windows, second
Runtime8-before-departure ordering, final VM/queue state, helper symmetry, eight
source/preview hashes and original instruction encodings. Detailed evidence is
retained in ignored `local/net4e12h-review-v1/`. These are analysis checks, not
new CPU/GPU runs, native racing reproductions or a full headless world test.

Integrity checks preserve **114 protected artifacts**, **eight foreign files**,
later previews including E12G, and **1053 preexisting nonignored files**, all
unchanged. Only this report is newly versionable. No functional edits, admission
expansion, protocol/ACK/state creation, Safari automation, preview, cleanup,
commit or push occurred.
