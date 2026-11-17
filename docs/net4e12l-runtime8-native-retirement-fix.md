# NET-4E12L — HOST Runtime8 after one completed native retirement

## Experimental preview and acceptance status

Build **`nfs3-net4e12l-runtime8-retirement-preview-20261116T032558Z`**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e12l-runtime8-retirement-preview-20261116T032558Z/nfs3hp.html>

Same URL for all three Safari instances, automatic native Create/Join roles,
relay **`ws://127.0.0.1:8004/net1`**, private temporary **MEMFS**. No IndexedDB
mount/import or real save access. Stable builds, main URL and prior previews
remain intact. No game startup, menu or racing session was automated. Only
the explicitly permitted technical GPU probes used Safari automation.

Applicable automated checks pass. **The second racing pause and subsequent
Continue remain pending real Safari acceptance.** There is no claim that a
Runtime8 ACK after retirement has now executed in a complete headless world.

Read in full before implementation:
[NET-4E12K](net4e12k-runtime8-retirement-predicate-verdict.md),
[NET-4E12J](net4e12j-runtime8-live-connection-diagnostics.md) and
[NET-4E12I](net4e12i-runtime8-post-retirement-audit.md).

## Exact functional change

Default-OFF option: **`NFS_NET4E12L_RUNTIME8_RETIREMENT`**, requiring the existing
J diagnostic/G HOST1/E HOST9 experimental baseline. Only the HOST branch of
`experiments/net4e2b/admission.h` changes its connection decision:

```text
C_new = C_old OR E_Runtime8_retired
```

`C_old` remains verbatim: current peer in bounds, all seven arena statuses
counted with `live+1==originalCount`, every original remote pointer in range,
108-byte aligned, fully mapped, pairwise distinct and status nonzero.

The alternative is evaluated only after the old connection fails, and only with
existing context/caller/role/session/membership guards satisfied in the HOST
branch and original count exactly3. It does not alter native count or arena.

The Runtime8-private scalar predicate implements K exactly. Let N be original
WORD `[7a2276]`, k=current ESI, P[j]=DWORD `[7a21f0+4*j]`, L[j]=DWORD `[P[j]+36]`,
G[j]=WORD `[7a22ca+2*j]` and A[j]=WORD `[7a22ba+2*j]`:

```text
E_Runtime8_retired =
    N == 3 AND k in {1,2} AND G[0] == 0
    AND both original remote pointers are in [7a22e8,7a22e8+7*108),
        108-byte aligned, fully mapped for108 bytes, and distinct
    AND G[k] == 0 AND L[k] != 0
    AND, for the unique other remote d, G[d] == 1 AND L[d] == 0
    AND original liveArena + 1 HOST + 1 verified retired/dead record == N
```

All original guards still control the actual admission:

| Requirement | Unchanged enforcement |
|---|---|
| Exact original caller | Authenticated `4c56c7 -> sub_4a6a10(30,8)`, nonzero original ECX target, HOST wait PC `4a6ab0`. No guessed x86 return address. |
| Provenance | Same application/CPU/FS/frame/thread, original scope and bound main thread, no nesting/reentry/termination. |
| Native session | Provider2, session3, Client-Server topology1, cancel0, native mode>1 and signed submode<=1. |
| Membership | Original N/local/ordered slots/pointers remain equal to scope entry; each original machine appears once. No compaction from N3 to N2. |
| Runtime8 native order | Frame phase8; nonzero scope target equals saved `[EBP+12]`, published `7d36c8` and previous `7d36cc`; coordination `7d36c0!=0`; disabled `560108==1`; signed consumed `7d5714>=target`. Native pause1 is **not** added. |
| Pending native ACK | Current G[k]==0 and A[k]!=8. No cumulative counter authorizes admission. |
| VM | Actual owner/current main entry, depth exactly1 and **real contenders>0**; unavailable metadata grants nothing. |
| Release/readmission | Existing graphics withdrawal, FIFO handoff, cancellation handling, CPU architecture and seven stack-word assertions. No new synchronization mechanism. |

Each record is validated before reading its status. The retired record remains
subject to mapping/identity checks. The arena credit is a local scalar for
exactly one gate1/status0 record, not a write to native state or a replacement
count. Requiring liveArena1 also rejects an extra live arena record outside
the original two-pointer map. No survivor set is cached across release.

The predicate is symmetric: current1/retired2 and current2/retired1 use the same
algorithm. Physical arena positions are not hardcoded to those machine IDs.
It grants no new permission for incomplete cleanup, status0 alone, a closed
socket alone, a second retired remote or original N2/N4/N8.

**ACK absent versus satisfied:** K explicitly retains a not-yet-published
word0 as a legitimate pending wait. Requiring ACK8 already present would defeat
admission. With word8, no handoff is granted and the original loop consumes it.
If no response arrives at all, this change does not manufacture progress:
native cancellation, liveness and deadline behavior remain responsible. Scalar
tests cover both word0 and word8; they do not pretend to execute a missing
wire response in a racing world.

HOST9, HOST1, CLIENT1, CLIENT Runtime8, stable N2 delegation, relay, Winsock,
FIFO, native callbacks/messages/ACKs, clocks, physics and graphics sources are
unchanged. Feature-off stripping restores J's Runtime8 policy exactly after
normalizing one split formatting line.

## Diagnostics retained

J's state, read-only observer, first/later connection-rejection limiter,
immutable publisher and budgets are byte-identical. Existing Runtime8 entry,
callback, publication, consumption, return, pause and resumed-world traces stay.
No per-frame trace, extra timing probe or second publication mechanism is added.

When the new alternative passes **all** admission guards, the existing bounded
release-request trace uses the name `Runtime8-retirement-credit-release` instead
of `VM-release-request`. It records existing role/machine/peer/pointer/cursor/VM
fields. This is a **request marker**, not proof by itself of actual VM release.
Correlate the following existing `VM-reacquired`, handoff counters and original
callback/ACK/native-return events. The original limit of two reports per peer
per scope remains; normal-path marker names and counters are unchanged.

At each actual guard poll, the scalar credit is recomputed. It cannot bypass
pending/order/owner/depth/contention rejection. In particular, K's first captured
row with zero contenders still fails full admission. Rejected Runtime8 connection
cases continue through the unchanged J observer; successful alternatives are not
mislabelled as original connection rejections.

For Safari, identify the **second** `Runtime8-enter` using its local target and
sequence, correlate survivor original reply and HOST callback/publication/
consumption for phase8 and the same peer, and compare before/after per-peer
`ackPublished8`/`ackConsumed8`. The first pause's count1 is not a second ACK.
Check trace drops/retention and scope boundaries; diagnostic ordinal or target
is not a fabricated native packet/session generation.

## Tests and evidence

Commands, logs, exit codes, diffs and fingerprints remain in ignored
`local/net4e12l-review-v1/`. Versioned tests reuse the existing J native component
fixture/runner and baseline guard suite; no parallel protocol or racing world
is introduced.

| Check | Result / actual scope |
|---|---|
| Full game CPU/WASM configure, compile and link | PASS, `build/web-net4e12l-v1`; new `build/net4e12l-runtime8-profile-v1`, original translations byte-identical to J. |
| Runtime8 scalar tests | **34,898 reported checks PASS**, with two newly permitted scalar cases (the mirrored N3 retirements); exact role/PC/caller/argument controls,256 native-order combinations and2048 guard vectors. These are read-only scalar fixtures, not invented guest participants. |
| Existing J diagnostic tests | **2468 PASS** compiled with L enabled; limiter, read-only/null/mapping behavior and decisions unchanged. |
| Existing HOST1 retirement guard suite | **32,558 PASS** compiled with L enabled; HOST9/HOST1 sources unchanged. |
| Profile/isolation checks | **6/6 PASS**: feature-off exact baseline, original translations, unrelated-source fingerprints, authenticated branch, unchanged guard conjunction/single handoff and bounded unchanged observer. |
| Original components N2/3/4/8 | Final **24/24 PASS**: original source/redistribution/done/scene/configuration/input components, each including readiness and Start. They do not execute continuous graphical Loading or second racing Runtime8. |
| Native A/B outside changed route | **24/24 equal to retained J runs** for completed links, phase sets, original calls/exits/callbacks and ACK wait-outcome counters. Not an interleaved timing benchmark; scheduling/poll counts need not match. |
| Current CPU/runtime regressions | **7/7 PASS**: VM admission/FIFO, pause/input, Glide3 threads, NET1 ABI, automatic roles, native lobby and configuration. |
| Source/JS/other guard groups | **13/13 PASS**: current profile, native resources, headless runner classification, applicable atomic-init checks, log download, temporary/persistent launcher, graphics-default storage and existing other-policy guard binaries. Historical whole-tree snapshot tests are not presented as current tests. |
| Final GPU probes | **7/7 PASS** in authorized Safari technical sessions: contracts, driver, fixture, pattern, video modes, serialized state and Draw sampling. Emitted samples match J. Four full-RGBA A/B rounds each report equality over **1,228,800 bytes**. This is synthetic GPU evidence, not image equality of a network race. |
| GPU/core provenance | Final probe `nfs-glide3-net4e12l-final-regression-20261116-v2` uses the exact final game core archive, checked by SHA256. |
| NET-4E15 transport N3 | PASS, original runner, detailed capture retained. |
| NET-4E15 `client_leaves_race` N3 | **NOT_REPRODUCIBLE**, exit3, no native racing Quit/world continuation. Not counted as functional success. |
| Package / HTTP | PASS: five artifact sizes/hashes and manifest match, isolation headers, three native resources, driver link identifier, automatic roles, MEMFS and existing relay8004 HTTP availability. No WebSocket/EA participant was injected by the check. |

The targeted negative matrix rejects new permission for: no contenders,
missing VM metadata/wrong owner/depth; incomplete/unknown retirement;
inactive/gated/invalid/unmapped/duplicate survivor or retired pointer; excess
arena liveness; wrong count/current/host gate; satisfied ACK8; stale order;
cancelled/session/membership/provenance guard failure. All-active N3 and N2/4/8
decisions preserve the old route. Exhaustive scalar A/B changes only the two
approved mirrored gate/status/count configurations. New scalar tests execute
no native callback/packet/handoff and leave their corresponding counters zero.

CPU/stack/cancellation during the real handoff remain covered by the unchanged
VM/ABI/FIFO components, not by a claim that the headless runner executed this
specific racing scenario. Actual post-retirement ACK8 publication/consumption,
HOST native return and subsequent menu/world progress remain manual evidence
to collect. No performance gain or complete pause fix is asserted from probes.

### Retained infrastructure failure and final-build repeat

The first N2 source-component attempt failed **before bootstrap** with
`listen EPERM 127.0.0.1`: the sandbox prohibited the harness's loopback listener.
Its exit1/output remain in `components-final.json` and
`final-N2-source-runner.log`. No Ready/native barrier failure occurred there.
After granting only the required loopback capability, the complete24-case
`verified` matrix passed without runner/criteria changes or hidden retries.

The final launcher notice then changed the compiled diagnostic build identifier
in the core archive. Consequently a separate complete `release` matrix, fresh
CPU tests and final v2 GPU probe were run against that **final** core; all pass.
Earlier successful results/probe remain retained but are not substituted for
the final-core evidence. Historical readiness intermittency is not declared
universally resolved. No functional failure was silently replaced by a rerun.

## Files changed and isolation

Four preexisting files have authorized changes:

- `experiments/net4e2b/admission.h:3–5,19–21,47–62,86–91`: opt-in private
  predicate, per-poll scalar credit, HOST-only connection alternative and bounded
  activation marker. Original native-order/pending/VM/handoff code remains.
- `CMakeLists.txt`: default-OFF option/dependency, new-profile verification and
  compile definition only in the existing opt-in experimental chain.
- `cmake/Web.cmake`: L-specific manual-test notice; no graphics/timing behavior.
- `scripts/stage-glide3-game-preview.py`: new-profile/predicate fingerprints in
  the new preview manifest; existing destinations cannot be overwritten.

New files:

- `experiments/net4e12l/predicate.h`, `CMakeLists.txt`.
- `scripts/prepare-net4e12l-profile.py`, `run-net4e12l-loading.cjs`.
- `tests/net4e12l_guards.cpp`, `net4e12l_baseline_guards.cpp`,
  `net4e12l_loading.cpp`, `test_net4e12l_profile.py`.
- This report.

The profile pins the actual J Runtime8 baseline SHA256 and copies original
translations to a new ignored destination; it does not rewrite any prior
manifest. The test/runner wrappers reuse existing native implementations and
criteria. No stable source policy, save file or database is migrated.

Verified packaged native resources retain their validated bytes:

| Resource | Bytes | SHA256 |
|---|---:|---|
| `drivers/nglide/voodoo2a.dll` | 69120 | `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b` |
| `drivers/nglide/glide3x.dll` | 1425408 | `87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6` |
| `drivers/nglide/thrash.ini` | 166 | `e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c` |

`modern_glide3_thrash.dll`, both existing retirement markers, J diagnostics and
the new Runtime8 marker are present in WASM; the new predicate is an actual
compiled header dependency. Package checks are not a claim of a new automated
game startup/DLL bind.

Integrity checks preserve **114 protected artifacts**, **eight foreign files**,
later previews including J and **1065 preexisting nonignored files**, except
the four authorized edits listed above. No cleanup, commit or push.

## Manual Safari acceptance, pending

Use the exact URL above in three Safari instances. HOST creates the original
TCP/IP Client-Server game; both CLIENTS join `10.0.0.1`.

1. Start racing, then pause. CLIENT1 leaves through the original native UI.
2. Only one survivor selects Continue once; verify sustained driving of HOST
   and CLIENT2.
3. **CLIENT2 presses Esc**. Check that both survivors reach the native pause.
4. Only one survivor selects Continue once. Both must drive for at least30
   seconds, without needing a second independent Continue command.
5. Download **all three complete logs before reload**, even if any stage blocks.
   Keep the retired CLIENT's log too.

Expected filename prefix:
`nfs3-net4e12l-runtime8-retirement-preview-20261116T032558Z-browser-log`.
Roles must be recovered from native machine IDs. Validate the second pause's
original ACK8, actual VM handoff/readmission, HOST Runtime8 return, native pause,
Continue and sustained world/simulation/presentation progression separately.
If a later dependency blocks, retain its PC/state rather than expanding admission.
CLIENT2 as **first** retired participant requires separate mirrored Safari
acceptance; the scalar symmetry tests do not replace it.
