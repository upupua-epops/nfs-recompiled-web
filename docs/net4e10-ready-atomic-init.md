# NET-4E10 — Atomic WebSocket setup and real Ready validation

## Result and preview

**The audited initialization correction passes its directed test, all33 original
network scenarios, independent regressions, seven Safari GPU probes, HTTP and
single-Safari startup. One experimental game preview is published.**

Build: `nfs3-net4e10-ready-atomic-preview-20261115T022620Z`.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e10-ready-atomic-preview-20261115T022620Z/nfs3hp.html>

Use that same URL in all three Safari instances, without `netRole`. Native
Create/Join selects roles; relay remains `ws://127.0.0.1:8004/net1`, HOST alias
`10.0.0.1`. Storage is temporary MEMFS only: no IndexedDB mount, user-save
access, migration or fabricated config. Reload discards the temporary session.
The existing three-endpoint relay is unchanged; if not already running, its
existing command is `node experiments/net4a/relay.cjs` (port8004).

This validates the captured setup race and the current tests, **not every
historical Ready failure or complete Continue N=3 in Safari**. The HOST1 policy
from NET-4E8 is retained without modification and awaits real acceptance.

References: [causal audit](net4e9-ready-root-cause-audit.md),
[HOST1](net4e8-host1-continue-admission.md),
[earlier capture](net4e6b-ready-causal-capture.md),
[original network gate](net4e6c-network-matrix-preview.md).
Private evidence is retained under ignored `local/net4e10-review-v1/`.

## Correction and invariants

Only one preexisting production file changes: `experiments/net1/guest.cpp`.
Its separate create/open/message/close/error calls are replaced by one call to
`socketinit::initialize`, supplied with the **same original callback pointers**.
The URLs, support/version/output guards, real callbacks, Hello encoding, Ready
decoder/publication, native WSADATA, startup deadlines/waits, roles and cleanup
remain byte-for-byte source-equivalent. `tests/test_net4e10_init.py` verifies the
exact bounded guest diff against the initial snapshot and preservation of all
other preexisting nonignored files.

New `experiments/net1/websocket_init.h` performs:

1. Direct execution on the main runtime, or one checked synchronous
   `emscripten_proxy_sync` to that runtime on the SDK system queue. The SDK's
   completion/cancellation contract keeps the request storage valid through
   the synchronous call. No private queue or event buffer is introduced.
2. Validate main-runtime execution, empty published handle, URL and all callback
   pointers. Create the real WebSocket exactly once and check its result.
3. Publish the actual positive SDK handle inside the operation using compare/
   exchange, without overwriting an existing handle. Install message, close,
   error and open handlers with their original signatures/userData/thread
   argument; check every result.
4. Return to the event loop only after all four are installed. A real open may
   then run the original Hello callback and receive the relay's real Ready.
5. On creation/installation failure, return an actual error. Retire only the
   newly created socket; clear its published handle before close/delete,
   preserving any different existing handle. Keep the original failure and
   actual close/delete results in the bounded diagnostic. No second attempt.

Atomicity here is relative to main-runtime WebSocket event dispatch. The helper
has no event-loop yield, Ready wait, VM acquisition/release, guest execution,
transport-mutex wait or synthetic callback. SDK imports execute locally on this
runtime rather than making four independent pthread-to-main requests. The
handle is published **before** handlers can observe it, closing the additional
handle-publication race described in NET-4E9.

The installed SDK source and its public proxying API were inspected, including
`system/lib/pthread/proxying.c:410–446`: sync waits for task completion or its
cancellation outcome. Actual forced OS-pthread cancellation during setup is not
newly exercised. Existing native cancellation/admission semantics are unchanged.

Bounded `[net1-init] atomic-main-runtime` records installed-handler count/result
and cleanup outcomes, at most24 normal setup records; failures remain visible.
Existing Ready op8, Runtime8, HOST9, CLIENT1/HOST1, per-peer ACK1 and native-world
traces remain. No frame/draw logging, timer, relay change or VM policy is added.

## Directed and main-runtime tests

The directed test uses the **formerly failing N=8/C scenario** with a separately
rebuilt baseline, real WebSockets, original frontend/transport and unmodified
relay. It passes once: eight processes,24 real Ready arrivals,24 completed
installations and24 corresponding native publications/startup observations.

The existing passive SDK traces prove that all four setter completions precede
all observed SDK event entries for their socket lifecycle. The plain observer
sees a function installed at each actual Ready arrival; the actual WASM call
returns ready1/dead0, corroborated by original C++ op8/WSAStartup audits and real
harness completion markers. The single main-runtime setup operation explains
why event dispatch cannot enter the previous installation gap; no sleep or
server delay is used to create favorable ordering.

`tests/net4e10_atomic.cpp` exercises the production setup algorithm with isolated
SDK failure doubles: handle before setters, exact callback pointers and order,
wrong runtime/nonempty handle/null callbacks, invalid creation results, each
setter failure, close failure, cleanup, no overwrite if publication is contested,
and a distinct subsequent lifecycle. Doubles **never invoke callbacks or emit
packets**; these are guard/error tests, not network success evidence.

A separate real Node/WASM main-runtime test uses the production helper and the
original `openCallback/messageCallback/errorCallback/closeCallback`:

- Setup returns with handle1, ready0/dead0/revision0 and no sent message yet.
- Real open sends exactly one original Hello; the relay supplies exactly one
  Ready. The same handle becomes ready1/dead0/revision1.
- The test relay actually closes the live connection. Original error/close
  callbacks run; ready becomes0/dead1/revision3. Two terminal callbacks explain
  the two revision increments; they are not duplicate Ready publications.

This tests the helper's direct main-runtime branch; the directed scenario and
matrix test its pthread-proxy branch. Main-branch observations use bounded test
polling/failure deadlines after setup, not runtime synchronization or pacing.
No native EA race, pause state or participant is synthesized by these tests.

## Complete matrix and regressions

All eleven executables required by the original33-case matrix were rebuilt in
**new ignored directories**, with the same fixtures, core dependencies, native
admission profiles, scenarios, arrival procedures and runner deadlines. The
shared guest adapter/header is the functional change. Old executables and all
old failed evidence remain intact. This is not a claim that unchanged old
binaries contain the fix.

`matrix-builds/{builds,mapping,inputs}.json` retain commands, exit codes, source
fingerprints, original/candidate JS/WASM hashes and provenance. `network/plan.json`
pins the rebuilt binaries before execution. Every case runs once; the runner
stops on a nonzero result and never substitutes a successful rerun.

| Gate | Result | Actual coverage |
| --- | --- | --- |
| Original cases1–12 |12/12|NET-4D2B N2/3/4/8 ×A/B/C, including the formerly failing N8/C.|
| Original cases13–24 |12/12|NET-4D3 readiness N2/3/4/8 ×A/B/C.|
| Original cases25–32 |8/8|Legacy paired H/I/J/K/L/M/R/S, original repetitions/components.|
| Original case33 |1/1|NET-3A automatic-role/early-quit component.|
| Atomic-init guards |Pass|Setup/error doubles described above; no generated success events.|
| Scope/preservation tests |4/4|Exact guest diff, unchanged other sources, one proxy/no fabrication, installed SDK local setter behavior.|
| Game/API CPU/WASM compile/link |Pass|Separate `build/web-net4e10-v1`, actual current code.|
| CPU/API regressions |13/13|ABI, FIFO/VM, pause input, Glide3 ownership/threads, NET1, roles/lobby, configuration, video, textures, Fog and memory/range contracts.|
| JS regressions |11/11|Transport/relay, launcher, persistence, Fog preferences and reliable Download; no real user databases.|
| E8/E6/E4/E2B/D5B profile regressions |5+5+5+4+4|Reversible source profiles, native bytes and unchanged prior policies.|
| HOST1/CLIENT1/HOST9/Runtime8 guards |435/527/430/556 checks|Existing predicates/provenance/negative models; not full N-player UI replay.|
| Current components |24/24|Six original Loading components ×N2/3/4/8. Before/after snapshots confirm E8/E6/E4 calls/exits/handoffs0 off-callsite.|
| Native resource guards/package |3/3 tests;3/3 exact files|Missing resources rejected; compiled data offsets/bytes/hashes verified.|
| Safari GPU |7/7|contracts, driver, fixture, pattern, video-modes, serialized-state, draw-sampling-contract.|
| GPU equivalence |Exact RGBA|Current-core synthetic comparison retains non-timing counters, depth/transparency/occlusion, Fog, mirror, textures and LFB/finish. No Windows parity or complete network-handoff scene claim.|
| HTTP + manifest |5/5 complete artifacts|HTML/JS/WASM/data/symbols streamed size/SHA equality; manifest exact.|
| Real Safari startup |Pass|Only Start clicked; actual THRASH binding/context and introduction progress. No menu navigation or multiplayer race.|

The independent runner contains58 successful invocations, including24 component
runs; scope/resource tests, directed/main-runtime tests, matrix and GPU are
recorded separately. The33-case Ready correlator confirms102 SDK processes with
306 real Ready/complete installations, plus72 paired processes with72 real
transport Ready deliveries. Paired harnesses use their original exported receive
path, not SDK initialization; those72 are counted separately. Post-return flag
samples are unlocked observations, corroborated by original audits/consumers,
not invented coherent transport-mutex snapshots.

The inherited whole-world harness limitation remains. Independent Loading and
pause/barrier components do not replay the complete loaded-world Continue UI.
No new N-player ACK/participant/callback/world state was manufactured to bypass
that limitation.

### Preserved errors and historical failures

The NET-4E8 baseline timeout and all earlier E6/D5B failures remain unchanged;
none is erased or called successful. This increment retains also its initial
build/setup errors: a const-qualified attribute pointer rejected by the SDK
signature, legacy CMake cache entries initially omitting UNINITIALIZED toolchain
values, and a directed-run preparation lookup before all mappings existed.
These occurred before those test cases executed; exact compiler/controller
errors are preserved. The API adapter, build-copy parser and preparation filter
were corrected; final compilations and first actual functional test executions
pass. Resuming a failed compilation is not a protocol retry or replacement of
a failed functional matrix case. There are no failed cases in the new33-case
execution and no Ready retry/replay implementation.

## Resources, startup and changes

The compiled data bundle contains byte-identical native files:

| Resource | Bytes | SHA-256 |
| --- | ---: | --- |
|drivers/nglide/voodoo2a.dll|69120|`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`|
|drivers/nglide/glide3x.dll|1425408|`87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6`|
|drivers/nglide/thrash.ini|166|`e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c`|

Packaging the historical wrapper does not translate or run nGlide. Safari at
02:35:03 UTC records private MEMFS, no fabricated config or IDBFS, then actual
`drivers\\nglide\\voodoo2a.dll` binding to `modern_glide3_thrash.dll`. Status
is `Running — temporary session`, canvas640×480 during the native introduction;
that is not a race-resolution/performance measurement. The observed session
is closed after startup. Browser TCP/Ready and Continue acceptance still need
the user's real three-Safari exercise.

Changed preexisting source: `experiments/net1/guest.cpp` only.

New project files:

- `experiments/net1/websocket_init.h`: the setup helper.
- `experiments/net4e10/CMakeLists.txt`, `tests/net4e10_main_init.cpp`,
  `scripts/run-net4e10-main-init.cjs`: real main-runtime/close harness.
- `tests/net4e10_atomic.cpp`, `tests/test_net4e10_init.py`: guards and scope.
- `scripts/prepare-net4e10-matrix.py`, `scripts/run-net4e10-matrix.py`,
  `scripts/analyze-net4e10-ready.py`: separate rebuilt original matrix and passive
  correlation; no modified relay or old harness source.
- This report.

No CMake production option, native admission, shared VM/FIFO implementation,
renderer, physics, clock, persistence, main URL or stable artifact is changed.
Private logs/data/binaries remain ignored. No cleanup, commit or push.

Final fingerprints: all114 protected artifacts, eight unrelated files and26
additional prior preview/probe artifacts match. Of996 preexisting nonignored
files, only the authorized `experiments/net1/guest.cpp` differs. The10 new
project files are listed above. `git diff --check` passes; branch `port-web`,
HEAD `2aebc321` is unchanged. The new preview's HTTP bytes/manifest also match.

## Required three-Safari acceptance

1. Open the exact preview URL above in three Safari instances without `netRole`.
   One Create Game, Client-Server; two Join Game, TCP/IP address `10.0.0.1`.
2. Enter the race, Esc on HOST, verify native pause on all three, then Continue.
3. Verify movement/clocks/presentation resume in all three. If successful,
   repeat Esc→Continue once.
4. Download all three **complete** build-prefixed logs before reloading, even
   if any instance blocks. No marker or console is required.

Keep native machine/role identity, Runtime8/HOST9/CLIENT1/HOST1 calls/returns,
per-peer ACK1 publication/consumption and original world return distinct. A
complete Ready path, successful Node/WASM barrier component or single Safari
startup is not a claim that Continue N=3 works or every historical Ready failure
is fixed. No automated multiplayer Safari race was performed.
