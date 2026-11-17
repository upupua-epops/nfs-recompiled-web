# NET-4E12D — HOST9 predicate verdict from Safari evidence

## Verdict

**SAFE TO IMPLEMENT**, for the narrow HOST9-only refinement specified below:
an original N=3 session, one **noncurrent** remote machine already marked
`gate=1` by native cleanup and with `status36=0`, and a distinct current survivor
with `gate=0`, nonzero native connection status and ACK9 pending. Preserve all
other admission guards and the existing handoff.

The missing operands from [NET-4E12B](net4e12b-host9-active-peer-guard-audit.md)
are now captured. Both its suspected failures are demonstrated: the all-arena
live count is too strict after retirement, and the unconditional liveness test
fails for original machine1. Neither failure concerns the current survivor's
connection or an invalid pointer.

This approves a **smaller change than B's optional general gate1/2, N=3–8
candidate**. Newly permitted cases are limited to one completed native retirement
in N=3. Gate2/dead, multiple retirements and new inactive-peer allowances for
N=4–8 are not needed to resolve the demonstrated HOST9 dependency and are not
part of this implementation recommendation. Existing accepted paths are retained.

This is permission to proceed to implementation/tests after user authorization,
not proof that a patch or complete Continue works. No code, admission, preview
or browser execution was changed or produced in this audit.

## 1. Inputs, identities and capture validity

All three original supplied logs were read in full and copied byte-for-byte into
ignored `local/net4e12d-review-v1/`. Native machine fields establish identities;
download suffixes are only labels, not identity evidence.

Prefix: `nfs3-net4e12c-host9-diagnostics-preview-20261115T205403Z-`.

| File | Native identity | Bytes / lines | SHA256 |
|---|---|---:|---|
| `browser-log-3.txt` | HOST machine0 | 2001190 / 1031 | `af46c1350f4ba0a1a45f3d49b7d6cbdb1250584e6b371d92ffd2c4964a4bd189` |
| `browser-log-2.txt` | Departing CLIENT machine1 | 2293728 / 1242 | `64b9e1f60b3804ee419d81b998134fe76b1a0ba3231dc913bb32e9b4fd7e53b5` |
| `browser-log.txt` | Surviving CLIENT machine2 | 2167041 / 1231 | `8586fb6d21647fba648acd25aea5cbe410cc541c43f1bf3d50999c6847e8bbe6` |

After departure, machine1's fresh receiver has reset/default role fields; these
do not make it a new HOST. Its last retained in-race identity is CLIENT machine1,
and it subsequently has only its listener, with no racing stream4.

The HOST's immutable diagnostic row is first published at **H1006**,
`21:34:26.500Z`, and repeated unchanged in later/final snapshots. Its actual
measurement is **21:34:26.080940Z**, sequence1, reset observation2, readiness
observation1. There is exactly one diagnostic record and overflow0; neither
observation number is a proven native membership-generation field.

The diagnostic calls the unchanged policy once, returns its result unchanged
and recognizes the increment of original rejection counter6. It collects scalar
operands after this rejected call while VM remains owned; this rejection made
no handoff. Thus the row is an operand snapshot of the actual connection denial,
not a later reconstructed roster based on socket closure. Nine relevant policy,
observer and guest source files hash-match the **observed NET-4E12C manifest**.

## 2. Demonstrated sequence and final dependency

Times are 2026-11-15 UTC. Embedded timestamps are used for events; publication
time can be later. No submillisecond inter-machine timing guarantee is inferred.

| Time | Evidence |
|---|---|
| 21:34:11.834–11.841 | Original Runtime8 returns and native pause activates on all three machines. Each final Runtime8 nativeReturns=1. |
| 21:34:17.320220 | HOST main-thread `4a60e0` send snapshot (H990) has length18, frame matching the native type14 broadcast, gate vector `[0,2,0,...]` and control word1=11. |
| 21:34:17.476380 | Departing CLIENT's original Finish7 epilogue has cancellation1 (D1207), followed by neutral relay role at17.609 and menu-side execution. This is a cancelled teardown return, not a successful new ACK7 exchange. |
| By 21:34:20.998180 | HOST receiver snapshot has gates `[0,1,0,...]`; survivor has `[0,2,0,...]` by19.967220. This difference is compatible with HOST local cleanup1 versus received retirement notification2. |
| 21:34:26.079880–26.080940 | HOST9 enters `4c588d(20,9)`, reaches `4a6ab0` waiting machine2 and rejects connection. Exact operands below. H994–1006. |
| 21:34:26.087520–26.095580 | Survivor processes original request9, consumes it, calls original reply at `4a6c33` (26.094900), reaches epilogue, and returns at `4c59f5`. S1192–1207. |
| 21:34:26.095920 onward | Survivor enters CLIENT1 through `4c5a0c`; original phase1 request remains0. It has real FIFO handoffs, but HOST has not returned from9 or published1. |
| Last HOST measured sample 21:34:36.381260 | PC `4a6ab0`, phase9, current peer2, clock9288, deadline11847, VM owner main/depth1, three contenders, hold10300.30ms. Final publication at38.748 repeats that sample. |

HOST final: HOST9 calls/exits=1/0, handoffs0, connection rejections4,566,833;
HOST1 calls0. All HOST ACK9 publication/consumption counters remain0. The
receiver is at transport-wait stage3, wake2442 versus VM-readmitted2441.

HOST stream65560 has RX2262, consumed2256, queued6, RX hash3359788303. Survivor
stream4 has TX2262 and the same hash. HOST TX13374/hash1708570899 matches
survivor RX/consumed13374 with queue0. The one survivor phase9 callback,
original reply and native return establish the queued response's origin; the
actual six-byte buffer contents were not separately dumped. There is no new
HOST callback/ACK9 consumption for it. See H1028–1029 and S1228–1229.

**Important guard timing:** the *first* immutable rejection row has
`vm.contenders=0`, depth1 and hold0.320ms. Changing connection eligibility must
**not** grant a handoff at that instant. Later native snapshots establish three
real contenders and sustained retention. Rejection6 is the first failed guard;
it does not certify that the later contenders guard passed at the first instant.

## 3. Exact operands and why expectedArenaLive is 2

| Original machine | Pointer | Gate | Status36 | Structural/uniqueness checks | Old live predicate | Native outer-barrier eligible |
|---|---|---:|---:|---|---:|---:|
| 0 HOST | No remote record | 0 | null | Not a remote peer | null | null |
| 1 departed | `0x7a22e8` | 1 | **0** | Valid and distinct | **0** | 0 |
| 2 survivor/current | `0x7a2354` | 0 | **1** | Valid and distinct | **1** | 1 |

Original count=3, signed native iteration count=3; slot map
`[0,1,2,-1,-1,-1,-1,-1]` and scope-entry pointer map still match. Provider2,
session3, topology1, cancel0; currentPeer=2, current ACK word=0. All seven arena
records are mapped; their DWORD status values are **`[0,1,0,0,0,0,0]`**. There is
no extra off-map live record in this capture.

`expectedArenaLive=2` is the observer's rendering of the **bridge admission's
old `N-1` requirement**, not a native assertion that two peers must ACK9. Current
source `experiments/net4e4/admission.h:32–33` counts all seven nonzero statuses
and requires `live+1==N`, then requires every original mapped peer to be live.
Consequently:

```text
old aggregate: 1 + 1 == 3               -> false
old peer1:    status36 != 0             -> false
old peer2:    status36 != 0             -> true
failingOldPeerMask = 1 << 1 = 2
old connection composite              -> false
```

The original game preserves the machine indices/count while excluding inactive
slots. Lowering N to2 would corrupt that identity relationship: the survivor
is still machine2, and the native callback maps its connection to ACK slot2.
The native loop visits two remote indices but has **one eligible remote peer**.
Neither native count3 nor the slot map is demonstrated stale or erroneous.

## 4. Original-executable verification

PE SHA256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
This audit independently compared and decoded **9 whole functions / 731
instruction encodings** with that executable. Evidence: `native-audit.json`,
`assembly.json`, `assembly.txt` in the private review directory.

| Native address/function | Verified consequence |
|---|---|
| `4a6a79..4a6a83` | Loop bound is the signed machine-count word, not a freshly computed live-stream count. |
| `4a6a89..4a6a9f` | Load original P[j]; skip if DWORD `[P[j]+0x24]==0`; otherwise skip if native gate[j]!=0. Only an eligible peer reaches HOST wait `4a6ab0`. |
| `4a6aa1..4a6aab` | Skipped peer's ACK/control word is cleared; no synthetic ACK is created. |
| `4a6af3` | Inner wait rechecks current connection liveness; cancellation and original timeout paths remain native. A mid-wait gate change is not identical to reentering the outer gate check. |
| `4c57ec..4c5809`, CALL `4c57fd -> 49ecf0` | HOST processes a native remote-control word11 through the original Client-Server retirement path. |
| `49ecf0`, store `49ed44` | Original retirement sets gate0 -> 2 and sends original type14 containing the gate vector. |
| `49ec70`, `49ec86..49eca1` | Original cleanup sees gate2, calls `49ecb0(P[j])`, then stores gate1. Gate1 is not inferred from a WebSocket close. |
| `49edb0` | CLIENT copies the original 16-byte notification vector; it need not locally match HOST's later gate1 transition immediately. |
| `4a6c40`, store `4a6c84`, observation `4a6c8b` | Original HOST callback maps connection to original machine and publishes that machine's ACK word. Existing `4a6b60` clears a matching ACK during consumption. |
| `4c588d -> 4a6a10(20,9)` | Exact HOST9 caller and arguments. After return, original reset at `4c58a5 -> 42d800` precedes HOST1 `4c58af(20,1)`. |
| `4a6470`; native inactive/timeout route `4a6b38..4a6b3a` | Unexpected loss can eventually be retired by the original game too. Gates do not encode a separate human-intent bit. |
| `4a6390` | Native session reset clears gates/ACKs, changes count/session and invalidates assumptions of an old barrier scope. No native generation ID is established by this audit. |

Generated references, read only: `build/net4e8-host1-profile-v2/nfs3hp.27.cpp`
(`sub_4a6a10`, line12999; `sub_4a6c40`, line13606), `.26.cpp`
(`sub_49ec70`, line650; `sub_49ecf0`, line824; `sub_49edb0`, line1055), and
`.30.cpp` (`sub_4c5720`, line29652; `sub_4c5b00`, line30837). PCs and executable
bytes are the durable references if generated line positions change.

The current capture closes B's missing EA-field evidence directly. No alias
between the TCP helper object's +0x24 and the EA record's +0x24 is needed.
`status36=0` alone would also fit an unprocessed connection loss; it is **not**
universal admission permission. Here it is paired with native gate1, unchanged
identity, valid mapped records, original retirement history and a different live
pending peer.

## 5. Exact recommended predicate

Keep all nonconnection guards, diagnostics and handoff semantics unchanged.
Define:

- N, k, P[j], G[j] and L[j] from current native memory with VM owned; L is
  DWORD `[P[j]+36]`, G is WORD `[7a22ca+2*j]`.
- J=`{1,...,N-1}`. `V(P)` retains the original arena bounds, 108-byte alignment
  and full mapped-range validation. Read L only after V succeeds.
- `liveArena` is the original count across **all seven** arena records.
- `C_old` is the existing connection predicate, unchanged.
- `OtherGuards` is the existing context/caller/role/session/membership/native
  order/pending/owner/depth/contenders conjunction.

```text
E_completed_retirement =
    N == 3
    and k in J
    and every original P[j] satisfies V and pointers are pairwise distinct
    and G[0] == 0
    and G[k] == 0 and L[k] != 0
    and the unique d in J excluding k has G[d] == 1 and L[d] == 0
    and liveArena + 1 /* HOST */ + 1 /* verified inactive/dead slot */ == N

C_new = C_old or E_completed_retirement
admit = OtherGuards and C_new
```

Use the added route only inside the already-authenticated HOST9 context:
HOST, `4c588d(20,9)`, pending PC `4a6ab0`. This is not a helper to replace
connection checks across policies. The identity/structural constraints are not
optional when computing E; failure must short-circuit before an unsafe read.

For this new route the aggregate is **retained as a consistency check, with its
expectation corrected**: `expectedLive=N-1-verifiedRetiredDead=1`. The credit is
a local scalar derived from original state, not a write to N, gates, ACKs or
membership. With two distinct validated mapped records, one live survivor and
one retired/dead record, requiring arenaLive=1 also rejects an extra live record
outside that map. This is stricter than simply deleting the global count.

The predicate credits no unmapped pointer, duplicate, missing record,
ungated/dead machine, unknown gate or cleanup-pending gate2/dead. It does not
drop a gate1 record from structural validation. A gated-but-still-live record
continues through **C_old** if that original predicate already accepted it;
socket closure is not newly required for any existing accepted path.

Swapping which remote machine is retired is the same indexed native algorithm,
not another hardcoded participant exception. The observed case is d=1,k=2;
d=2,k=1 requires component controls and its own Safari acceptance. N=2 retains
its exact existing delegation; N=4/8 and all cases outside E use C_old unchanged.
This does not add blanket rejection/hardening of every preexisting ambiguous
state that C_old may accept; it adds **no new permission** for such states.

### Unexpected loss, cancellation and races

An unexpected socket loss with `G=0,L=0` fails E and the old per-peer check.
A transport closure alone supplies no credit. If the original game has already
processed that loss into the **same** `G=1,L=0` retirement, these fields cannot
prove whether the initial cause was voluntary. Permitting a live survivor's VM
opportunity then respects native retirement; it does not validate the dead
connection or fabricate its response. A requirement to reject every unexpected
loss even after identical native cleanup would need additional causal history,
not a guessed meaning for status36. No such intent filter is proposed.

Keep provider/session/topology/cancel/mode checks, exact scoped caller and CPU/
FS/thread/frame provenance, and full identity equality with scope entry. Keep
current `G[k]=0, ACK[k]!=9`, depth1, actual owner and real contenders. At the
first captured instant E is true but full admission remains false because
contenders=0; later contenders can be considered only by the unchanged guards.

Do not cache the inactive set across release/readmission, equate a pointer or
handle with a connection generation, use diagnosticResetEpoch as authority,
or suppress native cancellation. Reread scalar state at each guarded poll.
The existing graphics retirement, FIFO, architecture/frame assertions and
legitimate termination path remain authoritative. Current-peer departure during
an already-running wait, or reset/reentry with reused identity, is not validated
by this captured pre-Continue retirement; required controls must fail closed
before publishing an implementation if those invariants do not hold.

## 6. Regression and rejection matrix

The new route has **not been implemented or experimentally tested**. This table
is its required acceptance matrix; only the supplied Safari failure/operands are
observed. Prior E12C component results are not a new fixed-world reproduction.

| Case | Required result / validation |
|---|---|
| Recorded N3, d1 gate1/L0, k2 gate0/L1 | Connection becomes eligible via E. First row still rejects full admission for no contenders; with real contenders all other guards must independently pass. |
| N3 mirrored d2/k1 | Same scalar result with valid original identity; unit/component positive, Safari pending. No machine-ID-specific bypass. |
| N2 normal pause/Continue | Exact old policy/delegation and native counters; E never selected. |
| N3 all active; N4/N8 ordinary components | C_new equals C_old. Compare decisions, native requests/ACKs and resource/synchronization behavior. |
| Gate0/L0 or a lost transport without native retirement | No new permission; reject the dead mapped peer. Do not generate a gate or ACK. |
| Gate2/L0, unknown gate/L0, multiple retired/dead peers, inactive current peer | E false; no broadened recovery. Native behavior may have another dependency; do not patch by analogy. |
| Retired gate1/L0 but extra off-map live arena record | Recalculated aggregate fails; reject. |
| Null/out-of-range/misaligned/unmapped/duplicate pointers; changed count/map/local ID | Structural or unchanged membership guard rejects. Retired status does not exempt memory/lifetime validation. |
| Current ACK9 already satisfied, native pause/order absent, wrong callsite/arguments/role/PC | Existing guards reject; no second handoff or success return. |
| Wrong session/provider/topology, native cancel, termination, stale/nested scope, changed CPU/FS/frame/thread | Existing guards reject; test cancellation during release and native reset/new-session ordering. No fabricated generation. |
| Wrong VM owner, depth0/depth2+, no contenders or failed owner snapshot | Existing owner/depth/contender guards reject. Reuse FIFO/graphics withdrawal unchanged. |
| HOST departs/cancels or CLIENT rejoins a later session | No old-scope credit; original cancellation/reset/membership rules apply. Separate component/lifecycle evidence required. |
| HOST1 / CLIENT1 / Runtime8 / Loading / Finish7 / EarlyQuit32 / HOST11 | All policy files and scope tables unchanged. Preserve existing positive/negative tests and N2 baseline. |

For a future implementation run current CPU/WASM/ABI, predicate-positive/negative
tests, N2/3/4/8 existing components, FIFO/threads/pause, transport, launcher,
persisted configuration, Download log and applicable GPU equivalence checks.
Require original survivor callback -> ACK9 publication -> matching consumption
**once** -> HOST native9 return; no extra requests, fabricated ACK, skipped
call, changed native count or frame/register mutation. Scheduling counters need
not be numerically identical; packet/ACK semantics must be.

NET-4E15 `client_leaves_race` remains **NOT_REPRODUCIBLE**, as recorded in E12C;
no world is executed by that capability result. It must not become PASS merely
because predicate/component tests pass.

## 7. Minimal implementation brief for Sol Medium

1. Change only HOST9's private connection calculation in
   `experiments/net4e4/admission.h`, preserving C_old and adding E as the narrowly
   conditioned alternative above. Do not move it into a helper used by other
   admissions. Test an equivalent pure scalar helper if useful, private to HOST9.
2. Preserve all earlier and later guards, exact callsite authentication,
   counters, scope lifetime, safe handoff and cancellation. Validate ranges
   before every newly needed dereference; read with VM held and cache no roster.
3. Preserve diagnostic raw fields. Old-count reconstruction can remain a labelled
   historical comparison; it must not be confused with the new decision. Add
   only bounded evidence needed to identify a granted retirement-credit route
   and the following original callback/ACK/return, without per-poll logging.
4. Run the matrix before packaging anything. Stop on failed ownership/lifetime,
   ABI, native-message or regression checks. The present audit authorizes no
   implementation, build or preview by itself.
5. After separate implementation authorization, Safari acceptance is the same
   three-player paused departure/Continue sequence, with all three complete
   logs. Show actual ACK9 consumption and HOST9 return, then report the next
   native state separately. No generic rerun is needed to reprove this cause.

### HOST1 remains a possible subsequent dependency

`experiments/net4e8/admission.h:33–34` contains the same old full-live count and
unconditional mapped-peer liveness checks. If the retirement state persists
after HOST9 and the original reset before `4c58af(20,1)`, HOST1 can reject for
the same operands. The current logs show **HOST1 calls=0 and no HOST1 diagnostic
record**, so that later failure is conditional, not observed. The intermediate
native reset/callbacks must not be assumed to leave all fields unchanged.

Do not change HOST1 preemptively or claim complete Continue. If it rejects,
capture its actual operands/context and seek a separate scope review. CLIENT1
currently waits because HOST has not published1; its real readmissions are not
evidence for another required admission change. Runtime8 completed before this
departure and is likewise out of scope.

## 8. Work performed and preservation

Only this report is added outside ignored analysis evidence. Read-only tools
parsed/deduplicated complete logs, checked recorded operands and transport
correspondence, verified nine observed-source hashes and original PE instruction
encodings, and evaluated the documented scalar exception on the **recorded**
row. That calculation is not an executing admission or a native callback test.
No synthetic native states or packets were constructed.

Integrity checks **PASS** against the pre-task fingerprints of **1035 nonignored
files**, the **114 protected artifacts**, **eight foreign files**, and later
preview artifacts including NET-4E12C. No functional source, old document,
admission, artifact, save, fixture or original log is modified. No browser,
compilation, preview, cleanup, commit or push is performed.
`git diff --check` passes; this report is the only new nonignored file.
