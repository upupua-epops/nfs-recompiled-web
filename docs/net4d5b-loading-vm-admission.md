# NET-4D5B — Grouped native Loading VM admission

## Scope and acceptance gates

This experiment follows [NET-4D5A](net4d5a-loading-barriers-audit.md) and
preserves NET-4D4B. The candidate authorizes only ten authenticated original
Loading callsites. It does not authorize arbitrary identifiers, runtime barriers,
or additional pending loops. No EA packet, ACK, callback, native state or return
is manufactured. No clock, physics, rendering or FIFO implementation is changed.

The harness gate precedes integration; integration/regression gates precede
staging a preview. Results and any failed gate are recorded below. Browser
multiplayer acceptance belongs to the user; no multiplayer Safari run is claimed.

## Exact policy

| Original callsites | Role | Native arguments |
| --- | --- | --- |
| `49bb07` / `49bb83` | HOST / CLIENT | EAX=60, EDX=15+i, saved ECX=i, 0≤i<N |
| `49bc3b` / `49bc5c` | HOST / CLIENT | EAX=60, EDX=23+i, saved ECX=i, 0≤i<N |
| `49acea` | either | EAX=30, EDX=31 |
| `474cae` | either | EAX=60, EDX=13 |
| `4c5f05` / `4c5f9e` | either | EAX=90/30, EDX=3/4 |
| `4c6429` / `4c64c8` | either | EAX=90/60, EDX=5/6 |

Fixed calls deliberately do not interpret ECX as a machine index. HOST ESI is
the waiting peer, independent of source i. Existing N=2 decisions delegate to
the unchanged baseline. Source15/16 retains NET-4D4B admission; readiness retains
NET-4D3. The grouped mechanism handles the remaining authenticated cases.

The explicit translated caller scope binds application, CPU object, FS, host
thread, original frame, argument tuple and captured native membership. Nested
or invalid scopes mask their parents. At the pending instruction, the policy
requires the matching HOST `4a6ab0` / CLIENT `4a6b87`, established TCP
Client-Server session, unchanged bounded membership and live distinct mapped
connections, correct frame arguments, pending native ACK/request and clear
gate, actual bound main VM ownership, recursion depth exactly1 and real
contenders. Cancellation, termination and reentrant handoff reject admission.
No return address is read from an invented x86 call frame.

The existing safe graphics retirement / release / FIFO readmission helper is
reused. Architectural registers and seven original stack words are checked
across handoff; legitimate termination is not undone. There are no sleeps,
synthetic timer ticks, ACK writes or changes to mutex scheduling.

## Evidence boundaries

The pinned original PE SHA-256 is
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The prior independent audit's4127 instruction records remain byte-matched.

Harness components execute original source/redistribution loops, original
CALL fragments31/13, whole native configuration3/4 and original input
initialization followed by5/6. They are independent prepared sessions, not a
contiguous successful Loading run. Optional outer frontend branches and world
initialization are not proved by invoking their components. Input prerequisites
use original `4c63c0`, never fabricated critical-section pointers.

The whole `49bab0` path has a known genuine graphical/frontend dependency at
`444be0`. No success/no-op replacement is provided. Returning all tested
barriers cannot establish resource transfer completeness, scene construction,
continuous type6 input, countdown, or racing in Safari.

The roster guards retain the accepted strict live-membership contract. Disconnect
or cancellation during Loading is not promoted as a validated recovery path;
rejecting a changed roster is not proof that all native teardown paths progress.
No membership guard is weakened to force progress.

## Results

**Harness gate passed; experimental integration compiled; preview publication is
stopped at the regression gate.** No multiplayer Safari test was run.

| Check | Actual result |
| --- | --- |
| Six components × N2/3/4/8 × request-before-CLIENT/simultaneous |48/48 pass|
| Same components, CLIENTS already in original pending loop before HOST, reversed CLIENT start order |24/24 pass|
| Original native component barrier returns |864, with690 original HOST peer ACK publications/consumptions|
| Guard controls |4992 checks; eleven Boolean rejection projections plus five actual rejection paths per exercised rule/actor|
| Native configuration copy before CLIENT local restoration |11 chunks/2192 bytes; full byte equality in all four CLIENT-first N cases|
| N2 grouped handoffs |0; delegated baseline handles it|
| Grouped handoffs / event drops in the72 cases |13096 /0; handoff count is scheduling-dependent|
| Profile tests |4/4: exact reversibility, authenticated manifest, explicit opt-in,72-case native assertions|
| Pinned PE/CALL/callback-table recheck |pass,4127 instruction records|
| Complete isolated game and API-test build |compile/link pass; existing pthread/memory-growth advisory|
| Existing network/readiness/NET-2/NET-3 regressions |31/33 pass initially; two pre-Start bootstrap failures retained below|
| JS relay/lobby, launcher, persistence, download |11/11 pass; isolated test storage only|
| Further CPU API execution and GPU regression stage |not executed after the failed regression gate|
| New playable preview / multiplayer Safari acceptance |not published / not run|

Each positive component case checks original callback, publication, consumption,
reply and native return exactly once per expected phase/peer. Native timeout,
inactive-peer and cancellation exits are0. It also checks architectural CPU and
stack preservation at real handoffs. The five live negative probes use a copied
CPU, wrong-role PC, invalid nested scope, genuine recursive depth2, and handoff
reentry. Other guard failures (including absent contenders, cancellation,
satisfied state and membership/connection mismatch) are Boolean projections of
the common rejection predicate, not claims of full disconnected-game recovery.
The call-table controls independently cover wrong role/timeout/phase/index,
i≥N, negative-encoded index and excluded runtime callsites. Production does not
compile the harness negative probes.

### Retained failures and decision not to publish

An additional early CLIENT-first trial failed **in the test controller** before
component31: the nonblocking transport snapshot returned `{busy:true}`, but the
controller dereferenced `streams.find`. The new controller retries only incomplete
diagnostic snapshots, at most40 times; it never reruns a native command, waits
for a fake ACK, or changes guest timing. All24 final CLIENT-first cases pass;
25 bounded busy-snapshot retries occurred across them. The failed trial remains
in `local/net4d5b-review-v1/done-N3-client-first`, separate from the final
`confirmed-*` results.

Two **unchanged NET-4D3 reference** cases, N3/B and N3/C, then failed before
Start, with `Native bootstrap timeout N4D3H1`. They produced no original controller
commands and no barrier execution. Their private relay received the neutral
registration, and the CLIENT JavaScript wire observer received original Ready
(op8,address`50331658`) near1178ms /949ms. Its runtime log did not record applying
Ready and later reported `relay startup timeout; no Winsock success`. Thus this
is not an observed failure inside the new Loading scope or its admission.

Six isolated reruns of the **same existing binary** (three per mode) all pass,
without changing runtime, SDK, transport or timeouts. That demonstrates
intermittence, **not a demonstrated cause or a fix**. Whether callback delivery,
installation ordering or another startup dependency lost progress remains open.
The two original failed cases are not converted into passes or removed from the
summary. Increasing deadlines, changing callback order or ignoring the failures
is not part of this implementation.

The automated approval review also rejected advancing to the CPU/GPU stage with
these unresolved regressions. In accordance with the user's stop condition,
there is **no new served preview URL**. The complete isolated compile is retained
in `build/web-net4d5b-v1` (compiled ID
`nfs3-net4d5b-loading-preview-20261114T000112Z`); this is not a published or
Safari-validated preview. The next action is to establish the Ready→runtime
bootstrap failure precisely, then complete the remaining regression gates before
staging. No multiplayer repetition is requested yet.

## Integration, diagnostics and resource evidence

The new CMake option `NFS_NET4D5B_LOADING` defaultsOFF and requires the isolated
D4B/D3/NET-4B/automatic-role temporary profile. It does not change the default
stable two-player policy. `prepare-net4d5b-profile.py` transforms a separately
copied verified D4B profile, authenticates its policy and diagnostics fingerprints,
and refuses changed/duplicate inputs. It changes only scopes, the existing two
pending hooks and passive native milestones. No generated C++ is hand-edited.
The reversible-overlay test restores every transformed file byte-for-byte.

The first generation attempt deliberately rejected an unexpected duplicate anchor
at`4a3690`. Examination showed two existing translations of that original entry
in part26. The adapter now explicitly checks exactly two copies for that one
read-only milestone, one elsewhere. Failed output is retained; the accepted
separate output is `build/net4d5b-loading-profile-v2`.

Diagnostics expose cumulative calls/exits/returns and original callback/ACK
counts for IDs0..35, last completed barrier, active caller/phase and a bounded
128-event ring. The separate64-event native dependency history observes selected
resource, transfer, scene/configuration, input and world-entry PCs, once per
milestone per barrier completion. It records original128Hz clock and configuration
cursor while VM ownership is held. Snapshot export uses atomics/try-locks, never
acquires the guest VM. Omitted/busy data is explicit. An observed milestone is
**not** proof that that function is the current blocking cause; first selected
successor and an exact pending barrier are deliberately distinguished.

`drivers/nglide/voodoo2a.dll` was located in the actual compiled preload data,
not inferred from MEMFS filenames:69120 bytes, SHA-256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
No replacement driver, fake UI or graphical initialization is supplied. The
intended experimental transport remains relay`8004`, automatic roles and MEMFS.
No user database is mounted or accessed by these tests.

## Files and reproducibility

New implementation: `experiments/net4d5b/{admission.h,milestones.h}`.
New harness: `experiments/net4d5b/{CMakeLists.txt,harness_observer.h}`,
`tests/net4d5b_loading.cpp`, `scripts/prepare-net4d5b-fixture.py`,
`scripts/run-net4d5b-loading.cjs`.
New profile/test: `scripts/prepare-net4d5b-profile.py`,
`tests/test_net4d5b_profile.py` and this document.
The only four pre-existing files changed in this task are `CMakeLists.txt`,
`cmake/Web.cmake`, `experiments/net1/guest.cpp` and
`scripts/stage-glide3-game-preview.py`, for explicit opt-in and diagnostics.
Existing source changes from NET-4A..D4B are preserved.

```sh
source ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
export PYTHONDONTWRITEBYTECODE=1
local/modern-tools-py313/bin/python scripts/prepare-net4d5b-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4d5b-fixture-NEW
emcmake cmake -S experiments/net4d5b -B build/net4d5b-harness-NEW -G Ninja \
  -DNET4D5B_CORE="$PWD/build/web-net4d4b-v1/libnfs_core.a" \
  -DNET4D5B_FIXTURE="$PWD/build/net4d5b-fixture-NEW"
cmake --build build/net4d5b-harness-NEW -j 2
node scripts/run-net4d5b-loading.cjs \
  build/net4d5b-harness-NEW/net4d5b_loading.js build/net4d5b-fixture-NEW \
  local/web-data-glide3-five-fog-v1 local/net4d5b-source-N3-NEW \
  3 C 1 source client-first
```

Scenarios: source,redistribute,done,scene,config,input. Orders: request-first,
simultaneous,client-first. Use fresh ignored destinations. `whole` retains the
explicit unavailable UI boundary; it is not advertised as successful Loading.
Final full-byte observer is fixture/harness v3; the policy is identical to the
v1 policy used by the first48 cases. Test artifacts and private diagnostic logs
remain ignored under `local/net4d5b-review-v1`; no user Safari logs are published.

All114 protected artifacts, extra D3/D4B previews and eight foreign files retain
their recorded hashes. Of898 pre-existing nonignored files, only the four
integration files named above changed. Stable policies, stable Glide2/Glide3,
checkpoints, relay, graphics, VM/FIFO implementation, save data, physics and
clocks remain untouched. No cleanup, multiplayer Safari test, commit or push.
