# NET-4E12F — HOST1 after completed native retirement

References: [NET-4E12D](net4e12d-host9-predicate-verdict.md),
[NET-4E12E](net4e12e-host9-native-retirement-fix.md),
[HOST1 original admission](net4e8-host1-continue-admission.md).

## Finding and independent verdict

**CAUSE DEMONSTRATED:** the HOST1 connection guard refuses VM admission after
one original participant has been natively retired and cleaned. It requires
both original remote records to remain live, although the native barrier has
excluded machine1 and is waiting only for machine2. HOST retains the VM at
`4a6ab0`, preventing its receiver from processing the survivor's subsequent
stream data. HOST9 now completes through its original callback and ACK path.

**SAFE TO IMPLEMENT**, limited to an independently scoped HOST1 connection
alternative for the demonstrated original N=3 session, one completed retirement
and a different live current peer with ACK1 pending. Preserve HOST1's additional
HOST9/reset provenance, pause/order guards and every VM/session/identity check.
This does not authorize reuse of HOST9's complete admission predicate or grant
admission merely because a peer has `status36=0`.

This audit changes no production code or admissions and creates no preview.
It does **not** establish that a future HOST1 change completes Continue or
restores sustained driving. The survivor returns into the world once, but its
subsequent presentation/world counters also stop. No separate downstream defect
is demonstrated while HOST remains blocked.

**One Continue command on one active player is sufficient.** The native
coordination propagates it; acceptance must not require individual Continue
presses by both survivors. This supersedes the ambiguous two-player wording
in NET-4E12E's manual procedure.

## 1. Inputs and identity

All three supplied logs were read completely. Native `host`/`machine` fields,
not download suffixes, identify participants. Prefix:
`nfs3-net4e12e-host9-retirement-preview-20261115T220401Z-`.

| File | Native identity | Bytes / lines | SHA256 |
|---|---|---:|---|
| `browser-log-3.txt` | HOST machine0 | 1978688 / 1017 | `cf6f75d123af32d4a262601d7b063d50b2e49ea15ee823dde0772152e412b55a` |
| `browser-log-2.txt` | Retired CLIENT machine1 | 1710369 / 1016 | `975944d98ed6997c06c3bc3042be203b6efbdc106e3e0d5d4217a95f37284930` |
| `browser-log.txt` | Surviving CLIENT machine2 | 1675282 / 1039 | `d38a752997ab51d87b9228556d08b92db9d6f09aa1cc7efc09a84e5246b95b97` |

Below, H/S/D line numbers refer to HOST/survivor/departed originals. Private
byte-identical copies, parsers and results are in ignored
`local/net4e12f-review-v1/`. Repeated snapshot records were deduplicated by
machine, diagnostic layer and sequence; repeated entries were checked equal.
All HOST9/CLIENT1/HOST1 layer drop counters and immutable-record overflow are
zero. Earlier general network traces have bounded retention; their absence is
not used to disprove a later send.

Nine current admission/context/observer source hashes match this preview's
manifest, including unchanged HOST1 and the opt-in HOST9 retirement predicate.
This is evidence about the actual observed build, not an assumed source revision.

## 2. Chronology and first new failure

Times are 2026-11-15 UTC, derived from embedded event measurement timestamps.
Publication can be later. Ordering within each instance and native dependencies
are authoritative; submillisecond cross-process clock accuracy is not assumed.

| Time / source | Demonstrated event |
|---|---|
| 22:24:27.642–27.647, all three | One native pause activation per machine after Runtime8. |
| Before Continue | HOST native gates become `[0,1,0,...]`; machine1's racing stream disappears. Machine1 returns to menu-side rendering. Its final barrier totals are 14/14; it never calls Continue9/1. |
| 37.416580–37.417640, H957–961 | HOST enters `4c588d(20,9)` and waits for peer2. Local action in ESI is 1. |
| 37.419080, immutable row1, published H992 | Actual retirement-credit HOST9 handoff, with owner/depth1 and two contenders. This is not mere scalar eligibility. |
| 37.423560–37.424980, S967–976 | Survivor processes request9, calls the original reply, reaches the epilogue and returns at `4c59f5`. Its local action ESI is **0**. |
| 37.425300 / 37.425880, H971/975 | HOST publishes then consumes original ACK9 for machine2, exactly once. |
| 37.426560–37.427160, H980–983 | HOST9 returns at `4c5892`; original reset runs; HOST1 enters at `4c58af(20,1)`. `predecessorVerified=1`. |
| 37.427640, H985 | First HOST1 `connection` rejection at `4a6ab0`, pending peer2, depth1 and one contender. |
| 37.427720, immutable row5, published H992 | Exact HOST1 operand snapshot confirms the all-original-live mismatch below. |
| 37.428140–37.430600, S987–1007 | Survivor's original phase1 callback publishes its request; native code consumes it, invokes the original reply at `4a6c33`, reaches the epilogue and returns at `4c5a11`. |
| 37.431200–37.431480, S1009–1011 | Survivor clears native pause/input flags at `4c4c37` and enters `4c48d0`, `native-world-after-resume`. |
| Latest measured HOST main sample 47.331700, republished H1014 at52.128 | Still `4a6ab0`, expected1, clock9949/deadline12508, owner main/depth1, three contenders and hold9903.92ms. |

HOST final H1015: total calls/exits **15/14**, HOST9 calls/exits/native returns
**1/1/1**, HOST9 handoffs **16**, ACK9 publication/consumption slot2 **1/1**.
HOST1 calls/exits/handoffs **1/0/0**, connection rejection counter6 **5,991,969**.
The Runtime8 exchange has already completed. There is no second pause activation
or new pending startup barrier explaining this failure.

Survivor final S1037: total calls/exits **15/15**; Continue9 and Continue1 each
have one native return. CLIENT1 callback, request publication, request
consumption, original reply call and epilogue each count **1**; six real CLIENT1
VM handoffs occur. These are separate per-layer observations of the same exchange,
not multiple ACKs. Departed machine1 has no Continue call or obligation to ACK it.

## 3. Exact HOST1 rejection operands

Current guard: `experiments/net4e8/admission.h:25–37`; connection at lines33–34.
It requires a valid current remote index, `arenaLive + 1 == N`, and every original
remote pointer to be valid, distinct and nonzero at DWORD offset36. The arena
contains seven 108-byte records starting at `7a22e8`.

Native identity fields are WORD count `7a2276`, WORD local index `7a2278`, WORD
HOST role `7a22da`; cancellation is WORD `7a22dc`. HOST's original remote map is
at `7a21f0+4*j`; gates and ACK words are `7a22ca+2*j` and `7a22ba+2*j`.
The observer's reset/readiness epochs are diagnostic provenance, not proven
native membership-generation fields (`nativeMembershipGeneration=null`).

| Original slot | Pointer | Gate | DWORD status36 | Valid mapped record / unique | Old live requirement | Native outer-loop eligible |
|---|---|---:|---:|---|---:|---:|
| HOST 0 | No remote record | 0 | — | — | — | — |
| Retired 1 | `7a22e8` | **1** | **0** | Yes / yes | **Fails** | No |
| Current survivor 2 | `7a2354` | **0** | **1** | Yes / yes | Passes | Yes |

Immutable HOST1 row5 also records:

- N=3, signed native iteration count3, current peer2; HOST role1/local0.
- Provider2, session3, topology1, cancel0; slot map
  `[0,1,2,-1,-1,-1,-1,-1]`, with scope-entry pointers unchanged and
  `membershipMatchesEntry=1`.
- All seven arena records mapped, statuses `[0,1,0,0,0,0,0]`, `arenaLive=1`.
- `expectedArenaLive=2`, equality0, `failingOldPeerMask=2`,
  `oldConnectionCompositeFromOperands=0`.
- Current ACK word0; VM owner7744376, native main entry `4f7fa0`, depth1,
  **one actual contender** at this first HOST1 poll.

Thus **both** the aggregate `1+1 != 3` and the unconditional machine1 liveness
conjunct fail. `expectedArenaLive` is the diagnostic's rendering of the bridge's
`N-1` requirement; it is not the native game's live ACK count. Changing native
N to2 would be wrong: the survivor remains original machine2.

The row is named `HOST1-first-observed-poll`, not a separate first-rejection
instrument. Its `originalFirstFailedGuard=null` must not be relabelled 6. The
adjacent E8 rejection event and its cumulative counter establish **connection**
as the first failed guard; the row supplies its operands. Neither establishes
that every guard evaluated after connection already passed. In particular,
`56010c` is not separately printed in this row; its existing live order check
must remain, even though original reset/provenance is observed.

Some HOST9 callback/return rows have `membershipMatchesEntry=0` because no
admission scope is current there (`initial=null` in the observer). That does not
prove a membership change. Both scoped HOST9 and HOST1 rows match their entry
identities, and the underlying pointer/slot values remain the same.

## 4. ACK1: distinguish original reply, arrival and consumption

| Stage | Evidence and certainty |
|---|---|
| HOST phase1 request | Native HOST1 call plus survivor callback/request/consumption for1. Confirmed. |
| Survivor response | S999/S1000 observe original `4a6c33` reply call; native epilogue and `4c5a11` return follow. One reply call. Confirmed native response path; no separately retained result/payload dump for that individual transport send. |
| Transport to HOST | Existing survivor stream65562 keeps receiving with error0. RX increases after ACK9, while guest consumption freezes at3006. Confirmed arrival of further stream data. The ACK1 response is strongly indicated within that backlog by the native path and ordering, but its exact six bytes are **not independently identified** in a retained raw receive frame. |
| HOST callback / publication | Continue-specific `net4e6.ackPublished1` remains zero in every slot; no new phase1 callback is observed after HOST1 entry. Confirmed failure to publish this ACK1, rather than evidence that the CLIENT never replied. Startup phase1 counters are separate and must not be reused here. |
| HOST consumption / return | `ackConsumed1` all zero; current word0; HOST1 exits0 and no native return. Confirmed. |

HOST transport snapshots of stream65562:

| Publication time / HOST line | RX bytes | Guest consumed | Queued | recv calls |
|---|---:|---:|---:|---:|
| 22:24:32.472 / H953 | 3000 | 3000 | 0 | 1035 |
| 37.472 / H991 | 3020 | **3006** | 14 | **1038** |
| 42.473 / H1000 | 4300 | **3006** | 1294 | **1038** |
| 47.475 / H1009 | 5580 | **3006** | 2574 | **1038** |

The extra six consumed bytes coincide with the confirmed original ACK9.
Neither the14 nor2574 pending bytes may simply be called “ACK1”: resumed CLIENT
traffic includes other native data. The HOST TX18175/hash688352183 matches
survivor RX/consumed18175 with that hash, including the newly handled requests.
Final reverse-direction totals are taken at different times; no equality is
claimed between their unmatched final hashes.

The HOST receiver's last published transport-wait state is **3**: transport
woke and is acquiring VM. `transportWake=2837`, `vmReacquired=2836`. Meanwhile
main owns the VM at the original phase1 wait, with sustained depth1 and three
contenders. Current clock9949 stays fixed while observations and TCP RX advance.
No timeout has legitimately completed, no transport error is reported, and there
is no evidence of FIFO violating admission order: the main thread never releases
the lock. Its previous HOST9 handoffs already demonstrated successful receiver
readmission and original ACK processing in this same session.

This establishes the HOST1 admission/VM dependency without claiming a raw ACK1
packet capture that the log does not contain. After a future approved change,
the existing native ACK1 publication and matching consumption observers must
establish the exact callback/ACK identity and unique consumption.

## 5. Independent verification against the original executable

Pinned PE `local/web-data-modern/nfs3.exe`, SHA256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
This audit byte-compared and independently decoded **15 whole functions / 1080
instruction encodings** from current generated sources against that PE, plus
four dispatch-table entries. Private `native-audit.json`, `assembly.txt` and
`native-tables.json` retain results. No original instruction was patched.

| Native location | Verified semantics |
|---|---|
| `sub_4a6a10`, `4a6a79..4a6aa1` | Signed original count bounds the HOST loop. It skips a remote when `[P+36]==0` or its gate is nonzero; skipped ACK word is cleared naturally. No ACK from retired machine1 is required. |
| `4a6ab0`, `4a6af3`, `4a6b60` | HOST pending wait, current-connection recheck and clearing a matched ACK. Existing cancellation/timeout branches remain native. |
| `sub_4a6c40`, store `4a6c84`, checkpoint `4a6c8b` | Original type4 callback maps the original connection to machine index and publishes its ACK. Consumption observation follows store `4a6b60` at `4a6b67`. |
| `49ecf0`, `49ec70` | Native retirement first marks gate2; cleanup calls `49ecb0` then stores gate1 at `49eca1`. HOST1's actual post-reset row confirms gate1/status0 persisted. This is not inferred from socket closure. |
| `4c588d`, `4c5892..4c58af` | HOST9 `(20,9)` returns; native control fields are cleared, `42d800` runs at `4c58a5`, then HOST1 `(20,1)` runs at `4c58af`. Reset helpers preserve the required EDX1. |
| `4c58b4..4c58c1` | Only after HOST1 returns does the coordination function return action1 to its caller. |
| `4a6c19`, `4a6c33`, `4c5a11` | CLIENT consumes request1, sends the original response and returns. It does **not** wait for HOST's consumption of that ACK before returning locally. |
| `sub_4c4be0`, `4c4c0c..4c4c37` | Original caller handles action1 return by clearing input-disabled/pause flags. HOST cannot reach that clear while HOST1 has not returned. |

Generated read-only references: `build/net4e12e-host9-profile-v2/nfs3hp.27.cpp`
(`sub_4a6a10`:13002, `sub_4a6c40`:13609); `.26.cpp`
(`sub_49ec70`:650, `sub_49ecf0`:824); `.30.cpp`
(`sub_4c5720`:29654, `sub_4c5b00`:30842, `sub_4c4be0`:26612,
`sub_4c48d0`:25867, `sub_4c55a0`:29306, `sub_4c4de0`:27139).
Native PCs and PE bytes remain the durable references if generated lines move.

### One command propagates natively

`sub_4c5720` saves the local action in ESI. HOST local action1 dispatches through
the original table entry `4c5704 -> 4c5883`, initiating9 then1. CLIENT first
checks the received request at `4c59b9..4c59e0`; request9 selects CLIENT9 then
CLIENT1 **before** it checks whether local ESI is1. In this capture HOST has
ESI1 while machine2 has **ESI0** in both native Continue calls and still completes
both phases. This directly demonstrates that the survivor need not press Continue.

The reverse command route is also present in the binary: CLIENT local action1
at `4c5a63` produces the original type8/subtype1 control message via `4c5a7a`.
Its original callback table maps subtype1 to `4c5b7e`, which sets `7d36c4=1`.
HOST observes that flag at `4c57c8` and selects action1 at `4c57d1`, using the
same9/1 path. This client-initiated case is statically verified here; this
particular capture demonstrates HOST-originated continuation, not a separate
manual test of survivor-originated continuation after retirement.

## 6. HOST1-specific minimum proposed change — not implemented

HOST9 and HOST1 use the same native outer loop and connection record semantics,
but their authorizing contexts are different. HOST1 additionally authenticates
the actual HOST9 epilogue/return and original reset entry/return, CPU/FS/thread,
outer frame/stack, same pause observation epoch and unchanged original identity:
`experiments/net4e8/context.h:14–32`, `admission.h:16–19,35`.
Those are required, not transferable from a HOST9 diagnostic event or a cached
retirement decision. The captured HOST1 has `predecessorVerified=1`.

For **HOST1 only**, retain the old connection predicate C_old exactly and add
the following independently scoped alternative, freshly read while VM is owned:

```text
J = {1, ..., N-1}; k = current native remote index
P[j] = original HOST map at 7a21f0 + 4*j
G[j] = WORD[7a22ca + 2*j]
L[j] = DWORD[P[j] + 36], only after full pointer validation
liveArena = original nonzero-status count over all seven 108-byte records

E_HOST1 = N == 3 and k in J
          and every P[j] is in the original arena, 108-byte aligned,
              fully mapped for108 bytes and pairwise distinct
          and G[0] == 0
          and G[k] == 0 and L[k] != 0
          and the unique d in J excluding k has G[d] == 1 and L[d] == 0
          and liveArena + 1 /* HOST */ + 1 /* cleaned retired slot */ == N

connection_HOST1 = C_old or E_HOST1
admit_HOST1 = every unchanged HOST1 guard and connection_HOST1
```

This credit changes only the bridge's aggregate expectation; native count,
identity, status, gates and ACKs remain untouched. It retains the seven-record
arena check: one extra live off-map record must still reject the new route.
Validate retired pointers too; do not short-circuit away safety checks because
a status is zero. Scope the collection behind valid context/role/session/identity.

Retain **all** existing HOST1 guards: explicit callsite `4c58af`, arguments
`(20,1)`, HOST role, wait PC `4a6ab0`; nonnested bound execution context and
nonterminated CPU; provider2/session3/topology1, cancellation0 and current native
mode; exact original identity; verified HOST9/reset chain; pause1/input-disabled1,
control `56010c=0`, same pause epoch; **current gate0 and ACK word !=1**; actual
main VM ownership, recursive depth exactly1 and **real contenders**. A satisfied
ACK must allow the original loop to progress without a new handoff. Reevaluate
the native state each poll; no lifetime cache or synthetic membership generation.

Use the existing graphics withdrawal, controlled release, FIFO readmission,
architectural register/frame preservation and cancellation contract unchanged
(`admission.h:43–48`). Do not replace it with a new concurrency mechanism.
Keep HOST9, CLIENT1, Runtime8, relay and N=2 delegation unchanged. This approves
no new exception for N4/N8, gate2/dead, unknown gates, multiple retirements or
other callsites. Any scalar helper reuse must not expand another policy's scope;
reusing the whole HOST9 authorization would lose HOST1's independent provenance.

An unexpectedly closed connection without completed native cleanup still fails.
After the native game itself genuinely completes cleanup, gate1/status0 records
that state; it does not prove whether the initiating cause was a human departure
or an earlier transport loss. Do not invent such an intent distinction.

## 7. Remaining dependency and required tests

The survivor has a real local resume return, not demonstrated sustained play.
Its mixed interval ending22:24:40.921 has182 presentations and one world entry;
the following interval ending45.921 has **zero presentations and zero world
entries**. Its last sampled main checkpoint is entry `4c55a0` at45.920540,
not a proven exact inner blocked instruction. Native timer clock advances from
9551 to10191, while the race observer's last simulation sample remains tick849
and predates Continue. A progressing timer or stale race-clock summary does not
establish simulation progress.

`4c4de0 -> 4c55a0` and the native input/coordination path are verified in the
binary, but the current CLIENT snapshots do not identify its precise post-return
wait. Continued native traffic and its absence of the HOST's long VM hold fit a
downstream dependency on stalled HOST progress. That explanation is plausible,
not a separately proven new CLIENT defect or authorization for another admission.
No later HOST dependency is reachable in this capture because HOST1 never returns.

Required implementation tests, before a future preview:

| Case | Required result |
|---|---|
| N3 all active | Same C_old decision and original exchange. |
| N3 one noncurrent gate1/status0 retirement, valid live survivor, ACK1 pending, every other guard true | New connection alternative permits the existing VM handoff. Cover both possible retired indices. |
| Same operands, zero contenders; wrong VM owner or depth !=1 | Reject. Current capture has contenders; no zero-contender special case is authorized. |
| Retired gate0/dead, gate2/dead, unknown gate, both dead; HOST gated | Reject new route. |
| Survivor dead/gated, invalid/duplicate/unmapped/misaligned pointer, extra arena live record | Reject new route, with no invalid reads. |
| ACK1 already satisfied | No admission; original native loop may return normally. |
| Cancellation, session/topology/membership change, reentry/reset mismatch | Reject new route; never reuse old scope identity or credit. |
| Missing HOST9 return/reset evidence, wrong pause epoch/flags/control, CPU/frame/thread mismatch | Reject under unchanged HOST1-specific order/context checks. |
| Wrong site/arguments/role/PC; N2/N4/N8 | No added permission. Preserve old accepted cases and N2 delegation exactly. |
| HOST9, CLIENT1, Runtime8, Finish7, EarlyQuit32, HOST11 | No policy changes. Compare decisions outside E_HOST1 against baseline. |

Use source/provenance checks, scalar positive/negative A/B coverage, native
components N2/3/4/8, VM/FIFO/ABI/graphics-withdrawal regressions, transport,
launcher/persistence/download and GPU RGBA equivalence. Scalar tests are not
fabricated native ACK processing and must not be presented as a racing-departure
reproduction. NET-4E15 still classifies the full `client_leaves_race` scenario
as **NOT_REPRODUCIBLE**; no full-world headless claim is made or runner rerun
substituted for Safari evidence in this audit.

Future Safari acceptance: original N3 race, pause, one CLIENT leaves through
the native UI, then **one** active player selects Continue once. Require actual
HOST1 handoff/readmission, original ACK1 publication and unique consumption for
the survivor, native HOST1 return, and continuing input, world/simulation clocks
and presentations on **both** survivors. Download all three logs before reload.
Test HOST-originated and survivor-originated command routes separately, followed
by another pause/resume cycle. Any new downstream wait requires its own evidence.

No extra diagnostic-only reproduction is needed to decide the connection
predicate: the missing operands are now captured. Existing ACK1/callback/order
observers can test the proposed change; if they fail to show its expected
progress, preserve the first new failure rather than broadening admission.

## 8. Audit checks and preservation

Executed read-only log assertions, duplicate/coverage checks, input SHA256 checks,
nine manifest/source comparisons, original-PE byte verification/disassembly and
four dispatch-table checks: **PASS**. These validate the evidence and analysis;
they are not new CPU/GPU execution or a native racing harness test. Private
`check-evidence.py`/`evidence-checks.json` retain reproducible assertions.

Integrity checks cover **114 protected artifacts**, the **eight foreign files**,
later preview artifacts including NET-4E12E, and **1044 preexisting nonignored
files**. All remain unchanged. The only new nonignored file is this report;
private analysis files remain ignored. No browser, build, preview, admission,
protocol, physics, clock, save, commit, push or cleanup operation was performed.
