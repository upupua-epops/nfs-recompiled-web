# NET-2S — HOST retention in the native summary-exit barrier33

## Conclusion and acceptance boundary

The new demonstrated dependency is **HOST VM retention at `0x4a6ab0`, waiting
for the original ACK33**, after both endpoints have successfully completed
Finish7. CLIENT processes request33, sends its original reply and returns
from its barrier. HOST has six unread stream bytes, its receiver awaits VM
readmission, and its native deadline clock stops while the main thread retains
the VM at depth1. FIFO cannot admit that receiver until the owner releases.
There is no demonstrated transport loss, closed peer, graphics failure or FIFO
ordering defect in this interval.

A separate old-policy Node/WASM build reproduces this dependency20/20 times.
Only after that proof, this increment adds HOST admission for the exact original
`0x44e4f4 → sub_4a6a10(40,33)` call. The candidate passes20 retained cases and20
normal sequences, including original callbacks, ACK clearing and native helper
return, without timeout. **This does not yet validate the physical OK input,
the complete results UI or bilateral return to the lobby in Safari.**

Baseline: `101ad037e8183742f90aa9567d770be90c3a7e45`, `port-web`.
Pending GFX-DEFAULTS-1 and NET-2R changes are preserved. No staging, commit,
push, cleanup, stable-build replacement or user-database access is performed.

### Subsequent Safari acceptance and remaining asymmetry

The user tested this preview in Hot Pursuit with both players arrested three
times. Race Summary no longer blocked: HOST returned to the multiplayer lobby,
CLIENT returned to the game's initial screen, and HOST remained alone in the
lobby. This validates removal of the observed barrier33 VM retention in that
session. It **does not** validate bilateral return to the same lobby or session
preservation. The asymmetric exit remains a separate, undiagnosed issue; no
functional change is introduced to correct it. No new successful-session logs
were attached to that acceptance, so no new ACK counts, timestamps or physical
OK callback trace are invented. Earlier pending statements describe the
implementation-time evidence, not a claim that this later test failed.

## Inputs and provenance

The user reports both players being arrested three times, both reaching Race
Summary/Busted, CLIENT returning to the lobby, and HOST remaining at the
original Quit Race? dialog despite explicitly pressing OK. This confirmation
is accepted; the failure is not attributed to an unconfirmed dialog.

Both supplied extracts were read completely. Native `hostRole`, independently
of filenames, identifies these endpoints:

| Supplied extract | Role | Size / SHA-256 |
| --- | --- | --- |
| `NET-2S-host-race-summary-relevant.txt` | HOST1 |465,169 bytes; `2070d2fbac322373697c48f13ec4696c981019d0ab9ddc6e543c91994c5b3914` |
| `NET-2S-client-race-summary-relevant.txt` | CLIENT0 |447,308 bytes; `c26a7e7d01c6af7a12be1c5559d7f6afdf26785718dafd7710ac8c922c3b55de` |

H/C references below use the extracts' **original source-line numbers** from
`nfs3-net2r-client-finish7-preview-20261111T033925Z-browser-log-4.txt` and
`...-3.txt`, respectively. The full originals are visible by metadata but
reading their contents is denied by macOS. They were not reconstructed or
claimed as fully inspected. The supplied extracts preserve bounded event tails
and recent snapshots sufficient for the wait diagnosis. No screenshot file
was supplied/read in this increment; the screen descriptions are the user's
observations. Neither exact arrest-counter stores nor physical OK delivery
is logged in these extracts.

Embedded native-event timestamps establish execution order. Publication times
of snapshots/download summaries are not treated as native transitions or
cross-browser latency measurements. A thread's `latest` PC can be stale after
its last instrumented boundary.

## Compared chronology — 2026-11-11 UTC

| Time / source lines | HOST | CLIENT / meaning |
| --- | --- | --- |
| `04:24:05.19640`–`.19670`; C1507 retained events | — | Callback7, request publication/consumption, original response, native return and post-Finish7 continuation. Input1→0, clock36489, cancellation0. |
| `04:24:05.19698`–`.19706`; H1466 retained events | Callback7, ACK publication, **matched ACK consumption**, native return and scope exit at `4c556e`; then `4c5573`/`4c559d`, input1→0, clock36750, cancellation0. | Both Finish7 routes really returned; this is not inferred from scope counters alone. |
| `04:24:05.357`–`.375`; H1341–1345 / C1370–1375 | Native tag3 session/participant refresh and UI-row submissions. | Same session hash2687179902, two machines. These records do not timestamp the visible Race Summary transition. |
| `04:24:35.698`–`04:24:50.700`; H1401/1410/1419/1428 | Last observed PC `4a60e0` and clock36771 are stale boundaries; VM holds are short. | This is not evidence that the main thread was already blocked throughout that interval. |
| `04:24:50.95200`–`.95202`; H1438 event tail | Enters `4a6a10`, EAX40, EDX33, cancellation0, clock42607; emits original tag4 payload **`04002100`** at `4a60e0`. | Identifier33 is a barrier value inside tag4, not message type33. |
| `04:24:50.95286`–`.95288`; C1479 event tail | — | Original `4a6c40` callback processes that payload; `4a6ccd` publishes request33. |
| `04:24:50.96160`–`.96172`; C1479 event tail | Waiting for peer1 ACK33. | Enters its `(40,33)` call with request33 present, consumes it, emits original reply `04002100`, and reaches native return `4a6c38`. Clock42347, deadline47467, cancellation0. |
| `04:24:52.50558`; C1473 | — | Fresh native session observation at `49b2a7`, consistent with the user's lobby report; it does not identify every visible UI transition. |
| `04:24:55.701`–`04:25:11.698`; H1438/1447/1456/1465 | Fresh pending33 observations at `4a6ab0`; clock **42607** and deadline **47727** remain fixed. VM hold grows4,604→9,609→15,614→20,619ms. Queue6, consumption60222 unchanged. | CLIENT has already returned from33. Its old main-thread `4a6c38` observation is not a new pending wait. |
| Final H1465 / C1506 | Main owner7474616, guest entry `4f7fa0`, depth1, **three** contenders. Receiver135600672, entry `4df730`, stage3: transportWake25349 / vmReacquired25348. ACK/gate slots0. | Receiver has a fresh `04:25:10.33498` observation, clock44827, stage2 transport wait, wake/reacquire20597/20597. Native clock is progressing at CLIENT. |
| Downloads H1473 / C1514 | HOST download at `04:25:14.090`; cached evidence is retained without guest entry. | CLIENT download at `04:25:11.813`. Download timestamps do not prove when OK was processed. |

Both endpoints record13/13 **instrumented scopes**, with zero admission-history
drops. HOST Finish7 has one call/exit/return and six handoffs; CLIENT has one
call/exit/return and five handoffs. HOST's recorded matched-ACK count is13 with
zero timeout/inactive/cancel branches. The old profile has **no scope for33**:
13/13 does not establish completion of this subsequent call.

Final HOST stream65541 remains established, error0: RX60228, consumed60222,
queued6, RX hash3074013466; TX264803, hash745377502. CLIENT stream4 remains
established, error0: RX264803, consumed264803, queued0; TX60228. Opposite
direction totals/hashes agree. The six unread bytes are consistent with the
captured original four-byte reply plus native framing; there is no raw queue
dump proving their decoded contents solely from their length. The causal
harness below independently checks every framed byte and the callback.

## Original code and the first blocked stage

Pinned Modern executable SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Read-only auditing checked715 distinct instruction records in eight relevant
functions directly against PE bytes. Native audit and parsed inputs remain in
ignored `local/net2s-review-v1/`.

Sources below refer to `build/modern-glide3-game-generation-1080-v1/`.

| Function / location | Verified native meaning |
| --- | --- |
| `sub_44e4c0`, `nfs3hp.15.cpp:1447` | Whole summary-exit helper. Multiplayer mode, live session, cancellation and role guards precede the call. HOST sets EDX33 at `44e4ea`, EAX40 at `44e4ef`, CALLs `4a6a10` at **`44e4f4`**, bytes `e817850500`; `44e4f9` restores the original epilogue. |
| `sub_44e510`, `44e53b → 44e4c0` | Original UI callback can enter that helper; after it returns, the native UI result is `0xb`. Raw callback EAX cases are not labelled as a particular physical button without proof. |
| `sub_44e600`, `44e630 → 44e4c0` | Original update path can also enter the helper after its existing `4cf090` decision. Barrier entry alone cannot distinguish this parent from the callback path. |
| `sub_441040`, `nfs3hp.12.cpp:1380` | CLIENT menu path checks native role0, cancellation0 and request33 at `4415a9..4415bd`; EDX33/EAX40 at `4415c7`/`4415cc`; second direct33 CALL **`4415d1`**. Afterwards `4415d6 → 445f10`, then native UI result `0xb`. No CLIENT33 admission is added. |
| `sub_4a6a10`, `4a6ab0` | HOST waits on peer1 ACK at `7a22bc`; original deadline is clock plus `(40 << 7)` =5,120 native128Hz ticks. Existing pump `4e7630(0)` does not release the VM. |
| `4a6440 → 4a6c40` | Real receiver dispatches tag4. CLIENT publishes request at `4a6ccd`; its matching native branch consumes it and responds. HOST callback maps the connection and publishes ACK before the original compare/clear at `4a6b60`. |

These are the two relevant direct33 callsites, not authorization for any call
that happens to share a pending PC. Barrier33 is summary-exit coordination;
results34/35 remain separate and unauthorized.

The first demonstrated blocked processing stage is **HOST receiver admission
to the VM**, after transport arrival and CLIENT's original response. The HOST
main thread cannot return from its summary helper while waiting for an ACK
which that same ownership prevents the receiver from publishing. The native
timer also needs progress, so the deadline does not expire. This prevents the
main path from returning to normal UI handling, consistent with the unresponsive
dialog. Whether OK arrived before or during this retention, and which helper
parent initiated it, cannot be recovered from these extracts. No assertion is
made that an explicitly recorded physical OK reached native code.

## Controlled reproduction and minimal change

The new fixture generator preserves the **whole HOST `44e4c0` helper** and the
original CLIENT argument/CALL fragment `4415c7..4415d6`. Separate Node/WASM
instances own independent guest memories, VM/FIFO locks, stacks, TLS and real
receiver threads. The existing adapter and ephemeral relay carry the original
EA request, framing, response and callbacks. Declared established-session
fixture state selects multiplayer; no request, ACK or completion state is
written to force progress.

CLIENT's receiver processes request33 before its native caller enters,
matching the logged order. HOST retains its VM until six real response bytes
are queued and a receiver contends. These conditions must persist for at least
512 further native polls. This isolates the observed exit ordering, **not an
entire two-arrested-player race, results UI replay or physical OK delivery**.
CLIENT's later UI cleanup `445f10` is not executed by this component. Unsupported
fixture paths, including the helper's other-role branch, remain explicit failures.

The old-policy binary was built/run before adding any33 rule:20/20 cases
observe CLIENT's original completion but HOST retention and policy rejection.
The controller then deliberately terminates the blocked test processes. No
timeout recovery or successful HOST return is attributed to those cases.

The candidate adds exactly:

`{0x44e4f4, 40, 33, HOST, nonindexed, CallKind::Summary33}`.

Only an explicitly opt-in NET profile wraps that native CALL in an authenticated
scope. The original18 rules remain unchanged from pending NET-2R, yielding19
static callsites. The common admission predicate's guard body and release
mechanism remain unchanged: application/CPU/thread/FS/frame identity, matching
role/arguments/PC, two-machine live TCP session/peer/gate, genuinely pending
ACK, no cancellation/termination, actual VM ownership, recursive depth exactly1
and real contenders. Safe graphics retirement precedes outer release; existing
FIFO performs readmission. No guest reference survives a handoff.

No CLIENT33, different site/argument/kind, satisfied ACK, recursion2, absent
contender or34/35 receives new permission. Tests preserve full CPU state and
280 active frame bytes across handoffs. No original instructions, messages,
ACK writes, timeouts, clocks, sleeps, renderer, FIFO, physics or relay are changed.

Diagnostics become schema**6**, policy
`audited-startup-runtime8-continue-finish7-host-summary33-v6`. `hostSummary33`
separates calls, scope exits, native returns and handoffs. Original ACK clearing,
timeout and inactive exits retain their NET-2R distinctions. Passive native UI
milestones at `44e510`, `44e600`, `44e4f9` and `44e540` retain raw EAX/EDX,
clock and cancellation; the first eight samples **per PC** are eligible, so an
automatic update cannot consume the callback's allowance. They clarify which
native parent/continuation executes, not an invented mapping of raw arguments
to physical OK. Existing bounded histories remain bounded; no per-poll/draw
logging is introduced.

## Verification and limits

Evidence is retained under ignored `local/net2s-implementation-v1/`.

| Check | Result and actual coverage |
| --- | --- |
| Old policy |20/20 expected HOST-retained states after real CLIENT reply/return; no HOST completion claimed. |
| Candidate Summary33 |20 retained +20 normal pairs;80 native completions/callbacks. Each endpoint TX/RX/consumed6, final queue0; actual HOST ACK consumption1, CLIENT0; zero timeout/inactive branches; native clock unchanged. Whole HOST helper returns. |
| Fresh NET-2H/I/J/K/L/M/R paired regressions |Each20 retained +20 sequences;280 pairs /1,600 original completions and callbacks. Includes Runtime8, Continue and inverse Finish7 order. NET-2N/O/Q are documentary Safari references, not separate executable harnesses. |
| Total positive paired set |320 pairs /1,680 completions and callbacks. The20 old-policy intentional stops are additional. Exact framed bytes match opposite endpoints without normalization, loss or reordering. |
| Guards / cancellation / ABI |Wrong role/site/kind/timeout/phase/context, CPU/thread/FS/frame, satisfied ACK, invalid peer/session, recursion, no contender, cancellation/termination and retirement boundaries pass. The pending-path negative sweep runs in retained scenarios; normal preprocessed-request scenarios need not enter every guard. |
| Python |52 native/profile/evidence tests pass, including exact rule, reversible translation and preserved prior rules/safety guards. |
| Complete Modern compile/link |Pass in fresh `build/web-net2s-v1`; no stable artifact rebuilt in place. Existing SDK pthread/growing-memory and large-resource warnings remain. |
|15 fresh Node/WASM probes |NET-1 guest/address/connect, lobby/transition, FIFO, pause input, guest threads/TLS/graphics ownership, ranges/memory protection, config writer, Glide2 video, Fog, textures and Modern API pass. |
| Relay / launchers / storage / download |Existing relay plus seven isolated JavaScript suites pass; ACK/timeout/inactive outcome unit passes. Storage uses doubles and never mounts user databases; no real game-save restoration is claimed. |
| Existing Safari GPU probes |Contracts, normal THRASH initialization/pattern, historical fixture and video modes pass: RGB565, ARGB1555(29), ARGB4444(42), lines(19), five Fog levels(52), opaque sky, quads, depth/alpha, LFB/finish and640/720/1080 transitions. |
| RGBA comparison |29 historical THRASH sample RGBA records exactly match the NET-2R run. This is sample equality, not full race-frame equivalence or Windows parity. |

The component retirement callback and GPU regressions establish their respective
contracts; they are not a live WebGL/Hot Pursuit UI integration test. The new
preview needs Safari acceptance for bilateral Race Summary exit and OK response.

Reproducible inputs: `scripts/prepare-net2s-summary-fixture.py --game GAME
--binary PINNED_PE --output NEW_FIXTURE`; configure `experiments/net2h` with
`NET2S_SUMMARY=ON`, `NET2I_PRODUCTION_ADMISSION=ON` and blocked phase33.
`scripts/run-net2h-paired.cjs BUILD/net2h_paired.js FIXTURE NEW_OUTPUT 20`
executes both candidate scenarios. The old-policy run additionally used
`--expect-host-blocked`. The retained old binary is not rebuilt/relabelled as
old after changing policy. The game generator adds `--summary33-admission`
only with the existing Finish7/Continue/Runtime8/common profile chain.

## Preview and focused manual acceptance

Build: **`nfs3-net2s-summary33-preview-20261111T043812Z`**.

HOST:
<http://127.0.0.1:8001/glide3-game-preview/nfs3-net2s-summary33-preview-20261111T043812Z/nfs3hp.html?netRole=host>

CLIENT:
<http://127.0.0.1:8001/glide3-game-preview/nfs3-net2s-summary33-preview-20261111T043812Z/nfs3hp.html?netRole=client>

Both use this exact build, private **temporary MEMFS only**, with no IDBFS
restore/write. The preview derives from the NET-2R profile, not the separate
pending GFX-DEFAULTS-1 overlay. The principal URL and all previous previews
remain intact.

HTTP verification returns200 for all five preview artifacts with their exact
manifest sizes. The served manifest confirms HOST-only `(40,33)` admission and
temporary MEMFS; the principal manifest remains
`nfs3-modern-texture-clamp-20261029T025113Z`. This verifies delivery, not gameplay.

One focused manual session: reproduce the same Hot Pursuit case with both
players reaching their native arrest limit/Race Summary. Let CLIENT return
first, confirm the HOST's original Quit Race? dialog with OK, and check that
both reach the multiplayer lobby. Download **both complete browser logs** after
return, or while still blocked if it recurs. No diagnostic markers or console
commands are needed. Acceptance requires original callback33, matched HOST
ACK33, native helper continuation and real lobby return; counters or Node/WASM
success alone do not meet that criterion.

## Exact NET-2S source inventory and preservation

Modified relative to the pending NET-2R/GFX working state:

* `experiments/net1/barrier_admission.h`: one HOST Summary33 rule/kind,
  separate schema6 counters and bounded passive UI milestones.
* `experiments/net2h/CMakeLists.txt`: isolated Summary33 fixture option.
* `scripts/net2i_profile.py`: reversible exact CALL scope/UI milestones.
* `scripts/prepare-net1-address-profile.py`: explicit dependent opt-in and manifest.
* `scripts/run-net2h-paired.cjs`: old retained33 proof, exact exchange/result checks.
* `tests/net2h_paired.cpp`: native helper/caller execution, retained reply and guards.
* `tests/test_net2r_profile.py`: retains exact prior18 rules while excluding only
  the independently tested new Summary33 rule from that historical list.

New files: `scripts/prepare-net2s-summary-fixture.py`,
`tests/test_net2s_profile.py` and this report. Generated fixtures, builds,
logs, source audits and local results remain ignored and unstaged.

Integrity checks cover all810 pre-existing tracked/pending source fingerprints:
only the seven NET-2S files above differ. The79 protected artifacts plus the
five GFX-DEFAULTS-1 and five NET-2R preview artifacts retain their expected
hashes, as do all eight unrelated files. HEAD/branch remain unchanged; nothing
is staged, committed or pushed. Stable Glide2/3, persistent data, timing,
physics, five Fog levels and prior NET policies are preserved.
