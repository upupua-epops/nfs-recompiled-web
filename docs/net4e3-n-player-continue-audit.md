# NET-4E3 — Three-machine Continue9/1 audit

## Conclusion and scope

**The first demonstrated failure is HOST VM retention in Continue9.** Both
CLIENTS execute the original phase-9 reply and return. Each reply reaches its
HOST TCP queue, but the HOST main thread retains the VM at `4a6ab0`, waiting for
machine 1. The receive worker is queued for VM readmission; no original HOST
phase-9 callback, ACK publication or consumption occurs. This is an admission
opportunity missing for N>2, not a demonstrated FIFO ordering defect.

**Continue1 is a separate rendezvous.** Both CLIENTS reach it and retain their
VMs at `4a6b87`. In this recording HOST has not returned from 9, entered its
phase-1 call, or sent request1. CLIENT queue lengths are zero. Their present
wait for that request is causally downstream of HOST9; this session does not
demonstrate a queued phase-1 packet blocked at a CLIENT callback. The native
phase-1 dependency and existing N=2 component evidence justify a staged
Continue9→1 reproduction before proposing a production phase-1 extension.

Runtime8 completes on all three machines, including both original HOST ACKs,
and the user confirms that the native pause is visible on all three. Do not
reopen Runtime8 or change its admission. Continue remains uncorrected and
unvalidated for N=3. This task changes documentation only: no production,
admission, harness, preview, relay or game execution changes.

References: [NET-4E2B](net4e2b-runtime8-safari-experiment.md),
[NET-2L](net2l-continue-diagnosis.md),
[NET-2M](net2m-continue-admission.md),
[NET-2N](net2n-safari-continue-validation.md), and
[NET-4D5B](net4d5b-loading-vm-admission.md).

## Evidence provenance and identities

All three complete attached logs were read. Build:
`nfs3-net4e2b-runtime8-preview-20261114T132652Z`. The following abbreviations refer
to original, one-based log lines; identity comes from native `machine`/`host`
events and readiness-bound `net4d3` membership, not filename suffixes.

| Label / filename suffix | Machine / role | Lines / bytes | SHA-256 |
| --- | --- | --- | --- |
| H / `browser-log-3.txt` | 0 / HOST | 1016 / 1812368 | `5f8c7c1e98cde6884758b237e933b18c12d0ccf5ebcafb886e99fb91f932055f` |
| C1 / `browser-log-2.txt` | 1 / CLIENT | 1028 / 1682009 | `8f98c7e326ff2f91929a4e99b59043a48456004370f6e70f483be7af537872ef` |
| C2 / `browser-log.txt` | 2 / CLIENT | 1023 / 1554100 | `16b05d4de09444afa6b007b9ef0897f6528f9e2caa7f63611dc3709d6f597fc1` |

Native slots are `[0,1,2,-1,-1,-1,-1,-1]`. HOST native peer records are
`peers[1]=7a22e8` and `peers[2]=7a2354`; these are EA record addresses, not socket
IDs. HOST virtual stream 65545 maps to C1 socket4; stream 65546 maps to C2
socket4. Both directional byte totals and rolling hashes corroborate the mapping.
Numerically identical thread IDs in different instances do not share a VM.

The complete temporary event sequences are retained: H 1–25, C1 1–19, C2 1–24,
with no gaps and zero reported trace drops. Their last aggregate `recent`
arrays equal the standalone events. Transition diagnostic drops/invalid counts
are also zero. Older general-purpose milestone rings report omissions, so they
must not be treated as complete packet histories.

The `*-final` JSON objects have trailing `fresh=false cachedForMs=...` text.
Parsing preserves the JSON and treats that suffix separately. Final barrier
and transition values equal each endpoint's last periodic snapshots exactly;
they are cached coherent evidence, not guest-memory reads at Download. Relevant
final lines are H1013–1014, C1 1025–1026 and C2 1020–1021. Local event timestamps,
not publication/download times, order execution. UTC below is a readable form
of embedded timestamps; cross-instance gaps are not calibrated network latency.

## Native contract, independently checked against the executable

Pinned Modern 1.6.1 `nfs3.exe`: 1698304 bytes, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Fresh static verification matched **1351 instruction-byte records in 12 whole
translated functions** against that PE, and decoded the relevant PE spans with
the installed Capstone. No code was regenerated or patched.

Sources: `build/net4e2b-runtime8-profile-v5/nfs3hp.27.cpp` (`4a60e0`:10265,
`4a6440`:11220, `4a6a10`:12996, `4a6c40`:13603), `.30.cpp`
(`4c4be0`:26607, `4c5720`:29649, `4c5b00`:30830), and `.42.cpp`
(`4f6640`:6928). The overlay contains only selected parts; the unchanged base
`build/modern-glide3-game-generation-1080-v1` supplies `.14.cpp:12993`
(`44bac0`), `.7.cpp:12311/12728` (`42d800`/`42d940`) and `.8.cpp:25867`
(`436d40`). These are inspection references, not files edited by this audit.

| Role / exact CALL → following PC | Arguments | Native context and outcome |
| --- | --- | --- |
| HOST `4c588d → 4c5892` | EAX=20, EDX=9 | `4c5720` multiplayer branch, HOST flag at `4c57a7`, action1 dispatch through `4c5704` to `4c5883`. Broadcast request9, then wait for every live ungated peer. |
| CLIENT `4c59f0 → 4c59f5` | EAX=20, EDX=9 | CLIENT branch `4c59b0`; comparison `4c59dc` requires original request word `7a229c==9`. Consume request9 and send original reply. |
| HOST `4c58af → 4c58b4` | EAX=20, EDX=1 | Only after9 returns: clear `56010c` and `7d36c4`, run original `42d800`, then broadcast/request1 and wait for live peers. Not reached in these logs. |
| CLIENT `4c5a0c → 4c5a11` | EAX=20, EDX=1 | Only after9 returns: clear `56010c`, run original `42d800`, then wait for original request1 and reply. Reached by both CLIENTS. |

These are register-based native arguments, not assumed stdcall arguments. ECX
at these calls is not Runtime8's input target or a Loading machine-loop index.
The barrier preserves EBX/ECX/ESI/EDI/EBP, saves EDX's identifier at `[EBP-4]`,
and restores its original stack on return; EAX/EDX are volatile. The intervening
`42d800 → 436d40/42d940` operations preserve EDX=1. In this sample both CLIENTS
actually reach their phase-1 CALL with EAX=20/EDX=1, proving the intervening
reset returned there; empty/nonempty cleanup must remain original.

`44bac0` maps `PSE_CONTINUE` to action1. The pause action consumer `4c4be0`
calls it at `4c4c07`, then `4c5720` at `4c4c0c`. Only after action1 returns does
it clear `560108` and `7d36a0` at `4c4c2b/31`. No such clear or subsequent
`native-world-after-resume` event occurs here. `pause-admission.phase=3` is the
observer's exclusion reason for the native pause flags, not EA barrier3.

### Request, ACK and VM ownership

`sub_4a6a10` builds a four-byte **type4** body: byte0=4 and little-endian phase
word at offset2. Byte1 is untouched native padding, not a protocol field to
normalize. The stream layer adds the original two-byte length prefix.

HOST calls `4a60e0` with EAX=0 at `4a6a74`: its original broadcast reaches the
live peers **before** the sequential wait. ESI starts at1 and iterates to the
native machine count minus1. For each actual peer, `[7a21f0+4*ESI]` identifies
its live connection record (`+36 !=0`). A zero gate at `[7a22ca+2*ESI]` requires
ACK phase equality at `[7a22ba+2*ESI]`. Pending PC is `4a6ab0`. Matching ACK
is consumed by the original clear at `4a6b60` under the native critical section;
then ESI advances. Thus C2 can reply even while HOST is still waiting for C1.

CLIENT pending PC `4a6b87` compares `[7a229c]` with `[EBP-4]`. After a match,
the original `4a6c12` clears that request and `4a6c33` sends the reply to the
HOST record `7a22e8`; `4a6c38` is the common epilogue. A return alone could
also be cancellation/inactive behavior, so publication, consumption, replies,
cancel flags and exceptional branch counters were checked together.

Original callback `4a6c40`, dispatched as type4 through `4a6440/4a6410`, uses
`4a6650` to map the HOST's source connection to its machine, then stores the
phase at `4a6c84` into that peer's ACK slot. CLIENT publication is `4a6cc7` to
`7a229c`. Both use the original critical section. Win32
`EnterCriticalSection` (`src/lib/winapi/kernel32.cpp:211–219`) releases VM,
locks the native section and then reacquires VM. A callback already entered
can still need another VM admission before publication. No ACK9 callback even
enters on HOST in this recording.

The original receive path `4f6640` peeks the frame, invokes its callback at
`4f6746`, and only then consumes the frame at `4f6769`. Queue length alone
therefore cannot distinguish an unstarted callback from an in-flight callback;
here the zero HOST phase-9 callback count supplies that distinction.

Native wait deadlines use `[79c1a4] + (20<<7)`, the existing 128-Hz control clock.
This is not the separate 64-Hz world/HUD clock. Neither is advanced by the audit.

## Observed Continue chronology

| Embedded UTC, 2026-11-14 | Original execution / source lines |
| --- | --- |
| `20:21:57.564–.585` | Runtime8 completes. H950–973:64 handoffs, two original callbacks, one ACK publication and consumption per peer1/2, native epilogue/scope exit and pause activation. C1 968–977: request8 already published, zero handoffs, native consume/reply/return/pause. C2 966–980:5 handoffs, original request callback/publication/consume/reply/return/pause. All targets are377; no pending Runtime8 remains. |
| `20:22:01.38374–.38604` | HOST Enter-down passes browser/SDL/VM/native dispatch stages10–15; original input ring consumption follows at `.39798` (H989 retained pause history). This supports the user's Continue action; the selected UI string itself is not captured. |
| `.39842 / .39870 / .39872` | H983, H990 retained native events: exact HOST `(20,9)` CALL, barrier entry, original `4a60e0` broadcast with raw body `04dc0900`. Native clock12665. No later HOST9 return. |
| `.40440–.40486` | C2 982–984: original type4 callback9 enters, publishes request9, exits. Raw body `04dc0900` also retained in C2 996. |
| `.40520–.40622` | C2 985–990: CLIENT9 call, consume, original reply CALL, native epilogue, call return `4c59f5`, then CLIENT1 call `4c5a0c`. Reply raw body `04000900` in C2 996. |
| `.40820–.40854` | C1 988–990: original callback9/publication/exit, same raw request. |
| `.42570–.42640` | C1 991–996: CLIENT9 call/consume/reply/epilogue/return, then CLIENT1 call. Reply raw body `04000900` in C1 1002. |
| Subsequent periodic samples | H990/999/1008: retained HOST9, growing hold and fixed clock. C1 1002/1011/1020 and C2 996/1006/1015: retained CLIENT1, growing holds and no request1. No exceptional exit or resume flag clear. |

Enter-up reaches HOST browser/SDL/VM-attempt stages10–12 at `.46560–.46600`,
but its remaining delivery is blocked after main acquires the long-lived VM.
That does not invalidate the already-consumed Enter-down and entered Continue
path. No client keyboard action is required to explain their network-driven
resume branch.

### Final native waits and transport

| Native sample | HOST / machine0 | CLIENT / machine1 | CLIENT / machine2 |
| --- | --- | --- | --- |
| Source / embedded UTC | H1008 / `20:22:13.54524` | C1 1020 / `20:22:15.01814` | C2 1015 / `20:22:12.46564` |
| Pending PC / phase | `4a6ab0` /9, **ESI1** | `4a6b87` /1 | `4a6b87` /1 |
| VM owner / entry | 7585272 / `4f7fa0` | 7585272 / `4f7fa0` | 7585272 / `4f7fa0` |
| Depth / contenders | 1 /3 | 1 /3 | 1 /4 |
| Continuous current hold |12146.20 ms|13591.76 ms|11059.24 ms|
| Native clock / deadline |12665 /15225|11989 /14549|11586 /14145|
| Cancellation / EA session |0 /3|0 /3|0 /3|
| Latest receiver |135725568, entry `4df730`|131630680, entry `4df730`|135041184, entry `4df730`|
| Wake / readmission, stage |2675 /2674,3|1862 /1861,3|1144 /1143,3|

Stage3 means transport woke and is acquiring VM. HOST also retains an older
worker record; it is not a second current ACK receiver. The full roster of
all other queued owners is not captured, so do not label each remaining
contender as a particular timer/input thread. Earlier main samples show
holds 2115.60→7024.54→12146.20 ms (HOST), 3628.80→8460.24→13591.76 ms (C1),
1090.98→5937.80→11059.24 ms (C2), with the same final clocks. C2 advances one
native tick between entering1 and its stable pending samples; it is not evidence
of an indefinitely advancing clock. These in-flight hold/wait durations overlap
and must not be summed as exclusive elapsed time.

| Link, latest transport | HOST RX / consumed / queued | CLIENT TX | HOST TX = CLIENT RX / consumed | Directional rolling hashes RX / TX at HOST |
| --- | --- | --- | --- | --- |
|65545 ↔ C1:4|3384 /3378 /6|3384|16973 /16973|2303198624 /3110543153|
|65546 ↔ C2:4|2718 /2712 /6|2718|16469 /16469|1157281359 /3542855165|

All four connected stream records have state5/error0; no disconnect or fatal
WASM exception is recorded in this transition. HOST consumption, recv and peek
counters stop while queued bytes grow by exactly6 on each link. CLIENT queues
are empty after receiving the requests and replying.

This identification goes beyond the length6 observation: from H979 to H1008,
each HOST TX/RX total increases exactly6. Applying the actual FNV-1a update in
`experiments/net1/stream.h:42` to the previous hash with the captured native
request frame `000404dc0900` and reply frame `000404000900` predicts all four
final hashes exactly. Each CLIENT direction matches its HOST counterpart.
Together with native call/return/raw body evidence, this identifies the pending
data as the phase-9 replies with high confidence. The unread queues themselves
are not dumped; a 32-bit rolling hash is not cryptographic proof of byte identity.
No relay packet, padding or ACK was generated or normalized for this check.

HOST ACK9 publication/callback count is0; both per-peer ACK/gate arrays stay0.
It has not consumed peer1 or reached its peer2 wait. The callback **could publish
both ACKs through the original per-peer slots** if admitted, as the audited
native path establishes. This N=3 session does not execute that counterfactual;
it remains the next controlled harness acceptance, not an asserted new result.

## Phase1 assessed independently

HOST phase1 calls/returns are0/0. Each CLIENT phase1 calls/returns are1/0 and
request word0. HOST9 is still upstream of the native queue reset and broadcast1.
Therefore there is no missing/lost request1 to diagnose in this recording, and
no evidence that CLIENT phase1 already discarded a valid packet. Aggregate
phase1 callbacks include the two startup rendezvous (HOST4, each CLIENT2);
they must not be presented as Continue1 traffic. E2B's complete post-Runtime8
event sequences contain no Continue1 callback or return.

Nevertheless each CLIENT1 loop currently owns its VM with real contenders.
Once HOST9 completes, the original HOST1 broadcast would need its CLIENT
receiver/callback to publish request1; HOST1 then needs its receiver to publish
the replies from every peer. This is a concrete native dependency, with actual
CLIENT1 VM retention observed, but its queued-message failure for N=3 is not
yet exercised. HOST1's own retention is not observed at all in these logs.

The existing N=2 NET-2L/2M reproduction is relevant separate evidence: it holds
HOST9 with the original queued reply, then CLIENT1 with the original queued
request, and releases only through the existing controlled admission/callback
path. The reviewed `local/net2m-paired-final-v1/results.json` contains40 pairs
(20 retained cases,20 admitted sequences), all80 endpoint processes exiting0;
NET-2M documents160 native completions/callbacks and restored CPU/frame/ABI.
These are **historical N=2 results**, re-inspected, not fresh N=3 tests.
NET-2N separately records manual two-Safari Continue acceptance.

The last two complete graphics windows per endpoint have zero presents/swaps,
clears and finishes. Earlier windows overlap pause and contain presentation
requests. This agrees with native code stopping before resume/rendering, not a
demonstrated new WebGL presentation defect. No post-Continue simulation-speed
validation can be derived from cached pre-pause race-clock samples.

## Existing policy versus the smallest proposed scope

`experiments/net1/barrier_admission.h:28–31` already authenticates four distinct
Continue caller contexts; `admit`, around lines165–168, explicitly requires
machine count2. Its HOST predicate also assumes ESI1. The current build retains
these original typed scopes, but all four Continue handoff counts are0 for N=3.
Do not remove that count guard globally or change the stable policy.

NET-4D5B's ten Loading callsites exclude all four Continue sites. NET-4E2B's
only new scope is Runtime8 and it delegates outside that scope; it is already
destroyed after8 returns. None of its pending-target/input-cursor rules apply
to Continue. Sharing wait PCs or phase1 with startup is not authorization.

| Candidate admission | Evidence / proposed decision |
| --- | --- |
| HOST9, `4c588d`, `(20,9)`, pending `4a6ab0` | **Directly justified first correction candidate.** Apply actual peer ESI in1..N−1 with its own live connection/gate/ACK; both peers' real replies are queued here. Harness must show callback/publication/consumption and HOST9 return. |
| CLIENT1, `4c5a0c`, `(20,1)`, pending `4a6b87` | **Separately justified follow-on candidate**, based on observed retained CLIENT1, exact native dependency and N=2 reproduction. Before production authorization, reproduce original queued request1 and blocked callback with N=3; then prove native consume/reply/return. |
| HOST1, `4c58af`, `(20,1)`, pending `4a6ab0` | **Conditional candidate only.** Exact original successor and per-peer ACK dependency are audited, but no HOST1 wait occurs in these logs. The same staged N-VM run must demonstrate its pending replies/retention and need for admission before inclusion. |
| CLIENT9, `4c59f0`, `(20,9)` | Both calls start with request9 already present, consume/reply/return without admission. Original CLIENT branch itself requires request9. Preserve observation and N=2 behavior; no new N>2 CLIENT9 admission is justified by this sample. Audit/reproduce any actually pending variant independently. |

Recommended next task: one **staged N-VM Continue9→1 diagnostic component**, not
another generic Safari capture or a blanket four-site/count expansion. It can
evaluate the three candidate rules separately before an implementation decision.
No new production rule is authorized or implemented by this report. N=4/8
runtime Continue is not validated by this N=3 audit.

### Guard contract for a separately authorized experiment

- Explicit generator-created invocation context at the exact original CALL;
  verify EAX timeout20, EDX phase, native role, app/CPU/FS/thread/frame and
  context lifetime. Never infer x86 return addresses. Wrong/nested scopes mask
  outer authorization. Keep existing N=2 delegation unchanged.
- Experimental N>2 Client-Server TCP session: provider2, session3, topology1,
  cancellation0, no translated termination; native multiplayer mode branch
  `6fd3b0` not0/1 and signed `6fd3a0<=1`. Require original paused context,
  membership/connection validity and unchanged authenticated machine mapping.
  Do not reuse Runtime8's nonzero target/pending coordination guards: those
  fields have naturally cleared before Continue.
- HOST only at `4a6ab0`, actual ESI in1..N−1 with a unique aligned mapped live
  EA connection, gate0 and ACK unequal to **this scope's phase**. CLIENT only
  at `4a6b87` with the live HOST connection and its request unequal to the
  authenticated phase. Already-published/consumed/gated conditions do not yield.
- Phase1 authorization must come from its exact Continue successor context
  after the original9 return and original reset, not merely an observed9
  elsewhere, a process-global phase number or the startup rule. Preserve native
  timeout, inactive/cancel branches and callback mutations across release.
- Actual VM ownership and main entry, depth exactly1 and actual contenders;
  nonblocking metadata sample, otherwise refuse. Reuse unchanged safe graphics
  retirement → outer VM release → FIFO readmission. Preserve architectural CPU
  and stack, recursive/cancellation semantics; no guest reference survives
  the release. No sleeps, pacing, artificial clocks or protocol/state writes.

## Acceptance plan and uncertainties

First, extend only an isolated diagnostic harness using original Continue caller
fragments, whole `4a6a10`, dispatcher/callbacks, native framing, real receive
threads and the original intervening reset functions. Any empty cleanup fixture
is an explicit coverage limit; do not present it as a loaded-world replay.

1. Reproduce N=3 with the current policy: both real replies9 reach HOST, pending
   HOST9 and CLIENT1 waits appear. No test ACK/native-word writes.
2. Permit test-only HOST9 admission: require one original callback/publication/
   consumption for each peer, original return, original reset and HOST1 entry.
   Observe whether request1 queues at each retained CLIENT. Do not silently
   authorize the next site when the first stops.
3. Evaluate CLIENT1 admission separately, then HOST1 if its real replies become
   blocked. Trace each request, callback, slot publication, consumption, reply
   and native return per peer and per invocation, with no duplication/loss.
4. Cover N=2,3,4,8 and both arrival orders, delayed request/callback, and a callback
   entering but yielding at the original critical-section boundary. Counts
   should be N−1 request publications/client replies and N−1 HOST ACK
   publications/consumptions **per successful phase**, not one per session.
5. Negative controls: wrong role/site/timeout/phase/kind, startup1 vs Continue1,
   incomplete original9/reset chain, foreign CPU/FS/thread/frame, stale/changed
   membership, duplicate/missing/inactive connection, wrong peer/gate,
   satisfied ACK/request, no VM owner, depth0/2, no contenders, metadata busy,
   termination, native cancellation before/during release and nested contexts.
   All must refuse without mutating native state. Verify CPU/stack, FIFO,
   graphics retirement/lease ordering and original cancellation semantics.

If the staged component substantiates the phase-1 candidates and all relevant
regressions pass, a separately authorized experimental MEMFS preview can test
one three-Safari race→HOST Esc→Continue cycle. Require Runtime8 unchanged,
per-peer9 and1 original exchanges/returns, pause flags cleared, world and native
clocks progressing, and fresh presentations at **all three** endpoints. A phase9
return alone is insufficient. Repeat a cycle and compare the stable N=2 route.

Required regression groups before that future preview: NET-2H/I/J/K/L/M and
NET-2N evidence controls; NET-4D2B/D3/D4B/D5B and Runtime8; CPU/WASM ABI,
memory/resource/thread/FIFO/pause tests; relay byte-only/multipeer/lobby;
launcher, isolated persistence and Download; GPU alpha=false, formats, depth,
Fog, LFB, presentation and exact existing RGBA equivalence. No shared database
or stable artifact should be used as a writable test fixture.

Remaining uncertainties are explicit: no fresh N=3 Continue harness run in this
audit, no HOST9 ACK callback executed in Safari, no request1 sent there, no
observed HOST1 wait, no proof of resumed nonempty cleanup/world/rendering after
an admission correction, and no validation of all roles/cycles/configurations.
The existing logs suffice for the first causal diagnosis; **no additional
manual reproduction or instrumentation is requested now**.

## Audit checks and preservation

Private review outputs are under `local/net4e3-review-v1/`: original log copies,
line-preserving parsed records, `audit-checks.json`, `evidence-summary.json`,
`frame-hash-correlation.json`, `native-disassembly.txt` and
`native-verification.json`. They are ignored local evidence, not publishable logs.

Checks performed here: three identities and complete E2B event sequences;
zero diagnostic drops; native8 completion and per-peer ACKs; Continue call/
return asymmetry; final-cache equality; all four directional stream matches and
four six-byte hash extensions; PE hash and 1351 native instruction records;
existing N=2 results inspected without claiming a fresh execution. No builds,
GPU runs, Safari sessions, new harness execution or production tests are needed
to substantiate this documentation-only audit. No new functional validation is
claimed from static analysis.

Only this report is added outside ignored local analysis. All 942 pre-existing
nonignored file fingerprints are unchanged. The 114 protected artifacts and
eight unrelated files have zero mismatches; the additional checked NET-4D3/
NET-4D4B artifacts and served NET-4E2B preview also retain their recorded sizes
and SHA-256 hashes. Results are in `local/net4e3-review-v1/integrity.json`.
`git diff --check` passes. Branch remains `port-web`, HEAD `2aebc32`.
Production and all prior admissions are unchanged. No preview, cleanup, commit
or push; stable builds, MEMFS references, saves and checkpoint remain untouched.
