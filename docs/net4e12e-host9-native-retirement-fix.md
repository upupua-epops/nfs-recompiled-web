# NET-4E12E — HOST9 after completed native retirement, N=3

## Release and acceptance boundary

**Build:** `nfs3-net4e12e-host9-retirement-preview-20261115T220401Z`

**URL:** <http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e12e-host9-retirement-preview-20261115T220401Z/nfs3hp.html>

**Relay:** `ws://127.0.0.1:8004/net1`; automatic original Create/Join roles,
no `netRole`. Storage is private temporary **MEMFS**, without IDBFS or imports
from real user saves. Existing builds/previews and the main URL are unchanged.

The scoped predicate from [NET-4E12D](net4e12d-host9-predicate-verdict.md) is
implemented and its applicable automated checks pass. **The racing departure,
actual retirement-conditioned HOST9 handoff, ACK9 consumption and complete
Continue remain pending real Safari validation.** No game or race was automated.
The user separately authorized automation of technical GPU probes only; those
seven probes were executed in an owned Safari WebDriver session and passed.

HOST1, CLIENT1, Runtime8 and all other admissions remain unchanged. HOST1 may
be the next dependency after HOST9 returns; this release does not preempt it.

## Exact implementation and correspondence to NET-4E12D

The feature is opt-in through `NFS_NET4E12E_HOST9_RETIREMENT`, default OFF and
requiring the isolated NET-4E12C diagnostic baseline. The old HOST9 connection
calculation remains intact, followed by the private alternative below. No
additional native callsite is admitted.

```text
E = N == 3
    && current peer k is one of the original remote indices
    && all original P[j] are in the seven-record arena,
       108-byte aligned, fully mapped and pairwise distinct
    && native gate[0] == 0
    && gate[k] == 0 && status36[k] != 0
    && the unique other remote d has gate[d] == 1 && status36[d] == 0
    && originalArenaLive + 1 /* HOST */ + 1 /* retired/dead slot */ == N

connection = oldConnection || E
admission = every unchanged other guard && connection
```

`experiments/net4e12e/predicate.h:10` implements E as a pure scalar predicate.
Only HOST9 uses it. `experiments/net4e4/admission.h:39–40` still performs the
original arena count and unconditional old peer checks. Lines41–57 evaluate
the alternative only after caller, role, session and unchanged-membership checks
pass and native count is exactly3. The collector checks the original pointer
bounds/alignment and full mapped range **before** reading `P[j]+36`.

The existing authenticated caller is HOST `0x4c588d -> sub_4a6a10(20,9)`, pending
PC `0x4a6ab0`. Fields/offsets are unchanged from D: DWORD status at P+36; WORD
gates at `7a22ca+2*j`; native count/local at `7a2276/7a2278`; HOST pointer map
at `7a21f0+4*j`. The current survivor still needs original ACK9 pending through
the unchanged `pending(gate,ack)` check.

No native count/map/gate/status is changed. The single credit corrects only the
**guard's expectation**, from two live remote records to one live record plus
one proven retired/dead original slot. An extra off-map live record still fails
the retained aggregate. Both original pointers remain subject to validation.
There is no credit for an ungated dead peer, gate2/dead, unknown gate, multiple
retirements, an inactive current peer, N2, N4 or N8.

All unchanged guards still govern the final decision: explicit scope/CPU/FS/
frame/thread, role and arguments; provider/session/topology, cancellation and
mode; exact identity; native pause/order; current gate and pending ACK; actual
main VM owner, depth exactly1 and **real contenders**. Connection eligibility
alone cannot trigger a yield. In particular, the original D capture's zero
contenders remains a rejection even when E is true.

The shared `handoff` invocation, graphics withdrawal, FIFO readmission,
architectural/frame assertions, cancellation and native return path are unchanged
at admission lines63–71. No socket/relay/Winsock/protocol implementation, physical
simulation, timer or pacing code was edited. The input structure is a C++ scalar
view for validation/diagnostics, not a native wire or guest-memory structure.

## Diagnostics retained and extended

The bounded `net4e12c.records` export remains in periodic/final barrier summaries
and Download log. A first event named **`HOST9-retirement-credit-handoff`** is
published only when the existing policy actually returns true after its normal
VM handoff and the HOST9 connection alternative was selected. No event claiming
a handoff is emitted for mere connection eligibility with no contenders.

`authorizedRetirementOperands` records the exact scalar count/current/arena,
pointers/mapping/statuses/gates used by E **before** the handoff. It is a
diagnostic copy only and is never reused to authorize a later poll. Existing
row fields are the fresh post-readmission state, which may already contain
the receiver's published ACK9. These two times must not be conflated.

The existing HOST9 release/reacquired traces, actual handoff counter and original
callback/publication/consumption/return observers remain authoritative. The
credit event arms the same bounded subsequent native milestones and optional
HOST1 observation. ACK9 counters are not incremented by the new predicate or
diagnostic. At most one new credit event per native reset segment is retained;
the global immutable-record capacity remains48, without eviction. No per-poll,
per-frame or per-draw trace is added.

`oldConnectionCompositeFromOperands` deliberately continues to describe the
**old** predicate. It may be false while the new policy has legitimately yielded.
The separate credit event and authorized operand copy explain that difference.
Socket state stays unknown where its mapping is unproven; native retirement is
not inferred from a closed WebSocket, rendering menu or numerical socket handle.

## Predicate tests and A/B results

Private evidence: ignored `local/net4e12e-review-v1/`; full commands, outputs,
native snapshots, return codes and unsuccessful historical checks are retained.

`tests/net4e12e_guards.cpp` executes the production scalar predicate and the
production guard-combination decision against an independent old-connection
reference. It does not construct guest participants or execute fabricated ACKs.

**32,442 checks PASS.** Exhaustive scalar A/B combinations produce **exactly
two newly permitted connection cases**: N3 with survivor1/retired2, and the
symmetric captured survivor2/retired1 case. All newly permitted cases have
host gate0, current gate0/live, other gate1/dead, valid distinct mapped records
and arenaLive1. Outside E, decisions equal the old reference.

| Directed case | Result |
|---|---|
| N3 all active | Old connection behavior retained. |
| N3 one cleaned retired CLIENT, valid survivor, pending ACK9, all VM guards true | Scalar full-guard decision permits admission; mirrored indices covered. |
| Same case without contenders | Reject. |
| ACK9 already satisfied | Reject via actual `net4e4::pending(0,9)`. |
| Retired peer gate0, gate2, gate3/unknown with status0 | Reject. No status0-only credit. |
| Invalid/misaligned/out-of-arena/unmapped/duplicate pointer, including retired pointer | Reject. |
| Survivor status0, survivor gated, HOST gated | Reject. |
| Extra arena live record; both remotes dead | Reject. |
| Cancel/session, membership, context/caller/role/order, VM owner/depth or contenders guard false | Reject through the unchanged production guard aggregator. Source checks separately confirm the original field checks remain intact. |
| N2/N4/N8, including retired/dead scalar records | No new permission; original N2 delegation is untouched. |

These are predicate/provenance controls, **not a VM-owned native racing
departure reproduction**. The existing handoff implementation itself is exercised
by the separate FIFO/ABI and native component regressions, not by fabricated
pause state in this scalar test.

## Executed regressions

| Check | Result / actual coverage |
|---|---|
| Full game configure, compile and link | PASS; new `build/web-net4e12e-v1`, native game/driver inputs, MEMFS, explicit retirement feature enabled. |
| Node/WASM components | **24/24 PASS** for N2,3,4,8: source, redistribution, done, scene, configuration and input, each with original frontend readiness/Start and original component callbacks/barriers. Not contiguous graphical Loading or racing. |
| Native serialization during real component callbacks | PASS; new operand field parses as null when no retirement credit was selected. No artificial credit is generated for readiness/Loading. |
| Native A/B: NET-4E12C versus new binary | N3 source and input PASS; completed readiness-link request/reply counts and exact native component phase/ACK counters match. Scheduling metrics are not treated as exact counter requirements. These components do not enter racing HOST9. |
| Fresh-build CPU suite | Seven PASS: VM FIFO/admission, pause/input, Glide3 threads, NET1 guest ABI, automatic roles, native lobby and configuration. |
| Applicable source/JS/guard suites | 13/13 command groups PASS: exact feature-off/source isolation, resources, runner classification, relevant atomic-init checks, launcher, persistence/defaults, Download log, and existing Runtime8/HOST9/CLIENT1/HOST1/HOST11 scalar guards. Historical guard binaries were reused read-only; current other-policy sources remain unchanged. |
| GPU/WebGL2 | **7/7 PASS** in Safari, limited to the separately authorized technical probes: contracts, driver, fixture, pattern, video-modes, serialized-state, draw-sampling-contract. New probe binaries use the current core archive; no game main or racing is executed. |
| RGBA checks | Current GPU assertions pass for texture formats, alpha/depth/fog/LFB, state/resource changes and presentation. Emitted synthetic RGBA readbacks match the retained baseline. Four Draw-sampling A/B rounds each report entireRGBAEqual=1 over1,228,800 bytes; this is that probe's own image comparison, not an image of the network failure. |
| NET-4E15 transport N3 | PASS using the existing supported scenario and its complete retained traces. Transport test payloads are not fabricated EA racing responses. |
| NET-4E15 client_leaves_race N3 | **NOT_REPRODUCIBLE**, expected exit3; components=[], barriers=[], no native world execution. |

### Historical whole-tree test failures, preserved and classified

The full historical `tests/test_net4e10_init.py` invocation produced two failed
assertions: `test_exact_guest_change` and `test_no_other_existing_source_changes`.
They freeze the whole source tree to the NET-4E10 milestone, before later
authorized HOST11/diagnostic work. The exact-guest assertion already fails on
the **pre-task** guest source; that file is unchanged by E12E. Three pre-task
file hashes already differ from that historical tree. This is recorded in
`historical-scope-classification.json`; the failed invocation remains in
`static-checks.json`.

The two still-applicable atomic initialization/SDK callback checks pass when
selected explicitly. Current-task isolation is tested against the actual E12E
pre-task baseline, not by changing historical expectations or deleting tests.
No Ready/ACK, runner PASS criterion or retry was added to make a native case
succeed. No native network/component/GPU case failed in the current matrix.
The historical Ready investigation is not declared universally resolved.

## Preview, package and HTTP

All five HTML/JS/WASM/data/symbol artifacts and manifest match their compiled
hashes/sizes over HTTP200, with COOP `same-origin` and COEP `require-corp`.
The existing relay8004 read-only HTTP check passes. Package checks send no
EA messages to the user's running relay. The linked WASM contains the credit
diagnostic, compiled commands enable `NFS_NET4E12E_HOST9_RETIREMENT=1`, and
the manifest fingerprints the new HOST9 predicate/profile.

The actual bundle contains the native resources, hash-matched to validated inputs:

| Entry | Bytes | SHA256 |
|---|---:|---|
| `/game/drivers/nglide/voodoo2a.dll` | 69120 | `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b` |
| `/game/drivers/nglide/glide3x.dll` | 1425408 | `87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6` |
| `/game/drivers/nglide/thrash.ini` | 166 | `e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c` |

`modern_glide3_thrash.dll` is linked. Actual game startup/DLL binding was not
executed by automation; only the synthetic GPU probes were authorized. The
native DLL/resource packaging and threaded HTTP environment are checked, not
assumed to prove a working racing transition.

The profile adapter creates a **new** manifest from pinned NET-4E12C source
versions, authenticates the unchanged generated translation files, explicitly
versions only the authorized HOST9/diagnostic fingerprints, and verifies the
remaining ancestry. It never edits an old preview or manifest. The two generated
translation parts are byte-identical to E12C; the C++ feature flag selects the
new host-side guard. Historical ancestor scope labels describe their overlays;
the separate `net4e12e` manifest entry identifies this release's functional scope.

## Modified files and lines

| File / line | Purpose |
|---|---|
| `experiments/net4e4/admission.h:4`, :18, :41 | Opt-in helper, diagnostic scalar copy in HOST9 scope, and C_old OR approved E. Original pending/VM checks :58–60 and handoff :63–71 remain unchanged. |
| `experiments/net4e12e/predicate.h:7` | Private scalar view, exact pointer predicate and E at:10–16. No guest writes or native resource layout changes. |
| `experiments/net4e12c/observe.h:60`, :79, :92 | Label authorizing scalars separately from post-handoff state; one actual-credit handoff record; reset only diagnostic flags. |
| `scripts/prepare-net4e12e-profile.py:10` | Pin prior audited hashes and create/verify a new versioned profile; no native instruction changes. |
| `experiments/net4e12e/CMakeLists.txt:1` | Isolated component/guard build, reusing existing core, native fixture and Node runner setup. |
| `tests/net4e12e_guards.cpp:8`, `tests/net4e12e_loading.cpp:1`, `tests/test_net4e12e_profile.py:1` | Independent old-predicate reference, directed/exhaustive A/B, existing native components, source/feature isolation. |
| `scripts/run-net4e12e-loading.cjs:1` | Existing component runner and assertions; new binary name only. |
| `CMakeLists.txt:13`, :321, :371 | Default-off feature/dependency, new-profile verification and compile definition. |
| `cmake/Web.cmake:92` | Isolated preview's accurate manual-test notice. |
| `scripts/stage-glide3-game-preview.py:67` | New profile/helper fingerprints and scope in the preview manifest. |
| This report | Implementation, evidence and manual acceptance boundary. |

The only functional policy change is HOST9. HOST1/CLIENT1/Runtime8 and all other
admission files, shared handoff/FIFO, guest/relay/Winsock, renderer, physics,
timers and persistence are unchanged. Stripping the new feature's conditional
blocks from HOST9 reproduces the pre-task header exactly. With the feature off,
the original HOST9 connection calculation is retained.

Integrity checks PASS for **114 protected artifacts**, **eight foreign files**,
later preview artifacts including NET-4E12C, and **1036 preexisting nonignored
files** except the five explicitly authorized integration/policy/diagnostic
files above. Old logs, fixtures, builds, saves and unrelated pending work are
preserved. Generated profiles, binaries and private evidence stay ignored.
No cleanup, commit or push was performed.
The five authorized existing-file diffs were also reversed mechanically to
pre-task hashes (with the equivalent feature-off JSON formatting normalized
for the diagnostic file); no other edits are hidden within them. All eight new
nonignored files and `git diff --check` pass whitespace checks.

## Safari manual acceptance

1. Open the exact new URL in three Safari instances without role parameters.
   HOST creates original TCP/IP Client-Server; CLIENT1/CLIENT2 join `10.0.0.1`.
2. Start a race and pause. Have CLIENT1 leave through the original UI **during
   pause**, without replacing departure by closing its browser/socket.
3. Select Continue in HOST and the survivor as the native UI permits. Observe
   whether both return to movement. If blocked, leave the state intact for logs.
4. Download **all three complete logs before reload**, including the departed
   CLIENT's log. No markers, console or manual timing is required.

Technical evidence sought: exact N3 retirement operands; actual HOST9
release/readmission with contenders; receiver's original ACK9 callback,
publication and one matching consumption; native9 epilogue/return. An ACK
already processed before a wait can also let the native barrier return without
requiring a new credit handoff; no event must be invented in that case.

Then separately check HOST1/CLIENT1, native world clocks/input and presentations.
**A HOST9 return alone is not functional acceptance of Continue.** If HOST1 now
rejects, capture that actual context/operands and stop: this implementation has
not changed it and does not authorize another expansion. Complete Continue and
continued play of HOST and survivor require both Safari traces plus the user's
observation. The mirrored departure case and later pause cycles remain separate
manual acceptance cases.
