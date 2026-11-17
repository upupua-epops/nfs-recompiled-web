# NET-4E12J — Passive live Runtime8 connection diagnostics

## Experimental preview and scope

Build: **`nfs3-net4e12j-runtime8-diagnostics-preview-20261116T024055Z`**.

URL: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e12j-runtime8-diagnostics-preview-20261116T024055Z/nfs3hp.html>

Same URL for all three Safari instances; automatic original Create/Join roles,
**relay `ws://127.0.0.1:8004/net1`**, private temporary **MEMFS**. No IndexedDB
mount, import or real save access. Stable builds and previous previews remain.

This implements only the capture requested by
[NET-4E12I](net4e12i-runtime8-post-retirement-audit.md), read in full before
editing. **Every original admission decision is retained.** HOST9/HOST1 and
their retirement alternatives remain unchanged. Runtime8 still rejects its
original connection condition; the manual test is expected to reproduce that
block and provide its missing operands. No functional fix is claimed.

Applicable automated validation passed. **The actual racing Runtime8 rejection
has not been captured by this implementation yet.** No game startup, menus or
race were automated; only the authorized technical GPU probes used Safari.

## Exact interception and limits

The default-OFF option is `NFS_NET4E12J_DIAGNOSTICS`, requiring the unchanged
NET-4E12G experimental baseline. At original authenticated HOST callsite
`4c56c7 -> sub_4a6a10(30,8)`, the existing Runtime8 policy still:

1. Evaluates `guards(a,c,pc)` **once**.
2. Computes its original first rejection and updates the original counters/trace.
3. If rejected, invokes a **void diagnostic hook**, then returns its original
   false result. No second admission evaluation or handoff occurs.

The hook recognizes valid HOST scopes, pending PC `4a6ab0` and first failed
guard6 (`connection`). It retains at most:

- `Runtime8-first-connection-rejection`: the first such rejection in that scope.
- `Runtime8-rejection-with-contenders`: one later rejection if the first had
  no contenders and an original subsequent guard evaluation sees contenders.

If the first observation already has contenders, no second observation is
needed. The diagnostic never grants admission, even when contenders appear.
Other roles, PCs, earlier failed guards, successful decisions and N2 delegation
are unchanged. Complete capture state short-circuits before further reading.

There is a32-attempt diagnostic budget per application instance. Records reuse
the **existing** `net4e12c` immutable publisher and48-record global capacity;
there is no second buffer, mutex, semaphore, timer or publication mechanism.
Overflow of that shared buffer remains reported by `net4e12c.overflow`. Reaching
32 Runtime8 records also means that diagnostic budget is exhausted; absence of
later records cannot establish absence of an operation. Existing evidence is
never cleared automatically.

## Fields, provenance and safety

Records appear in Download log's existing periodic/final
**`net2i-barriers[...].net4e12c.records`** array. Filter by the two Runtime8 event
names, not by old HOST9/HOST1 record shapes. Sequence numbers use the shared
publisher's next immutable sequence. Each row measures current values at the
rejection, not a substituted earlier snapshot.

| Fields | Provenance / interpretation |
|---|---|
| `pc`, `callsite`, `timeout`, `phase`, `scopeTarget`, CPU FS/frame/thread | Original live CPU and authenticated Runtime8 scope. The nonzero target is the original input cursor, not a machine index or seconds. |
| `build`, `application`, `scopeOrdinal`, `diagnosticResetObservation`, monotonic timestamp | Diagnostic correlation only. Reset observation follows existing `4a6390` checkpoints. **`nativeMembershipGeneration=null`**: no native generation field is invented. Ordinal/target are not wire-message IDs. |
| `firstFailedGuard`, name, `guards`, `guardOrder` | Actual already-evaluated guard vector and original first failure. Later guard results are preserved too; no assumption that a connection rejection proves they passed. |
| `machine`, `machines`, `slots`, `entrySlots`, `entryPeers`, `membershipMatchesEntry` | Current original count/local/slot/pointer map and comparison with the original scope-entry identity. No compaction to a two-machine session. |
| `provider`, `session`, `topology`, `cancel`, `mode`, `submodeRaw` | Native fields at `55e71c`, `7a22e0/e4/dc`, `6fd3b0/a0`. Submode is emitted raw; original signed comparison remains in the actual guard. |
| `framePhase`, `savedTarget` | DWORD `[EBP-4]` and `[EBP+12]`, only readable when original `g.order` already validated the frame/order. Otherwise null. |
| `pendingCoordination7d36c0`, `publishedTarget7d36c8`, `previousCursor7d36cc`, `inputDisabled`, `consumedInput7d5714`, `nativePause`, `nativeClock` | Exact named native addresses. This avoids confusing the old trace label `publishedPauseCursor` with the separate `7d36c8` target. Runtime8 can validly have nativePause0. |
| Seven `arena` entries, `evaluatedArenaLive`, `observedArenaLive`, `expectedArenaLive`, equality | Raw DWORD statuses at the original108-byte record positions. **`evaluatedArenaLive` copies the actual original loop result**; observed values are read afterward under the same uninterrupted VM lease. No arena count is replaced or compensated. |
| Per-participant pointer, original slot occurrence/position, entry-pointer match, arena range/alignment/full mapping and uniqueness, `status36`, `nativeStatusLive`, gate/cleanup meaning | Current original map; HOST0 is explicitly local and has no remote pointer. Mapping establishes readable storage, not native activity or successful retirement. Gate1 labels native cleanup processed; status is recorded independently. |
| `oldPeerConjunct`, `failingOldPeerMask`, `observedOldConnectionComposite` | Read-only breakdown/recheck of the original connection condition. The authoritative original result remains `guards[5]`; a recheck is not a second authorization. |
| `nativeBarrierEligible`, eligible remote / including-HOST counts | Derived explicitly as remote status nonzero AND gate0, plus the local authenticated HOST caller for the latter count. These are diagnostic counts, not a write to original membership or a new authoritative session/player count. Unknown operands produce null. |
| Per-machine ACK word, ACK8 publication/consumption totals, values at scope entry and deltas | Existing original-callback counters and native words. A previous pause's slot2 publication1 must not be mistaken for a new publication. No counter is reset or incremented by the observer. |
| `callbacks8AtScopeEntry`, `callbacks8Total` | Existing cumulative callback counters; correlate with scope/connection/timestamps because phase8 is reused. |
| `socketState=null`, `transportReceipt=null` | No direct socket mapping/receipt is inferred from a native pointer or ACK word. Use the existing independently timestamped transport/receiver snapshots to establish arrival. |
| VM availability, owner, original entry, depth, contenders, hold duration | Existing nonblocking `tryAdmissionSnapshot`, using the VM pointer already read by the original guard, with no intervening release. Unavailable metadata is null, not fabricated zero. This fresh snapshot can see different contention from the slightly earlier actual guard vector. |

### No additional blocking range lookups

`MemMap::containsRange` takes its allocation-map mutex. The final diagnostic
does **not** call it or add another execution-context validation that would
indirectly query that mutex. All original functional validations remain.

The reader instead uses a **verified immutable-image mapping proof**:

- Generated native application `.data`: base`536000`, size226816, end`56d600`.
- Native `.bss`: base`56e000`, size4919296, end`a1f000`.
- Actual application constructor in
  `build/glide3-graphics-defaults-profile-v1/nfs3hp.cpp:32` supplies those sections.
  `glide3GameSections` appends disjoint driver sections without removing them.
- `MemMap::init` maps the sections; only `MemMap::fini`, called by application
  destruction, clears them. The authenticated rejected scope is still executing
  with original context/session/membership guards passed and VM continuously held.
- Frame reads are limited to the range proven by original `g.order`; outside
  these proven regions, overflow, unsupported width or unproven frame yields null.

The profile verifier pins the actual generated application fingerprint and
checks the exact constructor section inputs. This is not a dynamic allocation
cache or a guess that an arbitrary peer pointer is valid. Mapping booleans in
the diagnostic explicitly identify this immutable-section proof; the actual
original guard result is exported separately. A future image-layout/lifetime
change requires revalidation. New read-only tests cover the section edges,
the gap, overflow and null behavior.

The VM pointer copy is diagnostic-only, freshly set during the same original
guard evaluation and used only on its rejected/no-release path. No guest
reference is used to authorize a later handoff. No new TCP lookup, callback,
queue consumption, VM lock/unlock, wait, retry, sleep, packet or native-state
write is introduced.

There is bounded CPU work for a capture, not a claim of zero observer overhead.
Native clocks and scheduling are not modified. No per-draw or per-frame timing
probe was added; actual rejected-row cost remains unmeasured until Safari
reaches that path.

## Validation and A/B evidence

Complete commands, outputs, exit codes, intermediate revisions and failures
are retained in ignored `local/net4e12j-review-v1/`.

| Check | Result / coverage |
|---|---|
| Full game configure, compile/link | PASS; fresh `build/web-net4e12j-v1`, final verified `build/net4e12j-diagnostic-profile-v6`. Native translation files byte-identical to G. |
| Diagnostic unit checks | **2468 PASS**: first/later limiter, no records without rejection, completion cap, null serialization, safe invalid reads, immutable-section boundaries and all2048 guard-vector combinations retaining the same rejection result through the observation limiter. No native rejection or ACK is fabricated. |
| Unchanged HOST1 scalar guard suite | **32,558 PASS** with the diagnostic compiled in; no new HOST1 permission. This is not a Runtime8 race reproduction. |
| Source/profile/isolation tests | **7 PASS**: generated profile, exact feature-off restoration, unrelated-source fingerprints, single original evaluation/copied live count, read-only/nonblocking capture, mapping proof and scope/budget. |
| Original components N2/3/4/8 | Final **24/24 PASS**, six original source/redistribution/done/scene/configuration/input components per N, each including native readiness/Start. Not continuous graphical Loading or a racing world. Intermediate complete matrices also remain retained. |
| Native A/B against retained G results | **24/24 equal** completed links, original phase sets, calls/exits/callbacks and ACK wait-outcome counters. Baseline runs are retained executions, not an interleaved timing benchmark. Diagnostic sequences and scheduling/poll counts are not asserted identical. |
| Download-log serialization | **102 VM component snapshots** parse through the existing immutable publisher; no invented Runtime8 rejection. Components never reach the live racing Runtime8. |
| Fresh CPU regressions | **7/7 PASS**: VM FIFO/admission, pause/input, Glide3 threads, NET1 ABI, automatic roles, native lobby and configuration. |
| Applicable source/JS/guard commands | **13/13 groups PASS**: current profile tests, resources, runner classification, applicable atomic-init/callback checks, log download, temporary/persistent launcher, graphics defaults storage and existing other-policy guard controls. |
| GPU | **7/7 PASS**, authorized Safari technical probes only: contracts, driver, fixture, pattern, video modes, serialized state and Draw sampling. Emitted synthetic pixel samples match G; four full-RGBA A/B rounds each report equality over1,228,800 bytes. No network-race image equality is claimed. |
| NET-4E15 transport N3 | PASS, existing runner and complete traces. |
| NET-4E15 native racing departure | **NOT_REPRODUCIBLE**, verified exit3; no full world or racing actions executed. |
| Package, native resources, HTTP | PASS, five artifact size/hash comparisons, manifest, isolation headers, DLL resources, linked driver, MEMFS and automatic roles; relay8004 read-only availability confirmed. |

Feature-off stripping restores the previous Runtime8 guard/admission code exactly
apart from two normalized line breaks. The observer additions similarly restore
the previous C publisher/export. The native guard expressions, original counters,
handoff implementation, CPU/stack restoration and return decisions are unchanged.
HOST9, HOST1, CLIENT1, FIFO, relay, Winsock and graphics sources hash-match the
pre-task baseline. This is source-level noninterference plus reachable native
component A/B; it does not pretend to be an executed end-to-end Runtime8 A/B
after retirement. The actual new rejected-row contents and resumed-world behavior
remain pending the manual capture.

### Preserved failed development checks and historical issues

The first build found an invalid `auto*` initialization from `MemoryAccessor`;
the diagnostic now uses the original runtime's explicit pointer conversion.
A subsequent guard-test build lacked its early `<cassert>` include; it was
corrected. Both failed logs remain. A direct expanded-test build also used the
SDK's default, sandbox-protected cache and failed before rebuilding; the output
of its older guard executable is retained but **not counted as final validation**.
The existing project-local Emscripten cache/ports environment was restored, and
the final executable's2468 diagnostic checks are verified with checked exit0.
No tool or dependency was installed.

Final provenance checking found that the first successful seven GPU probes
used an archive from an earlier intermediate build. Those results remain in
`gpu-full-results.json` and are not the final-core evidence. A separate final
probe build/session (`nfs-glide3-net4e12j-final-regression-20261116-v1`) was
created without replacing it; all seven probes passed again, matching the final
game core SHA256 and retained G pixel emissions. Final evidence is
`gpu-final-full-results.json`, `gpu-final-summary.json` and
`gpu-final-core-check.json`. An initial read-only lookup also used the game
manifest name instead of the probe's `probe-info.json`; it changed no artifact.

None of these failures was classified as a game/protocol regression or hidden
by a retry criterion. Final native component runs did not fail. Historical Ready
intermittency is not declared universally resolved. Old whole-tree snapshot
tests tied to earlier milestones are not represented as current passes; the
still-applicable atomic initialization/callback tests were selected explicitly.

## Files and isolation

Five preexisting files changed, all for the opt-in diagnostic/integration:

- `experiments/net4e2b/admission.h`: diagnostic scope state, original live-count
  and VM-pointer copies, and the void hook on the already rejected path.
- `experiments/net4e12c/observe.h`: include diagnostic implementation, expose the
  next existing publication sequence and observe native reset for correlation.
  The existing48-cell buffer and export remain the publication mechanism.
- `CMakeLists.txt`: default-OFF option/dependency, profile verification and flag.
- `cmake/Web.cmake`: diagnostic-only manual-test notice.
- `scripts/stage-glide3-game-preview.py`: new passive feature/profile/header
  fingerprints, without overwriting previous artifacts.

New files:

- `experiments/net4e12j/state.h`, `observe.h`, `CMakeLists.txt`.
- `scripts/prepare-net4e12j-profile.py`, `run-net4e12j-loading.cjs`.
- `tests/net4e12j_guards.cpp`, `net4e12j_loading.cpp`,
  `test_net4e12j_profile.py`.
- This report.

The profile copies a new ignored output, checks the previous G policy hashes,
preserves every original translation, and versions only diagnostic fingerprints.
No old profile/manifest is rewritten. Removing the opt-in integration blocks
restores the three build/staging files to their pre-task bytes.

Native bundle entries are verified against validated inputs:

| Entry | Bytes | SHA256 |
|---|---:|---|
| `/game/drivers/nglide/voodoo2a.dll` | 69120 | `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b` |
| `/game/drivers/nglide/glide3x.dll` | 1425408 | `87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6` |
| `/game/drivers/nglide/thrash.ini` | 166 | `e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c` |

`modern_glide3_thrash.dll`, the new diagnostic strings and feature flag are in
the compiled package. Actual game startup/DLL binding was not automated or
claimed from packaging/GPU checks alone.

Integrity checks PASS for **114 protected artifacts**, **eight foreign files**,
additional stable/experimental previews and **1055 preexisting nonignored files**
except the five explicitly authorized diagnostic/integration changes above.
No cleanup, save modification, main-URL replacement, commit or push occurred.

## One manual capture in three Safari instances

1. Open the exact URL above in three Safari instances. HOST creates the original
   TCP/IP Client-Server session; CLIENT1 and CLIENT2 join `10.0.0.1`.
2. Start racing and pause.
3. CLIENT1 leaves through the original game UI during pause.
4. **Only one survivor presses Continue once.** Confirm HOST and CLIENT2 return
   to driving; do not send a second Continue command.
5. Pause again. At the Runtime8 block, download **all three complete logs before
   reload**, including the already retired CLIENT1 log.

**CLIENT2 does not need to leave.** Keeping that client in pause separates the
missing Runtime8 operands from the later retirement/teardown scenario. No markers,
console or manual timing is required. Expected filenames begin
`nfs3-net4e12j-runtime8-diagnostics-preview-20261116T024055Z-browser-log`;
native machine fields, not suffixes, identify the roles.

The capture should establish the actual failing peer/count/mapping operands,
scope/current cursor agreement, ACK8 counter deltas, and first versus later
contention while the original admission result remains false. It is diagnostic
evidence for the next audit, not validation of a Runtime8 fix.
