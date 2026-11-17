# NET-4E12G — HOST1 admission after completed native retirement, N=3

## Preview and acceptance boundary

Build: **`nfs3-net4e12g-host1-retirement-preview-20261115T225057Z`**.

URL: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e12g-host1-retirement-preview-20261115T225057Z/nfs3hp.html>

The same URL serves all three instances. Roles are assigned by original Create
Game / Join Game, without `netRole`. Relay: **`ws://127.0.0.1:8004/net1`**.
Storage: isolated temporary **MEMFS**, no IDBFS, no real saves imported.

The exact HOST1-only connection alternative approved in
[NET-4E12F](net4e12f-host1-post-retirement-audit.md) is implemented behind the
default-OFF `NFS_NET4E12G_HOST1_RETIREMENT` option. Applicable automated checks
pass. **Full functional acceptance remains pending real Safari evidence.**
No game startup, menu interaction or race was automated. Only the seven explicitly
authorized technical GPU probes used Safari WebDriver.

The demonstrated NET-4E12E failure is the basis for this change: original N=3,
machine1 natively retired/cleaned, machine2 live; HOST9 consumes original ACK9
and returns; HOST1 rejects its old all-original-live requirement while retaining
VM. The three E12E logs and their full analysis remain preserved in the F review.
The exact raw ACK1 bytes were not separately identified in that backlog; this
implementation neither assumes their contents nor manufactures a reply.

**One Continue command from one active player must propagate to both survivors.**
There is no requirement for separate Continue commands on HOST and CLIENT.

## Exact predicate and isolation

Only `experiments/net4e8/admission.h` has a functional admission change.
Original HOST1 connection checks at lines39–40 remain intact. The new alternative
at lines41–53 runs only after caller, role, session and unchanged-membership
checks pass, with native count exactly3 and old connection eligibility false.

Native operands are freshly collected with VM owned:

- N/local: WORD `7a2276` / `7a2278`; original HOST peer map `7a21f0+4*j`.
- P[j] must be within the original seven-record arena at `7a22e8`, 108-byte
  aligned, fully mapped for108 bytes, and distinct from the other remote record.
- G[j] is WORD `7a22ca+2*j`; L[j] is DWORD `[P[j]+36]`, read only after P[j]
  has passed range/alignment/mapping validation.
- `liveArena` is the original seven-record nonzero-status count, retained
  unchanged from the preceding old connection calculation.

```text
E_HOST1 = N == 3 and current k in {1,2}
          and all original remote pointers valid, fully mapped and distinct
          and G[0] == 0
          and G[k] == 0 and L[k] != 0
          and the unique other remote d has G[d] == 1 and L[d] == 0
          and liveArena + 1 /* HOST */ + 1 /* cleaned retired slot */ == N

connection_HOST1 = oldConnection_HOST1 or E_HOST1
admission_HOST1 = all unchanged HOST1 guards and connection_HOST1
```

`experiments/net4e12g/predicate.h:10–16` implements that scalar expression in a
**HOST1-private namespace**. It does not invoke or modify HOST9's helper or
authorization. The mathematical connection alternative matches the approved
operands; HOST1's separate authorization is still applied in full:

- Explicit authenticated callsite `4c58af -> sub_4a6a10(20,1)`, HOST role and
  pending PC `4a6ab0`, bound CPU/FS/frame/thread and nonnested scope.
- Original provider2/session3/topology1, mode, cancellation0, nonterminated CPU,
  exact original participant count/local/slots/pointers.
- Observed HOST9 epilogue/return and original reset entry/return in the same
  outer frame/stack, thread and pause epoch. The unmodified
  `experiments/net4e8/context.h` remains authoritative.
- Native pause1/input-disabled1, control `56010c=0`, saved phase1 and matching
  pause epoch (`admission.h:54`).
- Current native gate0 and ACK word **not equal to1**, through the unchanged
  `pending` check (`:55`). This is native pending state, not a claim about bytes
  present in a transport queue.
- Actual main VM owner, recursive depth **exactly1**, and **real contenders**
  (`:56`). No contender means no admission, even when E_HOST1 is true.

No native count, pointer map, activity, gate, ACK or session state is written.
The one retirement credit adjusts only the bridge's scalar count expectation;
the arena consistency check still rejects an extra live off-map record. Gate2,
an ungated dead peer or `status36=0` alone does not authorize anything.

Collection is reevaluated on every relevant poll; `creditedInput` is a diagnostic
copy, not a cache used to approve a later call. All later order/pending/VM guards
still have to pass. No new exception applies to N2/N4/N8 or another site/phase.
Existing N2 delegation and old accepted paths are unchanged.

The entire `admit` function after guard evaluation is byte-identical to the
pre-task version: original graphics withdrawal, controlled release and FIFO
readmission, register/frame assertions, cancellation and return semantics
(`admission.h:58–67`). HOST9, CLIENT1, Runtime8 and all other policies, native
translations, relay, Winsock, FIFO, clocks, physics and renderer remain unchanged.

## Bounded diagnostics

The existing immutable diagnostic export retains capacity48 and its native-reset
segmentation. At most one new **`HOST1-retirement-credit-handoff`** record is
published per reset segment, **only after the full unchanged policy returns true
following its actual handoff**. A scalar connection match, rejected order check,
zero contenders or a cancelled/unsuccessful handoff does not produce that event.

`authorizedRetirementOperands` can now describe HOST1's captured pre-handoff
count/current/arena and original peer pointers/statuses/gates. The surrounding
row contains fresh post-readmission state; those times must not be conflated.
The scope's scalar match alone is not proof that all other guards permitted a
handoff; the named event and actual `admissionReturned`/handoff counters are.

Existing E8 release/reacquired and native return observers remain. Existing E6
per-machine `ackPublished1` and `ackConsumed1` counters and original EA callback
observers identify actual ACK1 progress; they are not incremented by this change.
Continue returns, pause/input clearing, world-entry observations, race clocks
and presentation windows remain available to distinguish a barrier return from
sustained play. No frame/draw logging was added.

## Tests and evidence

Private commands, complete outputs, exit codes, retained failures and artifacts:
ignored `local/net4e12g-review-v1/`. The full E12F predicate, E12D verdict and
E12E implementation report were reread before editing. F's three-log assertions
and nine preview/source hash matches passed before the new changes.

### Directed guards and decision A/B

`tests/net4e12g_guards.cpp` exercises the production HOST1-private scalar helper,
the existing production guard-combination decision and actual HOST1 argument,
pending, native-order and predecessor-fact predicates. It compares against an
independent old connection calculation. **32,558 checks PASS**.

The enumerated scalar A/B matrix permits **exactly two new connection cases**:
N3 survivor1/retired2 and the captured survivor2/retired1, with host gate0,
current gate0/live, other gate1/dead, valid distinct mapped records and arenaLive1.
Outside E_HOST1, decisions match the old reference. This is a decision comparison,
not a measurement of racing performance or native membership creation.

| Case | Result |
|---|---|
| N3 all active | Original connection decision retained. |
| N3 one cleaned retired noncurrent peer, valid survivor, pending ACK1, all other guards true | New combined scalar decision permits the existing admission. Both index orders covered. |
| Same case without contenders, wrong owner or depth | Reject via unchanged guard aggregator. |
| Retired peer gate0/dead, gate2/dead, unknown gate, both remotes dead | Reject new route. |
| Survivor inactive/gated, invalid/misaligned/out-of-arena/unmapped pointer, duplicate pointers | Reject new route. Retired pointer mapping is also validated. |
| Extra live arena record or HOST gated | Reject new route. |
| ACK1 already satisfied | Reject admission via actual HOST1 pending predicate; native loop is free to return normally. |
| Caller/role/session/membership/order/cancellation/context guard false | Reject combined decision. Source-isolation tests verify actual native field checks remain unchanged. |
| Missing predecessor fact or wrong phase/pause/input order | Reject the corresponding production predicate. |
| Wrong site/role/arguments, N2/N4/N8 | No new permission; old decisions and N2 delegation retained. |

Scalar tests do not construct guest participants, fabricate ACKs, call a pretend
EA receiver or prove a native racing departure. The VM/ABI implementation is
exercised separately by fresh CPU regressions.

### Regression results

| Check | Result and actual coverage |
|---|---|
| Full game configure, compile/link | PASS, fresh `build/web-net4e12g-v1`, opt-in HOST1 enabled, MEMFS and original native resources. |
| Component build / guard executable | PASS, fresh `build/net4e12g-components-v1`; current headers, existing unchanged core and original fixture. |
| Original Node/WASM components | **24/24 PASS**: source, redistribution, done, scene, configuration and input for N2/3/4/8; original readiness/Start and native component callbacks/barriers. Not contiguous graphical Loading or racing. |
| Retained NET-4E12E versus current component results | **24/24 equal** completed readiness-link request/reply counts, original completed phase sets, calls/exits/callback/ACK wait-outcome counters. Baseline results are retained prior executions, not an interleaved timing benchmark. |
| Fresh-build CPU tests | **7/7 PASS**: VM admission/FIFO, pause/input, Glide3 threads, NET1 guest ABI, automatic role, native lobby, configuration. |
| Source/JS/guard command groups | **13/13 PASS**: five new profile/isolation tests, resource guard, NET-4E15 classification, applicable WebSocket atomic-init/SDK callback tests, Download log, temporal/persistent launcher, graphics defaults storage, existing Runtime8/HOST9/CLIENT1/HOST1/HOST11 guard binaries. Historical guard binaries are component controls, not rebuilt native racing tests. |
| Current GPU probes | **7/7 PASS** in authorized Safari technical automation: contracts, driver, fixture, pattern, video modes, serialized state, Draw-sampling contract; current core archive. |
| GPU equality | Emitted synthetic RGBA pixel samples match retained E12E outputs. Four current Draw-sampling A/B rounds each report full `entireRGBAEqual=1` over1,228,800 bytes with unchanged exact counters. Probe assertions cover alpha/depth/occlusion, fog, mirror, texture replacement, LFB/finish and presentation. No network-race image is claimed. |
| NET-4E15 transport N3 | **PASS**, existing transport runner and complete traces; not synthetic EA racing responses. |
| NET-4E15 client_leaves_race N3 | **NOT_REPRODUCIBLE**, verified exit3, no native world/components/barriers executed. Correctly not counted as PASS. |
| Package / HTTP | PASS; manifest and five artifacts size/hash match over HTTP200, isolation headers, native DLL hashes, linked driver, relay8004 read-only availability. |

### Failures and historical limits retained

The first attempted N2 component runner failed **before bootstrap** with
`listen EPERM` at127.0.0.1: sandbox denied its local listener. Its log/result and
nonzero exit remain in `validated-N2-source*` and `components-validated.json`.
The separately labelled `loopback-*` matrix ran with local-network authorization;
no bootstrap failure was replaced by a silent retry or changed PASS criterion.

The first NOT_REPRODUCIBLE invocation produced its summary, then its shell
wrapper failed on zsh's read-only variable `status`. Both that summary and the
wrapper error are accounted for. A separately named supervisor check confirms
the expected exit3 without that wrapper. No game scenario was rerun or made to
pass by this correction to the local measurement wrapper.

No new Ready or native component failure appeared in the current24-case matrix.
The historical intermittent bootstrap incident is not declared universally
resolved. E12E's previously recorded whole-tree NET-4E10 assertion failures pin
an older source milestone; they predate this change and do not authorize
ignoring new failures. Only its still-applicable atomic initialization/callback
checks were rerun here. Current scope/isolation tests use the actual pre-G
baseline and do not change historical tests or expectations.

## Files and profile provenance

Five preexisting files changed; all other preexisting files remain identical:

| File / location | Change |
|---|---|
| `experiments/net4e8/admission.h:4,18,41` | Default-off helper/diagnostic storage and exact HOST1 connection alternative. Original order, pending, owner/depth/contenders and handoff remain. |
| `experiments/net4e12c/observe.h` | One bounded actual HOST1 credit-handoff event and its pre-handoff scalar operands; reset only the new diagnostic flag. |
| `CMakeLists.txt` | Default-off option requiring E12E, new profile verification and compile definition. |
| `cmake/Web.cmake` | Preview-only notice explicitly requires just one active player to issue Continue. |
| `scripts/stage-glide3-game-preview.py` | New feature/profile/header fingerprints and truthful HOST1-only manifest scope. |

New versioned files:

- `experiments/net4e12g/predicate.h`, `experiments/net4e12g/CMakeLists.txt`.
- `scripts/prepare-net4e12g-profile.py`, `scripts/run-net4e12g-loading.cjs`.
- `tests/net4e12g_guards.cpp`, `tests/net4e12g_loading.cpp`,
  `tests/test_net4e12g_profile.py`.
- This report.

The profile adapter clones a **new** ignored output, validates previous E12E
source-policy hashes and every original translation, versions only the authorized
HOST1/diagnostic fingerprints and records ancestry explicitly. Native translation
files remain byte-identical to E12E. Old profiles/manifests are never rewritten;
ancestor scope labels describe their overlays, while the new `net4e12g` manifest
entry states this feature's scope.

Removing the new conditional blocks restores pre-task HOST1 exactly. The observer
restores pre-task behavior/text with only an `else` line-break normalization.
The three integration files reduce byte-for-byte to their pre-task contents by
removing the new opt-in blocks. `check-task-diff.py` and source tests passed.

Native bundle entries match validated inputs:

| Entry | Bytes | SHA256 |
|---|---:|---|
| `/game/drivers/nglide/voodoo2a.dll` | 69120 | `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b` |
| `/game/drivers/nglide/glide3x.dll` | 1425408 | `87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6` |
| `/game/drivers/nglide/thrash.ini` | 166 | `e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c` |

The package contains linked `modern_glide3_thrash.dll`, the exact HOST1 credit
diagnostic and compiled feature flag. Actual game startup/DLL binding is not
claimed from these packaging checks or the synthetic GPU probes.

Integrity checks PASS: **114 protected artifacts**, **eight foreign files**,
additional previews including E12E, and **1045 preexisting nonignored files**
except the five authorized changes listed above. No stable build, main URL,
real save, old preview, log or unrelated pending work was changed. Git remains
on `port-web`, without commit/push, cleanup or history operation.

## Manual Safari validation — still required

1. Open the exact preview URL in three Safari instances. HOST creates the original
   TCP/IP Client-Server session; two CLIENTS join `10.0.0.1`.
2. Enter a race and pause. CLIENT1 leaves using the native game UI during pause;
   do not substitute closing its socket/tab.
3. **Only HOST or CLIENT2 selects Continue once.** Do not issue a second command
   to make the other survivor advance.
4. Check that HOST and CLIENT2 automatically resume and both keep driving,
   with continuing world/simulation clocks, controls and presentations.
5. Download **all three complete logs before reload**, including the retired
   CLIENT. No markers, console or extra timing procedure is required.

Expected technical proof: exact HOST1 alternative operands, actual release and
FIFO readmission with contenders, original callback's ACK1 publication and one
matching consumption for the survivor, native HOST1 return and continuing world
progress at both active machines. ACK1 may also arrive early enough for the
native loop to return without needing a credit handoff; do not require or invent
a handoff in that case.

HOST1 returning alone is insufficient. The previous survivor's single world
entry followed by stopped presentation is not accepted as sustained resumption.
If another dependency remains, preserve the first new PC/state and stop before
expanding admission. After the first successful case, survivor-originated
Continue, mirrored retirement and another pause/resume cycle are separate
acceptance checks, not already validated by this release.
