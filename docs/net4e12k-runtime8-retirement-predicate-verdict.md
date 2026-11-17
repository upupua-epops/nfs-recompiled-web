# NET-4E12K — Runtime8 native-retirement predicate verdict

## Verdict and scope

**SAFE TO IMPLEMENT**, exclusively for authenticated **HOST Runtime8**, original
N=3, one completed native retirement and one valid current survivor, using the
predicate in section 5. **No implementation is made by this audit.**

NET-4E12J supplies the current operands missing from
[NET-4E12I](net4e12i-runtime8-post-retirement-audit.md). At the second capture,
every existing guard passes except `connection`: its all-original-live check
rejects a participant that the original barrier already skips. The HOST retains
the VM; the survivor's original response arrives, but its receiver cannot run
the original callback. This establishes the connection-guard mismatch and VM
dependency, not successful execution of a future fix or complete pause cycle.

The approved alternative is **HOST-only**, not a change to CLIENT Runtime8,
HOST9, HOST1 or their shared synchronization machinery. Preserve the original
connection calculation and allow one precisely validated retirement credit;
preserve all other Runtime8 guards, including real contention. The first row,
with zero contenders, must continue rejecting admission.

References read: [NET-4E12I](net4e12i-runtime8-post-retirement-audit.md),
[NET-4E12J](net4e12j-runtime8-live-connection-diagnostics.md),
[HOST9 verdict](net4e12d-host9-predicate-verdict.md), current Runtime8/HOST9/HOST1
policies and their native call/cleanup/callback paths.

## 1. Inputs and event coverage

These are the three new original logs, prefix
`nfs3-net4e12j-runtime8-diagnostics-preview-20261116T024055Z-`.
Native role/machine fields establish identity; suffixes alone do not.

| Suffix | Native identity | Lines | SHA256 |
|---|---|---:|---|
| `browser-log-3.txt` | HOST, machine 0 | 1063 | `7cbc11d3974398814346579bcca5fb27243c63d3fde0016b0e9cfb4a568f2349` |
| `browser-log-2.txt` | Retiring CLIENT, machine 1 | 1026 | `16a9b57cc73408203bf7c5f8808eb7bae1af3da80e34583bcc6a3734f6eebcb0` |
| `browser-log.txt` | Surviving CLIENT, machine 2 | 1087 | `bcd2afc657f1b0d93a47b5a59ef5d2db09f2a1abd1c74f5124c050aceccccefc` |

H/C1/C2 line references below mean these originals. Embedded monotonic
measurement timestamps determine order within each process; publication can be
later. UTC labels below are their reported time coordinates, not a claim of
submillisecond clock synchronization across independent instances.

Deduplicating repeated immutable rows by sequence retains HOST diagnostic rows
1–9, with Runtime8 rows **8 and 9**, first published together at H1019. Repeated
copies match exactly. Recovered Runtime8/Continue trace sequences cover HOST
1–43, C1 1–10 and C2 1–40 without gaps. Their reported drops and immutable
publisher overflow are zero. This does not make the separate finite native-PC
ring a complete instruction history.

| Measured time, 2026-11-16 UTC | Demonstrated progression |
|---|---|
| 03:01:59.445–59.449 | First Runtime8 completes; original pause activates on all three machines. |
| By 03:02:09.305680 | HOST9 immutable row H1006 directly observes machine1 gate1/status0 after native retirement. Original N3/slot map remain. |
| 03:02:09.303–09.330 | HOST9 and HOST1 return; machine2 completes CLIENT9/CLIENT1. Both survivors clear pause and reach the native world. HOST consumes original ACK9 and ACK1 for machine2 once each; retired machine1 contributes neither. |
| 03:02:12.702–17.702 | HOST windows still record world work before the second pause. HOST enters second Runtime8 at 17.108760, target690, then sends original type4 payload `04000800` at 17.108900. H1011/native ring. |
| 17.109140 | First live connection rejection, immutable sequence8: no contenders. |
| 17.112660 | Second live rejection, sequence9: actual guard vector has real contention and only connection fails. |
| C2 17.112600–17.114480 | Original callback/request publication, request consumption, reply call, barrier epilogue and native pause activation. C2-1009–1018. |
| H17.702620 | Survivor stream contains six queued bytes, before later CLIENT2 departure. Receiver waits to reacquire VM. H1018. |
| C2 20.382300 onward | Later control-send/teardown traffic appears, after the second Runtime8 response and initial six queued bytes. This is a separate subsequent action, not the cause of the initial HOST block. |
| H37.505580, published H1055/1060 | Same wait8/current2, clock10797/deadline14637; VM continuously held for20396.60ms, depth1, three contenders. No second Runtime8 return before download. |

HOST final calls/exits are16/15. Runtime8 native calls/returns are2/1; C2 has
2/2. The 71 cumulative `net4e2b.handoffs` belong to the first invocation; the
second scope records no release/readmission. Growing aggregate VM waits are
not summed as exclusive wall time.

## 2. Current operands: no substitution of an earlier snapshot

H1019 sequences8/9 were captured under the same uninterrupted VM lease as
their respective single original guard evaluations. Both identify
`4c56c7 -> (30,8)`, HOST0/N3/current ESI2, scope ordinal2 and target690.
There is no proven native generation counter: `nativeMembershipGeneration`
is null. Diagnostic ordinal/reset observations are correlation, not authority.

| Operand | First rejection, 17.109140 | With contenders, 17.112660 |
|---|---|---|
| Guard vector, order documented by J | `[1,1,1,1,1,0,1,1,1,1,0]` | `[1,1,1,1,1,0,1,1,1,1,1]` |
| First failed guard | 6, connection | 6, connection |
| Provider/session/topology/cancel | 2/3/1/0 | Same |
| Mode/submode; native pause | 4/0; pause0 | Same |
| Current/entry original slots | `[0,1,2,-1,-1,-1,-1,-1]`, equal | Same |
| Seven arena statuses | `[0,1,0,0,0,0,0]` | Same |
| Actual evaluated / observed arena live | 1 / 1 | 1 / 1 |
| Old expected arena live / equality | 2 / false | Same |
| Old failing peer mask | 2, bit for machine1 | Same |
| VM owner / native entry / depth | 7745936 / `4f7fa0` / 1 | Same |
| Actual contention guard / fresh VM contenders | false / 0 | true / 1 |

At both observations the original map and all remote structural operands are
known, not inferred from a socket handle:

| Participant | Original identity and arena | Current native state | Consequence |
|---|---|---|---|
| HOST0 | Local slot0; no remote pointer | gate0 | Local owner, not a remote ACK source. |
| Machine1 | slot1, P1=`7a22e8`, physical arena0 | gate1/status36=0 | Cleanup processed; natively excluded; old per-peer conjunct fails. |
| Machine2 | slot2, P2=`7a2354`, physical arena1 | gate0/status36=1 | Current eligible survivor; old individual connection conjunct passes. |

Both pointers are distinct, in range,108-byte aligned, fully mapped, occur once
in the original slot identity, and match scope-entry pointers. J's mapping
booleans use its pinned immutable-image proof; they are not a fresh blocking
allocation-map lookup. The actual guard independently retains its normal range
checks. Both actual arena-loop count and passive read count are1. Therefore
the exact failures are **`1 + HOST != original N3` and machine1 status0**;
mapping, uniqueness, current-peer bounds and survivor status do not fail.

## 3. Original executable and why this is a Runtime8-specific change

Rechecked22 complete translated functions,1278 instruction byte encodings
against original `local/web-data-modern/nfs3.exe`, SHA256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Current J generated sources are used for this check. Private disassembly and
assertions are retained in `local/net4e12k-review-v1/`.

| Original function / PCs | Relevant verified contract |
|---|---|
| `sub_4c55a0`, `4c567f..4c56c7` | Wait for original nonzero coordination/target and consumed input cursor; save target, disable input; call barrier with EAX30, EDX8 and original target in ECX. |
| `sub_4a6a10`, `4a6a79..4a6a9f` | Iterate original machine count. Skip peer if DWORD `[P+36]==0` **or** WORD gate!=0. Skipped word is cleared natively at `4a6aa1..ab`. |
| `4a6ab0..4a6b11` | Wait current peer's original phase word; retain cancellation, connection-liveness recheck and native clock/deadline handling. |
| `sub_49ecf0`, `49ed44`; `sub_49ec70`, `49ec86..49eca1` | Original retirement sets gate2; cleanup calls `49ecb0(P)` and subsequently stores gate1. Gate1/status0 is the required pair, not an interpretation of WebSocket closure. |
| `sub_4a6c40`, `4a6c63..4a6c84` | Map original connection to machine, publish native ACK word for that index. `4a6b60` clears a matching word on native HOST consumption. |
| CLIENT `4a6c19..4a6c38` | Consume original request, send original response via `4a60e0`, then return; does not wait for HOST consumption. |
| `4c56cc..4c56ef`, `sub_4c4de0` / `sub_4c4d80` | After Runtime8: native reset, clear target/coordination, `4f0100`/`4e7630` wait, then return toward native pause activation/menu. These are separate subsequent dependencies. |

Generated references: `build/net4e12j-diagnostic-profile-v6/nfs3hp.27.cpp`,
`sub_4a6a10:13002`, `sub_4a6c40:13609`; `.26.cpp`, `sub_49ec70:650`,
`sub_49ecb0:745`, `sub_49ecf0:824`; `.30.cpp`, `sub_4c55a0:29306`,
`sub_4c4de0:27139`, `sub_4c4d80:27038`. Native PCs are the stable reference.

Current policy: `experiments/net4e2b/admission.h:7–12,20–21,30–68`.
Identity/membership: `experiments/net4d3/admission.h:11–24`. HOST9/HOST1
alternatives: `experiments/net4e12e/predicate.h:10–17` and
`experiments/net4e12g/predicate.h:10–17`, integrated in the independently scoped
`net4e4`/`net4e8` policies. Nine current policy/observer/context/predicate hashes
match J's preview manifest.

Their scalar retirement arithmetic can be justified here **because the same
original barrier skips that exact gate/status pair**. Their full authorization
cannot be copied: HOST9/HOST1 require pause1 and their own call/predecessor
contracts. Runtime8 validly has pause0 and must retain its input-cursor ordering:

```text
[EBP-4] == 8
scope.target != 0 && [EBP+12] == scope.target
DWORD[7d36c0] != 0
DWORD[7d36c8] == scope.target && DWORD[7d36cc] == scope.target
DWORD[560108] == 1
int32(DWORD[7d5714]) >= int32(scope.target)
```

J observes phase8, saved/published/previous/consumed target690, coordination1
and disabled1. Neither target690, invocation2 nor a particular retired index
should become a hardcoded authorization.

## 4. Current ACK8 and transport versus accumulated counters

The survivor's **current native ACK word is0** at both rejection observations.
For each remote, publication/consumption totals are1/1 **and scope-entry
baselines are1/1**, so current-scope deltas are0/0. Callback total2 equals its
scope-entry baseline2. Those totals describe the first pause; they are not
evidence of a published or consumed second ACK8. Final HOST totals remain
unchanged, with no second return. CLIENT2 records the second request callback,
publication/consumption and original reply exactly once in its trace.

At C2 17.114080 the original sender records `04000800`; H17.702620 has stream
65573 RX4824/hash327500414, consumed4818, queued6, recvCalls1716. C2's next
transport snapshot has stream4 TX4824/the same hash. HOST receiver135668824
is at stage3 (transport woke, acquiring VM), wake3386/readmitted3385. Later
HOST snapshots retain consumed4818/recvCalls1716 while queued bytes grow.
Main thread remains wait8, depth1, clock10797 below deadline14637.

This is corroborated original reply/arrival without native HOST consumption,
not a direct queue-head payload dump. J deliberately emits socket/receipt=null
in its operand row. The later62/76 queued bytes include later traffic and must
not be labelled62/76 bytes of ACK8. CLIENT2's later teardown does not explain
the six bytes already queued before that action.

For admission retain **current gate0 and ACK word!=8**, read under VM ownership,
not an accumulated-count test. Word0 plus this scope's zero deltas and pending
native PC prove the recorded unsatisfied wait. A published8 must deny handoff
and let the original loop consume/return. Transport arrival need not be a new
guard: yielding only offers real contenders an opportunity; it does not assert
that they will publish an ACK. Without a response, native cancellation,
liveness and timeout paths remain responsible. No synthetic ACK is justified.

## 5. Exact predicate approved for a later implementation

Keep `C_old`, including its seven-record count, unchanged. Define:

- N: original WORD `[7a2276]`; local WORD `[7a2278]` remains0.
- k: original current ESI; `J={1,2}` only for this alternative.
- P[j]: original DWORD `[7a21f0+4*j]`.
- L[j]: DWORD `[P[j]+36]`, read only after validating the full record.
- G[j]: original WORD `[7a22ca+2*j]`; A[j]: WORD `[7a22ba+2*j]`.
- V(P): `P>=7a22e8`, `P-7a22e8<7*108`, `(P-7a22e8)%108==0`,
  existing full `MemMap::containsRange(P,108)` check. Keep both original remote
  pointers pairwise distinct and scope-entry identity unchanged.
- liveArena: the existing count of nonzero status DWORDs over all seven records.

Only within the authenticated HOST `4c56c7(30,8)` scope at PC `4a6ab0`:

```text
E_Runtime8_retired =
    N == 3
    and k in {1,2}
    and V(P[1]) and V(P[2]) and P[1] != P[2]
    and G[0] == 0
    and G[k] == 0 and L[k] != 0
    and, for the unique d in {1,2} excluding k,
        G[d] == 1 and L[d] == 0
    and liveArena + 1 /* HOST */ + 1 /* completed retired/dead slot */ == N

C_new = C_old or E_Runtime8_retired

admit = existing context AND caller AND role AND session AND membership
        AND C_new AND existing Runtime8 native-order
        AND (G[k] == 0 AND A[k] != 8)
        AND existing VM-owner AND depth==1 AND actual contenders>0
```

No raw pointer/status read may bypass range/lifetime validation. Evaluate the
alternative only in its authenticated current context, with original provider2,
session3, Client-Server topology1, cancel0, native mode>1 and signed submode<=1.
Keep exact application/CPU/FS/frame/thread/scoped caller provenance, bound main
thread, no nesting/reentry/termination, original slot identity exactly once per
machine and equality with scope entry. Keep original owner/native-entry and
nonblocking metadata checks; unavailable ownership metadata grants nothing.

The arena expectation is compensated **only locally and by one** proven
retired/dead record: `expectedLive=N-1-1=1`. Do not change the arena, original N,
native map, gates or ACKs. Requiring liveArena1 rejects an additional live record
outside the two-pointer map. Do not simply delete the aggregate check or count
open sockets. Even the retired pointer must remain mapped, aligned and unique.

This is symmetric in original remote indices: recorded d1/k2 and mirrored
d2/k1 use the same native indexed loop; no `machine==1` assumption is necessary.
The mirrored live Safari scenario is **not yet demonstrated**. Preserve stable
N2 delegation and old N4/N8 paths. Do not newly credit a CLIENT, two retired
peers, gate2 cleanup-pending record, ungated dead record or unknown gate.

No-retirement cases retain `C_old`; this does not add blanket rejection of any
state the old policy accepted. For example, a gated but still-live record may
remain accepted by `C_old`; it receives no new retirement credit. Likewise a
transport loss alone grants nothing. If the original game later processes an
unexpected loss into the identical gate1/status0 cleanup, the native operands
do not encode human intent; this predicate respects that processed retirement,
not a claimed distinction between voluntary and involuntary initial causes.

Reread current scalars each poll; never cache a survivor set across VM release.
Retain original safe graphics withdrawal/FIFO readmission, architecture/stack
assertions and cancellation handling. A passing captured contender value is
not permanent ownership of a waiter; retain the existing handoff's own checks.
Changed membership/session, a new scope after reset, survivor retirement during
handoff or termination must follow existing native paths, not cached credit.
Diagnostic ordinals/pointer reuse are not session-generation certificates.

## 6. Required implementation and acceptance matrix

These are **required future tests**, not tests of an implemented fix. Offline
evaluation over the two actual J rows gives E=true for both, full admission=false
for sequence8 and true for9. No native state or callback was manufactured.

| Case | Required outcome |
|---|---|
| Recorded d1 gate1/L0, k2 gate0/L1, arena1, pending ACK8, all other guards and real waiter | New alternative eligible; original receiver/callback must publish and HOST consume current ACK8 once, then return natively. |
| Mirrored d2/k1 with otherwise valid original map | Same decision; add scalar/component controls and separate Safari acceptance. |
| Same rows, zero contenders; VM snapshot unavailable, wrong owner/entry, depth0 or>1 | No admission. In particular sequence8 remains false. |
| Gate0/L0, gate2/L0, unknown gate, retirement without mapped/cleaned record | No new permission. A socket close alone is insufficient. |
| Current survivor inactive, gated, malformed/unmapped/duplicate pointer; extra live arena record | Reject alternative; preserve structural/current-peer guard failures. |
| Both remote peers retired or no live survivor | Reject alternative; two-to-one session behavior is outside scope. |
| ACK8 already published; invalid target/order; stale earlier-pause totals only | No handoff on satisfied ACK or invalid order. Counters do not authorize. Test phase reuse without resetting native words. |
| Wrong role/PC/callsite/timeout/phase, nested scope, changed CPU/FS/frame/thread, slot order/map/count/local identity | No new permission; exact original context guards remain. |
| Cancellation, termination, wrong provider/session/topology/mode, membership change, reset/reentry | No new permission; test cancellation during release and ordinary scope teardown/restoration. |
| N3 all active, first pause or later pause without retirement | Exact existing decision/counters; no retirement credit. |
| N2; N4/N8; CLIENT Runtime8; HOST9/HOST1/CLIENT1; Loading/finish/quit paths | Existing policies and behavior unchanged. Component matrix N2/3/4/8, ABI/FIFO/VM, transport, persistence and GPU regressions. |

Future change should be confined to the HOST branch of
`experiments/net4e2b/admission.h` plus a Runtime8-private read-only scalar
predicate/tests and opt-in experimental build plumbing. Reuse the existing
handoff, not a new scheduler. Keep HOST9/HOST1 source and decision paths intact.
Compare before/after decisions outside the approved alternative; assert exact
original request/reply/publication/consumption counts, CPU/stack restoration,
no contention/no handoff and unchanged cancellation. Scheduling counts need not
be equal. NET-4E15 full-world scenarios remain **NOT_REPRODUCIBLE**; its supported
components cannot validate a second racing pause after retirement.

After automated checks, a future manual acceptance must show HOST and survivor
driving after one native retirement, then both reaching the second native pause
without VM retention, with the survivor's original ACK8 published/consumed once
for that invocation. The original post-barrier reset/wait/menu paths remain
separate checks; no evidence presently guarantees they cannot expose a further
dependency. A single Continue command from **one** survivor must propagate and
resume both; do not require two commands. A second retirement is unnecessary
and not authorized by this verdict. No new capture is needed to decide this
predicate; functional acceptance remains pending an implementation and Safari.

## 7. Checks and preservation

Three original input hashes, native identities, immutable-row equality, complete
bounded transition sequences, per-scope ACK deltas, transport hash/byte chain,
later-departure ordering and nine current-source/preview hashes pass offline
assertions. Original executable recheck:22 functions/1278 instructions PASS.
These checks execute no new native racing harness and claim no fixed-world,
graphics or performance result. No new build or regression battery was needed
for an audit that changes no functional code.

Integrity checks PASS for all **114 protected artifacts**, **eight foreign
files**, additional later previews including J, and **1064 preexisting
nonignored files**. Only this report is newly versionable; private evidence
stays ignored. No admission, protocol, native state, physics, clock, save,
browser, preview, commit, push or cleanup was changed or invoked.
