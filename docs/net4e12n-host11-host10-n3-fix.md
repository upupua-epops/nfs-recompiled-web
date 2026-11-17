# NET-4E12N — Experimental HOST11 / HOST10 admission, N=3

## Result and boundary

Implemented only the two HOST/all-active-N3 menu-action admissions approved by
[NET-4E12M](net4e12m-host-menu-transitions-audit.md). Build, directed guards,
original native barrier components, unchanged-component regressions and GPU
checks pass. An isolated MEMFS preview is available for manual acceptance.

**Neither complete Race Results nor complete Restart is validated by these
components. No multiplayer Safari session was automated or run in this task.**
The game launcher was not opened: native DLL packaging/binding identity was
verified statically; runtime `bindLibraryPath` and the game menu remain for the
manual preview test. Safari automation was limited to the technical GPU probes.
The original N3 Finish7 policy gap identified in M remains unchanged. Historical
bootstrap intermittence is not declared resolved.

Preview:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e12n-host-menu-preview-20261116T125259Z/nfs3hp.html>

Use the same URL on all three Safari instances, without `netRole`.
Relay: `ws://127.0.0.1:8004/net1`, existing experimental three-endpoint relay.
Storage: temporary MEMFS, no IndexedDB mount or real saves.

## Original executable and callsites

Fresh verification matched **4956 original instruction encodings in 22 whole
functions**, including menu coordinator `sub_4c5720`, barrier `sub_4a6a10`, EA
callback `sub_4a6c40` and TCP framed send `sub_4f7030`, against the pinned PE:

`nfs3.exe`: `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.

| Route | Required explicit context | Original CALL and arguments | Original next instruction |
|---|---|---|---|
| Race Results | HOST, N3, coordinator ESI/action3 | `4c594c`, bytes `e8bf10feff`, `(20,11)` | `4c5951` |
| Restart | HOST, N3, coordinator ESI/action2 | `4c58cc`, bytes `e83f11feff`, `(20,10)` | `4c58d1` |

The new profile wraps these **two existing translated CALLs** in an explicit
RAII context. It captures the real caller's arguments/action before the
original callee changes ESI into its peer-loop index. It does not read a
fabricated x86 return address. Original instruction text/bytes, call order,
termination check and all other generated units are unchanged; the profile
regression reverses only the inserted C++ hooks and compares every file with L.
Production profile: `build/net4e12n-menu-profile-v3`.

## Exact scope and conjunction

`experiments/net4e12n/admission.h:6` selects an operation only for HOST, count3,
timeout20 and the exact `(site, phase, saved action)` tuple above. A selected
scope fails closed on any failed guard; unselected invocations delegate to the
unchanged existing `net4e12c` chain.

The guard at `admission.h:35` requires all of:

- Exact app/CPU/FS/frame/thread binding, non-nested authenticated scope, no
  handoff already active, no termination, and no overlapping earlier admission
  scope. The existing N2 HOST11 wrapper remains intact around its original CALL;
  it is invalid for N3 and is not substituted or broadened.
- Native HOST/local0, pending-loop PC `4a6ab0`, original provider TCP2,
  session3/Client-Server1, cancel0, native network mode greater than1 and signed
  submode at most1. Entry identity, ordered slots and peer pointers must match
  the original scope membership.
- Exactly two live original arena entries; native host gate0; current peer1 or2;
  both remote peer pointers distinct, aligned within the original seven-entry
  arena, mapped for108 bytes, native status nonzero and native gates0.
  **No retirement credit or relaxed connection condition is added.**
- Valid native frame, `[EBP-4]` equal to the scope phase, current peer gate0 and
  that peer's original ACK word unequal to the phase. A matching already
  published ACK needs no admission. Queued TCP data is not synthesized or
  consumed by this predicate; normal receiver callbacks process it.
- Actual ownership by the current thread and bound main guest entry, recursive
  depth exactly1, and **at least one real VM contender**. No handoff is allowed
  with zero contenders, other ownership/depth, cancellation or invalid context.

The only handoff is the existing audited
`net1::barriers::detail::handoff` (`admission.h:64`): graphical retirement,
controlled VM release and FIFO readmission. Architectural registers and seven
native frame words are checked across it; legitimate runtime termination is
not overwritten. No VM implementation, packets, ACK words, participant fields,
clocks, sleeps, physics, relay or renderer are modified.

## Diagnostics

`experiments/net4e12n/observe.h` delegates existing observation once and adds a
VM-owned scope witness. Downloaded `net2i-barriers` snapshots have a separate
`net4e12n` schema1 object, operations11/10, exact calls/scope exits, handoffs,
original callback/publication/consumption counts per native peer, normal native
epilogues and caller continuations. Do not infer these new N3 calls from the
legacy admitted-call total, whose scope is unchanged.

Native witnesses: callback `4a6c40`, publication after original store `4a6c8b`,
original consumption `4a6b60 -> 4a6b67`, normal epilogue `4a6c38`, caller
continuations `4c5951`/`4c58d1`. Scope/app/membership/peer checks prevent attributing
another callback to this operation. Return is not inferred merely from a scope
exit. The direct component cannot execute the caller continuation; its
continuation counter is correctly zero.

Transitions retain monotonic times, machine/count/phase/peer, VM owner/entry/
depth/contenders, cancellation and native clock. At most128 recent events,
first48 printed events and at most two release/readmission pairs per peer per
call. Publication uses the existing try-lock; diagnostic drops are explicit.
No per-draw/frame trace or new waiting/synchronization is introduced.

## Tests and retained evidence

Private evidence is retained under `local/net4e12n-review-v1/`, not shipped in
the preview. Every tested final component links the current game core. GPU
probe metadata confirms the exact final core SHA256
`54fd07accd41dae65a6a3daee3fc3a124783befe7a1e449c1b6ebe586fefe431`.

| Check | Result / real coverage |
|---|---|
| Fresh game and component C++/WASM builds | PASS, link/assertions enabled; existing SDK pthread/memory-growth and large asset-bundle warnings retained |
| Directed new predicate checks | 5719 PASS: exact caller/role/N/action/timeout/phase, mappings, distinct pointers, arena count, gates/status/current peer, pending ACK and all11 guard conjunctions including ownership/depth/contenders |
| Existing retirement guard projection with new module linked | 34898 PASS; no old policy source changed |
| Source/profile/isolation tests | 5 PASS; original translations reversible, opt-in OFF by default, safety conjunction and bounded diagnostics |
| HOST11/10 native A/B | 8/8 expected outcomes: two phases × old/new policy × two CLIENT response orders |
| Native Loading components | 24/24 PASS: source, redistribution, done, scene, config, input for N2/3/4/8; original phase/callback/ACK counters and completed links equal retained L results |
| Current CPU/WASM regression programs | 7/7 PASS: VM admission/FIFO, pause input, Glide3 threads, guest networking, automatic roles, lobby and config |
| Other applicable groups | 13/13 PASS: source/resource/runner tests, atomic Ready contracts, download, temporary/persistent launchers, default-preference storage and earlier Runtime8/HOST9/CLIENT1/HOST1/N2-HOST11 guard programs |
| Safari technical GPU probes only | 7/7 exit0: contracts, driver, fixture, pattern, modes, serialized-state, draw-sampling-contract; emitted RGBA samples equal L; four complete 1228800-byte RGBA A/B comparisons identical |
| NET-4E15 transport N3 | PASS, original supported transport runner,15 stream/isolation checks; opaque transport test data, not fabricated EA messages |
| NET-4E15 world scenarios | `early_race_results` and `client_leaves_race`: **NOT_REPRODUCIBLE**, exit3. No claim that world/menu transitions or Restart are reproduced headless |
| Package / HTTP | PASS: five artifacts and manifest hashes, three native driver resources, MEMFS, automatic roles, relay8004, isolation headers |

### Directed native component scope and A/B

The new component adapter reuses the pinned existing native frontend/bootstrap,
Create/Join, Ready/Start, receiver, transport and full original barrier function
in three isolated VMs. It supplies an **explicit audited caller/action argument
fixture** to that whole barrier, not a synthetic request/ACK or native membership
state. It does **not** execute `sub_4c5720`, a menu, a world or the successors.
TCP mode is selected through the original parsed widget callback.

Both client-order permutations are request-first, matching the observed Safari
path: actual original client callback arrival gates invocation of the original
client barrier. `client-first` in the reused runner argument names the reversed
CLIENT response order here, not a fabricated pre-request state. CLIENT policies
are unchanged. Old-policy cases deliberately remain blocked and are counted as
successful **block reproductions**, not successful action transitions. Their
owned processes are stopped after collecting snapshots.

| Phase / CLIENT reply order | Old policy | New policy |
|---|---|---|
|11 /1 then2|HOST waits;6 real bytes pending per connection; zero ACK publication/consumption|24 handoffs; callback/publication/consumption once per peer; original barrier returns|
|11 /2 then1|Same controlled block|30 handoffs; same exact once-only result|
|10 /1 then2|Same controlled block|17 handoffs; same exact once-only result|
|10 /2 then1|Same controlled block|22 handoffs; same exact once-only result|

No timeout, inactive-peer or cancellation branch was taken in these positive
runs. Actual framed bytes **including native padding**, per-endpoint order and
SHA256 are identical before/after for each case. Each peer request and reply is
six bytes, body type4 plus the original phase. There are eight wire observations
per case, counting sent/received on both ends, not eight EA messages.
Handoff counts are observations of contention, not performance benchmarks.

### Failed development attempts, retained rather than erased

- Initial local listener launch failed `EPERM` under the sandbox; no protocol
  ran. The same authorized local tests ran with loopback permission.
- The first new request-first assertion incorrectly waited for **consumption**
  before invoking the consumer. It was corrected to wait for the actual
  original callback, without changing game behavior or relaxing final checks.
- A fixture version omitted the new production observer hooks: independent
  native counters showed the barrier returned, but new diagnostic counters
  stayed zero. The next fixture accidentally delegated existing observers
  twice, causing Start/component checks to fail. The final fixture invokes
  only the new read-only observer beside the existing independent observer;
  production still delegates the existing observer chain exactly once.

All failed runs/logs remain in the evidence directory (`network-*`,
`callback-gated-*`, `observer-wired-*`, initial `release-N2-source`). The final
`isolated-observer-*` A/B and `final-N*` matrix use the corrected isolated fixture;
no unexplained regression was replaced by a successful rerun. No historical
Ready failure is claimed fixed, and no Ready failure occurred in the final runs.

## Files changed in this increment

| File | Purpose |
|---|---|
| `experiments/net4e12n/admission.h` | Separate exact HOST/N3 action11/10 scope, conjunction and existing safe handoff |
| `experiments/net4e12n/observe.h` | Bounded original callback/ACK/epilogue/continuation witnesses |
| `experiments/net4e12n/CMakeLists.txt` | Existing-core component/guard build |
| `scripts/prepare-net4e12n-profile.py` | Exactly two authenticated original CALL wrappers and observation hooks; pinned new profile |
| `scripts/prepare-net4e12n-components.py` | Isolated existing-fixture extension; direct whole-barrier component, explicit coverage limit |
| `scripts/run-net4e12n-loading.cjs` | Reuses existing bootstrap/transport/Loading runner; checks old blocks and new native returns |
| `tests/net4e12n_guards.cpp` | Positive/negative scalar predicate tests |
| `tests/net4e12n_baseline_guards.cpp` | Reuses unchanged prior-policy checks |
| `tests/net4e12n_loading.cpp` | Reuses native component fixture |
| `tests/test_net4e12n_profile.py` | Exact provenance, original code and isolation checks |
| `CMakeLists.txt` | Default-OFF opt-in, profile verification and definition |
| `experiments/net1/guest.cpp` | Opt-in combined diagnostic export; unchanged non-N branch |
| `cmake/Web.cmake` | Isolated preview instructions |
| `scripts/stage-glide3-game-preview.py` | New profile/header provenance in manifest |
| This report | Results, evidence and manual acceptance boundaries |

These are this increment's four preexisting-file edits and eleven new files;
the much larger pending Git diff also contains preserved earlier milestones.
No staging, commit, push or cleanup was performed.

## Reproduction commands and Safari acceptance

Examples from the repository root, using the retained current binaries/fixtures:

```sh
python3 -B tests/test_net4e12n_profile.py
../emsdk/node/24.19.0_64bit/bin/node build/net4e12n-components-v1/net4e12n_guards.js

../emsdk/node/24.19.0_64bit/bin/node scripts/run-net4e12n-loading.cjs \
  build/net4e12n-components-v1/net4e12n_loading.js \
  build/net4e12n-component-fixture-v3 local/web-data-glide3-five-fog-v1 \
  local/my-new-host11-component 3 C 1 host11 request-first
```

Use a fresh output directory. `host11-old`, `host10-old` and `host10` select the
other directed cases. Existing `source/redistribute/done/scene/config/input`
retain their original runner meanings. Builders and exact commands/results are
also retained in the private evidence directory.

For Safari, use **separate fresh sessions** for A and B:

1. All three open the preview URL. HOST selects Create Game, both CLIENTS Join.
   Confirm the native lobby and start the race through the existing game UI.
2. **A:** HOST selects Quit Race → Race Results. Download all three complete logs
   before reload. Check HOST phase11 `nativeReturns/continuations`, both original
   ACK11 callbacks/publications/consumptions and any subsequent Finish7 wait.
3. **B:** from a new session, HOST selects Restart. Download all three complete
   logs before reload. Check phase10 returns/continuation, both ACK10s and the
   actual subsequent phases5/6 and world progress; record any new block.

A returned HOST11/10 is not evidence of completed results/restart. Acceptance
requires the actual original transition on all three screens and corroborating
logs. Do not add a second synthetic action or broaden a later barrier on this
build.

Integrity: all **114 protected artifacts**, all **eight foreign files**, earlier
previews and other preexisting sources were checked unchanged, except the four
explicit integration files above. Existing save storage was not opened or
modified. The preview is a new directory and the principal URL remains intact.
