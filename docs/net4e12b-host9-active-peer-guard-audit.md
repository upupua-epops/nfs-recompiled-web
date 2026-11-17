# NET-4E12B — HOST9 connection eligibility after native departure

## Verdict and scope

**MORE EVIDENCE REQUIRED before a production change.** The native eligibility
rule and a narrowly scoped replacement predicate can be specified. The existing
Safari evidence establishes the HOST9 `connection` rejection and the resulting
VM dependency, but does **not** expose the individual liveness/count operands
at that rejection. It does not justify naming an observed value for an undumped
EA connection field, proving every teardown/reentry case, or changing other
admissions.

The candidate is to retain structural validation of the original machine map,
require a live current peer, and stop requiring a live connection for a slot
that the original game has already gated out. **Do not lower machineCount,
compact IDs, synthesize an active roster or ACK, or weaken all connection checks.**
This is an audit, not an implementation or a new game reproduction.

## 1. Evidence and reproducibility

This extends [NET-4E12](net4e12-n-player-in-race-disconnect-audit.md), reusing its
three complete NET-4E10 logs, reconstructed event sequences, transport pairing
and hash-matched policy sources. It does not substitute another Safari session.
The source root for native references below is
`build/net4e8-host1-profile-v2/`; generated code was read, never edited.

The executable SHA256 is
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
This audit independently checked **22 whole functions / 1296 instruction
encodings** against that PE and decoded them with Capstone. Read-only evidence
and scripts are in ignored `local/net4e12b-review-v1/` (`native-audit.json`,
`addon-native-audit.json`, both assembly files). NET-4E12's additional callback
and action-path evidence remains applicable; its larger instruction count is
not added to this audit's independent count.

No browser, build, socket-disconnect experiment or headless world was run here.
NET-4E15's retained `client_leaves_race --players 3` result is still
**NOT_REPRODUCIBLE / exit 3**, components=[], barriers=[], zero VM executions.
It is not evidence that a native departure or Continue has been reproduced.

## 2. Exact existing guard

Source: [HOST9 admission](../experiments/net4e4/admission.h), lines 24–48;
[identity/membership](../experiments/net4d3/admission.h), lines 6–28;
[HOST peer bounds](../experiments/net4e2b/admission.h), line 7.

For `n = native count`, `k = CPU.ESI`, `P[j] = peer pointer`, the **connection
conjunct alone** currently requires all of:

1. `2 < n <= 8 && 0 < k < n`.
2. Count every nonzero DWORD at `0x7a22e8 + 108*r + 36`, `r=0..6`, including
   records outside the current peer map; require `live + 1 == n`.
3. For **every** original peer `j=1..n-1`: pointer in the seven-record arena,
   108-byte aligned, full 108-byte range mapped, and `DWORD[P[j]+36] != 0`.
4. All those peer pointers distinct.

There is no gate/activity exception in either (2) or (3). Count is original
machine count, not the number of surviving TCP streams.

Other mandatory guards, unchanged by any proposed connection adjustment:

| Guard | Existing requirement |
|---|---|
| Context | Explicit nonnested HOST9 scope; same application, CPU, FS, frame and SDL owner thread; bound original main thread; VM held; no termination or handoff reentry; no Runtime8 scope. |
| Caller/role | Only `0x4c588d -> sub_4a6a10(20,9)`, HOST, pending PC `0x4a6ab0`, N>2. |
| Session | DWORD provider `55e71c=2`, session `7a22e0=3`, topology `7a22e4=1`; WORD cancel `7a22dc=0`; game mode DWORD `6fd3b0>1`; signed DWORD `6fd3a0<=1`. |
| Membership | Current count, local machine, eight slots and peer pointers exactly equal scope-entry identity; local=0; every machine ID occurs once. No count reduction or slot renumbering. |
| Native order | Mapped barrier frame; saved phase DWORD `[EBP-4]=9`; pause DWORD `7d36a0=1`, input-disabled DWORD `560108=1`. |
| Pending | Current peer gate WORD `7a22ca+2*k=0`, ACK/control WORD `7a22ba+2*k != 9`. |
| VM | Actual main owner `0x4f7fa0`, current SDL thread, depth exactly 1, actual contenders. Failed ownership snapshot fails closed. |

`net4d3::rejection` reports the **first** failed guard. Index 6 is connection;
its event does not certify that later order/pending/owner guards were evaluated
successfully. Separate native snapshots establish the observed pending state
and VM ownership.

## 3. Actual three-machine state

Identities come from native machine fields and paired streams, not suffix order.
All times below are 2026-11-15 UTC. Publication timestamps are not substituted
for embedded event timestamps. References use original log line numbers.

| Participant | Native/session evidence at the relevant transition |
|---|---|
| HOST machine 0, log-9 | Original N=3 and slots `[0,1,2,-1,-1,-1,-1,-1]` retained. `P[1]=0x7a22e8`, `P[2]=0x7a2354`. At Continue, waits **machine 2**, not departed machine 1. |
| Departing CLIENT machine 1, log-8 | Native action 4 send at `02:53:13.634540`; cancellation set by original Client-Server branch; local teardown and cancelled Finish7 return. Socket 4 removed, listener 3 remains, neutral relay role at 13.955; subsequent menu presentation continues. Fresh reset/default `hostRole=1` is not promotion to HOST. |
| Survivor CLIENT machine 2, log-7 | Processes original type14 retirement notification; completes CLIENT9 with original reply at `23.478720` and native return at `23.478940`; enters CLIENT1 at `23.479000`, waiting for HOST's unpublished phase 1. HOST stream 65554 corresponds to its stream 4. |

At `13.643880` HOST dispatches native type8 from P[1]. Its original handler
publishes control word 11 for machine 1. HOST processes it and at `13.645320`
broadcasts type14 with gate vector `[0,2,0,...]`. The survivor receives type14 at
`13.651100`. At the later HOST9 wait, HOST's vector is `[0,1,0,...]`.

HOST9 enters at `23.473260`; first `connection` denial is E4 sequence 444 at
`23.473540`, depth 1, two contenders. Later main snapshots (H1305, H1314/H1319)
show PC `4a6ab0`, ESI=2, gate1=1, gate2=0, ACK9 pending, cancel=0, main VM owner,
five contenders and uninterrupted hold 2250.28 -> 7249.84 ms. The final record
republishes the older sample; it is not a longer measured hold.

HOST9 calls/exits become 13/12; handoffs remain 679; connection denials reach
3,208,185. Survivor TX6798/hash2335981276 equals HOST RX6798; HOST consumed6792,
queued6. The host receiver is waiting for VM readmission (stage3, wake4714 vs
readmitted4713). No new host ACK9 publication/consumption follows the survivor's
reply. This is an admission dependency, not a demonstrated FIFO ordering bug.

**Which connection fails?** Machine 1 is the original peer deliberately retired
by the game, while the pending callback belongs to live survivor machine 2.
The structural all-original-peers-live requirement conflicts with that native
state. However, neither `DWORD[P[1]+36]`, `DWORD[P[2]+36]` nor the seven-record
live count is recorded at the denial. The evidence does not distinguish
`live+1!=3` from `L[1]==0`, or prove that both failed. An extra off-map live
record could also affect the global count. Reporting a measured `live=1` or
an observed `P[1]+36=0` would exceed the logs.

## 4. Native authority for activity and retirement

| Field / address | Verified consumer or writer; meaning supported by code |
|---|---|
| WORD `7a2276`, WORD `7a2278` | Machine count and local machine ID used by original barriers/registration. Count remains 3 in this departure; it is not an active-count field. |
| WORD slots `7a227a+2*s`; DWORD pointers `7a21f0+4*j` | Slot-to-machine map and HOST machine-to-connection map. `4a66c0` constructs these; admission snapshots them without changing them. |
| EA record `P[j]+0x24` (DWORD) | Native connection eligibility/liveness used at `4a6a90`, then rechecked inside HOST wait at `4a6af3`. Zero permits the native skip/inactive path. It is not itself a declaration of voluntary departure. |
| WORD `G[j]=7a22ca+2*j` | Native per-machine gate. Barrier entry checks `G[j]==0` at `4a6a96`; **any nonzero gate skips that peer** and clears its ACK/control word through `4a6aa1..4a6aab`. |
| Gate 2 | `49ecf0`, `49ed3a..49ed44`, changes 0 -> 2 and broadcasts the 16-byte gate vector in original type14. This is native retirement pending local cleanup. |
| Gate 1 | `49ec70`, `49ec86..49eca1`, finds gate2, calls `49ecb0(P[j])`, then stores 1. This explains observed HOST gate2 -> gate1; both values remain ineligible to the barrier. The cleanup loop uses DWORD `6fd514`; do not replace barrier machineCount with that different bound. |
| Type14 | `49edb0` copies 16 bytes from original message+2 to `7a22ca`. A CLIENT may still show gate2 after HOST has locally cleaned up to1. Equality of gate vectors at every instant is not required. |
| WORD `7a22ba+2*j` | Shared native ACK/control mailbox. Type8/control3 sets 11 through `4c5b00`; this is not a barrier11 ACK. Type4 uses `4a6c40` to publish barrier ACK; `4a6b60` consumes a matching ACK9. |
| WORD cancel `7a22dc`, related `7a22de`; DWORD session `7a22e0` | Native cancellation/session lifecycle. `4a6390` resets count to1, gates/ACKs to0 and session to0. These are not a ready-to-resume roster. |

Key source anchors: .26.cpp:650 (`49ec70`), :745 (`49ecb0`), :824
(`49ecf0`), :1055 (`49edb0`); .27.cpp:11094 (`4a6390`), :11197
(`4a6410`), :11294 (`4a6470`), :11400 (`4a64c0`), :11504 (`4a6500`),
:12066 (`4a66c0`), :12999 (`4a6a10`); .30.cpp:29652 (`4c5720`), :30837
(`4c5b00`). Native PCs remain the durable references if regeneration moves lines.

### Native inactivity is not a transport-close or intent bit

The observed voluntary route is distinguishable by its **history**: CLIENT
action4 -> type8/control3 -> HOST control11 -> `49ecf0` -> type14. A gate alone
does not retain that history. The native HOST barrier also calls `49ecf0` from
its inactive/timeout route at `4a6b38..4a6b3a`. Status callback `4a6470` either
sets native cancellation or maps the connection with `4a6650` and retires that
machine through `49ecf0`, depending on native session/role. Thus native handling
can eventually retire an unexpectedly lost peer too.

Before such native handling, a transport close with gate0 is **not** authority
to invent gate1/2. After original handling publishes retirement, that machine
is natively inactive regardless of whether its departure was voluntary.
There is no demonstrated separate field that proves human intent.

TCP helper `4f71a0` closes its socket and writes its object's +0x24=0; `4f6870`
also writes its own +0x24 and calls its status callback. Equal offsets do not
establish object identity with P[j]. Neither an unmapped transport handle nor
those instructions substitute for an actual `P[j]+36` measurement. The proposed
predicate needs no guessed TCP/EA pointer alias or numerical handle reuse.

### A departed participant may keep rendering or retain a socket

Admission should follow native barrier eligibility, not whether a browser still
renders a menu, its WebSocket remains open, or every TCP object has been freed.
For a structurally valid original slot with gate1/2, **both** `L[j]=0` and
`L[j]!=0` are compatible with the native barrier skipping it. Requiring a closed
socket would recreate a different unwarranted dependency. This refines E12's
overly conservative suggestion that every gated-but-live record must be
ambiguous: the barrier's explicit gate check establishes its ineligibility.

In this capture D's race stream actually disappears and its menu keeps drawing.
The gated-but-still-open variant is a static contract analysis, not a tested
Safari result.

## 5. Precise candidate predicate — unimplemented

Preserve every nonconnection guard above. Evaluate scalar native fields under
the already-owned VM; do not cache an active set across a handoff.

Let `J={1,...,n-1}`, `L[j]=DWORD[P[j]+36]`, `G[j]=WORD[7a22ca+2*j]`.
`V(p)` means `p>=0x7a22e8`, `p-0x7a22e8<7*108`, `(p-0x7a22e8)%108==0`
and the full 108-byte range is mapped. Validate V before reading L.

```text
connectionCandidate =
    (2 < n <= 8 and 0 < k < n)
    and (all P[j], j in J, satisfy V and are pairwise distinct)
    and (all G[j], j in J, are one of 0, 1, 2)
    and (for each j in J: G[j] == 0 implies L[j] != 0)
    and (G[k] == 0 and L[k] != 0)

pendingUnchanged = (G[k] == 0 and ACK[k] != 9)
admit = all existing nonconnection guards and connectionCandidate
```

This replaces the full-arena live-count equality and unconditional per-peer
liveness requirement **only inside HOST9**. All original mapped pointers,
identity equality, bounds and uniqueness remain required, even for inactive
slots. It reads existing gates, never creates or persists an active mask.

Native barrier eligibility itself is `G[j]==0 && L[j]!=0`. The candidate is
deliberately stricter: an ungated-but-dead record causes rejection rather than
authorizing a new unexpected-loss recovery policy. It tolerates known native
gates1/2 only, although native code skips any nonzero gate. It does not validate
physical TCP reachability from a nonzero native status; neither did the old
predicate. No Ready, ACK or live transport is implied by admission.

Known missing operands must be recorded before approving this candidate for
production. Its correctness must also be checked when membership changes while
VM is released; source-level plausibility is not experimental acceptance.

## 6. Case matrix and lifecycle boundaries

Only the specific N3 paused departure/Continue failure is captured here. Other
rows are **static expectations / required tests**, not experimental results.
“Accept” below means a VM opportunity after *all* guards pass, not barrier
success, a fabricated connection or complete Continue.

| Case | Required accept/reject behavior |
|---|---|
| N2 normal pause/Continue | Delegate unchanged stable N2 policy. HOST9 N>2 candidate is never selected. Stable code checks its current live peer, pending ACK and native context, not an N3 full-arena count. |
| N3 all active | Accept current live, gate0 pending peer when owner/depth/contenders/order hold. Reject changed identity, closed current peer, satisfied ACK, wrong caller/role/phase or no contenders. Must preserve baseline counts and output. |
| N3 C1 leaves during pause; H and C2 Continue | With gate1/2 for C1, unchanged original map, valid records and live gate0 C2, candidate permits HOST9 opportunity. The old guard rejects in the observed session. Original receiver must consume C2's reply and publish/consume ACK9 once. C1's gate is not an ACK. |
| N3 unexpected CLIENT loss, no native retirement yet | Gate0 with L=0 rejects; a relay/stream close alone grants nothing. If L is still nonzero, native status has not yet reflected loss; do not claim the guard detects it. Original callbacks/cancel/timeout remain responsible. No connection-loss behavior validated here. |
| Unexpected loss already retired by original game | Gate1/2 may be excluded like any native-inactive slot, if all other guards pass. This does not prove voluntary departure or authorize synthetic retirement. |
| HOST leaves/cancels session | Reject when cancel!=0, terminated context, wrong session/role/order or not HOST9. HOST action4/32 and other exit paths are different callsites and gain no new admission. CLIENT host-loss branch `4a6ba9..4a6bc6` sets original cancellation; do not reinterpret reset hostRole defaults as a valid HOST9 context. |
| CLIENT leaves, then a new session starts | Old scope/identity must not authorize the new session. Native reset count1/session0, role changes or changed mapping reject. A later real HOST9 uses a fresh explicit scope and current original identity. Retired gates must be reset by original initialization (`4a6390`/`4a6500`/registration), not by the candidate. New-session behavior/ABA remains to be component-tested. |

### Release, cancellation and reentry risks

The shared handoff (`experiments/net1/guest.cpp:54–67`) rechecks actual waiters
and depth1, retires graphics through `unlockContext`, releases VM and reacquires
through the existing FIFO lock. HOST9 checks architectural CPU equality and
seven saved frame words after readmission, preserving legitimate termination.
No guest reference should cross this boundary; cached peer addresses are not
a resource-lifetime guarantee. Subsequent guard evaluation must reread count,
map, gates, liveness, cancellation and pending state with VM held.

Keep exact scope identity/nesting/owner checks. Do not introduce a global cache
or use pauseEpoch as a proven session-generation counter. Current Identity
contains count/local/slots/pointers, not a session generation. Address/handle
reuse and cancel-reset-reentry ordering need explicit controls; an unchanged
numeric pointer alone does not prove the same connection lifetime.

The captured departure precedes HOST9 entry. A **current waited peer** becoming
gated while HOST9 is already waiting is another ordering: `4a6ab0`'s inner loop
rechecks connection liveness/cancel, but does not simply reexecute the outer
gate test after every handoff. Do not claim the candidate handles that ordering
or silently weaken `pending` to do so. Diagnose any such stop independently.

## 7. Other admissions and downstream limits

| Component | Effect of a HOST9-local connection change |
|---|---|
| HOST1 | No direct policy change. [E8 admission](../experiments/net4e8/admission.h):33–34 independently repeats the full-live count/all-peer check. It may become the next rejection after HOST9 returns. The observed final cycle has not reached it; no fix or full-Continue claim is justified. |
| CLIENT1 | [E6 admission](../experiments/net4e6/admission.h) validates its host connection and CLIENT9/reset provenance. The survivor is waiting for HOST's unpublished1 with working admission, not failing a missing-client check. Preserve it. |
| Runtime8 | [E2B admission](../experiments/net4e2b/admission.h):30–31 has a similar HOST all-live condition, but all 13 Runtime8 calls completed before departure here. A future pause after departure is not validated. Do not change that policy by sharing the new predicate globally. |
| N2, Loading, Finish7, EarlyQuit32, HOST11 | Remain unchanged. No shared helper replacement, caller-table expansion, machine-count rewrite, new ACK rule or success return. |

This is why recovering HOST9 is not evidence that the survivors can finish the
whole Continue or repeat a later pause cycle.

## 8. Exact missing evidence and acceptance plan

The next diagnostic datum is **one bounded, VM-owned first-rejection row** for
the existing HOST9 `connection` decision, correlated with original retirement:

- Instance/machine, monotonic sequence/time, explicit callsite/arguments, PC,
  current peer, cancel/session/topology, scope-entry and current identity.
- Seven arena liveness values and computed old live count; each original peer's
  P, range/alignment/uniqueness result, native L, G and ACK; each failed old
  subpredicate separately. Record unknown/unavailable values as such.
- Native gate publication and cleanup boundary, actual receiver connection,
  VM owner/depth/waiters; retain callback/publication/consumption/return sequence.
- If TCP socket identity is included, prove its mapping to the EA record instead
  of deriving it from a shared offset or GL/transport handle.

Use existing nonblocking bounded publication, not a log for each rejected poll,
another blocking mutex or a request to repeat a generic race. No instrumentation
was added in this audit. This closes the undumped-operand gap; it must not
reclassify an older selected PC as a live runtime instruction pointer.

Required future tests before integration:

1. Pure predicate: N3 all-live; departed j1/j2 with gate1 and gate2, L zero and
   nonzero; active survivor; gate0/L0; unknown gate; current peer inactive/dead;
   invalid/out-of-range/misaligned/duplicate/unmapped pointers; stale off-map
   arena entry. N2 must select the existing policy. Test N4/N8 components without
   claiming those sessions were run in Safari.
2. Preserve rejection of wrong caller/arguments/role/phase, changed membership,
   cancelled/terminated/nested scope, already-satisfied ACK, wrong VM owner,
   recursive depth and no contenders. A stale scope must not survive native
   reset/reentry or reused connection identity.
3. Existing legitimate callback/VM component tests: graphics retirement and FIFO,
   architecture/frame preservation, cancellation during handoff, exactly-once
   publication/consumption of a real survivor ACK9. Do not manufacture a racing
   departure to make the component look like a complete-world reproduction.
4. Keep Loading, Runtime8, HOST9-before-departure, CLIENT1, HOST1 and N2 regressions,
   transport, persistence and GPU equivalence. A new HOST1/Runtime8 denial is a
   separate result, not permission to widen the HOST9 change.

**Essential Safari acceptance after separately authorized implementation:** N3
race -> original pause -> one CLIENT leaves by the original UI -> HOST Continue.
Capture all three complete logs. Demonstrate native retirement, current survivor
callback, one new ACK9 publish/consume and HOST9 return. Then report HOST1,
CLIENT1, world clocks/input/presentation independently; stop at any new rejection.
Repeat with the other CLIENT as leaver and protect normal N2/N3 pause cycles.
Unexpected transport loss, HOST cancellation and a new session need their own
evidence; they are not accepted by the observed voluntary departure alone.

## 9. Preservation

Only this report is added outside ignored audit evidence. No functional source,
generated code, admission, fixture, runner, build, preview, save, original log or
preexisting document is changed. Integrity verification covers the 114 protected
artifacts, eight foreign files and all 1026 preexisting nonignored files, plus
the later readiness/Loading and NET-4E10/NET-4E13D preview artifacts. No cleanup,
commit or push is performed.

Final checks **PASS**: `integrity.json` reports 114 protected artifacts, eight
foreign files and 1026 preexisting nonignored files with zero mismatches;
additional preview checks also have zero mismatches. Recorded-log assertions,
the eight observed-build source hashes and the native gate `[0,1,0,...]` check
pass. `git diff --check` passes. No execution/regression suite is claimed for
this documentation-only audit.
