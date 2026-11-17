# NET-4E12I — Runtime8 after one native retirement

## Verdict

**MORE EVIDENCE REQUIRED** before approving a functional Runtime8 alternative.

The current HOST Runtime8 `connection` refusal and resulting VM retention are
demonstrated. Its all-original-live requirement is stricter than the native
barrier's eligible-peer set after retirement. However, the second Runtime8 does
not record its current per-peer status/mapping checks or seven-record arena
count. The last immutable connection-operand row is **9.262860 seconds earlier**,
inside HOST1. It must not be relabelled a current Runtime8 measurement.

Thus the code identifies exactly **where and how** connection eligibility can
fail, but the logs do not identify every failed scalar conjunct at that poll.
No new predicate, approval formula, admission, diagnostic implementation or
preview is introduced. The next permitted step is the passive capture specified
in section7; stop before changing behavior.

References read: [NET-4E12H](net4e12h-disconnect-symmetry-audit.md),
[NET-4E12F](net4e12f-host1-post-retirement-audit.md),
[NET-4E12G](net4e12g-host1-native-retirement-fix.md),
[existing Runtime8 contract](net4e2b-runtime8-safari-experiment.md).

## 1. Evidence and chronology

The three complete original NET-4E12G Safari logs were rechecked against the
byte-identical inputs used in H. Native identities are:

| File suffix | Machine / role | SHA256 |
|---|---|---|
| `browser-log-3.txt` | HOST0 | `2d9932b37f9fc2b9f086f630e620aec32a72de5cb955ed031dd97db5200f4fbd` |
| `browser-log-2.txt` | First departing CLIENT1 | `5e491b8a8bb40d84b067537bbd51151aa56986f8db646361812c532de88d1893` |
| `browser-log.txt` | CLIENT2, survivor then later departing | `5ed564414cdc367dbd44ec0dd47c700cb055b53e9cb1cbd28771e888404baabe` |

Prefix: `nfs3-net4e12g-host1-retirement-preview-20261115T225057Z-`.
H/C2 lines below refer to those originals. Full parsed data, chronological
records and native-byte disassembly from H are reused, not regenerated builds
or substitute earlier Safari captures. Timestamps are embedded measurements,
not necessarily publication time; submillisecond clock alignment between
instances is not assumed.

| Time, 2026-11-15 UTC | Evidence |
|---|---|
| 23:05:14.485–14.508 | First Runtime8 target372 completes with both remote ACK8s; all three enter native pause. |
| By19.280 | CLIENT1 completes its native local departure/teardown. HOST later directly observes its cleaned gate1/status0 record. |
| 24.458560–24.477500 | Immutable HOST9/HOST1 rows show original N3/map, machine1 cleaned/dead, machine2 active, arenaLive1. HOST9 and HOST1 genuinely hand off, consume original ACK9/ACK1 and return. |
| 24.477820–33.739 | Both survivors return to the world and advance simulation ticks/world entries/presentations; H documents the separate windows. This is not merely one resume checkpoint. |
| 33.739960, H1020 | Second HOST Runtime8 enters `4c56c7(30,8)`, local input target660, original count3. |
| 33.740180 | HOST sends original phase8 payload `04000800`. |
| 33.740360, H1021 | `connection` is first rejected guard at HOST wait `4a6ab0`, current native CPU ESI2. |
| 33.751780–33.753420, C2 native events / C2-1029–1037 | CLIENT2 runs original phase8 callback, publishes/consumes its request, sends original reply `04000800`, returns from Runtime8 and activates native pause. |
| 37.267, H1027 | HOST has six bytes queued, before CLIENT2 sends departure control. No new ACK8 publication/consumption occurs. |
| 37.507–37.630 | CLIENT2 subsequently sends its departure control, cancels/returns through native teardown and closes its stream. HOST is already blocked. |
| Latest HOST sample42.186240, published H1042 at47.203 | Same native wait8/current2, main VM held, depth1, three contenders, native clock10373. |

The observed second block is **pre-menu Runtime8 after one prior retirement**.
It begins before the second CLIENT departure. HOST never records its second
native pause activation; CLIENT2 does. `pause-admission.phase=0` on HOST is a
stale execution-state classification, not evidence that it continues driving.
The session-state value3 is not the barrier number8.

## 2. Exact connection calculation and the unresolved operand

`experiments/net4e2b/admission.h:26–28` retains this HOST condition:

```text
connection = hostPeer(originalCount, currentESI)
             AND (count of nonzero status36 across all seven arena records
                  + 1 HOST == originalCount)
             AND every original remote pointer is in the arena,
                 108-byte aligned, fully mapped for108 bytes, pairwise distinct
             AND every original remote status36 != 0
```

The native source of identity is `experiments/net4d3/admission.h:11–19`:
WORD count/local at `7a2276/7a2278`, slot map at `7a227a+2*j`, HOST pointer map
at `7a21f0+4*j`. Status is DWORD `[P[j]+36]`; gate is WORD
`7a22ca+2*j`; ACK word is WORD `7a22ba+2*j`.

`net4d3::rejection` checks context, caller, role, session, membership, connection,
order, pending, owner, depth and contenders, in that order. H1021 identifies
**guard6**, so guards1–5 passed. It does not certify all later guards. In
particular, the first trace has zero contenders and must not authorize a yield.

At that actual rejection, original count3 and CPU ESI2 establish that
`hostPeer(3,2)` is true. Pointer arithmetic establishes two distinct, aligned
in-arena addresses. The remaining connection calculation is the aggregate,
full-mapping checks and raw statuses. **Those scalar results are not printed
for this poll.** There is no arenaLive field or peer-status vector in the
Runtime8 event or final thread sample.

Earlier HOST1 rows directly measured `arenaLive=1`, L1=0, L2=1 and fully mapped
records. If unchanged at Runtime8, both `1+1!=3` and L1=0 independently fail
the old connection condition. That is the leading explanation and matches the
retained native gate1. It is an inference about current operands, not a fresh
measurement of their exact values. Do not claim that H1021 itself captured
`expectedArenaLive=2/arenaLive=1` or a failing-peer mask.

## 3. Per-participant evidence, with observation times

The actual machine/slot map at the second call is still
`[0,1,2,-1,-1,-1,-1,-1]`; it has not compacted to original N2. Current peer
pointers match those in the completed HOST1 scope. Guard5 proves scope-entry
membership comparison passed at rejection, but no native membership-generation
number is established.

| Participant | Identity / physical arena position | Earlier directly measured connection operands, 23:05:24.47 | Runtime8-specific observation / limit |
|---|---|---|---|
| HOST0 | Local0, native slot0; no remote peer record | Native host gate0 | Role/local/count are direct at entry/rejection. Latest native gate0; no remote ACK from itself is required. |
| Retired machine1 | Original slot1; P1=`7a22e8`, arena record0 | Valid, fully mapped, unique; gate1/status0, native cleanup processed; ACK word0 | Same pointer at Runtime8, native gate1 retained in later snapshots. Outer native barrier excludes this machine by gate alone. Current exact status36/mapping result is **not** printed. Socket65566 previously closed; that close is not the eligibility criterion. |
| Survivor machine2 | Original slot2; P2=`7a2354`, arena record1 | Valid, fully mapped, unique; gate0/status1; original ACK1 subsequently published/consumed once | HOST really waits at ESI2; later gate0/ACK word0. Native continued wait includes current-peer liveness rechecks, supporting nonzero native liveness while looping, but not an independently dumped exact `status36=1`. Stream65567 receives the original response before later closure. |

Do not label CLIENT2 as a second natively cleaned HOST participant merely
because it subsequently reaches its own menu. HOST never demonstrates that
cleanup. A pointer address, arena position and socket ID are different identities.

The original barrier (`sub_4a6a10`, `4a6a79..4a6aa1`) skips a remote when status36
is0 **or** its gate is nonzero. It clears the skipped word and advances. Its
iteration count remains original N3. Therefore the all-historical-live bridge
check can indeed demand a connection the original barrier already excludes.
This proves the semantic mismatch in the condition, while leaving the current
aggregate/status operands to capture before approving its replacement.

## 4. Runtime8-specific order, VM and original ACK8

Runtime8 cannot inherit HOST9/HOST1's full predicate. It executes **before**
native pause activation and has a native input-cursor ordering contract,
`experiments/net4e2b/admission.h:4–8,30`:

| Operand | Required contract | Current evidence |
|---|---|---|
| Callsite, timeout, phase | `4c56c7`,30,8 | Direct call/scope and native send/wait. |
| Caller target | Nonzero saved ECX target | Scope entry ECX660. It is an input cursor, not machine index or game seconds. |
| Frame phase / saved target | DWORD `[EBP-4]`=8, `[EBP+12]`=caller target | Phase8 printed in native wait snapshots; saved stack target not separately dumped. |
| Coordination pending | DWORD `7d36c0 !=0` | `pendingCoordination=1`. |
| Published target | DWORD `7d36c8 == scope.target` | Trace field `target=660`. |
| Previous/published cursor | DWORD `7d36cc == scope.target` | Trace's field **`publishedPauseCursor=660`** reads this address. Do not confuse its label with `7d36c8`. |
| Input disabled / consumed | DWORD `560108=1`, signed DWORD `7d5714 >= target` | `inputDisabled=1`, `consumedInput=660`. |
| Native pause | No requirement for pause1 in Runtime8's order guard | `pause=0` is expected here; copying HOST9's pause1 condition would be wrong. |
| Pending HOST peer | Current gate0 and ACK word !=8 | Later native gate2-index word0/ACK0. No second publication or consumption is recorded. |

All context/session/topology/cancellation/identity, ownership and FIFO protections
remain necessary. Guard4 passing supports the original provider2/session3/
topology1/cancel0/mode conditions; cancellation0 is also printed. A complete
current guard vector is not exported.

The final main sample measured42.186240 identifies owner7744424/native main
entry `4f7fa0`, depth1, three contenders and continuous hold8445.92ms. Earlier
entry had one contender; the first connection denial had zero. Its clock stays
10373 below deadline14213; there is no native timeout return. Receiver135775344
has transport-wake3166/readmitted3165, stage3 (waiting to reacquire VM).

The second HOST Runtime8 makes no actual handoff or native return. Its final
handoffs79 and callback/publication/consumption counts belong to the first
Runtime8; complete per-instance sequences distinguish the reused phase8:

| Endpoint / invocation | Original callback / request / reply / ACK evidence |
|---|---|
| HOST first, target372 | Two original callbacks; ACK8 slots1 and2 each published and consumed once; returns. |
| HOST second, target660 | No additional original phase8 callback, publication, consumption or native return. Final calls/exits2/1. |
| CLIENT2 second, target660 | Request callback, publication, consumption, original reply call, epilogue and scope exit all observed; enters native pause. Final calls/exits2/2. |

CLIENT2's actual outgoing reply payload `04000800` is retained at native sender
`4a60e0`/33.752800. Its TX4752/hash2088435978 matches HOST RX4752/hash2088435978;
HOST consumed4746/queued6 before the later departure. HOST's unchanged recv
count1689 and consumption4746 show transport arrival without guest consumption.
No direct HOST queue-head payload dump exists, but native response/stream evidence
corroborates the pending ACK8 route. The later queue20 includes additional
departure traffic and must not be called20 bytes of ACK8.

Native ACK word0 means **not yet published/consumed**, not “CLIENT sent no ACK.”
Requiring that word already equal8 before allowing a handoff would defeat its
purpose; once it equals8 the native loop can progress without admission. Conversely,
word0 by itself does not prove a response exists on the wire or authorize success.

## 5. Comparison and required test matrix

These are static/observational expectations, **not newly executed racing tests**.
The original N2 path delegates through `net4d5b` to
`experiments/net1/barrier_admission.h:151–184`. It authenticates the same native
Runtime8 target/order, count exactly2, pending live peer1 or CLIENT host record;
it does not run this N>2 all-seven-arena predicate. Existing N2 acceptance is
historical evidence, not a new experiment here. Original N3 with one retired
remote must not be treated as original N2.

| Case | Current evidence / required behavior in any future authorized change |
|---|---|
| N3, all active, first pause | Real Safari target372 completes. Retain old decision and all original request/ACK counts. |
| N3, one cleaned retired peer, live other peer, later pause | Current block demonstrated. Fresh scalar/guard capture required before approving an alternative. Retired record remains validated; no count/membership writes. |
| N3, second pause with all active | Not present in these three logs. It must not gain or need retirement credit merely because it is the second invocation. Scope/cursor freshness matters, not invocation number. |
| Retirement incomplete: gate0/dead or gate2/dead, unknown gate | Not equivalent to completed cleanup. A prospective completed-retirement-only alternative must reject these cases. |
| Survivor invalid, unmapped, duplicate pointer, gated or inactive | Reject any new live-survivor alternative. Preserve native inactive/cancel/timeout handling; do not convert socket closure into cleanup. |
| ACK8 not yet published, word0 | Legitimate pending state; not sufficient authorization by itself. Need all other proven guards and real contenders. Do not demand a synthetic publication. |
| No actual response arrives on wire | Not reproduced here. Preserve native loss/cancel/timeout behavior; no success fabrication or resend. Handoff is not an ACK guarantee. |
| ACK8 already published, word8 | No new handoff; original native loop consumes it normally. |
| No contenders / wrong owner / depth !=1 | Reject, including the observed initial zero-contender poll. |
| Wrong role/PC/callsite/arguments, stale cursor or identity, cancelled session | Reject new permission. A matching numeric phase alone is insufficient. |
| N2 | Preserve stable delegation and exact decisions. No retirement exception inferred from a two-survivor original N3 case. |
| N4/N8 | Preserve existing paths. This audit supplies no new retirement permission or racing validation for these counts. |
| Both remotes retired / HOST alone | Different scenario; not covered by a live-current-peer alternative. Original barrier skip/teardown paths must remain responsible. |

Index independence must be demonstrated through original slot/pointer/gate
operands for either surviving index1 or2, not `machine!=0` or fixed arena record
positions. HOST9/HOST1's symmetric scalar code is supporting design evidence,
not automatic authorization for Runtime8. No Runtime8 predicate is approved here.

## 6. Possible dependencies after Runtime8

The original return path is known and unchanged:

1. `4c56cc -> 42d800` performs the original reset.
2. `4c56d1/4c56d7` clear target/pending coordination.
3. `4c56dd..4c56ed` run the original `4f0100`/`4e7630` loop.
4. The caller's `4c4de0 -> 4c4d80` path sets native pause/input state and reaches
   `4c4dc4`, followed by the original menu handling.

CLIENT2 reaches that menu on the second call; HOST reached it on the first.
HOST has not returned on the second, so no later HOST block can be demonstrated
or excluded. The caller/reset/loop/menu PCs should be observed after any future
change; returning from Runtime8 alone does not prove a working pause.

In addition, CLIENT2 later sends departure control while ACK8 is still queued.
Original type4 ACK publication and type8 control11 use the peer word. Their native
ordering/cancellation/cleanup paths must be preserved. No new HOST callback has
run for either item, so an overwrite or a last-player failure is **not** proven.
Do not preempt this uncertainty with ACK writes or another admission expansion.

The original native-byte audit from H remains applicable:22 functions/1278
instruction encodings against PE SHA256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Relevant generated sources are `build/net4e12g-host1-profile-v1/nfs3hp.27.cpp`
(`sub_4a6a10`:13002, `sub_4a6c40`:13609) and `.30.cpp`
(`sub_4c55a0`:29306, `sub_4c4de0`:27139, `sub_4c4d80`:27038).

## 7. Minimal passive capture, then stop

No further generic reproduction or hypothetical predicate is warranted first.
To close the actual operand gap, propose one opt-in, immutable observation of
the **first HOST Runtime8 connection rejection per authenticated scope**, and
at most one later relevant snapshot when real contention becomes nonzero:

- Instance/reset observation ID, local monotonic timestamp/sequence and scope
  ordinal/target, original caller/arguments/PC, CPU/FS/frame/thread and native
  role/count/local/slot/pointer identity. Diagnostic IDs are not fabricated native
  membership generations. Phase8 is reused, so phase alone is not correlation.
- Exact existing guard vector and first-failure index from the **single original
  evaluation**. Never invoke `admit` again merely to collect diagnostics.
- All original remote pointers, arena range/alignment/full-mapping/uniqueness
  booleans, status36 and gate values after safe mapping validation; computed
  native outer-loop eligibility per peer. Keep HOST separate from remote records.
- Raw statuses/mapping for all seven arena records, the **actual** computed live
  count/expected count and which old peer conjuncts fail, including any off-map
  live record. Never change the count while observing it.
- Current and scope-entry identity comparison, session/provider/topology/mode/
  cancellation, every saved/published/previous/consumed Runtime8 cursor and frame
  phase. Preserve and name the distinction between `7d36c8` and `7d36cc`.
- Actual per-peer ACK words plus baseline deltas of existing publication and
  consumption counters at this scope entry; do not reset original counters or
  mistake the first pause's slot2 count1 for a second ACK8.
- Nonblocking VM owner/depth/contender snapshot, including “metadata unavailable”
  rather than interpreting unavailable data as zero. Read any transport data
  only from existing passive snapshots with their own timestamps; do not add a
  socket lookup, native call, blocking mutex or queue-consumption operation.

Reuse existing callback/send/return/world observers for subsequent progress.
If exact receive payload identity remains necessary, a separate bounded passive
head observation must never consume or reparse messages to make progress. The
current raw sender and byte/hash evidence already establishes the relevant route;
the immediate missing data is the connection/order guard operands.

This record must leave the existing decision unchanged, add no handoff, wait,
retry, sleep, ACK, native state or protocol action, and remain bounded across
frames. Only after that capture can a new report independently authorize an
exact Runtime8-specific connection alternative and its positive/negative tests.
No instrumentation or preview was implemented in this task.

## 8. Checks and preservation

Three original log hashes revalidated; H's complete-event/ACK/transport/native
evidence assertions passed unchanged. Source review checked the exact guard,
its rejection order, native cursor aliases, N2 delegation and post-return path.
Private `local/net4e12i-review-v1/missing-operands.json` explicitly records which
fields are absent and the9.262860-second gap. No new native racing/headless test
was run. NET-4E15 full-world limitations remain **NOT_REPRODUCIBLE**; a component
test is not a substitute for this live second pause.

All **114 protected artifacts**, **eight foreign files**, later previews and
**1054 preexisting nonignored files** remain unchanged. Only this report is newly
versionable; private analysis files stay ignored. No functional code, admission,
native participants/counts, protocol, physics, clocks, save, preview, browser,
commit, push or cleanup was changed or invoked.
